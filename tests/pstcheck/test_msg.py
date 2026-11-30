#!/usr/bin/env python3
#
# Tests of the messaging level of the strict validator for Personal Storage
# Table (PST) files
#
# The tests write the nodes of a small mailbox with the writers of
# test_ndb.py and test_ltp.py, which share no code with libpff, plant one
# fault into them and expect the checker to report exactly that fault.
# Files written by Outlook or other products are checked if the environment
# variable PSTCHECK_SAMPLE_FILES names them (separated by the path separator
# of the platform).
#
# Copyright (C) 2026, grommunio GmbH
#
# Refer to AUTHORS for acknowledgements.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Lesser General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""Tests of the messaging level of pstcheck."""

import collections
import io
import os
import re
import struct
import subprocess
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import ltp  # noqa: E402  pylint: disable=wrong-import-position
import msg  # noqa: E402  pylint: disable=wrong-import-position
import ndb  # noqa: E402  pylint: disable=wrong-import-position
import pstcheck  # noqa: E402  pylint: disable=wrong-import-position
from test_ltp import (  # noqa: E402  pylint: disable=wrong-import-position
    Context,
    Copy,
    Heap,
    add_context,
    multi,
    text,
    write_bth,
    write_pc,
    write_tc,
)
from test_ndb import (  # noqa: E402  pylint: disable=wrong-import-position
    Builder,
    CheckCase,
    pattern,
)

RECORD_KEY = pattern(16, 77)

ROOT = 0x122
SUBTREE = 0x8022
SEARCH_ROOT = 0x8042
DELETED = 0x8062
INBOX = 0x8082
ARCHIVE = 0x80A2
SPAM = 0x2223

MESSAGE_PLAIN = 0x200024
MESSAGE_ATTACHMENTS = 0x200044
MESSAGE_EMBEDDING = 0x200064
MESSAGE_EMPTY = 0x2000A4
MESSAGE_ASSOCIATED = 0x100028
EMBEDDED = 0x200084

GUID_APPOINTMENT = bytes.fromhex("02200600000000 00c000000000000046")
GUID_TASK = bytes.fromhex("03200600000000 00c000000000000046")
GUID_HEADERS = bytes.fromhex("86030200000000 00c000000000000046")
GUID_COMMON = bytes.fromhex("08200600000000 00c000000000000046")

# The names of the name-to-id map: ( wGuid, number or name ). The last two
# are PidLidSideEffects and PidLidHeaderItem, the columns Outlook's object
# model reads of a contents table
NAMES = (
    (3, 0x8205),
    (2, "Keywords"),
    (4, 0x8101),
    (5, "content-class"),
    (1, 0x0085),
    (2, "DoNotForward"),
    (3, 0x8223),
    (6, 0x8510),
    (6, 0x8578),
)
VIEW_NAMES = NAMES[-2:]

_FIXED8 = (0x0005, 0x0006, 0x0007, 0x0014, 0x0040)

# The largest value that is stored in a heap: a larger one is in a subnode,
# which the row of a table and its object share
HEAP_LIMIT = 2047


def tags_of(columns, *more):
    """Returns the tags of the columns of a template besides the row id
    and the row version."""
    return (
        tuple(
            (identifier << 16) | types[0]
            for identifier, types in columns
            if identifier not in (0x67F2, 0x67F3)
        )
        + more
    )


HIERARCHY_TAGS = tags_of(msg.HIERARCHY_COLUMNS)
CONTENTS_TEMPLATE_TAGS = tags_of(msg.CONTENTS_COLUMNS)
VIEW_TAGS = (0x80070003, 0x80080003)
CONTENTS_TAGS = CONTENTS_TEMPLATE_TAGS + VIEW_TAGS + (0x8001001F,)
ASSOCIATED_TAGS = tags_of(msg.ASSOC_CONTENTS_COLUMNS)
SEARCH_TAGS = tags_of(msg.SEARCH_CONTENTS_COLUMNS)
ATTACHMENT_TAGS = tags_of(msg.ATTACHMENT_COLUMNS)
RECIPIENT_TAGS = tags_of(msg.RECIPIENT_COLUMNS)
RECEIVE_TAGS = (0x001A001F, 0x66050003)
OUTGOING_QUEUE_TAGS = tags_of(msg.OUTGOING_QUEUE_COLUMNS)
INTERNAL_16_TAGS = tags_of(msg.INTERNAL_TABLE_16_COLUMNS)
INTERNAL_17_TAGS = tags_of(msg.INTERNAL_TABLE_17_COLUMNS)
INTERNAL_18_TAGS = tags_of(msg.INTERNAL_TABLE_18_COLUMNS)

_TABLE_ONLY = (
    0x0E30,
    0x0E33,
    0x0E34,
    0x0E38,
    0x0E3C,
    0x0E3D,
    0x0E17,
    0x65C6,
    0x3013,
    0x67F1,
)


def entry_id(nid, key=RECORD_KEY):
    """Returns the entry id of a node."""
    return bytes(4) + key + struct.pack("<I", nid)


def persist_data(entry_ids):
    """Returns a PidTagAdditionalRenEntryIdsEx value."""
    data = b""
    for number, value in enumerate(entry_ids):
        elements = (
            struct.pack("<HHI", 2, 4, 0)
            + struct.pack("<HH", 1, len(value))
            + value
            + struct.pack("<HH", 0, 0)
        )
        data += struct.pack("<HH", 0x8001 + number, len(elements)) + elements
    return data + struct.pack("<HH", 0, 0)


class Pc(object):
    """The description of a node with a property context."""

    def __init__(self, properties=(), parent=0, sub_nodes=None):
        # [ id, type, value ]: value is a number for the types of up to
        # 4 bytes and bytes otherwise
        self.properties = [list(item) for item in properties]
        self.parent = parent
        # NID -> Pc, Tc or Raw
        self.sub_nodes = dict(sub_nodes or {})

    def find(self, identifier):
        """Returns [ id, type, value ] of a property or None."""
        for item in self.properties:
            if item[0] == identifier:
                return item
        return None

    def get(self, identifier):
        """Returns the value of a property."""
        return self.find(identifier)[2]

    def set(self, identifier, ptype, value):
        """Sets or adds a property."""
        item = self.find(identifier)
        if item is None:
            self.properties.append([identifier, ptype, value])
        else:
            item[1:3] = [ptype, value]

    def remove(self, identifier):
        """Removes a property."""
        self.properties.remove(self.find(identifier))

    def context(self):
        """Returns the test_ltp.Context of the node."""
        context = write_pc(self.properties, heap_limit=HEAP_LIMIT)
        for nid in sorted(self.sub_nodes):
            context.sub_nodes.append((nid, self.sub_nodes[nid].context()))
        return context


class Tc(object):
    """The description of a node with a table context."""

    def __init__(self, tags, rows=(), parent=0):
        self.tags = tuple(tags)
        # [ row id, row version, { tag: value } ]: value is a number for
        # the types of up to 8 bytes and bytes otherwise
        self.rows = [list(row) for row in rows]
        self.parent = parent

    def row(self, row_id):
        """Returns the cells of a row."""
        for row in self.rows:
            if row[0] == row_id:
                return row[2]
        raise KeyError(row_id)

    def remove(self, row_id):
        """Removes a row."""
        self.rows = [row for row in self.rows if row[0] != row_id]

    def context(self):
        """Returns the test_ltp.Context of the node."""
        return write_tc(self.tags, self.rows, heap_limit=HEAP_LIMIT)


class Raw(object):
    """The description of a node with raw data or none."""

    def __init__(self, data=None, parent=0):
        self.data = data
        self.parent = parent

    def context(self):
        """Returns the data of the node as subnode content."""
        return self.data


def build(nodes, crypt_method=ndb.CRYPT_PERMUTE):
    """Returns the image of a file with the given nodes: NID -> Pc, Tc or
    Raw."""
    builder = Builder(crypt_method)
    builder.unique = 0x10000
    builder.shared_values = {}
    for nid in sorted(nodes):
        node = nodes[nid]
        if isinstance(node, Raw):
            builder.add_node(
                nid, builder.add_data(node.data) if node.data else 0, 0, node.parent
            )
        else:
            data_bid, sub_bid = add_context(builder, node.context())
            builder.add_node(nid, data_bid, sub_bid, node.parent)
    return builder.finish()


def item_map(entries=(), client=0x9C, key_size=16, root_size=4):
    """Returns the data of an item identifier map (node 0xc01) with the
    given ( item identifier, NID ) entries, in this order."""
    heap = Heap(client)
    root = heap.allocate(bytes(root_size))
    header = heap.allocate(bytes(8))
    write_bth(
        heap,
        header,
        key_size,
        4,
        [
            (int.from_bytes(key, "little"), struct.pack("<I", nid))
            for key, nid in entries
        ],
    )
    heap.get(root)[0:4] = struct.pack("<I", header)
    heap.user_root = root
    pages = heap.build()
    assert len(pages) == 1
    return bytes(pages[0])


def cell_value(ptype, value):
    """Returns the value of a property as the value of a cell."""
    if ptype in _FIXED8:
        return int.from_bytes(value, "little")
    return value


def name_map(names=NAMES, padding=True, buckets=251):
    """Returns the name-to-id map of ( wGuid, number or name )."""
    entries = b""
    strings = b""
    records = collections.OrderedDict()
    for index, (guid, name) in enumerate(names):
        kind = guid << 1
        if isinstance(name, str):
            kind |= 1
            value = len(strings)
            data = text(name)
            strings += struct.pack("<I", len(data)) + data
            if padding:
                strings += bytes(-len(strings) % 4)
            base = ndb.compute_crc(data)
        else:
            value = base = name
        entries += struct.pack("<IHH", value, kind, index)
        records.setdefault((base ^ kind) % buckets, []).append(
            struct.pack("<IHH", base, kind, index)
        )
    properties = [
        (0x0001, 0x0003, buckets),
        (0x0002, 0x0102, GUID_APPOINTMENT + GUID_TASK + GUID_HEADERS + GUID_COMMON),
        (0x0003, 0x0102, entries),
        (0x0004, 0x0102, strings),
    ]
    for bucket in sorted(records):
        properties.append((0x1000 + bucket, 0x0102, b"".join(records[bucket])))
    return Pc(properties)


class _Auto(int):
    """A size that the mailbox sets when its nodes are made, see
    Mailbox.finish_message. A test that plants another size replaces it."""


AUTO = _Auto(0x7F000000)

_INLINE = {0x0002: 2, 0x0003: 4, 0x0004: 4, 0x000A: 4, 0x000B: 1}


def content_size(content):
    """Returns the size of the data of a node and of its subnodes."""
    if content is None:
        return 0
    if isinstance(content, Context):
        return sum(len(page) for page in content.heap.build()) + sum(
            content_size(child) for _, child in content.sub_nodes
        )
    if isinstance(content, list):
        return sum(len(block) for block in content)
    return len(content)


def values_size(node):
    """Returns the sum of the sizes of the values of an attachment as
    Outlook counts them for PidTagAttachSize."""
    total = 0
    for _, ptype, value in node.properties:
        if ptype in _INLINE:
            total += _INLINE[ptype]
        elif ptype == 0x000D and len(value) == 8:
            total += struct.unpack("<I", value[4:8])[0]
        else:
            total += len(value)
    return total


def message(subject, flags, parent, extra=(), sub_nodes=None):
    """Returns a message."""
    properties = [
        (0x001A, 0x001F, text("IPM.Note")),
        (0x0E07, 0x0003, flags),
        (0x0E08, 0x0003, AUTO),
        (0x3007, 0x0040, pattern(8, 31)),
        (0x3008, 0x0040, pattern(8, 32)),
        (0x300B, 0x0102, pattern(16, 33 + len(subject or ""))),
    ]
    if subject is not None:
        properties.append((0x0037, 0x001F, text(subject)))
    properties.extend(extra)
    # The start of the body, as written by Outlook
    for identifier, ptype, value in extra:
        if (identifier, ptype) == (0x1000, 0x001F):
            properties.append((0x6619, 0x001F, value[:510]))
    if sub_nodes is None:
        sub_nodes = {0x692: Tc(RECIPIENT_TAGS)}
    return Pc(properties, parent, sub_nodes)


def attachment(name, data, extra=(), sub_nodes=None):
    """Returns an attachment."""
    properties = [
        (0x0E20, 0x0003, AUTO),
        (0x3705, 0x0003, 1),
        (0x370B, 0x0003, 0xFFFFFFFF),
        (0x3704, 0x001F, text(name)),
    ]
    if data is not None:
        properties.append((0x3701, 0x0102, data))
    properties.extend(extra)
    return Pc(properties, 0, sub_nodes)


class Mailbox(object):
    """The description of a mailbox, from which the nodes of a file
    follow.

    What the tables say about folders, messages and attachments is
    derived when nodes() is called: a fault planted before is in every
    place where the object is described, a fault planted into the nodes
    is in one place only.
    """

    def __init__(self):
        self._version = 0
        self.contents_tags = CONTENTS_TAGS
        self.names = name_map()
        self.store = Pc(
            [
                (0x0FF9, 0x0102, RECORD_KEY),
                (0x3001, 0x001F, text("Test")),
                (0x35DF, 0x0003, 0x8B),
                (0x35E0, 0x0102, entry_id(SUBTREE)),
                (0x35E3, 0x0102, entry_id(DELETED)),
                (0x35E7, 0x0102, entry_id(SEARCH_ROOT)),
                (0x67FF, 0x0003, 0),
                (0x3416, 0x0102, entry_id(SPAM)),
                (0x0E34, 0x0102, pattern(24, 5)),
            ]
        )
        special = [
            (0x36D0, 0x0102, entry_id(ARCHIVE)),
            (0x36D1, 0x0102, b""),
            (0x36D7, 0x0102, pattern(46, 6)),
            (0x36D8, 0x1102, multi([entry_id(ARCHIVE), b"", pattern(46, 7)])),
            (0x36D9, 0x0102, persist_data([entry_id(DELETED), pattern(46, 8)])),
        ]
        # NID -> [ name, nidParent, further properties ]
        self.folders = collections.OrderedDict(
            (
                (ROOT, ["", ROOT, special]),
                (SUBTREE, ["Top of Personal Folders", ROOT, []]),
                (SEARCH_ROOT, ["Search Root", ROOT, []]),
                (DELETED, ["Deleted Items", SUBTREE, []]),
                (
                    INBOX,
                    ["Inbox", SUBTREE, special + [(0x3613, 0x001F, text("IPF.Note"))]],
                ),
                (ARCHIVE, ["Archive", INBOX, []]),
                (SPAM, ["SPAM Search Folder 2", ROOT, []]),
            )
        )
        embedded = message(
            "\x01\x01Embedded",
            0x11,
            0,
            [(0x0E04, 0x001F, text("Embedded Recipient"))],
            sub_nodes={
                0x692: Tc(RECIPIENT_TAGS, [self.recipient(21, "Embedded Recipient")]),
                0x8085: attachment("inner.bin", pattern(64, 9)),
            },
        )
        self.messages = collections.OrderedDict(
            (
                (
                    MESSAGE_PLAIN,
                    message(
                        "\x01\x01Hello",
                        0x01,
                        INBOX,
                        [
                            (0x0E04, 0x001F, text("Recipient One")),
                            (0x0E03, 0x001F, text("Recipient Two")),
                            (0x1000, 0x001F, text("A short body")),
                            (0x8001, 0x001F, text("Category")),
                            (0x8000, 0x0003, 15),
                            (0x0017, 0x0003, 1),
                            (0x0E06, 0x0040, pattern(8, 34)),
                        ],
                        {
                            0x692: Tc(
                                RECIPIENT_TAGS + (0x5FFD0003, 0x80040003),
                                [
                                    self.recipient(11, "Recipient One"),
                                    self.recipient(12, "Recipient Two", 2),
                                ],
                            )
                        },
                    ),
                ),
                (
                    MESSAGE_ATTACHMENTS,
                    message(
                        "\x01\x05RE: Subject",
                        0x10,
                        INBOX,
                        [
                            (0x1000, 0x001F, text("b" * 5000)),
                            (0x0070, 0x001F, text("Subject")),
                        ],
                        {
                            0x692: Tc(RECIPIENT_TAGS),
                            0x8025: attachment("a.txt", pattern(100, 10)),
                            0x8045: attachment(
                                "b.bin",
                                pattern(20000, 11),
                                [(0x3707, 0x001F, text("b long name.bin"))],
                            ),
                        },
                    ),
                ),
                (
                    MESSAGE_EMBEDDING,
                    message(
                        "\x01\x01Forwarded",
                        0x11,
                        ARCHIVE,
                        [(0x0E04, 0x001F, text("Recipient Three"))],
                        sub_nodes={
                            0x692: Tc(
                                RECIPIENT_TAGS, [self.recipient(13, "Recipient Three")]
                            ),
                            0x8065: attachment(
                                "Embedded",
                                None,
                                [
                                    (
                                        0x3701,
                                        0x000D,
                                        struct.pack(
                                            "<II", EMBEDDED, embedded.get(0x0E08)
                                        ),
                                    ),
                                ],
                                {EMBEDDED: embedded},
                            ),
                        },
                    ),
                ),
                (MESSAGE_EMPTY, message("", 0x01, DELETED)),
                (
                    MESSAGE_ASSOCIATED,
                    message(
                        None,
                        0x41,
                        INBOX,
                        [
                            (0x3001, 0x001F, text("Configuration")),
                            (0x7003, 0x0003, 2),
                        ],
                    ),
                ),
            )
        )
        self.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].set(0x3705, 0x0003, 5)
        self.receive_folders = [("", INBOX), ("IPM", INBOX), ("IPC", ROOT)]

    def version(self):
        """Returns the next row version."""
        self._version += 1
        return self._version

    def recipient(self, row_id, name, kind=1):
        """Returns a row of a recipient table."""
        return [
            row_id,
            self.version(),
            {
                0x0C150003: kind,
                0x3001001F: text(name),
                0x3002001F: text("SMTP"),
                0x3003001F: text(name.replace(" ", ".") + "@example.com"),
                0x0E0F000B: 1,
                0x0FFE0003: 6,
                0x300B0102: pattern(20, row_id),
            },
        ]

    @staticmethod
    def contents_cells(node):
        """Returns the cells of the row of a message in a contents table
        that are no copies of its properties: PidTagMessageStatus and
        PidTagConversationId, which Outlook computes from the conversation
        topic and index of the message ([MS-PST] 5.4)."""
        cells = {0x0E170003: 0}
        topic = node.find(0x0070)
        index = node.find(0x0071)
        tracking = node.find(0x3016)
        value = msg.conversation_id(
            topic[2] if topic is not None and topic[1] == 0x001F else None,
            index[2] if index is not None and index[1] == 0x0102 else None,
            tracking is not None and tracking[1] == 0x000B and tracking[2],
        )
        if value is not None and value is not msg.CONVERSATION_ID_UNKNOWN:
            cells[0x30130102] = value
        return cells

    def row(self, row_id, node, tags, extra=None):
        """Returns the row of a table for an object."""
        cells = dict(extra or {})
        for tag in tags:
            item = node.find(tag >> 16)
            if (
                item is not None
                and item[1] == tag & 0xFFFF
                and tag >> 16 not in _TABLE_ONLY
            ):
                cells[tag] = cell_value(item[1], item[2])
        return [row_id, self.version(), cells]

    def finish_message(self, node):
        """Adds the attachment table of a message and of the messages it
        embeds and sets the sizes that were left to the mailbox:
        PidTagMessageSize, the size of the data of the node and of its
        subnodes, ulSize of an embedded message and PidTagAttachSize, the
        sum of the sizes of the values. Returns PidTagMessageSize."""
        rows = []
        for nid in sorted(node.sub_nodes):
            if nid & 0x1F != 0x05:
                continue
            child = node.sub_nodes[nid]
            for number in sorted(child.sub_nodes):
                if not isinstance(child.sub_nodes[number], Pc):
                    continue
                size = self.finish_message(child.sub_nodes[number])
                item = child.find(0x3701)
                if (
                    item is not None
                    and item[1] == 0x000D
                    and item[2] == struct.pack("<II", number, AUTO)
                    and isinstance(size, int)
                ):
                    item[2] = struct.pack("<II", number, size)
            item = child.find(0x0E20)
            if item is not None and isinstance(item[2], _Auto):
                item[2] = 0
                item[2] = values_size(child)
            rows.append(self.row(nid, child, ATTACHMENT_TAGS))
        if rows:
            node.sub_nodes[0x671] = Tc(ATTACHMENT_TAGS, rows)
        item = node.find(0x0E08)
        if item is not None and isinstance(item[2], _Auto):
            item[2] = 0
            item[2] = content_size(node.context())
        return None if item is None else item[2]

    def nodes(self):
        """Returns the nodes of the file: NID -> Pc, Tc or Raw."""
        receive = [
            [number + 1, self.version(), {0x001A001F: text(name), 0x66050003: folder}]
            for number, (name, folder) in enumerate(self.receive_folders)
        ]
        nodes = {
            0x21: self.store,
            0x61: self.names,
            0x1E1: Raw(),
            0x201: Raw(struct.pack("<I", SPAM)),
            0x261: Raw(),
            0x60D: Tc(HIERARCHY_TAGS),
            0x60E: Tc(CONTENTS_TEMPLATE_TAGS),
            0x60F: Tc(ASSOCIATED_TAGS),
            0x610: Tc(SEARCH_TAGS),
            0x62B: Tc(RECEIVE_TAGS, receive),
            0x64C: Tc(OUTGOING_QUEUE_TAGS),
            0x671: Tc(ATTACHMENT_TAGS),
            0x692: Tc(RECIPIENT_TAGS),
            0x6B6: Tc(INTERNAL_16_TAGS),
            0x6D7: Tc(INTERNAL_17_TAGS),
            0x6F8: Tc(INTERNAL_18_TAGS),
            0xC01: Raw(item_map()),
            0xEC1: Raw(),
            0x2226: Raw(),
            0x2227: Pc([(0x660B, 0x0003, 0)]),
            0x2230: Tc(SEARCH_TAGS),
        }
        for nid, node in self.messages.items():
            self.finish_message(node)
            nodes[nid] = node
        for nid, (name, parent, extra) in self.folders.items():
            children = [
                child
                for child, entry in self.folders.items()
                if entry[1] == nid and child != nid
            ]
            normal = [
                number
                for number, node in self.messages.items()
                if node.parent == nid and number & 0x1F == 0x04
            ]
            associated = [
                number
                for number, node in self.messages.items()
                if node.parent == nid and number & 0x1F == 0x08
            ]
            nodes[nid] = Pc(
                [
                    (0x3001, 0x001F, text(name)),
                    (0x3602, 0x0003, len(normal)),
                    (
                        0x3603,
                        0x0003,
                        len(
                            [
                                number
                                for number in normal
                                if not (
                                    self.messages[number].find(0x0E07) or [0, 0, 0]
                                )[2]
                                & 1
                            ]
                        ),
                    ),
                    (0x360A, 0x000B, 1 if children else 0),
                ]
                + list(extra),
                parent,
            )
            if nid & 0x1F != 0x02:
                continue
            nodes[nid + 0x0C] = Tc(
                self.contents_tags,
                [
                    self.row(
                        number,
                        self.messages[number],
                        self.contents_tags,
                        self.contents_cells(self.messages[number]),
                    )
                    for number in normal
                ],
            )
            nodes[nid + 0x0D] = Tc(
                ASSOCIATED_TAGS,
                [
                    self.row(
                        number, self.messages[number], ASSOCIATED_TAGS, {0x0E170003: 0}
                    )
                    for number in associated
                ],
            )
        for nid in self.folders:
            if nid & 0x1F != 0x02:
                continue
            nodes[nid + 0x0B] = Tc(
                HIERARCHY_TAGS,
                [
                    self.row(child, nodes[child], HIERARCHY_TAGS)
                    for child, entry in self.folders.items()
                    if entry[1] == nid and child != nid
                ],
            )
        return nodes


def _resize_message(node):
    """Sets the sizes of a message and of the messages it embeds to
    what its nodes hold. Returns PidTagMessageSize."""
    table = node.sub_nodes.get(0x671)
    for nid in sorted(node.sub_nodes):
        child = node.sub_nodes[nid]
        if nid & 0x1F != 0x05 or not isinstance(child, Pc):
            continue
        for number in sorted(child.sub_nodes):
            inner = child.sub_nodes[number]
            if not isinstance(inner, Pc) or inner.find(0x0E08) is None:
                continue
            size = _resize_message(inner)
            item = child.find(0x3701)
            if (
                item is not None
                and item[1] == 0x000D
                and item[2][:4] == struct.pack("<I", number)
            ):
                item[2] = struct.pack("<II", number, size)
        item = child.find(0x0E20)
        if item is not None and item[1] == 0x0003:
            item[2] = 0
            item[2] = values_size(child)
            if isinstance(table, Tc):
                for row in table.rows:
                    if row[0] == nid and 0x0E200003 in row[2]:
                        row[2][0x0E200003] = item[2]
    item = node.find(0x0E08)
    if item is None or item[1] != 0x0003:
        return 0
    item[2] = content_size(node.context())
    return item[2]


def resize(nodes):
    """Sets the sizes of the messages and attachments of the nodes to
    what the nodes hold now, in the objects and in the rows of the
    tables: for a fault that was planted into the nodes and changes the
    size of a message as a side effect."""
    for nid in sorted(nodes):
        node = nodes[nid]
        if nid & 0x1F not in (0x04, 0x08) or not isinstance(node, Pc):
            continue
        size = _resize_message(node)
        table = nodes.get(node.parent + (0x0C if nid & 0x1F == 0x04 else 0x0D))
        if isinstance(table, Tc):
            for row in table.rows:
                if row[0] == nid and 0x0E080003 in row[2]:
                    row[2][0x0E080003] = size
    return nodes


def set_count(nodes, nid, identifier, value):
    """Sets a count of a folder, in the folder and in the row of the
    hierarchy table of its parent."""
    ptype = 0x000B if identifier == 0x360A else 0x0003
    nodes[nid].set(identifier, ptype, value)
    if nid != ROOT:
        nodes[nodes[nid].parent + 0x0B].row(nid)[(identifier << 16) | ptype] = value


class MsgCase(CheckCase):
    """Base class with the check helpers of this level."""

    def check(self, image, tolerant=False, allowed=(), measure=False, lower=()):
        """Checks an image up to the messaging level. Returns ( report,
        output ). The levels below must find nothing but the codes of
        lower."""
        path = image if isinstance(image, str) else self.write(image)
        stream = io.StringIO()
        report = ndb.Report(
            stream=stream, lines_per_code=5, tolerant=tolerant, allowed=allowed
        )
        with ndb.NdbFile(path) as ndb_file:
            ndb_file.check(report, measure=measure)
            if not report.fatal:
                ltp.check(ndb_file, report)
            if not isinstance(image, str):
                self.assertEqual(
                    set(report.violation_codes) - set(lower), set(), stream.getvalue()
                )
            if not report.fatal:
                msg.check(ndb_file, report)
        return report, stream.getvalue()

    def expect(self, nodes, codes, also=(), tolerance=False, lower=(), count=None):
        """Checks that exactly the given codes are violations of a file
        with the given nodes.

        A code that is a tolerance must be a warning in tolerant mode.
        """
        image = build(nodes) if isinstance(nodes, dict) else nodes
        result, output = self.check(image, lower=lower)
        found = set(result.violation_codes) - set(lower)
        for code in codes:
            self.assertIn(code, found, output)
        self.assertEqual(found - set(codes) - set(also), set(), output)
        self.assertEqual(result.warnings, 0, output)
        if count is not None:
            self.assertEqual(
                sum(result.violation_codes[code] for code in codes), count, output
            )
        if tolerance:
            for code in codes:
                self.assertIn(code, msg.TOLERANCES)
            report, output = self.check(image, tolerant=True, lower=lower)
            self.assertEqual(
                set(report.violation_codes) - set(also) - set(lower), set(), output
            )
            for code in codes:
                self.assertIn(code, report.warning_codes, output)
            report, output = self.check(image, allowed=codes, lower=lower)
            self.assertEqual(
                set(report.violation_codes) - set(also) - set(lower), set(), output
            )
        else:
            for code in codes:
                self.assertNotIn(code, msg.TOLERANCES)
        return result


class PrimitivesTest(unittest.TestCase):
    """Tests of the functions that the checks are built from."""

    def test_multiple_binary(self):
        self.assertEqual(
            msg._split_multiple_binary(multi([b"ab", b"", b"cde"])),
            [b"ab", b"", b"cde"],
        )
        self.assertEqual(msg._split_multiple_binary(multi([])), [])
        self.assertIsNone(msg._split_multiple_binary(b"\x01\x00"))
        self.assertIsNone(msg._split_multiple_binary(struct.pack("<II", 2, 12)))
        self.assertIsNone(
            msg._split_multiple_binary(struct.pack("<III", 2, 14, 12) + b"abc")
        )
        self.assertIsNone(
            msg._split_multiple_binary(struct.pack("<II", 1, 50) + b"abc")
        )

    def test_persist_data(self):
        first, second = entry_id(INBOX), pattern(46, 1)
        self.assertEqual(
            msg._split_persist_data(persist_data([first, second])), [first, second]
        )
        self.assertEqual(msg._split_persist_data(b""), [])
        self.assertEqual(
            msg._split_persist_data(struct.pack("<HH", 0, 0) + b"junk"), []
        )
        self.assertIsNone(
            msg._split_persist_data(struct.pack("<HH", 0x8001, 40) + bytes(8))
        )
        self.assertIsNone(
            msg._split_persist_data(struct.pack("<HHHH", 0x8001, 8, 1, 24) + bytes(4))
        )

    def test_contains(self):
        values = [3, 5, 9]
        for value in range(11):
            self.assertEqual(msg._contains(values, value), value in values)
        self.assertFalse(msg._contains([], 1))

    def test_template_columns(self):
        # The column lists are those of the templates that Outlook
        # writes by their size: [MS-PST] 2.4.4.4.1, 2.4.4.5.1, 2.4.4.6.1,
        # 2.4.8.6.2.1, 2.4.6.1.1 and 2.4.5.3.1 and one more column of the
        # contents, the associated contents and the search contents table
        for columns, count in (
            (msg.HIERARCHY_COLUMNS, 13),
            (msg.CONTENTS_COLUMNS, 28),
            (msg.ASSOC_CONTENTS_COLUMNS, 15),
            (msg.SEARCH_CONTENTS_COLUMNS, 19),
            (msg.ATTACHMENT_COLUMNS, 6),
            (msg.RECIPIENT_COLUMNS, 14),
        ):
            self.assertEqual(len(columns), count)
            self.assertEqual(len(set(pid for pid, _ in columns)), count)
            self.assertTrue(all(len(types) == 1 for _, types in columns))
        for columns, identifier in msg.OUTLOOK_COLUMNS:
            self.assertIn(identifier, dict(columns))

    def test_required_columns(self):
        # What the Inbox Repair Tool of Outlook reports as "TC (nid=...)
        # missing required column (...)" for a table whose TCINFO it
        # rejects, per kind of table
        for columns, required, optional in (
            (
                msg.HIERARCHY_COLUMNS,
                "0E300102 0E330014 0E340102 0E380003 3001001F 36020003 "
                "36030003 360A000B 3613001F 66350003 66360003",
                (),
            ),
            (
                msg.CONTENTS_COLUMNS,
                "00170003 001A001F 00360003 0037001F 00390040 0042001F "
                "0057000B 0058000B 0070001F 00710102 0E03001F 0E04001F "
                "0E060040 0E070003 0E080003 0E170003 0E300102 0E330014 "
                "0E340102 0E380003 0E3C0102 0E3D0102 10970003 30080040 "
                "30130102 65C60003",
                (),
            ),
            (
                msg.ASSOC_CONTENTS_COLUMNS,
                "001A001F 3001001F 6800001F 6803000B 68051003 682F001F "
                "70030003 70040102 70050102 7006001F 70070003",
                (0x0E070003, 0x0E170003),
            ),
            (
                msg.SEARCH_CONTENTS_COLUMNS,
                "00170003 001A001F 00360003 0037001F 0042001F 0057000B "
                "0058000B 0E03001F 0E04001F 0E05001F 0E060040 0E070003 "
                "0E080003 0E170003 0E2A000B 30080040 67F10003",
                (),
            ),
            (msg.ATTACHMENT_COLUMNS, "0E200003 3704001F 37050003 370B0003", ()),
            (
                msg.RECIPIENT_COLUMNS,
                "0C150003 0E0F000B 0FF90102 0FFE0003 0FFF0102 3001001F "
                "3002001F 3003001F 300B0102 39000003 39FF001F 3A40000B",
                (),
            ),
            (msg.OUTGOING_QUEUE_COLUMNS, "00390040 0E100003 0E140003", ()),
            (msg.INTERNAL_TABLE_16_COLUMNS, "0E330014 0E370102 0E380003", ()),
            (
                msg.INTERNAL_TABLE_17_COLUMNS,
                "001A001F 0E300102 0E310102 0E330014 0E340102 0E380003 0E3E0102",
                (),
            ),
        ):
            tags = set(
                (identifier << 16) | types[0]
                for identifier, types in columns
                if (identifier, types) not in ((0x67F2, (0x0003,)), (0x67F3, (0x0003,)))
            )
            self.assertEqual(
                tags - set(optional), set(int(tag, 16) for tag in required.split())
            )


class CleanFileTest(MsgCase):
    """Checks files without faults."""

    def test_file(self):
        mailbox = Mailbox()
        image = build(mailbox.nodes())
        report, output = self.check(image, measure=True)
        self.assertEqual(report.violations, 0, output)
        self.assertEqual(report.warnings, 0, output)
        self.assertIn(
            "M msg-counts: folders 6 search folders 1 messages 4 "
            "associated messages 1 attachments 4 embedded messages 1 "
            "recipients 4 named properties 9\n",
            output,
        )
        self.assertIn(
            "M msg-tree: folders below the root folder 7, messages in them "
            "4, attachments of these messages 3\n",
            output,
        )

    def test_encodings(self):
        for method in (ndb.CRYPT_NONE, ndb.CRYPT_CYCLIC):
            report, output = self.check(build(Mailbox().nodes(), crypt_method=method))
            self.assertEqual((report.violations, report.warnings), (0, 0), output)

    def test_minimum(self):
        # The nodes of [MS-PST] 2.7.1 and nothing else: no receive folder
        # table, no named property, no message
        mailbox = Mailbox()
        mailbox.messages.clear()
        del mailbox.folders[INBOX], mailbox.folders[ARCHIVE]
        mailbox.folders[ROOT][2] = []
        mailbox.names = Pc([(0x0001, 0x0003, 251)])
        mailbox.contents_tags = CONTENTS_TEMPLATE_TAGS
        mailbox.store.set(0x35DF, 0x0003, 0x89)
        nodes = mailbox.nodes()
        for nid in (0x62B, 0x261, 0x2226, 0x2227, 0x2230):
            del nodes[nid]
        # Such a file is not what Outlook writes: its Inbox Repair Tool
        # misses the receive folder table and the nodes of the search
        # folder
        self.expect(
            nodes,
            ["NODE.OUTLOOK-MISSING", "FOLDER.SEARCH-NODES"],
            tolerance=True,
            count=4,
        )
        for nid in (0x64C, 0x6B6, 0x6D7, 0x6F8, 0xC01, 0xEC1):
            del nodes[nid]
        self.expect(
            nodes,
            ["NODE.OUTLOOK-MISSING", "FOLDER.SEARCH-NODES"],
            tolerance=True,
            count=10,
        )

    def test_large_folder(self):
        # A contents table with a row matrix of several blocks in a
        # subnode and a heap of several pages
        mailbox = Mailbox()
        for index in range(600):
            mailbox.messages[0x200104 + 0x20 * index] = message(
                "\x01\x01Message %d" % index,
                index & 1,
                ARCHIVE,
                [(0x0042, 0x001F, text("Sender %d" % index))],
            )
        report, output = self.check(build(mailbox.nodes()), measure=True)
        self.assertEqual((report.violations, report.warnings), (0, 0), output)
        self.assertIn(" messages 604 ", output)

    def test_deep_embedding(self):
        # Messages in messages: every level is checked
        mailbox = Mailbox()
        inner = message("\x01\x01Level 0", 0x01, 0)
        for level in range(1, 12):
            inner = message(
                "\x01\x01Level %d" % level,
                0x11,
                0,
                sub_nodes={
                    0x692: Tc(RECIPIENT_TAGS),
                    0x8025: attachment(
                        "Level",
                        None,
                        [
                            (
                                0x3701,
                                0x000D,
                                struct.pack("<II", EMBEDDED, inner.get(0x0E08)),
                            )
                        ],
                        {EMBEDDED: inner},
                    ),
                },
            )
            inner.sub_nodes[0x8025].set(0x3705, 0x0003, 5)
        inner.parent = INBOX
        mailbox.messages[0x2000C4] = inner
        nodes = mailbox.nodes()
        report, output = self.check(build(nodes), measure=True)
        self.assertEqual((report.violations, report.warnings), (0, 0), output)
        self.assertIn(" embedded messages 12 ", output)
        # A fault at the innermost level is found
        node = nodes[0x2000C4]
        for _ in range(11):
            node = node.sub_nodes[0x8025].sub_nodes[EMBEDDED]
        node.remove(0x300B)
        result = self.expect(resize(nodes), ["MESSAGE.PROPERTY-MISSING"])
        self.assertEqual(result.violations, 1)


class NodeTest(MsgCase):
    """Faults of the mandatory nodes, [MS-PST] 2.7.1."""

    def test_missing(self):
        for nid in (0x1E1, 0x201, 0x60D, 0x60E, 0x60F, 0x610, 0x671, 0x692):
            nodes = Mailbox().nodes()
            del nodes[nid]
            self.expect(nodes, ["NODE.MISSING"], count=1)

    def test_missing_store(self):
        nodes = Mailbox().nodes()
        del nodes[0x21]
        self.expect(nodes, ["NODE.MISSING"], count=1)

    def test_missing_name_map(self):
        nodes = Mailbox().nodes()
        del nodes[0x61]
        self.expect(nodes, ["NODE.MISSING"], count=1)

    def test_missing_root_folder(self):
        nodes = Mailbox().nodes()
        del nodes[ROOT]
        # Nothing has a parent any more
        self.expect(
            nodes,
            ["NODE.MISSING"],
            also=("FOLDER.PARENT", "FOLDER.TABLE-ORPHAN", "STORE.RECEIVE-FOLDER"),
        )

    def test_missing_search_folder(self):
        mailbox = Mailbox()
        del mailbox.folders[SPAM]
        mailbox.store.remove(0x3416)
        nodes = mailbox.nodes()
        nodes[0x201] = Raw()
        self.expect(nodes, ["NODE.MISSING"], count=1)

    def test_outlook_missing(self):
        # The nodes that only Outlook and its Inbox Repair Tool demand
        for nid in (0x62B, 0x64C, 0x6B6, 0x6D7, 0x6F8, 0xC01, 0xEC1):
            nodes = Mailbox().nodes()
            del nodes[nid]
            self.expect(nodes, ["NODE.OUTLOOK-MISSING"], tolerance=True, count=1)

    def test_outlook_columns(self):
        for nid in (0x64C, 0x6B6, 0x6D7, 0x6F8):
            nodes = Mailbox().nodes()
            nodes[nid].tags = nodes[nid].tags[1:]
            self.expect(nodes, ["NODE.OUTLOOK-COLUMNS"], count=1)
        # Outlook adds columns and rows to these tables
        nodes = Mailbox().nodes()
        nodes[0x64C].tags += (0x0E070003, 0x0E29001F)
        nodes[0x6F8].rows.append([0x14, 1, {0x30070040: 5}])
        self.expect(nodes, [])

    def test_item_map(self):
        # As written by Outlook: 34 bytes without entries
        self.assertEqual(
            item_map().hex(),
            ("1800ec9c200000000000000040000000b510040000000000020000000c0010001800"),
        )
        keys = sorted(pattern(16, seed) for seed in (9, 80, 200))
        nodes = Mailbox().nodes()
        nodes[0xC01] = Raw(item_map(zip(keys, (INBOX, MESSAGE_PLAIN, SPAM))))
        self.expect(nodes, [])
        # An entry for a node that does not exist
        nodes[0xC01] = Raw(item_map(zip(keys, (INBOX, 0x8FE2, SPAM))))
        self.expect(nodes, ["NODE.ITEM-MAP-ENTRY"], count=1)
        # Item identifiers that are not in order
        nodes[0xC01] = Raw(item_map(zip(reversed(keys), (INBOX, MESSAGE_PLAIN, SPAM))))
        self.expect(nodes, ["NODE.ITEM-MAP"], count=1)

    def test_item_map_structure(self):
        for data in (
            item_map(client=0xCC),
            item_map(key_size=8),
            item_map(root_size=8),
            b"\x00" * 34,
            None,
        ):
            nodes = Mailbox().nodes()
            nodes[0xC01] = Raw(data)
            self.expect(nodes, ["NODE.ITEM-MAP"], count=1)

    def test_template_rows(self):
        for nid in (0x60D, 0x60E, 0x60F, 0x610, 0x671, 0x692):
            nodes = Mailbox().nodes()
            nodes[nid].rows.append([0x8022, 1, {}])
            self.expect(nodes, ["NODE.TEMPLATE-ROWS"], count=1)

    def test_template_columns(self):
        for nid in (0x60D, 0x60E, 0x60F, 0x610, 0x671, 0x692):
            nodes = Mailbox().nodes()
            nodes[nid].tags = nodes[nid].tags[1:]
            self.expect(nodes, ["NODE.TEMPLATE-COLUMNS"], tolerance=True, count=1)

    def test_template_columns_outlook(self):
        # The columns that the lists of [MS-PST] do not have and the
        # Inbox Repair Tool demands: "TC (nid=...) missing required
        # column (...)"
        for nid, tag in ((0x60E, 0x30130102), (0x60F, 0x682F001F), (0x610, 0x0058000B)):
            nodes = Mailbox().nodes()
            self.assertIn(tag, nodes[nid].tags)
            nodes[nid].tags = tuple(item for item in nodes[nid].tags if item != tag)
            self.expect(nodes, ["NODE.TEMPLATE-COLUMNS"], tolerance=True, count=1)
            _, output = self.check(build(nodes))
            self.assertIn(
                "has no column 0x%08x, which the template of Outlook "
                "demands of it" % tag,
                output,
            )

    def test_template_column_types(self):
        # PidTagReplItemid as in the templates of Outlook
        self.assertEqual(Mailbox().nodes()[0x60D].tags[0], 0x0E300102)
        # As in [MS-PST] 2.4.4.4.1 and 2.4.4.5.1: the Inbox Repair Tool
        # misses column 0x0e300102
        for nid in (0x60D, 0x60E):
            for tag in (0x0E300003, 0x0E30001F):
                nodes = Mailbox().nodes()
                nodes[nid].tags = tuple(
                    tag if item == 0x0E300102 else item for item in nodes[nid].tags
                )
                self.expect(nodes, ["NODE.TEMPLATE-COLUMNS"], tolerance=True, count=1)
        # PidTagContainerClass as in the table of [MS-PST] 2.4.4.4.1
        nodes = Mailbox().nodes()
        nodes[0x60D].tags = tuple(
            0x36130102 if item == 0x3613001F else item for item in nodes[0x60D].tags
        )
        self.expect(nodes, ["NODE.TEMPLATE-COLUMNS"], tolerance=True, count=1)

    def test_search_activity_list(self):
        nodes = Mailbox().nodes()
        nodes[0x201] = Raw(struct.pack("<II", SPAM, 0x4443))
        self.expect(nodes, ["NODE.SEARCH-ACTIVITY-LIST"], tolerance=True)
        nodes[0x201] = Raw(struct.pack("<II", SPAM, INBOX))
        self.expect(nodes, ["NODE.SEARCH-ACTIVITY-LIST"], tolerance=True)

    def test_search_activity_list_missing(self):
        # The Inbox Repair Tool: "SAL missing entry (nid=2223)"
        for data in (None, struct.pack("<I", 0)):
            nodes = Mailbox().nodes()
            nodes[0x201] = Raw(data)
            self.expect(
                nodes,
                ["NODE.SEARCH-ACTIVITY-LIST-MISSING"],
                also=["NODE.SEARCH-ACTIVITY-LIST"] if data else (),
                tolerance=True,
                count=1,
            )
        # Every search folder is in the list
        mailbox = Mailbox()
        mailbox.folders[0x8023] = ["Search", SEARCH_ROOT, []]
        nodes = mailbox.nodes()
        self.expect(
            nodes,
            ["NODE.SEARCH-ACTIVITY-LIST-MISSING"],
            also=["FOLDER.SEARCH-NODES"],
            tolerance=True,
            count=1,
        )
        nodes[0x201] = Raw(struct.pack("<II", SPAM, 0x8023))
        self.expect(nodes, ["FOLDER.SEARCH-NODES"], tolerance=True)

    def test_search_activity_list_queued(self):
        # A search folder that Outlook has not added to the list yet: the
        # SUDT_SRCH_ADD is in one of the queues ([MS-PST] 2.4.8.1.4)
        add = struct.pack("<HHI", 0, 9, SPAM) + pattern(12, 1)
        other = struct.pack("<HHI", 0, 5, 0x8022) + pattern(12, 2)
        for nid in (0x1E1, 0xEC1):
            nodes = Mailbox().nodes()
            nodes[0x201] = Raw()
            nodes[nid] = Raw(other + add)
            self.expect(nodes, [])
            # Another descriptor of the search folder, another folder
            for kind, folder in ((10, SPAM), (11, SPAM), (9, 0x8023)):
                nodes[nid] = Raw(
                    other + struct.pack("<HHI", 0, kind, folder) + bytes(12)
                )
                self.expect(
                    nodes,
                    ["NODE.SEARCH-ACTIVITY-LIST-MISSING"],
                    tolerance=True,
                    count=1,
                )

    def test_search_activity_list_size(self):
        nodes = Mailbox().nodes()
        nodes[0x201] = Raw(struct.pack("<I", SPAM) + b"\x00")
        self.expect(nodes, ["NODE.SEARCH-ACTIVITY-LIST-SIZE"])

    def test_unreadable(self):
        # A table where a property context must be: the LTP level tells
        # what is wrong, this level that it cannot look at the object
        for nid in (0x21, 0x61, INBOX, MESSAGE_PLAIN):
            nodes = Mailbox().nodes()
            nodes[nid] = Tc(RECEIVE_TAGS, parent=nodes[nid].parent)
            result, output = self.check(
                build(nodes),
                lower=("HN.CLIENT-SIGNATURE", "BTH.HEADER", "PC.SHAPE", "BTH.TYPE"),
            )
            self.assertIn("NODE.UNREADABLE", result.violation_codes, output)
            self.assertIn("E NODE.UNREADABLE node 0x%x: " % nid, output)


class StoreTest(MsgCase):
    """Faults of the message store, [MS-PST] 2.4.3."""

    def test_property_missing(self):
        nodes = Mailbox().nodes()
        nodes[0x21].remove(0x3001)
        self.expect(nodes, ["STORE.PROPERTY-MISSING"], count=1)

    def test_property_missing_entry_id(self):
        # The bit of the mask goes with the entry id
        nodes = Mailbox().nodes()
        nodes[0x21].remove(0x35E7)
        nodes[0x21].set(0x35DF, 0x0003, 0x0B)
        self.expect(nodes, ["STORE.PROPERTY-MISSING"], count=1)

    def test_property_type(self):
        nodes = Mailbox().nodes()
        nodes[0x21].set(0x3001, 0x001E, b"Test")
        self.expect(nodes, ["STORE.PROPERTY-TYPE"], also=["NODE.STRING8"], count=1)

    def test_record_key(self):
        nodes = Mailbox().nodes()
        nodes[0x21].set(0x0FF9, 0x0102, RECORD_KEY[:15])
        self.expect(nodes, ["STORE.RECORD-KEY"], count=1)
        nodes[0x21].remove(0x0FF9)
        self.expect(nodes, ["STORE.PROPERTY-MISSING"], count=1)

    def test_valid_folder_mask(self):
        for mask in (0x0B, 0x8A, 0x83, 0x8F, 0x9B, 0xAB, 0xCB, 0x89):
            nodes = Mailbox().nodes()
            nodes[0x21].set(0x35DF, 0x0003, mask)
            self.expect(nodes, ["STORE.VALID-FOLDER-MASK"], count=1)

    def test_valid_folder_mask_entry_ids(self):
        mailbox = Mailbox()
        for identifier in (0x35E2, 0x35E4, 0x35E5, 0x35E6):
            mailbox.store.set(identifier, 0x0102, entry_id(ARCHIVE))
        mailbox.store.set(0x35DF, 0x0003, 0xFF)
        self.expect(mailbox.nodes(), [])
        # Without the mask nothing is announced
        mailbox.store.remove(0x35DF)
        self.expect(mailbox.nodes(), [])

    def test_valid_folder_mask_inbox(self):
        # No folder receives the messages: the inbox bit is clear
        mailbox = Mailbox()
        mailbox.receive_folders = [("", ROOT), ("IPC", INBOX)]
        self.expect(mailbox.nodes(), ["STORE.VALID-FOLDER-MASK"], count=1)
        mailbox.store.set(0x35DF, 0x0003, 0x89)
        self.expect(mailbox.nodes(), [])
        # Message classes are compared without regard to case
        mailbox.receive_folders = [("", ROOT), ("ipm", INBOX)]
        self.expect(mailbox.nodes(), ["STORE.VALID-FOLDER-MASK"], count=1)

    def test_receive_folder(self):
        mailbox = Mailbox()
        mailbox.receive_folders.append(("IPM.Task", 0x9992))
        self.expect(mailbox.nodes(), ["STORE.RECEIVE-FOLDER"], count=1)
        mailbox.receive_folders[-1] = ("IPM.Task", MESSAGE_PLAIN)
        self.expect(mailbox.nodes(), ["STORE.RECEIVE-FOLDER"], count=1)
        nodes = Mailbox().nodes()
        del nodes[0x62B].row(2)[0x66050003]
        self.expect(nodes, ["STORE.RECEIVE-FOLDER"], count=1)

    def test_receive_folder_class(self):
        # SCANPST: "Receive folder table row (...), bad message class
        # (...)", and it removes the row
        for name in (
            ".",
            "IPM.",
            ".IPM",
            "IPM..Note",
            "IPM.N\u00f6te",
            "IPM.A\x01B",
        ):
            mailbox = Mailbox()
            mailbox.receive_folders.append((name, INBOX))
            self.expect(mailbox.nodes(), ["STORE.RECEIVE-FOLDER"], count=1)
        mailbox = Mailbox()
        for name in ("IPM.Note ", "IPM Note", "I", "IPM.{x}", "REPORT.IPM.Note.NDR"):
            mailbox.receive_folders.append((name, INBOX))
        self.expect(mailbox.nodes(), [])

    def test_receive_folder_default(self):
        # The Inbox Repair Tool: "Receive folder table missing default
        # message class"
        for folders in ([("IPM", INBOX), ("IPC", ROOT)], []):
            mailbox = Mailbox()
            mailbox.receive_folders = folders
            mailbox.store.set(0x35DF, 0x0003, 0x8B if folders else 0x89)
            self.expect(mailbox.nodes(), ["STORE.RECEIVE-FOLDER"], count=1)
        # "Receive folder table row (...), missing message class": it
        # removes the row
        nodes = Mailbox().nodes()
        del nodes[0x62B].row(2)[0x001A001F]
        self.expect(nodes, ["STORE.RECEIVE-FOLDER"], count=1)
        nodes = Mailbox().nodes()
        del nodes[0x62B].row(1)[0x001A001F]
        self.expect(nodes, ["STORE.RECEIVE-FOLDER"], count=2)

    def test_receive_folder_columns(self):
        nodes = Mailbox().nodes()
        nodes[0x62B] = Tc((0x001A001F,), [[1, 1, {0x001A001F: b""}]])
        self.expect(nodes, ["STORE.RECEIVE-FOLDER"], count=1)


class EntryIdTest(MsgCase):
    """Faults of entry ids, [MS-PST] 2.4.3.2."""

    def test_form(self):
        for value in (entry_id(SUBTREE)[:20], b"\x01" + entry_id(SUBTREE)[1:], b""):
            nodes = Mailbox().nodes()
            nodes[0x21].set(0x35E0, 0x0102, value)
            self.expect(nodes, ["EID.FORM"], count=1)

    def test_record_key(self):
        nodes = Mailbox().nodes()
        nodes[0x21].set(0x35E3, 0x0102, entry_id(DELETED, pattern(16, 1)))
        self.expect(nodes, ["EID.RECORD-KEY"], count=1)

    def test_node_store(self):
        # An entry id to a missing node
        for identifier in (0x35E0, 0x35E3, 0x35E7):
            nodes = Mailbox().nodes()
            nodes[0x21].set(identifier, 0x0102, entry_id(0x9002))
            self.expect(nodes, ["EID.NODE"], count=1)

    def test_node_store_no_folder(self):
        nodes = Mailbox().nodes()
        nodes[0x21].set(0x35E3, 0x0102, entry_id(MESSAGE_PLAIN))
        self.expect(nodes, ["EID.NODE"], count=1)

    def test_node_store_other_property(self):
        # A value that is an entry id of this file by its form
        nodes = Mailbox().nodes()
        nodes[0x21].set(0x3416, 0x0102, entry_id(0x80023))
        self.expect(nodes, ["EID.NODE"], count=1)
        nodes[0x21].set(0x3416, 0x0102, entry_id(0x80023, pattern(16, 2)))
        self.expect(nodes, [])
        nodes[0x21].set(0x3416, 0x0102, entry_id(MESSAGE_PLAIN))
        self.expect(nodes, [])

    def test_node_folder(self):
        for nid in (ROOT, INBOX):
            nodes = Mailbox().nodes()
            nodes[nid].set(0x36D0, 0x0102, entry_id(0x9002))
            self.expect(nodes, ["EID.NODE"], count=1)
            nodes[nid].set(0x36D0, 0x0102, entry_id(MESSAGE_PLAIN))
            self.expect(nodes, ["EID.NODE"], count=1)

    def test_node_additional_entry_ids(self):
        nodes = Mailbox().nodes()
        nodes[INBOX].set(
            0x36D8, 0x1102, multi([entry_id(ARCHIVE), b"", entry_id(0x9002)])
        )
        self.expect(nodes, ["EID.NODE"], count=1)
        nodes = Mailbox().nodes()
        nodes[ROOT].set(
            0x36D9,
            0x0102,
            persist_data([entry_id(ARCHIVE), entry_id(0x9002), entry_id(0x9022)]),
        )
        self.expect(nodes, ["EID.NODE"], count=2)

    def test_foreign(self):
        nodes = Mailbox().nodes()
        nodes[INBOX].set(0x36D4, 0x0102, entry_id(0x9002, pattern(16, 3)))
        self.expect(nodes, ["EID.FOREIGN"], tolerance=True, count=1)

    def test_persist_data(self):
        nodes = Mailbox().nodes()
        nodes[ROOT].set(0x36D9, 0x0102, persist_data([entry_id(ARCHIVE)])[:-8])
        self.expect(nodes, ["EID.PERSIST-DATA"], count=1)


class NameMapTest(MsgCase):
    """Faults of the name-to-id map, [MS-PST] 2.4.7."""

    def bucket(self, node, index):
        """Returns ( property id, records ) of the bucket of an entry."""
        for identifier, _, value in node.properties:
            if identifier < 0x1000:
                continue
            records = [value[offset : offset + 8] for offset in range(0, len(value), 8)]
            for record in records:
                if struct.unpack("<IHH", record)[2] == index:
                    return identifier, records
        raise KeyError(index)

    def test_hash(self):
        # The fixture agrees with a file of Outlook: "Keywords" of
        # PS_PUBLIC_STRINGS is in the bucket that [MS-PST] 2.4.7.5 names
        base = ndb.compute_crc(text("Keywords"))
        identifier, records = self.bucket(name_map(), 1)
        self.assertEqual(identifier, 0x1000 + (base ^ 5) % 251)
        self.assertIn(struct.pack("<IHH", base, 5, 1), records)

    def test_bucket_count(self):
        mailbox = Mailbox()
        mailbox.names.remove(0x0001)
        self.expect(mailbox.nodes(), ["NAME.BUCKET-COUNT"], count=1)
        mailbox.names = name_map(buckets=250)
        self.expect(mailbox.nodes(), ["NAME.BUCKET-COUNT"], count=1)
        mailbox.names.set(0x0001, 0x0102, struct.pack("<I", 251))
        self.expect(mailbox.nodes(), ["NAME.BUCKET-COUNT"], count=1)

    def test_stream(self):
        for identifier in (0x0002, 0x0003):
            mailbox = Mailbox()
            mailbox.names.set(identifier, 0x0102, mailbox.names.get(identifier) + b"\0")
            self.expect(mailbox.nodes(), ["NAME.STREAM"], count=1)
        mailbox = Mailbox()
        mailbox.names.set(0x0004, 0x001F, mailbox.names.get(0x0004))
        self.expect(mailbox.nodes(), ["NAME.STREAM"], also=("NAME.STRING-OFFSET",))

    def test_stream_missing(self):
        # The three streams are demanded ([MS-PST] 2.4.7.1), also of a
        # map whose entries need none of them: numbers of PS_MAPI. Such
        # a map has no names for the columns of a contents table with
        # rows (FOLDER.VIEW-COLUMNS): the mailbox has no messages
        numbers = tuple((1, 0x8500 + index) for index in range(len(NAMES)))

        def mailbox_with():
            mailbox = Mailbox()
            mailbox.messages.clear()
            mailbox.names = name_map(names=numbers)
            return mailbox

        mailbox = mailbox_with()
        self.assertEqual(mailbox.names.get(0x0004), b"")
        self.expect(mailbox.nodes(), [])
        for identifiers in ((0x0002,), (0x0004,), (0x0002, 0x0004)):
            mailbox = mailbox_with()
            for identifier in identifiers:
                mailbox.names.remove(identifier)
            self.expect(mailbox.nodes(), ["NAME.STREAM"], count=len(identifiers))
        # Without the entry stream there are no named properties
        mailbox = mailbox_with()
        mailbox.names.remove(0x0003)
        result = self.expect(
            mailbox.nodes(),
            ["NAME.STREAM"],
            also=("NAME.BUCKET-RECORD", "NAME.UNMAPPED"),
        )
        self.assertEqual(result.violation_codes["NAME.STREAM"], 1)
        # No stream at all is the map without names of [MS-PST] 2.7.3.2
        # (see CleanFileTest.test_minimum), which has no buckets either
        for identifier in (0x0002, 0x0004):
            mailbox.names.remove(identifier)
        result = self.expect(mailbox.nodes(), ["NAME.BUCKET-RECORD", "NAME.UNMAPPED"])
        self.assertEqual(result.violation_codes["NAME.BUCKET-RECORD"], len(NAMES))
        # With the names of the fixture the entries miss the streams too
        mailbox = Mailbox()
        for identifier in (0x0002, 0x0004):
            mailbox.names.remove(identifier)
        result = self.expect(
            mailbox.nodes(),
            ["NAME.STREAM"],
            also=(
                "NAME.ENTRY-GUID",
                "NAME.STRING-OFFSET",
                "NAME.BUCKET-MISSING",
                "NAME.BUCKET-RECORD",
            ),
        )
        self.assertEqual(result.violation_codes["NAME.STREAM"], 2)

    def test_entry_index(self):
        mailbox = Mailbox()
        entries = bytearray(mailbox.names.get(0x0003))
        struct.pack_into("<H", entries, 8 * 2 + 6, 5)
        mailbox.names.set(0x0003, 0x0102, bytes(entries))
        self.expect(mailbox.nodes(), ["NAME.ENTRY-INDEX"], count=1)

    def test_entry_guid(self):
        for guid in (0, 7, 100):
            mailbox = Mailbox()
            mailbox.names = name_map(NAMES + ((guid, 0x1234),))
            self.expect(mailbox.nodes(), ["NAME.ENTRY-GUID"], count=1)
        mailbox.names = name_map(NAMES + ((5, 0x1234),))
        self.expect(mailbox.nodes(), [])

    def test_string_offset(self):
        for offset in (4000, 632, 2):
            mailbox = Mailbox()
            entries = bytearray(mailbox.names.get(0x0003))
            struct.pack_into("<I", entries, 8 * 3, offset)
            mailbox.names.set(0x0003, 0x0102, bytes(entries))
            self.expect(mailbox.nodes(), ["NAME.STRING-OFFSET"], count=1)

    def test_string_size(self):
        # A name of an odd number of bytes
        mailbox = Mailbox()
        strings = bytearray(mailbox.names.get(0x0004))
        struct.pack_into("<I", strings, 0, 15)
        mailbox.names.set(0x0004, 0x0102, bytes(strings))
        self.expect(
            mailbox.nodes(),
            ["NAME.STRING-OFFSET"],
            also=("NAME.BUCKET-RECORD", "NAME.BUCKET-MISSING"),
        )

    def test_string_alignment(self):
        mailbox = Mailbox()
        mailbox.names = name_map(NAMES + ((2, "odd"), (2, "next")), padding=False)
        self.expect(mailbox.nodes(), ["NAME.STRING-ALIGNMENT"], tolerance=True)

    def test_duplicate(self):
        mailbox = Mailbox()
        mailbox.names = name_map(NAMES + ((2, "Keywords"),))
        self.expect(mailbox.nodes(), ["NAME.DUPLICATE"], tolerance=True, count=1)
        mailbox.names = name_map(NAMES + ((3, 0x8223),))
        self.expect(mailbox.nodes(), ["NAME.DUPLICATE"], tolerance=True, count=1)
        # The same name in another property set is another name
        mailbox.names = name_map(NAMES + ((5, "Keywords"), (4, 0x8223)))
        self.expect(mailbox.nodes(), [])

    def test_bucket(self):
        mailbox = Mailbox()
        identifier, _ = self.bucket(mailbox.names, 0)
        mailbox.names.set(0x1000 + 251, 0x0102, mailbox.names.get(identifier))
        mailbox.names.remove(identifier)
        self.expect(mailbox.nodes(), ["NAME.BUCKET"], also=("NAME.BUCKET-MISSING",))
        mailbox = Mailbox()
        identifier, _ = self.bucket(mailbox.names, 0)
        mailbox.names.set(identifier, 0x0003, 5)
        self.expect(mailbox.nodes(), ["NAME.BUCKET"], also=("NAME.BUCKET-MISSING",))

    def test_bucket_empty(self):
        # Only buckets with records exist
        mailbox = Mailbox()
        used = set(item[0] for item in mailbox.names.properties)
        free = [number for number in range(0x1000, 0x10FB) if number not in used]
        mailbox.names.set(free[0], 0x0102, b"")
        self.expect(mailbox.nodes(), ["NAME.BUCKET"], count=1)
        mailbox = Mailbox()
        identifier, _ = self.bucket(mailbox.names, 4)
        mailbox.names.set(
            identifier, 0x0102, mailbox.names.get(identifier) + b"\0\0\0\0"
        )
        self.expect(mailbox.nodes(), ["NAME.BUCKET"], count=1)

    def test_bucket_record(self):
        for offset, value in ((0, 0xFF), (4, 0x09), (6, 0x40)):
            mailbox = Mailbox()
            identifier, records = self.bucket(mailbox.names, 3)
            record = bytearray(records[0])
            record[offset] ^= value
            mailbox.names.set(identifier, 0x0102, bytes(record) + b"".join(records[1:]))
            self.expect(
                mailbox.nodes(), ["NAME.BUCKET-RECORD"], also=("NAME.BUCKET-MISSING",)
            )

    def test_bucket_record_twice(self):
        mailbox = Mailbox()
        identifier, records = self.bucket(mailbox.names, 3)
        mailbox.names.set(identifier, 0x0102, b"".join(records + records[:1]))
        self.expect(mailbox.nodes(), ["NAME.BUCKET-RECORD"], count=1)

    def test_bucket_place(self):
        # The record of a name in another bucket than its hash names
        mailbox = Mailbox()
        identifier, records = self.bucket(mailbox.names, 1)
        self.assertEqual(len(records), 1)
        mailbox.names.remove(identifier)
        mailbox.names.set(
            identifier ^ 1,
            0x0102,
            records[0] + (mailbox.names.find(identifier ^ 1) or [0, 0, b""])[2],
        )
        self.expect(mailbox.nodes(), ["NAME.BUCKET-PLACE"], tolerance=True, count=1)

    def test_bucket_missing(self):
        mailbox = Mailbox()
        identifier, records = self.bucket(mailbox.names, 5)
        self.assertEqual(len(records), 1)
        mailbox.names.remove(identifier)
        self.expect(mailbox.nodes(), ["NAME.BUCKET-MISSING"], count=1)

    def test_unmapped_property(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x8009, 0x0003, 1)
        self.expect(mailbox.nodes(), ["NAME.UNMAPPED"], count=1)
        mailbox = Mailbox()
        mailbox.store.set(0xFFFE, 0x0003, 1)
        self.expect(mailbox.nodes(), ["NAME.UNMAPPED"], count=1)
        # 0xFFFF is not the id of a named property
        mailbox = Mailbox()
        mailbox.store.set(0xFFFF, 0x0003, 1)
        mailbox.folders[INBOX][2].append((0x8006, 0x0003, 1))
        self.expect(mailbox.nodes(), [])

    def test_unmapped_column(self):
        nodes = Mailbox().nodes()
        table = nodes[MESSAGE_PLAIN].sub_nodes[0x692]
        table.tags += (0x80200003,)
        self.expect(resize(nodes), ["NAME.UNMAPPED"], count=1)
        nodes = Mailbox().nodes()
        nodes[ARCHIVE + 0x0C].tags += (0x9000001F,)
        self.expect(nodes, ["NAME.UNMAPPED"], count=1)

    def test_unmapped_everywhere(self):
        # Every context of the file is looked at: attachments, embedded
        # messages, subnodes of any kind and nodes of other types
        places = (
            lambda nodes: nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x8045],
            lambda nodes: nodes[MESSAGE_EMBEDDING]
            .sub_nodes[0x8065]
            .sub_nodes[EMBEDDED],
            lambda nodes: nodes[MESSAGE_EMBEDDING]
            .sub_nodes[0x8065]
            .sub_nodes[EMBEDDED]
            .sub_nodes[0x8085],
            lambda nodes: nodes[0x2227],
            lambda nodes: nodes[SPAM],
        )
        for place in places:
            nodes = Mailbox().nodes()
            place(nodes).set(0x8100, 0x0003, 1)
            self.expect(resize(nodes), ["NAME.UNMAPPED"], count=1)
        for place in (
            lambda nodes: nodes[MESSAGE_PLAIN],
            lambda nodes: nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x8025],
            lambda nodes: nodes[SUBTREE],
        ):
            nodes = Mailbox().nodes()
            place(nodes).sub_nodes[0x6B6] = Tc((0x80300003,))
            self.expect(resize(nodes), ["NAME.UNMAPPED"], count=1)
        nodes = Mailbox().nodes()
        nodes[0x6D7].tags += (0x80300003,)
        nodes[0xE01] = Pc([(0x8031, 0x0003, 1)])
        self.expect(nodes, ["NAME.UNMAPPED"], count=2)

    def test_no_map(self):
        # Without a map that can be read no id is judged
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x9000, 0x0003, 1)
        nodes = mailbox.nodes()
        del nodes[0x61]
        self.expect(nodes, ["NODE.MISSING"], count=1)


class FolderTest(MsgCase):
    """Faults of folders, [MS-PST] 2.4.4."""

    def test_parent(self):
        nodes = Mailbox().nodes()
        nodes[DELETED].parent = 0x9002
        nodes[SUBTREE + 0x0B].remove(DELETED)
        self.expect(nodes, ["FOLDER.PARENT"], count=1)

    def test_parent_kind(self):
        # The parent of a folder is a folder, not a search folder
        for parent in (SPAM, MESSAGE_PLAIN, 0x21, DELETED + 0x0B):
            nodes = Mailbox().nodes()
            nodes[DELETED].parent = parent
            nodes[SUBTREE + 0x0B].remove(DELETED)
            self.expect(nodes, ["FOLDER.PARENT"], count=1)

    def test_parent_root(self):
        nodes = Mailbox().nodes()
        nodes[ROOT].parent = 0
        self.expect(nodes, ["FOLDER.PARENT"], count=1)

    def test_parent_self(self):
        nodes = Mailbox().nodes()
        nodes[DELETED].parent = DELETED
        nodes[SUBTREE + 0x0B].remove(DELETED)
        self.expect(nodes, ["FOLDER.PARENT"], count=1)

    def test_parent_cycle(self):
        mailbox = Mailbox()
        mailbox.folders[0x80C2] = ["One", 0x80E2, []]
        mailbox.folders[0x80E2] = ["Other", 0x80C2, []]
        self.expect(mailbox.nodes(), ["FOLDER.PARENT-CYCLE"], count=2)

    def test_string_length(self):
        # 1023 characters are what the Inbox Repair Tool accepts in the
        # hierarchy table
        mailbox = Mailbox()
        mailbox.folders[ARCHIVE][0] = "n" * 1023
        mailbox.folders[INBOX][2][-1] = (0x3613, 0x001F, text("c" * 1023))
        self.expect(mailbox.nodes(), [])
        mailbox = Mailbox()
        mailbox.folders[ARCHIVE][0] = "n" * 1024
        self.expect(mailbox.nodes(), ["FOLDER.STRING-LENGTH"], count=1)
        mailbox = Mailbox()
        mailbox.folders[INBOX][2][-1] = (0x3613, 0x001F, text("c" * 1024))
        self.expect(mailbox.nodes(), ["FOLDER.STRING-LENGTH"], count=1)
        # The row of such a folder refers to the data block of the value
        # of the folder
        mailbox = Mailbox()
        mailbox.folders[ARCHIVE][0] = "n" * 1024
        nodes = mailbox.nodes()
        nodes[INBOX + 0x0B].row(ARCHIVE)[0x3001001F] = Copy(text("n" * 1024))
        self.expect(
            nodes,
            ["FOLDER.HIERARCHY-CELL-COPY"],
            also=["FOLDER.STRING-LENGTH"],
            tolerance=True,
            count=1,
        )

    def test_table_missing(self):
        for offset in (0x0B, 0x0C, 0x0D):
            nodes = Mailbox().nodes()
            del nodes[DELETED + offset]
            self.expect(nodes, ["FOLDER.TABLE-MISSING"], count=1)

    def test_table_orphan(self):
        for nid in (0x90CD, 0x90CE, 0x90CF):
            nodes = Mailbox().nodes()
            nodes[nid] = Tc(HIERARCHY_TAGS)
            self.expect(nodes, ["FOLDER.TABLE-ORPHAN"], count=1)
        # The tables of a search folder are no folder tables
        nodes = Mailbox().nodes()
        nodes[SPAM + 0x0B] = Tc(HIERARCHY_TAGS)
        self.expect(nodes, ["FOLDER.TABLE-ORPHAN"], count=1)

    def test_table_parent(self):
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0C].parent = INBOX
        self.expect(nodes, ["FOLDER.TABLE-PARENT"], count=1)

    def test_property_missing(self):
        for identifier in (0x3602, 0x3603, 0x360A):
            nodes = Mailbox().nodes()
            nodes[DELETED].remove(identifier)
            del nodes[SUBTREE + 0x0B].row(DELETED)[
                (identifier << 16) | (0x000B if identifier == 0x360A else 0x0003)
            ]
            self.expect(nodes, ["FOLDER.PROPERTY-MISSING"], tolerance=True, count=1)

    def test_name_missing(self):
        # The tolerance for the counters does not cover the name
        nodes = Mailbox().nodes()
        nodes[DELETED].remove(0x3001)
        del nodes[SUBTREE + 0x0B].row(DELETED)[0x3001001F]
        self.expect(nodes, ["FOLDER.NAME-MISSING"], count=1)
        report, output = self.check(build(nodes), tolerant=True)
        self.assertEqual(report.violation_codes.get("FOLDER.NAME-MISSING"), 1, output)
        self.assertEqual(report.warnings, 0, output)
        nodes = Mailbox().nodes()
        nodes[SPAM].remove(0x3001)
        del nodes[ROOT + 0x0B].row(SPAM)[0x3001001F]
        self.expect(nodes, ["FOLDER.NAME-MISSING"], count=1)

    def test_property_missing_search_folder(self):
        nodes = Mailbox().nodes()
        nodes[SPAM].remove(0x3602)
        del nodes[ROOT + 0x0B].row(SPAM)[0x36020003]
        self.expect(nodes, ["FOLDER.PROPERTY-MISSING"], tolerance=True, count=1)

    def test_property_type(self):
        nodes = Mailbox().nodes()
        nodes[DELETED].set(0x3001, 0x001E, b"Deleted Items")
        del nodes[SUBTREE + 0x0B].row(DELETED)[0x3001001F]
        self.expect(nodes, ["FOLDER.PROPERTY-TYPE"], also=["NODE.STRING8"], count=1)
        nodes = Mailbox().nodes()
        nodes[DELETED].set(0x360A, 0x0003, 0)
        del nodes[SUBTREE + 0x0B].row(DELETED)[0x360A000B]
        self.expect(nodes, ["FOLDER.PROPERTY-TYPE"], count=1)

    def test_table_columns(self):
        for offset in (0x0B, 0x0C, 0x0D):
            nodes = Mailbox().nodes()
            nodes[SEARCH_ROOT + offset].tags = nodes[SEARCH_ROOT + offset].tags[1:]
            self.expect(nodes, ["FOLDER.TABLE-COLUMNS"], tolerance=True, count=1)

    def test_table_columns_outlook(self):
        # What the Inbox Repair Tool reports as "TC (nid=...) missing
        # required column (...)" and [MS-PST] does not demand: a column
        # that only the template of Outlook has, PidTagReplItemid with
        # the type of [MS-PST] 2.4.4.4.1
        for offset, old, new in (
            (0x0C, 0x30130102, None),
            (0x0D, 0x682F001F, None),
            (0x0B, 0x0E300102, 0x0E300003),
            (0x0C, 0x0E300102, 0x0E300003),
        ):
            nodes = Mailbox().nodes()
            table = nodes[SEARCH_ROOT + offset]
            self.assertIn(old, table.tags)
            table.tags = tuple(
                new if tag == old else tag
                for tag in table.tags
                if tag != old or new is not None
            )
            self.expect(nodes, ["FOLDER.TABLE-COLUMNS"], tolerance=True, count=1)
            _, output = self.check(build(nodes))
            self.assertIn("has no column 0x%08x, " % old, output)

    def test_search_nodes(self):
        # The Inbox Repair Tool: "Search folder (nid=2226) missing update
        # queue", "Search folder (nid=2227) missing criteria object"
        for nid in (0x2226, 0x2227, 0x2230):
            nodes = Mailbox().nodes()
            del nodes[nid]
            self.expect(nodes, ["FOLDER.SEARCH-NODES"], tolerance=True, count=1)
            _, output = self.check(build(nodes))
            self.assertIn("node 0x%x\n" % nid, output)
        # A normal folder has no such nodes
        nodes = Mailbox().nodes()
        self.assertNotIn(INBOX + 4, nodes)
        self.expect(nodes, [])

    def test_search_table_columns(self):
        # "TC (nid=2230) missing required column (0058000B)"
        nodes = Mailbox().nodes()
        nodes[0x2230].tags = tuple(
            tag for tag in nodes[0x2230].tags if tag != 0x0058000B
        )
        self.expect(nodes, ["FOLDER.TABLE-COLUMNS"], tolerance=True, count=1)
        nodes = Mailbox().nodes()
        nodes[0x2230].tags = nodes[0x2230].tags[1:]
        self.expect(nodes, ["FOLDER.TABLE-COLUMNS"], tolerance=True, count=1)
        # Columns that a view has added
        nodes = Mailbox().nodes()
        nodes[0x2230].tags += (0x0E1D001F, 0x10800003)
        self.expect(nodes, [])
        # Outlook keeps structures of its own in such a node as well
        # (node 0x730 of its files): the LTP level tells what it is
        nodes = Mailbox().nodes()
        nodes[0x2230] = Raw(item_map())
        self.expect(nodes, [], lower=("HN.CLIENT-RESERVED",))

    def test_hierarchy_row_missing(self):
        # The number of rows of a hierarchy table
        nodes = Mailbox().nodes()
        nodes[SUBTREE + 0x0B].remove(INBOX)
        self.expect(nodes, ["FOLDER.HIERARCHY-ROW-MISSING"], count=1)
        nodes = Mailbox().nodes()
        nodes[ROOT + 0x0B].remove(SPAM)
        self.expect(nodes, ["FOLDER.HIERARCHY-ROW-MISSING"], count=1)

    def test_hierarchy_row_stale(self):
        nodes = Mailbox().nodes()
        row = nodes[SUBTREE + 0x0B].rows[0]
        nodes[SEARCH_ROOT + 0x0B].rows.append([row[0], 50, dict(row[2])])
        self.expect(nodes, ["FOLDER.HIERARCHY-ROW-STALE"], count=1)
        nodes = Mailbox().nodes()
        nodes[SEARCH_ROOT + 0x0B].rows.append([0x9002, 50, {}])
        self.expect(nodes, ["FOLDER.HIERARCHY-ROW-STALE"], count=1)
        # The root folder is not its own child
        nodes = Mailbox().nodes()
        nodes[ROOT + 0x0B].rows.append([ROOT, 50, {}])
        self.expect(nodes, ["FOLDER.HIERARCHY-ROW-STALE"], count=1)

    def test_hierarchy_cell(self):
        for tag, value in (
            (0x3001001F, text("Other")),
            (0x36020003, 7),
            (0x36030003, 5),
            (0x360A000B, 0),
            (0x3613001F, text("IPF.Task")),
            (0x3613001F, b""),
        ):
            nodes = Mailbox().nodes()
            nodes[SUBTREE + 0x0B].row(INBOX)[tag] = value
            self.expect(nodes, ["FOLDER.HIERARCHY-CELL"], count=1)

    def test_hierarchy_cell_stale(self):
        # A cell for a property that the folder does not have
        nodes = Mailbox().nodes()
        nodes[SUBTREE + 0x0B].row(DELETED)[0x3613001F] = text("IPF.Note")
        self.expect(nodes, ["FOLDER.HIERARCHY-CELL"], count=1)
        nodes = Mailbox().nodes()
        nodes[SUBTREE + 0x0B].row(DELETED)[0x66350003] = 0
        self.expect(nodes, ["FOLDER.HIERARCHY-CELL"], count=1)

    def test_hierarchy_cell_type(self):
        mailbox = Mailbox()
        mailbox.folders[DELETED][2].append((0x3613, 0x0102, b"IPF.Note"))
        nodes = mailbox.nodes()
        nodes[SUBTREE + 0x0B].row(DELETED)[0x3613001F] = b"IPF.Note"
        self.expect(nodes, ["FOLDER.HIERARCHY-CELL"], count=1)

    def test_hierarchy_cell_missing(self):
        for tag in (0x3001001F, 0x36020003, 0x360A000B, 0x3613001F):
            nodes = Mailbox().nodes()
            del nodes[SUBTREE + 0x0B].row(INBOX)[tag]
            self.expect(
                nodes, ["FOLDER.HIERARCHY-CELL-MISSING"], tolerance=True, count=1
            )

    def test_hierarchy_table_only(self):
        # The replication properties exist in the table only
        nodes = Mailbox().nodes()
        cells = nodes[SUBTREE + 0x0B].row(INBOX)
        cells[0x0E300102] = pattern(16, 5)
        cells[0x0E330014] = 6
        cells[0x0E340102] = pattern(24, 1)
        cells[0x0E380003] = 0
        self.expect(nodes, [])

    def test_contents_row_missing(self):
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0C].remove(MESSAGE_PLAIN)
        set_count(nodes, INBOX, 0x3602, 1)
        self.expect(nodes, ["FOLDER.CONTENTS-ROW-MISSING"], count=1)
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0D].remove(MESSAGE_ASSOCIATED)
        self.expect(nodes, ["FOLDER.CONTENTS-ROW-MISSING"], count=1)

    def test_contents_row_stale(self):
        # The row of a message of another folder
        nodes = Mailbox().nodes()
        row = nodes[DELETED + 0x0C].rows[0]
        nodes[SEARCH_ROOT + 0x0C].rows.append([row[0], 60, dict(row[2])])
        set_count(nodes, SEARCH_ROOT, 0x3602, 1)
        self.expect(nodes, ["FOLDER.CONTENTS-ROW-STALE"], count=1)
        # The row of an associated message among the messages
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0C].rows.append([MESSAGE_ASSOCIATED, 60, {0x0E070003: 0x41}])
        set_count(nodes, INBOX, 0x3602, 3)
        self.expect(nodes, ["FOLDER.CONTENTS-ROW-STALE"], count=1)
        # The row of a message that does not exist
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0D].rows.append([0x100048, 60, {0x0E070003: 0x41}])
        self.expect(nodes, ["FOLDER.CONTENTS-ROW-STALE"], count=1)

    def test_content_count(self):
        for nid, value in (
            (INBOX, 3),
            (INBOX, 0),
            (DELETED, 0),
            (SEARCH_ROOT, 1),
            (ROOT, 3),
        ):
            nodes = Mailbox().nodes()
            set_count(nodes, nid, 0x3602, value)
            self.expect(nodes, ["FOLDER.CONTENT-COUNT"], count=1)

    def test_content_count_associated(self):
        # Associated messages do not count
        mailbox = Mailbox()
        mailbox.messages[0x100048] = message(None, 0x40, DELETED)
        nodes = mailbox.nodes()
        self.assertEqual(nodes[DELETED].get(0x3602), 1)
        self.expect(nodes, [])

    def test_unread_count(self):
        for nid, value in ((INBOX, 0), (INBOX, 2), (DELETED, 1)):
            nodes = Mailbox().nodes()
            set_count(nodes, nid, 0x3603, value)
            self.expect(nodes, ["FOLDER.UNREAD-COUNT"], count=1)

    def test_unread_count_flags(self):
        # The count follows the flags of the messages
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x0E07, 0x0003, 0)
        nodes = mailbox.nodes()
        self.assertEqual(nodes[INBOX].get(0x3603), 2)
        self.expect(nodes, [])
        # Without a cell in the row the message tells
        tags = tuple(tag for tag in CONTENTS_TAGS if tag != 0x0E070003)
        nodes[INBOX + 0x0C].tags = tags
        for row in nodes[INBOX + 0x0C].rows:
            del row[2][0x0E070003]
        self.expect(nodes, ["FOLDER.TABLE-COLUMNS"], tolerance=True)

    def test_view_columns(self):
        # A contents table with rows has the columns of the named
        # properties that Outlook's object model reads of every message:
        # PidLidSideEffects and PidLidHeaderItem. Outlook adds a missing
        # column, for which it writes all rows of the table again
        mailbox = Mailbox()
        mailbox.contents_tags = CONTENTS_TEMPLATE_TAGS + (0x8001001F,)
        # The contents tables of the Inbox, of the archive and of the
        # deleted items have rows
        self.expect(mailbox.nodes(), ["FOLDER.VIEW-COLUMNS"], tolerance=True, count=6)
        for tag in VIEW_TAGS:
            mailbox = Mailbox()
            mailbox.contents_tags = tuple(
                other for other in CONTENTS_TAGS if other != tag
            )
            self.expect(
                mailbox.nodes(), ["FOLDER.VIEW-COLUMNS"], tolerance=True, count=3
            )
        # A column of another type and names that the map does not have
        mailbox = Mailbox()
        mailbox.contents_tags = tuple(
            0x8007000B if tag == 0x80070003 else tag for tag in CONTENTS_TAGS
        )
        self.expect(mailbox.nodes(), ["FOLDER.VIEW-COLUMNS"], tolerance=True, count=3)
        mailbox = Mailbox()
        mailbox.names = name_map(NAMES[:-2] + ((6, 0x8511), (3, 0x8578)))
        self.expect(mailbox.nodes(), ["FOLDER.VIEW-COLUMNS"], tolerance=True, count=6)
        # A table without rows has the columns of the template
        mailbox = Mailbox()
        mailbox.messages.clear()
        mailbox.contents_tags = CONTENTS_TEMPLATE_TAGS
        self.expect(mailbox.nodes(), [])

    def test_subfolders(self):
        for nid, value in ((INBOX, 0), (DELETED, 1), (SUBTREE, 0)):
            nodes = Mailbox().nodes()
            set_count(nodes, nid, 0x360A, value)
            self.expect(nodes, ["FOLDER.SUBFOLDERS"], count=1)
        nodes = Mailbox().nodes()
        nodes[ROOT].set(0x360A, 0x000B, 0)
        self.expect(nodes, ["FOLDER.SUBFOLDERS"], count=1)


class MessageTest(MsgCase):
    """Faults of messages, [MS-PST] 2.4.5."""

    def test_parent(self):
        for nid, table in (
            (MESSAGE_EMPTY, DELETED + 0x0C),
            (MESSAGE_ASSOCIATED, INBOX + 0x0D),
        ):
            for parent in (0x9002, SPAM, 0, MESSAGE_PLAIN):
                mailbox = Mailbox()
                nodes = mailbox.nodes()
                nodes[nid].parent = parent
                nodes[table].remove(nid)
                if nid == MESSAGE_EMPTY:
                    set_count(nodes, DELETED, 0x3602, 0)
                self.expect(nodes, ["MESSAGE.PARENT"], count=1)

    def test_property_missing(self):
        for identifier in (0x001A, 0x0E07, 0x0E08, 0x3007, 0x3008, 0x300B):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_EMPTY].remove(identifier)
            self.expect(mailbox.nodes(), ["MESSAGE.PROPERTY-MISSING"], count=1)

    def test_property_missing_associated(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_ASSOCIATED].remove(0x300B)
        self.expect(mailbox.nodes(), ["MESSAGE.PROPERTY-MISSING"], count=1)

    def test_property_missing_embedded(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[
            EMBEDDED
        ].remove(0x3008)
        result, output = self.check(build(mailbox.nodes()))
        self.assertEqual(list(result.violation_codes), ["MESSAGE.PROPERTY-MISSING"])
        self.assertIn(
            "E MESSAGE.PROPERTY-MISSING node 0x%x/0x8065/0x%x: the "
            "embedded message has no property 0x30080040"
            % (MESSAGE_EMBEDDING, EMBEDDED),
            output,
        )

    def test_property_type(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x001A, 0x001E, b"IPM.Note")
        self.expect(
            mailbox.nodes(), ["MESSAGE.PROPERTY-TYPE"], also=["NODE.STRING8"], count=1
        )
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x3007, 0x0014, pattern(8, 1))
        self.expect(mailbox.nodes(), ["MESSAGE.PROPERTY-TYPE"], count=1)

    def test_message_status(self):
        # PidTagMessageStatus need not be in the message ([MS-PST]
        # 2.5.2.3) and may be
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x0E17, 0x0003, 2)
        self.expect(mailbox.nodes(), [])

    def test_row_cell(self):
        # A cell of a contents table row differs from the message
        for tag, value in (
            (0x0037001F, text("\x01\x01Other")),
            (0x0E070003, 0x03),
            (0x001A001F, b""),
            (0x30080040, 5),
            (0x0E04001F, text("Recipient")),
            (0x8001001F, text("Categories")),
            (0x00170003, 2),
        ):
            nodes = Mailbox().nodes()
            nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[tag] = value
            self.expect(nodes, ["MESSAGE.ROW-CELL"], count=1)

    def test_row_cell_associated(self):
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0D].row(MESSAGE_ASSOCIATED)[0x3001001F] = text("X")
        self.expect(nodes, ["MESSAGE.ROW-CELL"], count=1)

    def test_row_cell_stale(self):
        # A cell for a property that the message does not have
        nodes = Mailbox().nodes()
        nodes[DELETED + 0x0C].row(MESSAGE_EMPTY)[0x0E04001F] = text("To")
        self.expect(nodes, ["MESSAGE.ROW-CELL"], count=1)

    def test_row_cell_type(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x8001, 0x0102, b"Category")
        nodes = mailbox.nodes()
        self.expect(nodes, [])
        nodes[DELETED + 0x0C].row(MESSAGE_EMPTY)[0x8001001F] = b"Category"
        self.expect(nodes, ["MESSAGE.ROW-CELL"], count=1)

    def test_row_cell_large(self):
        # Values in subnodes are compared as well
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x0042, 0x001F, text("Sender; " * 800))
        nodes = mailbox.nodes()
        self.expect(nodes, [])
        nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x0042001F] = text(
            "Sender; " * 799 + "Sender, "
        )
        self.expect(nodes, ["MESSAGE.ROW-CELL"], count=1)

    def test_row_cell_copy(self):
        # A value of 2048 bytes or more is in a subnode of the message and
        # the subnode of the table refers to the same data block, as in
        # files of Outlook. SCANPST reports a row with a copy: "Contents
        # Table for ..., row doesn't match sub-object"
        for identifier, ptype, value in (
            (0x0042, 0x001F, text("Sender; " * 800)),
            (0x0037, 0x001F, text("\x01\x01" + "s" * 1022)),
            (0x0071, 0x0102, pattern(2048, 40)),
        ):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(identifier, ptype, value)
            nodes = mailbox.nodes()
            self.expect(nodes, [])
            nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[(identifier << 16) | ptype] = Copy(
                value
            )
            self.expect(nodes, ["MESSAGE.ROW-CELL-COPY"], tolerance=True, count=1)
        # A smaller value is a copy
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x0071, 0x0102, pattern(2047, 40))
        nodes = mailbox.nodes()
        nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x00710102] = Copy(pattern(2047, 40))
        self.expect(nodes, [])
        # An associated message
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_ASSOCIATED].set(0x3001, 0x001F, text("c" * 1024))
        nodes = mailbox.nodes()
        self.expect(nodes, [])
        nodes[INBOX + 0x0D].row(MESSAGE_ASSOCIATED)[0x3001001F] = Copy(text("c" * 1024))
        self.expect(nodes, ["MESSAGE.ROW-CELL-COPY"], tolerance=True, count=1)

    def test_row_cell_missing(self):
        for tag in (0x0037001F, 0x0E070003, 0x0E03001F, 0x0E060040):
            nodes = Mailbox().nodes()
            del nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[tag]
            self.expect(nodes, ["MESSAGE.ROW-CELL-MISSING"], tolerance=True, count=1)

    def test_row_size(self):
        nodes = Mailbox().nodes()
        nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x0E080003] = 999
        self.expect(nodes, ["MESSAGE.ROW-SIZE"], tolerance=True, count=1)

    def test_size(self):
        # PidTagMessageSize is the size of the data of the node of the
        # message and of all its subnodes, as Outlook stores it; SCANPST
        # accepts 10 percent ("row doesn't match sub-object" above)
        for nid, delta in (
            (MESSAGE_PLAIN, 1),
            (MESSAGE_ATTACHMENTS, -1),
            (MESSAGE_ASSOCIATED, 100),
        ):
            mailbox = Mailbox()
            nodes = mailbox.nodes()
            size = nodes[nid].get(0x0E08)
            self.assertEqual(size, content_size(nodes[nid].context()))
            mailbox = Mailbox()
            mailbox.messages[nid].set(0x0E08, 0x0003, size + delta)
            self.expect(mailbox.nodes(), ["MESSAGE.SIZE"], tolerance=True, count=1)
        # The sum of the sizes of the values, which the format does not
        # ask for, is not the size
        mailbox = Mailbox()
        node = mailbox.messages[MESSAGE_PLAIN]
        node.set(
            0x0E08,
            0x0003,
            sum(
                len(value) if isinstance(value, bytes) else 4
                for identifier, _, value in node.properties
                if identifier != 0x0E08
            ),
        )
        self.expect(mailbox.nodes(), ["MESSAGE.SIZE"], tolerance=True, count=1)

    def test_size_embedded(self):
        # The size of an embedded message is that of its subnode: SCANPST
        # "has sub-object (tag=3701000D) with invalid size"
        mailbox = Mailbox()
        nodes = mailbox.nodes()
        inner = nodes[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED]
        size = inner.get(0x0E08)
        self.assertEqual(size, content_size(inner.context()))
        self.assertEqual(
            nodes[MESSAGE_EMBEDDING].sub_nodes[0x8065].get(0x3701),
            struct.pack("<II", EMBEDDED, size),
        )
        mailbox = Mailbox()
        node = mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065]
        node.sub_nodes[EMBEDDED].set(0x0E08, 0x0003, size - 4)
        node.set(0x3701, 0x000D, struct.pack("<II", EMBEDDED, size - 4))
        self.expect(mailbox.nodes(), ["MESSAGE.SIZE"], tolerance=True, count=1)

    def test_row_size_type(self):
        # PidTagMessageSize of another type, in the message and in the
        # table: a cell that differs is a wrong copy like any other
        for ptype, size, other in (
            (0x0014, 8, 7),
            (0x0002, 2, 7),
            (0x0102, None, b"\x07"),
        ):
            mailbox = Mailbox()
            if size is None:
                value = b"\x05\x00\x00\x00\x00"
            else:
                value = (5).to_bytes(size, "little")
            if ptype == 0x0002:
                value = 5
            mailbox.messages[MESSAGE_PLAIN].set(0x0E08, ptype, value)
            mailbox.contents_tags = tuple(
                (0x0E080000 | ptype) if tag == 0x0E080003 else tag
                for tag in CONTENTS_TAGS
            )
            nodes = mailbox.nodes()
            self.expect(
                nodes, ["MESSAGE.PROPERTY-TYPE"], also=("FOLDER.TABLE-COLUMNS",)
            )
            nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x0E080000 | ptype] = other
            result = self.expect(
                nodes,
                ["MESSAGE.PROPERTY-TYPE", "MESSAGE.ROW-CELL"],
                also=("FOLDER.TABLE-COLUMNS",),
            )
            self.assertEqual(result.violation_codes["MESSAGE.ROW-CELL"], 1)

    def test_row_status(self):
        nodes = Mailbox().nodes()
        del nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x0E170003]
        self.expect(nodes, ["MESSAGE.ROW-STATUS"], tolerance=True, count=1)

    def test_row_table_only(self):
        # Cells that are no copies of a property of the message
        nodes = Mailbox().nodes()
        cells = nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)
        cells[0x0E170003] = 0x1000
        cells[0x0E300102] = pattern(16, 5)
        cells[0x0E330014] = 6
        cells[0x0E340102] = pattern(24, 1)
        cells[0x0E380003] = 0
        cells[0x0E3C0102] = pattern(24, 2)
        cells[0x0E3D0102] = pattern(16, 3)
        cells[0x65C60003] = 0
        cells.pop(0x30130102, None)
        self.expect(nodes, [])

    def test_fai_flag(self):
        # mfFAI if and only if the message is an associated one
        for nid, flags in ((MESSAGE_ASSOCIATED, 0x01), (MESSAGE_PLAIN, 0x41)):
            mailbox = Mailbox()
            mailbox.messages[nid].set(0x0E07, 0x0003, flags)
            self.expect(mailbox.nodes(), ["MESSAGE.FAI-FLAG"], count=1)

    def test_submit_flag(self):
        # SCANPST: "Message flags shouldn't have MSGFLAG_SUBMIT"
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED].set(
            0x0E07, 0x0003, 0x15
        )
        self.expect(mailbox.nodes(), ["MESSAGE.SUBMIT-FLAG"], tolerance=True, count=1)

    def test_fai_flag_embedded(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED].set(
            0x0E07, 0x0003, 0x51
        )
        self.expect(mailbox.nodes(), ["MESSAGE.FAI-FLAG"], count=1)

    def test_display_names(self):
        # PidTagDisplayTo, PidTagDisplayCc and PidTagDisplayBcc are the
        # display names of the recipients of that type, as Outlook stores
        # them and as SCANPST counts them in the size of the message:
        # "Contents Table for ..., row doesn't match sub-object"
        for identifier, value in (
            (0x0E04, text("Recipient One; Recipient Two")),
            (0x0E04, text("Recipient")),
            (0x0E04, b""),
            (0x0E03, text("Recipient One")),
            (0x0E03, b""),
            (0x0E02, text("Hidden")),
        ):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(identifier, 0x001F, value)
            self.expect(
                mailbox.nodes(), ["MESSAGE.DISPLAY-NAMES"], tolerance=True, count=1
            )
        for identifier in (0x0E04, 0x0E03):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].remove(identifier)
            self.expect(
                mailbox.nodes(), ["MESSAGE.DISPLAY-NAMES"], tolerance=True, count=1
            )
        # An embedded message
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[
            EMBEDDED
        ].remove(0x0E04)
        self.expect(mailbox.nodes(), ["MESSAGE.DISPLAY-NAMES"], tolerance=True, count=1)

    def test_display_names_recipients(self):
        # Recipients of the third type, which is the lower 2 bits of
        # PidTagRecipientType (the other bits are flags such as MAPI_P1),
        # a recipient without a name and an empty property for a type
        # without recipients
        def mailbox_with(bcc=None, empty=False):
            mailbox = Mailbox()
            node = mailbox.messages[MESSAGE_PLAIN]
            node.sub_nodes[0x692].rows.extend(
                (
                    mailbox.recipient(14, "Recipient Four", 0x10000003),
                    mailbox.recipient(15, "Recipient Five", 7),
                    mailbox.recipient(16, "", 0x80000001),
                    mailbox.recipient(17, "Recipient Seven", 4),
                )
            )
            if bcc is not None:
                node.set(0x0E02, 0x001F, text(bcc))
            if empty:
                mailbox.messages[MESSAGE_EMPTY].set(0x0E04, 0x001F, b"")
            return mailbox

        self.expect(
            mailbox_with().nodes(), ["MESSAGE.DISPLAY-NAMES"], tolerance=True, count=1
        )
        self.expect(
            mailbox_with("Recipient Four").nodes(),
            ["MESSAGE.DISPLAY-NAMES"],
            tolerance=True,
            count=1,
        )
        self.expect(mailbox_with("Recipient Four; Recipient Five", True).nodes(), [])

    def test_display_names_end(self):
        # The names end in front of the first one of more than 8176
        # bytes, whatever the type of its recipient
        def mailbox_with(length, cc, bcc):
            mailbox = Mailbox()
            node = mailbox.messages[MESSAGE_PLAIN]
            node.sub_nodes[0x692].rows.insert(1, mailbox.recipient(14, "x" * length, 3))
            if cc is None:
                node.remove(0x0E03)
            if bcc is not None:
                node.set(0x0E02, 0x001F, text(bcc))
            return mailbox

        self.expect(
            mailbox_with(4089, "", None).nodes(),
            ["MESSAGE.DISPLAY-NAMES"],
            tolerance=True,
            count=1,
        )
        self.expect(
            mailbox_with(4089, None, "x" * 4089).nodes(),
            ["MESSAGE.DISPLAY-NAMES"],
            tolerance=True,
            count=1,
        )
        self.expect(mailbox_with(4089, None, None).nodes(), [])
        self.expect(mailbox_with(4088, "", "x" * 4088).nodes(), [])

    def test_body_prefix(self):
        # Property 0x6619001f is the first 255 characters of a PidTagBody
        # of type PtypString, as Outlook stores it; SCANPST reports the
        # row of a message with a body and without the property if the
        # contents table has the column: "Contents Table for ..., row
        # doesn't match sub-object"
        mailbox = Mailbox()
        node = mailbox.messages[MESSAGE_ATTACHMENTS]
        self.assertEqual(node.get(0x6619), text("b" * 255))
        self.expect(mailbox.nodes(), [])
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].remove(0x6619)
        self.expect(mailbox.nodes(), ["MESSAGE.BODY-PREFIX"], tolerance=True, count=1)
        for value in (
            text("A short bod"),
            text("A short body."),
            b"",
            text("a short body"),
        ):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(0x6619, 0x001F, value)
            self.expect(
                mailbox.nodes(), ["MESSAGE.BODY-PREFIX"], tolerance=True, count=1
            )
        # 254 or 256 characters of a longer body
        for length in (254, 256):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_ATTACHMENTS].set(
                0x6619, 0x001F, text("b" * length)
            )
            self.expect(
                mailbox.nodes(), ["MESSAGE.BODY-PREFIX"], tolerance=True, count=1
            )
        # Another type, and a prefix without a body of type PtypString
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x6619, 0x0102, b"A short body")
        self.expect(mailbox.nodes(), ["MESSAGE.BODY-PREFIX"], tolerance=True, count=1)
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].set(0x6619, 0x001F, text("Start"))
        self.expect(mailbox.nodes(), ["MESSAGE.BODY-PREFIX"], tolerance=True, count=1)
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x1000, 0x001E, b"A short body")
        self.expect(
            mailbox.nodes(),
            ["MESSAGE.BODY-PREFIX", "NODE.STRING8"],
            tolerance=True,
            count=2,
        )
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x1000, 0x001E, b"A short body")
        mailbox.messages[MESSAGE_PLAIN].remove(0x6619)
        self.expect(mailbox.nodes(), ["NODE.STRING8"], tolerance=True, count=1)
        # An embedded message
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED].set(
            0x1000, 0x001F, text("Inner body")
        )
        self.expect(mailbox.nodes(), ["MESSAGE.BODY-PREFIX"], tolerance=True, count=1)

    def test_body_prefix_surrogate_pair(self):
        # A prefix does not end between the halves of a surrogate pair:
        # 254 characters are accepted if the 255th is a high surrogate
        body = text("c" * 254) + "\U0001f600".encode("utf-16-le") + text("d")
        for size, codes in (
            (508, []),
            (510, []),
            (512, ["MESSAGE.BODY-PREFIX"]),
            (506, ["MESSAGE.BODY-PREFIX"]),
        ):
            mailbox = Mailbox()
            node = mailbox.messages[MESSAGE_PLAIN]
            node.set(0x1000, 0x001F, body)
            node.set(0x6619, 0x001F, body[:size])
            self.expect(mailbox.nodes(), codes, tolerance=bool(codes))

    def test_conversation_id_values(self):
        # [MS-PST] 5.4 with the upper case of Outlook, which SCANPST
        # accepts: the sharp s, the micro sign, the dotless i and the
        # final sigma stay as they are
        index = b"\x01" + pattern(5, 1) + pattern(16, 2) + pattern(5, 3)
        self.assertEqual(
            msg.conversation_id(text("Mixed Case Topic"), None, 0),
            bytes(bytearray.fromhex("9d14aae8474793281abec3957d041bef")),
        )
        self.assertEqual(
            msg.conversation_id(text("stra\u00dfe \u00fcber"), None, 0),
            bytes(bytearray.fromhex("7f74cd695fd1517f5be2f6c458ef6325")),
        )
        self.assertEqual(
            msg.conversation_id(text("a" * 255), None, 1),
            bytes(bytearray.fromhex("344aecc001e07300497e21b99263ecd5")),
        )
        self.assertEqual(
            msg.conversation_id(b"", None, 0),
            bytes(bytearray.fromhex("d41d8cd98f00b204e9800998ecf8427e")),
        )
        self.assertEqual(
            msg.conversation_id(text("\u00b5\u0131\u03c2\u00ff"), None, 0),
            msg.conversation_id(text("\u00b5\u0131\u03c2\u0178"), None, 0),
        )
        self.assertEqual(
            msg.conversation_id(text("\u043f\uff41\u1ea1"), None, 0),
            msg.conversation_id(text("\u041f\uff21\u1ea0"), None, 0),
        )
        # A tracked conversation index with the header 0x01 and of at
        # least 22 bytes holds the value
        self.assertEqual(msg.conversation_id(text("Topic"), index, 1), pattern(16, 2))
        self.assertEqual(msg.conversation_id(None, index, 1), pattern(16, 2))
        self.assertEqual(
            msg.conversation_id(text("Topic"), index, 0),
            msg.conversation_id(text("TOPIC"), None, 0),
        )
        self.assertEqual(
            msg.conversation_id(text("Topic"), index[:21], 1),
            msg.conversation_id(text("TOPIC"), None, 0),
        )
        self.assertEqual(
            msg.conversation_id(text("Topic"), b"\x02" + index[1:], 1),
            msg.conversation_id(text("TOPIC"), None, 0),
        )
        # No value
        self.assertIsNone(msg.conversation_id(None, None, 0))
        self.assertIsNone(msg.conversation_id(None, index, 0))
        self.assertIsNone(msg.conversation_id(text("a" * 256), None, 0))
        # The upper case of U+0250, of U+0000 and of a surrogate without
        # its pair is not known, that of U+1F600 is
        for topic in ("a\u0250", "a\x00b"):
            self.assertIs(
                msg.conversation_id(text(topic), None, 0), msg.CONVERSATION_ID_UNKNOWN
            )
        self.assertIs(
            msg.conversation_id(b"\x3d\xd8a\x00", None, 0), msg.CONVERSATION_ID_UNKNOWN
        )
        self.assertEqual(
            len(msg.conversation_id("a\U0001f600".encode("utf-16-le"), None, 0)), 16
        )

    def test_conversation_id(self):
        index = b"\x01" + pattern(5, 1) + pattern(16, 2) + pattern(5, 3)
        # The mailbox computes the cell as Outlook does
        for properties in (
            [(0x0070, 0x001F, text("Topic"))],
            [(0x0070, 0x001F, text("Topic")), (0x0071, 0x0102, index)],
            [
                (0x0070, 0x001F, text("Topic")),
                (0x0071, 0x0102, index),
                (0x3016, 0x000B, 1),
            ],
            [(0x0071, 0x0102, index), (0x3016, 0x000B, 1)],
            [(0x0070, 0x001F, text("a" * 256))],
            [],
        ):
            mailbox = Mailbox()
            for identifier, ptype, value in properties:
                mailbox.messages[MESSAGE_PLAIN].set(identifier, ptype, value)
            self.expect(mailbox.nodes(), [])
        # A cell with another value, a cell of a message that has no
        # value and the property in the message
        for properties, cell in (
            ([(0x0070, 0x001F, text("Topic"))], pattern(16, 9)),
            (
                [
                    (0x0070, 0x001F, text("Topic")),
                    (0x0071, 0x0102, index),
                    (0x3016, 0x000B, 1),
                ],
                msg.conversation_id(text("Topic"), None, 0),
            ),
            (
                [(0x0070, 0x001F, text("Topic")), (0x0071, 0x0102, index)],
                pattern(16, 2),
            ),
            ([], pattern(16, 9)),
            (
                [(0x0070, 0x001F, text("a" * 256))],
                msg.conversation_id(text("A" * 255), None, 0),
            ),
            (
                [
                    (0x0070, 0x001F, text("Topic")),
                    (0x3013, 0x0102, msg.conversation_id(text("Topic"), None, 0)),
                ],
                None,
            ),
        ):
            mailbox = Mailbox()
            for identifier, ptype, value in properties:
                mailbox.messages[MESSAGE_PLAIN].set(identifier, ptype, value)
            nodes = mailbox.nodes()
            if cell is not None:
                nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x30130102] = cell
            self.expect(nodes, ["MESSAGE.CONVERSATION-ID"], tolerance=True, count=1)
        # A cell is not judged if the upper case of the topic is not known
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x0070, 0x001F, text("a\u0250"))
        nodes = mailbox.nodes()
        nodes[INBOX + 0x0C].row(MESSAGE_PLAIN)[0x30130102] = pattern(16, 9)
        self.expect(nodes, [])

    def test_subject_unmarked(self):
        for subject in ("Plain", "RE: Plain", "\x01", "x"):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(0x0037, 0x001F, text(subject))
            self.expect(
                mailbox.nodes(), ["MESSAGE.SUBJECT-UNMARKED"], tolerance=True, count=1
            )

    def test_subject_marker(self):
        for subject in ("\x01\x00Subject", "\x01\x0aRE: Subj", "\x01\x02"):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(0x0037, 0x001F, text(subject))
            self.expect(mailbox.nodes(), ["MESSAGE.SUBJECT-MARKER"], count=1)

    def test_subject_forms(self):
        for subject in (
            "\x01\x01",
            "\x01\x05RE: ",
            "\x01\x04FW: Subject",
            "\x01\x01" + "s" * 3000,
        ):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(0x0037, 0x001F, text(subject))
            self.expect(mailbox.nodes(), [])
        # A subject of another type is not the subject of [MS-PST]
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_PLAIN].set(0x0037, 0x001E, b"Plain")
        self.expect(mailbox.nodes(), ["NODE.STRING8"], tolerance=True, count=1)

    def test_string8(self):
        # [MS-PST] 2.5: a Unicode file stores all strings in Unicode
        for ptype, value in ((0x001E, b"text"), (0x101E, multi([b"a", b"b"]))):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_PLAIN].set(0x7C00, ptype, value)
            self.expect(mailbox.nodes(), ["NODE.STRING8"], tolerance=True, count=1)
            nodes = Mailbox().nodes()
            nodes[0x21].set(0x7C00, ptype, value)
            self.expect(nodes, ["NODE.STRING8"], tolerance=True, count=1)

    def test_recipient_table_missing(self):
        mailbox = Mailbox()
        del mailbox.messages[MESSAGE_EMPTY].sub_nodes[0x692]
        self.expect(
            mailbox.nodes(),
            ["MESSAGE.RECIPIENT-TABLE-MISSING"],
            tolerance=True,
            count=1,
        )
        mailbox = Mailbox()
        embedded = (
            mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED]
        )
        del embedded.sub_nodes[0x692]
        embedded.remove(0x0E04)
        self.expect(
            mailbox.nodes(),
            ["MESSAGE.RECIPIENT-TABLE-MISSING"],
            tolerance=True,
            count=1,
        )

    def test_recipient_display_name(self):
        # SCANPST reports the message of a recipient without the cell,
        # an empty display name is accepted
        mailbox = Mailbox()
        row = mailbox.recipient(14, "", 1)
        mailbox.messages[MESSAGE_PLAIN].sub_nodes[0x692].rows.append(row)
        self.expect(mailbox.nodes(), [])
        del row[2][0x3001001F]
        self.expect(
            mailbox.nodes(), ["RECIPIENT.DISPLAY-NAME"], tolerance=True, count=1
        )

    def test_recipient_columns(self):
        mailbox = Mailbox()
        table = mailbox.messages[MESSAGE_EMPTY].sub_nodes[0x692]
        table.tags = table.tags[1:]
        self.expect(mailbox.nodes(), ["RECIPIENT.COLUMNS"], count=1)

    def test_has_attach(self):
        # mfHasAttach if and only if the message has attachments
        for nid, flags in (
            (MESSAGE_ATTACHMENTS, 0x00),
            (MESSAGE_PLAIN, 0x11),
            (MESSAGE_EMPTY, 0x10),
        ):
            mailbox = Mailbox()
            mailbox.messages[nid].set(0x0E07, 0x0003, flags)
            self.expect(mailbox.nodes(), ["MESSAGE.HAS-ATTACH"], count=1)

    def test_has_attach_embedded(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED].set(
            0x0E07, 0x0003, 0x01
        )
        self.expect(mailbox.nodes(), ["MESSAGE.HAS-ATTACH"], count=1)


class AttachmentTest(MsgCase):
    """Faults of attachments, [MS-PST] 2.4.6."""

    def test_table_missing(self):
        nodes = Mailbox().nodes()
        del nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671]
        self.expect(resize(nodes), ["ATTACHMENT.TABLE-MISSING"], count=1)

    def test_table_unused(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].sub_nodes[0x671] = Tc(ATTACHMENT_TAGS)
        self.expect(
            mailbox.nodes(), ["ATTACHMENT.TABLE-UNUSED"], tolerance=True, count=1
        )

    def test_columns(self):
        nodes = Mailbox().nodes()
        table = nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671]
        table.tags = tuple(tag for tag in table.tags if tag != 0x3704001F)
        for row in table.rows:
            del row[2][0x3704001F]
        self.expect(resize(nodes), ["ATTACHMENT.COLUMNS"], count=1)

    def test_row_stale(self):
        # A row of the attachment table without subnode
        nodes = Mailbox().nodes()
        del nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x8045]
        self.expect(resize(nodes), ["ATTACHMENT.ROW-STALE"], count=1)
        nodes = Mailbox().nodes()
        nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671].rows.append([0x692, 70, {}])
        self.expect(resize(nodes), ["ATTACHMENT.ROW-STALE"], count=1)

    def test_row_stale_only(self):
        # The only row without subnode: the message has no attachment
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_EMPTY].sub_nodes[0x671] = Tc(
            ATTACHMENT_TAGS, [[0x8025, 70, {0x0E200003: 5}]]
        )
        self.expect(
            mailbox.nodes(),
            ["ATTACHMENT.ROW-STALE"],
            also=("ATTACHMENT.TABLE-UNUSED",),
            count=1,
        )

    def test_row_missing(self):
        nodes = Mailbox().nodes()
        nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671].remove(0x8025)
        self.expect(resize(nodes), ["ATTACHMENT.ROW-MISSING"], count=1)
        nodes = Mailbox().nodes()
        nodes[MESSAGE_EMBEDDING].sub_nodes[0x8065].sub_nodes[EMBEDDED].sub_nodes[
            0x671
        ].remove(0x8085)
        self.expect(resize(nodes), ["ATTACHMENT.ROW-MISSING"], count=1)

    def test_row_cell(self):
        for tag, value in (
            (0x0E200003, 1),
            (0x37050003, 2),
            (0x370B0003, 0),
            (0x3704001F, text("c.txt")),
        ):
            nodes = Mailbox().nodes()
            nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671].row(0x8045)[tag] = value
            self.expect(nodes, ["ATTACHMENT.ROW-CELL"], count=1)

    def test_row_cell_copy(self):
        # SCANPST: "Attachment table for ..., row doesn't match sub-object"
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_ATTACHMENTS].sub_nodes[0x8025].set(
            0x3704, 0x001F, text("n" * 1024)
        )
        nodes = mailbox.nodes()
        self.expect(nodes, [])
        nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671].row(0x8025)[0x3704001F] = Copy(
            text("n" * 1024)
        )
        self.expect(nodes, ["ATTACHMENT.ROW-CELL-COPY"], tolerance=True, count=1)

    def test_row_cell_stale(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_ATTACHMENTS].sub_nodes[0x8025].remove(0x3704)
        nodes = mailbox.nodes()
        self.expect(nodes, [])
        nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671].row(0x8025)[0x3704001F] = text(
            "a.txt"
        )
        self.expect(resize(nodes), ["ATTACHMENT.ROW-CELL"], count=1)

    def test_row_cell_missing(self):
        nodes = Mailbox().nodes()
        del nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x671].row(0x8025)[0x3704001F]
        self.expect(resize(nodes), ["ATTACHMENT.ROW-CELL-MISSING"], count=1)

    def test_property_missing(self):
        for identifier in (0x0E20, 0x3705, 0x370B):
            mailbox = Mailbox()
            mailbox.messages[MESSAGE_ATTACHMENTS].sub_nodes[0x8025].remove(identifier)
            self.expect(mailbox.nodes(), ["ATTACHMENT.PROPERTY-MISSING"], count=1)

    def test_property_type(self):
        mailbox = Mailbox()
        mailbox.messages[MESSAGE_ATTACHMENTS].sub_nodes[0x8025].set(
            0x370B, 0x0002, 0xFFFF
        )
        self.expect(mailbox.nodes(), ["ATTACHMENT.PROPERTY-TYPE"], count=1)

    def embedding(self, mailbox):
        """Returns the attachment that embeds a message."""
        return mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065]

    def test_object_missing(self):
        mailbox = Mailbox()
        self.embedding(mailbox).remove(0x3701)
        self.expect(mailbox.nodes(), ["ATTACHMENT.OBJECT"], count=1)
        mailbox = Mailbox()
        self.embedding(mailbox).set(0x3701, 0x0102, pattern(8, 1))
        self.expect(mailbox.nodes(), ["ATTACHMENT.OBJECT"], count=1)

    def test_object_node(self):
        # The object is a subnode of another type
        mailbox = Mailbox()
        node = self.embedding(mailbox)
        node.sub_nodes[0x8068] = node.sub_nodes.pop(EMBEDDED)
        node.set(
            0x3701,
            0x000D,
            struct.pack("<II", 0x8068, node.sub_nodes[0x8068].get(0x0E08)),
        )
        self.expect(mailbox.nodes(), ["ATTACHMENT.OBJECT"], count=1)

    def test_object_other_method(self):
        # An object that is no message: its data is a subnode of NID type
        # 0x09 with the size the value names
        mailbox = Mailbox()
        node = self.embedding(mailbox)
        node.sub_nodes = {0x8029: Raw(pattern(500, 4))}
        node.set(0x3701, 0x000D, struct.pack("<II", 0x8029, 500))
        node.set(0x3705, 0x0003, 6)
        self.expect(mailbox.nodes(), [])
        # SCANPST: "has sub-object (tag=3701000D) with invalid NIDType"
        for nid in (0x809F, 0x8026):
            mailbox = Mailbox()
            node = self.embedding(mailbox)
            node.sub_nodes = {nid: Raw(pattern(500, 4))}
            node.set(0x3701, 0x000D, struct.pack("<II", nid, 500))
            node.set(0x3705, 0x0003, 6)
            self.expect(
                mailbox.nodes(), ["ATTACHMENT.OBJECT-TYPE"], tolerance=True, count=1
            )
        mailbox = Mailbox()
        node = self.embedding(mailbox)
        node.sub_nodes = {0x8029: Raw(pattern(500, 4))}
        node.set(0x3701, 0x000D, struct.pack("<II", 0x8029, 499))
        node.set(0x3705, 0x0003, 6)
        self.expect(mailbox.nodes(), ["ATTACHMENT.OBJECT-SIZE"], count=1)
        mailbox = Mailbox()
        node = self.embedding(mailbox)
        node.sub_nodes = {0x8029: Raw(pattern(500, 4))}
        node.set(0x3701, 0x000D, struct.pack("<II", 0x8049, 500))
        node.set(0x3705, 0x0003, 6)
        self.expect(
            mailbox.nodes(),
            ["ATTACHMENT.OBJECT"],
            lower=("PC.VALUE-OBJECT", "LTP.SUBNODE-UNUSED"),
            count=1,
        )

    def test_size(self):
        # PidTagAttachSize is the sum of the sizes of the values, its own
        # 4 bytes included, as Outlook stores it: SCANPST "missing or
        # invalid PR_ATTACH_SIZE"
        nodes = Mailbox().nodes()
        node = nodes[MESSAGE_ATTACHMENTS].sub_nodes[0x8025]
        # Size (4), method (4), rendering position (4), filename, data
        self.assertEqual(node.get(0x0E20), 12 + len(text("a.txt")) + 100)
        for delta in (-4, 1):
            mailbox = Mailbox()
            node = mailbox.messages[MESSAGE_ATTACHMENTS].sub_nodes[0x8045]
            node.set(0x0E20, 0x0003, values_size(node) + delta)
            self.expect(mailbox.nodes(), ["ATTACHMENT.SIZE"], tolerance=True, count=1)
        # The size of the embedded message takes the place of the 8
        # bytes of the object value
        nodes = Mailbox().nodes()
        node = nodes[MESSAGE_EMBEDDING].sub_nodes[0x8065]
        self.assertEqual(node.get(0x0E20), values_size(node))
        self.assertEqual(
            node.get(0x0E20),
            12 + len(text("Embedded")) + node.sub_nodes[EMBEDDED].get(0x0E08),
        )
        mailbox = Mailbox()
        mailbox.nodes()
        node = mailbox.messages[MESSAGE_EMBEDDING].sub_nodes[0x8065]
        node.set(0x0E20, 0x0003, node.get(0x0E20) + 8)
        self.expect(mailbox.nodes(), ["ATTACHMENT.SIZE"], tolerance=True, count=1)

    def test_object_size(self):
        mailbox = Mailbox()
        node = self.embedding(mailbox)
        node.set(
            0x3701,
            0x000D,
            struct.pack("<II", EMBEDDED, node.sub_nodes[EMBEDDED].get(0x0E08) + 1),
        )
        self.expect(mailbox.nodes(), ["ATTACHMENT.OBJECT-SIZE"], count=1)


class CommandLineTest(MsgCase):
    """Tests of the command line tool at this level."""

    def run_tool(self, *arguments):
        """Runs pstcheck.py. Returns ( exit status, output )."""
        process = subprocess.Popen(
            [
                sys.executable,
                os.path.join(os.path.dirname(os.path.abspath(__file__)), "pstcheck.py"),
            ]
            + list(arguments),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            universal_newlines=True,
        )
        output, _ = process.communicate()
        return process.returncode, output

    def test_levels(self):
        status, output = self.run_tool("--list-levels")
        self.assertEqual((status, output), (0, "ndb ltp msg\n"))
        self.assertEqual(pstcheck.available_levels(), ["ndb", "ltp", "msg"])

    def test_clean(self):
        path = self.write(build(Mailbox().nodes()))
        status, output = self.run_tool("--level", "msg", path)
        self.assertEqual(status, 0, output)
        self.assertEqual(output, "%s: level msg: 0 violations, 0 warnings\n" % path)

    def test_violations(self):
        nodes = Mailbox().nodes()
        set_count(nodes, INBOX, 0x3602, 9)
        del nodes[MESSAGE_EMPTY].sub_nodes[0x692]
        path = self.write(build(resize(nodes)))
        status, output = self.run_tool("--level", "msg", path)
        self.assertEqual(status, 2, output)
        self.assertIn(
            "E FOLDER.CONTENT-COUNT node 0x%x: PidTagContentCount is 9, "
            "the contents table has 2 rows\n" % INBOX,
            output,
        )
        self.assertIn(
            "E MESSAGE.RECIPIENT-TABLE-MISSING node 0x%x: " % MESSAGE_EMPTY, output
        )
        # The levels below do not see it
        status, output = self.run_tool("--level", "ltp", path)
        self.assertEqual(status, 0, output)
        status, output = self.run_tool("--level", "msg", "--tolerant", path)
        self.assertEqual(status, 1, output)
        self.assertIn("W MESSAGE.RECIPIENT-TABLE-MISSING ", output)
        status, output = self.run_tool(
            "--level", "msg", "--allow", "MESSAGE.RECIPIENT-TABLE-MISSING", "-q", path
        )
        self.assertEqual(status, 1, output)
        self.assertNotIn("RECIPIENT", output)

    def test_tolerances(self):
        status, output = self.run_tool("--list-tolerances")
        self.assertEqual(status, 0)
        listed = set(
            line.split()[1].rstrip(":")
            for line in output.splitlines()
            if line.startswith("msg ")
        )
        self.assertEqual(listed, set(msg.TOLERANCES))
        path = self.write(build(Mailbox().nodes()))
        status, output = self.run_tool(
            "--level", "msg", "--allow", ",".join(msg.TOLERANCES), "-q", path
        )
        self.assertEqual((status, output), (0, ""))
        status, output = self.run_tool(
            "--level", "msg", "--allow", "FOLDER.CONTENT-COUNT", "-q", path
        )
        self.assertEqual(status, 125, output)

    def test_codes(self):
        # Every code of the level is planted by a test of this file, and
        # the tolerances are codes of the level
        directory = os.path.dirname(os.path.abspath(__file__))
        with open(os.path.join(directory, "msg.py")) as stream:
            source = stream.read()
        source = source[source.index("class _Unreadable") :]
        codes = set(
            re.findall(
                r'"((?:NODE|STORE|EID|NAME|FOLDER|MESSAGE|RECIPIENT|ATTACHMENT)'
                r'\.[A-Z0-9-]+)"',
                source,
            )
        )
        for prefix in ("STORE", "FOLDER", "MESSAGE", "ATTACHMENT"):
            self.assertIn('"%s", where, context' % prefix, source)
            codes.update((prefix + ".PROPERTY-MISSING", prefix + ".PROPERTY-TYPE"))
        for code in (
            "FOLDER.HIERARCHY-CELL",
            "MESSAGE.ROW-CELL",
            "ATTACHMENT.ROW-CELL",
        ):
            self.assertIn(code, codes)
            codes.add(code + "-MISSING")
            codes.add(code + "-COPY")
        self.assertGreater(len(codes), 60)
        self.assertEqual(set(msg.TOLERANCES) - codes, set())
        with open(os.path.abspath(__file__)) as stream:
            tests = stream.read()
        for code in sorted(codes):
            self.assertIn('"%s"' % code, tests, code)

    def test_lower_level_fault(self):
        # A fault of the NDB level that leaves the nodes readable does
        # not keep this level from its work
        nodes = Mailbox().nodes()
        set_count(nodes, INBOX, 0x3602, 9)
        image = bytearray(build(nodes))
        image[ndb.DLIST_OFFSET + 12] ^= 0xFF
        path = self.write(image)
        status, output = self.run_tool("--level", "msg", path)
        self.assertGreater(status, 1, output)
        self.assertIn("E FOLDER.CONTENT-COUNT ", output)
        self.assertNotIn("internal error", output)


class RobustnessTest(MsgCase):
    """Checks damaged files: whatever the bytes of the nodes are, the
    check ends with a report."""

    def test_random_faults(self):
        image = build(Mailbox().nodes(), crypt_method=ndb.CRYPT_NONE)
        end = len(bytes(image).rstrip(b"\x00"))
        path = os.path.join(self.directory, "faults.pst")
        # A generator of its own, so that the faults are the same in
        # every run
        state = 24680
        found = set()
        for _ in range(600):
            mutant = bytearray(image)
            for _ in range(1 + state % 3):
                state = (state * 1103515245 + 12345) & 0x7FFFFFFF
                offset = (
                    ndb.AMAP_FIRST
                    + ndb.PAGE_SIZE
                    + (state >> 4) % (end - ndb.AMAP_FIRST - ndb.PAGE_SIZE)
                )
                state = (state * 1103515245 + 12345) & 0x7FFFFFFF
                mutant[offset] = (
                    mutant[offset] ^ (1 << ((state >> 8) & 7)),
                    (state >> 8) & 0xFF,
                    0x00,
                    0xFF,
                )[(state >> 16) & 3]
            with open(path, "wb") as stream:
                stream.write(mutant)
            report = ndb.Report(stream=io.StringIO())
            with ndb.NdbFile(path) as ndb_file:
                ndb_file.check(report, check_block_crc=False)
                if not report.fatal:
                    ltp.check(ndb_file, report)
                    msg.check(ndb_file, report)
            found.update(report.violation_codes)
        # The faults reach the objects of the level
        for prefix in ("NODE.", "NAME.", "FOLDER.", "MESSAGE.", "ATTACHMENT."):
            self.assertTrue([code for code in found if code.startswith(prefix)], found)

    def test_bth_loop(self):
        # Index records of the BTree of a property context that name
        # their own record array: the walk ends with a report. The tool
        # is run with a time limit, an endless walk fails the test
        image = bytearray(build(Mailbox().nodes(), crypt_method=ndb.CRYPT_NONE))
        with ndb.NdbFile(self.write(image)) as ndb_file:
            ndb_file.check(ndb.Report(stream=io.StringIO()))
            block = ndb_file.data_blocks(ndb_file.node(MESSAGE_PLAIN)[0])[0]
            data = bytes(ndb_file.decode(block, ndb_file.read_block(block)))
        position = image.find(data)
        self.assertGreater(position, 0)
        self.assertEqual(image.find(data, position + 1), -1)
        (page_map,) = struct.unpack_from("<H", data, 0)
        (count,) = struct.unpack_from("<H", data, page_map)
        offsets = struct.unpack_from("<%dH" % (count + 1), data, page_map + 4)

        def extent(hid):
            index = (hid >> 5) & 0x7FF
            return offsets[index - 1], offsets[index]

        header, _ = extent(struct.unpack_from("<I", data, 4)[0])
        self.assertEqual(data[header], 0xB5)
        (root,) = struct.unpack_from("<I", data, header + 4)
        start, end = extent(root)
        self.assertGreaterEqual(end - start, 12)
        image[position + header + 3] = 8
        for number in range((end - start) // 6):
            struct.pack_into(
                "<HI", image, position + start + 6 * number, number + 1, root
            )
        path = self.write(image)
        process = subprocess.Popen(
            [
                sys.executable,
                os.path.join(os.path.dirname(os.path.abspath(__file__)), "pstcheck.py"),
                "--level",
                "msg",
                "--no-block-crc",
                path,
            ],
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            universal_newlines=True,
        )
        try:
            output, _ = process.communicate(timeout=120)
        except subprocess.TimeoutExpired:
            process.kill()
            process.communicate()
            self.fail("the check of a BTree on heap with a loop does not end")
        self.assertLess(process.returncode, 101, output)
        self.assertIn(
            "E NODE.UNREADABLE node 0x%x: the message cannot be read: the "
            "BTree on heap refers to heap allocation 0x%x more than "
            "once\n" % (MESSAGE_PLAIN, root),
            output,
        )
        self.assertIn("E BTH.SHARED node 0x%x: " % MESSAGE_PLAIN, output)

    def test_bth_shared(self):
        # Two index records with the same record array, and a record
        # array that is the BTHHEADER
        class Heap(object):
            def __init__(self, allocations):
                self.allocations = allocations

            def read(self, hid):
                return self.allocations[hid]

        header = struct.pack("<BBBBI", 0xB5, 2, 6, 1, 0x40)
        leaf = struct.pack("<HHI", 1, 3, 5) + struct.pack("<HHI", 2, 3, 6)
        heap = Heap(
            {
                0x20: header,
                0x40: struct.pack("<HI", 1, 0x60) + struct.pack("<HI", 3, 0x80),
                0x60: leaf,
                0x80: leaf,
            }
        )
        self.assertEqual(
            list(msg._walk_bth(heap, 0x20, 2, 6)), [leaf[:8], leaf[8:]] * 2
        )
        heap.allocations[0x40] = struct.pack("<HI", 1, 0x60) + struct.pack(
            "<HI", 3, 0x60
        )
        with self.assertRaises(msg._Unreadable):
            list(msg._walk_bth(heap, 0x20, 2, 6))
        heap.allocations[0x40] = struct.pack("<HI", 1, 0x20)
        with self.assertRaises(msg._Unreadable):
            list(msg._walk_bth(heap, 0x20, 2, 6))

    def test_missing_nodes(self):
        # Any node may be absent; only a node that neither [MS-PST] nor
        # Outlook demands is not missed
        nodes = Mailbox().nodes()
        for nid in sorted(nodes):
            reduced = dict(nodes)
            del reduced[nid]
            report, output = self.check(build(reduced))
            self.assertEqual(
                report.violations == 0, nid == 0x261, "0x%x: %s" % (nid, output)
            )

    def test_empty_file(self):
        report, output = self.check(build({}))
        self.assertEqual(
            set(report.violation_codes),
            set(["NODE.MISSING", "NODE.OUTLOOK-MISSING"]),
            output,
        )


class SampleFileTest(MsgCase):
    """Checks files written by Outlook or other products."""

    def test_samples(self):
        names = os.environ.get("PSTCHECK_SAMPLE_FILES", "")
        paths = [name for name in names.split(os.pathsep) if name]
        if not paths:
            self.skipTest("PSTCHECK_SAMPLE_FILES is not set")
        for path in paths:
            report, output = self.check(path, tolerant=True)
            self.assertEqual(report.violations, 0, "%s:\n%s" % (path, output))


if __name__ == "__main__":
    unittest.main()
