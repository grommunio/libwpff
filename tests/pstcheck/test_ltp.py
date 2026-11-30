#!/usr/bin/env python3
#
# Tests of the LTP level of pstcheck
#
# The tests build small PST files with heaps, property contexts and table
# contexts with a writer of their own, check that they are clean and that
# every single fault that is planted into them is reported under its code.
#
# The structures of [MS-PST] section 3 and of an empty file of Outlook that
# are kept in ../data (write_*.N) are checked if they are present.
#
# Files written by Outlook or other products are checked if the environment
# variable PSTCHECK_SAMPLE_FILES names them (separated by the path separator
# of the platform): they must be clean in tolerant mode.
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

"""Tests of the LTP level of pstcheck."""

import io
import os
import re
import struct
import subprocess
import sys
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import ltp  # noqa: E402  pylint: disable=wrong-import-position
import ndb  # noqa: E402  pylint: disable=wrong-import-position
import pstcheck  # noqa: E402  pylint: disable=wrong-import-position
from test_ndb import (  # noqa: E402  pylint: disable=wrong-import-position
    Builder,
    CheckCase,
    pattern,
)

PAGE_MAX = 8176
ALLOCATION_MAX = 3580

TAG_ROW_ID = 0x67F20003
TAG_ROW_VERSION = 0x67F30003

# Types whose value is the cell of a table row, with the size of the cell
INLINE_SIZES = {
    0x0002: 2,
    0x0003: 4,
    0x0004: 4,
    0x000A: 4,
    0x000B: 1,
    0x0005: 8,
    0x0006: 8,
    0x0007: 8,
    0x0014: 8,
    0x0040: 8,
}

# Lowest number of free bytes of the fill levels 0 to 14
FILL_LEVELS = (
    3584,
    2560,
    2048,
    1792,
    1536,
    1280,
    1024,
    768,
    512,
    256,
    128,
    64,
    32,
    16,
    8,
)


def header_size(index):
    """Returns the size of the header of a heap page."""
    if index == 0:
        return 12
    if index % 128 == 8:
        return 66
    return 2


def fill_level(free):
    """Returns the fill level of a heap page."""
    level = 0
    while level < 15 and free < FILL_LEVELS[level]:
        level += 1
    return level


def text(value):
    """Returns the bytes of a PtypString."""
    return value.encode("utf-16-le")


def multi(items):
    """Returns the bytes of a multi-valued property with variable size
    items."""
    data = struct.pack("<I", len(items))
    offset = 4 + 4 * len(items)
    for item in items:
        data += struct.pack("<I", offset)
        offset += len(item)
    return data + b"".join(items)


class Heap(object):
    """Writes a heap on node."""

    def __init__(self, client):
        self.client = client
        self.user_root = 0
        self.pages = [[]]
        self.header_sizes = {}
        self._used = self._header_size(0)
        # HID -> ( page, offset ), set by build()
        self.places = {}

    def _header_size(self, index):
        return self.header_sizes.get(index, header_size(index))

    def new_page(self):
        """Starts a page."""
        self.pages.append([])
        self._used = self._header_size(len(self.pages) - 1)

    def allocate(self, data):
        """Adds an allocation and returns its HID."""
        page = self.pages[-1]
        end = self._used + len(data)
        if ((end + 1) & ~1) + 4 + 2 * (len(page) + 2) > PAGE_MAX and page:
            self.new_page()
            page = self.pages[-1]
        page.append(bytearray(data))
        self._used += len(data)
        return ((len(self.pages) - 1) << 16) | (len(page) << 5)

    def get(self, hid):
        """Returns the bytes of an allocation, which can be changed."""
        return self.pages[hid >> 16][((hid >> 5) & 0x7FF) - 1]

    def build(self):
        """Returns the pages."""
        images = []
        for index, page in enumerate(self.pages):
            data = bytearray(self._header_size(index))
            offsets = []
            for number, allocation in enumerate(page):
                self.places[(index << 16) | ((number + 1) << 5)] = (index, len(data))
                offsets.append(len(data))
                data += allocation
            offsets.append(len(data))
            if len(data) & 1:
                data.append(0)
            struct.pack_into("<H", data, 0, len(data))
            data += struct.pack("<HH", len(page), 0)
            data += struct.pack("<%dH" % len(offsets), *offsets)
            images.append(data)
        struct.pack_into("<BBI", images[0], 2, 0xEC, self.client, self.user_root)
        for index, data in enumerate(images):
            if index < 8:
                base, start = 0, 8
            else:
                base, start = 8 + 128 * ((index - 8) // 128), 2
            if self._header_size(base) != header_size(base):
                continue
            position = index - base
            images[base][start + position // 2] |= fill_level(PAGE_MAX - len(data)) << (
                4 * (position % 2)
            )
        # Every page but the last one fills its block, as every block of
        # a data tree but the last one
        for data in images[:-1]:
            data.extend(bytes(PAGE_MAX - len(data)))
        return images


def write_bth(heap, header, key_size, entry_size, records, capacity=None):
    """Writes the record arrays of a BTH and fills in its BTHHEADER.

    records are ( key, data ) in key order. Returns the HIDs of the leaf
    arrays and of the index arrays, bottom up.
    """
    if capacity is None:
        capacity = ALLOCATION_MAX // (key_size + entry_size)
    arrays = []
    for start in range(0, len(records), capacity):
        group = records[start : start + capacity]
        arrays.append(
            (
                group[0][0],
                heap.allocate(
                    b"".join(
                        key.to_bytes(key_size, "little") + data for key, data in group
                    )
                ),
            )
        )
    hids = [hid for _, hid in arrays]
    levels = 0
    capacity = min(capacity, ALLOCATION_MAX // (key_size + 4))
    while len(arrays) > 1:
        levels += 1
        parents = []
        for start in range(0, len(arrays), capacity):
            group = arrays[start : start + capacity]
            parents.append(
                (
                    group[0][0],
                    heap.allocate(
                        b"".join(
                            key.to_bytes(key_size, "little") + struct.pack("<I", hid)
                            for key, hid in group
                        )
                    ),
                )
            )
        arrays = parents
        hids.extend(hid for _, hid in arrays)
    heap.get(header)[:] = struct.pack(
        "<BBBBI", 0xB5, key_size, entry_size, levels, arrays[0][1] if arrays else 0
    )
    return hids


class Context(object):
    """A property or table context under construction: its heap and the
    subnodes of its node."""

    def __init__(self, client):
        self.heap = Heap(client)
        # ( NID, content ): content is the raw data, a list of blocks or
        # a Context
        self.sub_nodes = []
        self.next_nid = 0x5F
        # The largest value that is stored in the heap
        self.heap_limit = ALLOCATION_MAX
        # Functions that change the list of the built pages
        self.patches = []
        # HNID of the value by property id or by ( row, tag )
        self.values = {}
        self.arrays = []
        # Table contexts
        self.info = 0
        self.row_index = 0
        self.columns = []
        self.ends = ()
        self.rows = 0
        # Set when the node is written
        self.page_bids = []

    def new_nid(self):
        """Returns the NID of a new subnode of type 0x1F."""
        nid = self.next_nid
        self.next_nid += 0x20
        return nid

    def store(self, value, in_heap=None):
        """Stores the bytes of a value and returns its HNID."""
        if not value:
            return 0
        if in_heap is None:
            in_heap = len(value) <= self.heap_limit
        if in_heap:
            return self.heap.allocate(value)
        nid = self.new_nid()
        self.sub_nodes.append((nid, value))
        return nid

    def patch(self, page, offset, data):
        """Overwrites bytes of a page once it is built."""

        def function(pages):
            pages[page][offset : offset + len(data)] = data

        self.patches.append(function)

    def patch_map(self, page, function):
        """Calls function( data, offset of the HNPAGEMAP ) for a built
        page."""

        def wrapper(pages):
            function(pages[page], struct.unpack_from("<H", pages[page], 0)[0])

        self.patches.append(wrapper)

    def column(self, tag):
        """Returns the TCOLDESC of a column as a list."""
        for column in self.columns:
            if column[0] == tag:
                return column
        raise KeyError(tag)

    def write_info(
        self, rows_hnid=None, index=0, row_index=None, ends=None, columns=None
    ):
        """Writes the TCINFO into its allocation."""
        if rows_hnid is None:
            rows_hnid = self.rows
        if columns is None:
            columns = self.columns
        data = struct.pack(
            "<BB4HIII",
            0x7C,
            len(columns),
            *(
                tuple(ends or self.ends)
                + (self.row_index if row_index is None else row_index, rows_hnid, index)
            ),
        )
        for column in columns:
            data += struct.pack("<IHBB", *column)
        self.heap.get(self.info)[:] = data


def write_pc(properties, capacity=None, in_heap=None, context=None, heap_limit=None):
    """Returns the Context of a property context of ( id, type, value ):
    value is a number for the types of up to 4 bytes and bytes otherwise.
    A value of more than heap_limit bytes, by default the largest heap
    allocation, is stored in a subnode."""
    if context is None:
        context = Context(0xBC)
    if heap_limit is not None:
        context.heap_limit = heap_limit
    header = context.heap.allocate(bytes(8))
    context.heap.user_root = header
    records = []
    for identifier, ptype, value in properties:
        if not isinstance(value, int):
            value = context.store(value, in_heap)
        context.values[identifier] = value
        records.append((identifier, struct.pack("<HI", ptype, value)))
    context.arrays = write_bth(context.heap, header, 2, 6, sorted(records), capacity)
    return context


def layout(tags):
    """Returns ( columns, rgib ) of a table with the given columns besides
    PidTagLtpRowId and PidTagLtpRowVer. The cells are placed in the given
    order, the bits of the cell existence block as well."""
    columns = [[TAG_ROW_ID, 0, 4, 0], [TAG_ROW_VERSION, 4, 4, 1]]
    widths = [(tag, INLINE_SIZES.get(tag & 0xFFFF, 4)) for tag in tags]
    bits = dict((tag, bit + 2) for bit, tag in enumerate(tags))
    offset = 8
    ends = []
    for group in ((4, 8), (2,), (1,)):
        for tag, width in widths:
            if width in group:
                columns.append([tag, offset, width, bits[tag]])
                offset += width
        ends.append(offset)
    ends.append(offset + (len(columns) + 7) // 8)
    return sorted(columns), tuple(ends)


def write_tc(
    tags,
    rows,
    capacity=None,
    in_heap=None,
    matrix_nid=0x3F,
    pad_blocks=True,
    rows_in_heap=None,
    heap_limit=None,
):
    """Returns the Context of a table context.

    rows are ( row id, row version, { tag: value } ): value is a number
    for the types of up to 8 bytes and bytes otherwise. A value of more
    than heap_limit bytes, by default the largest heap allocation, is
    stored in a subnode.
    """
    context = Context(0x7C)
    if heap_limit is not None:
        context.heap_limit = heap_limit
    heap = context.heap
    context.row_index = heap.allocate(bytes(8))
    context.columns, context.ends = layout(tags)
    context.info = heap.allocate(bytes(22 + 8 * len(context.columns)))
    heap.user_root = context.info
    end_1b, row_size = context.ends[2:4]
    matrix = bytearray()
    records = []
    for position, (row_id, version, cells) in enumerate(rows):
        row = bytearray(row_size)
        struct.pack_into("<II", row, 0, row_id, version)
        row[end_1b] |= 0xC0
        for tag in sorted(cells):
            value = cells[tag]
            _, offset, width, bit = context.column(tag)
            if not isinstance(value, int):
                value = context.store(value, in_heap)
                context.values[(position, tag)] = value
            row[offset : offset + width] = value.to_bytes(width, "little")
            row[end_1b + bit // 8] |= 0x80 >> (bit % 8)
        matrix += row
        records.append((row_id, struct.pack("<I", position)))
    context.arrays = write_bth(heap, context.row_index, 4, 4, sorted(records), capacity)
    if rows_in_heap is None:
        rows_in_heap = len(matrix) <= ALLOCATION_MAX
    if not rows:
        context.rows = 0
    elif rows_in_heap:
        context.rows = heap.allocate(matrix)
    else:
        size = PAGE_MAX // row_size * row_size
        blocks = [
            bytes(matrix[start : start + size]) for start in range(0, len(matrix), size)
        ]
        if pad_blocks:
            blocks = [
                block + bytes(PAGE_MAX - len(block)) for block in blocks[:-1]
            ] + blocks[-1:]
        context.sub_nodes.append((matrix_nid, blocks))
        context.rows = matrix_nid
    context.write_info()
    return context


def join(builder, bids):
    """Writes the XBLOCK, or the XXBLOCK and XBLOCKs, over blocks and
    returns the BID of the data tree."""
    if len(bids) == 1:
        return bids[0]
    groups = [
        bids[start : start + ndb.XBLOCK_MAX_ENTRIES]
        for start in range(0, len(bids), ndb.XBLOCK_MAX_ENTRIES)
    ]
    roots = []
    for group in groups:
        total = sum(builder.blocks[bid][1] for bid in group)
        payload = struct.pack("<BBHI", 1, 1, len(group), total)
        for bid in group:
            payload += struct.pack("<Q", builder._refer(bid))
        roots.append((builder.add_block(payload, True), total))
    if len(roots) == 1:
        return roots[0][0]
    payload = struct.pack("<BBHI", 1, 2, len(roots), sum(total for _, total in roots))
    for bid, _ in roots:
        payload += struct.pack("<Q", builder._refer(bid))
    return builder.add_block(payload, True)


class Copy(bytes):
    """The data of a subnode that gets blocks of its own, see
    add_context()."""


def add_context(builder, context):
    """Writes a context and its subnodes. Returns ( bidData, bidSub ).

    If the builder has the attribute shared_values, a dictionary, subnodes
    with the same data of 2048 bytes or more refer to the same blocks, as
    the row of a table and its object do in files of Outlook. Data of
    the class Copy is exempt."""
    shared = getattr(builder, "shared_values", None)
    pages = context.heap.build()
    for function in context.patches:
        function(pages)
    context.page_bids = [builder.add_block(bytes(page)) for page in pages]
    data_bid = join(builder, context.page_bids)
    entries = []
    for nid, content in context.sub_nodes:
        if isinstance(content, Context):
            entries.append((nid,) + add_context(builder, content))
        elif isinstance(content, list):
            entries.append(
                (nid, join(builder, [builder.add_block(block) for block in content]), 0)
            )
        elif shared is None or len(content) < 2048 or isinstance(content, Copy):
            entries.append((nid, builder.add_data(content), 0))
        else:
            content = bytes(content)
            if content not in shared:
                shared[content] = builder.add_data(content)
            entries.append((nid, shared[content], 0))
    return data_bid, builder.add_sub_nodes(entries)


def build(nodes, crypt_method=ndb.CRYPT_NONE, unique=None):
    """Returns the image of a file with the given nodes: NID -> Context,
    raw data or None for a node without data."""
    builder = Builder(crypt_method)
    if unique is not None:
        builder.unique = unique
    for nid in sorted(nodes):
        content = nodes[nid]
        if content is None:
            builder.add_node(nid)
        elif isinstance(content, Context):
            data_bid, sub_bid = add_context(builder, content)
            builder.add_node(nid, data_bid, sub_bid)
        else:
            builder.add_node(nid, builder.add_data(content))
    return builder.finish()


# ----------------------------------------------------------------------
# Contexts the tests start from


def properties():
    """Returns properties of every type and kind of storage."""
    return [
        (0x0FF9, 0x0102, pattern(16, 1)),
        (0x3001, 0x001F, text("Personal Folders")),
        (0x3002, 0x001F, b""),
        (0x35DF, 0x0003, 0x89),
        (0x6601, 0x000B, 1),
        (0x6602, 0x0002, 0x1234),
        (0x6603, 0x0004, 0x3F800000),
        (0x6605, 0x0040, pattern(8, 2)),
        (0x6606, 0x0014, pattern(8, 3)),
        (0x6607, 0x0005, pattern(8, 4)),
        (0x6608, 0x0006, pattern(8, 5)),
        (0x6609, 0x0007, pattern(8, 6)),
        (0x660A, 0x0048, pattern(16, 7)),
        (0x660B, 0x001E, b"string"),
        (0x660C, 0x1002, pattern(6, 8)),
        (0x660D, 0x1003, pattern(12, 9)),
        (0x660E, 0x1014, pattern(16, 10)),
        (0x660F, 0x1048, pattern(32, 11)),
        (0x6610, 0x101F, multi([text("one"), b"", text("three")])),
        (0x6611, 0x1102, multi([b"\x01", b"\x02\x03", b""])),
        (0x6612, 0x101E, multi([])),
        (0x6613, 0x0102, pattern(21, 12)),
        (0x6614, 0x1040, b""),
        (0x1000, 0x001F, text("x" * 4000)),
        (0x1009, 0x0102, pattern(30000, 13)),
        (0x1013, 0x1102, multi([pattern(3000, 14), pattern(3001, 15)])),
    ]


def property_context():
    """Returns a property context with every type and kind of storage."""
    return write_pc(properties())


TABLE_TAGS = (
    0x3001001F,
    0x0E080003,
    0x0E1B000B,
    0x00390040,
    0x67AA0002,
    0x66700048,
    0x30130102,
    0x68051003,
    0x6806101F,
    0x0E17000B,
)


def table_rows(count, size=0):
    """Returns rows for a table of TABLE_TAGS. The row ids do not ascend
    with the position of the rows."""
    rows = []
    for index in range(count):
        cells = {
            0x3001001F: text("Row %d" % index) + pattern(size, index),
            0x0E080003: 1000 + index,
            0x00390040: 0x01D0000000000000 + index,
            0x67AA0002: (index + 1) & 0xFFFF,
            0x30130102: pattern(10 + index % 50, index) + pattern(size, 3),
            0x0E17000B: index & 1,
        }
        if index % 2 == 0:
            cells[0x0E1B000B] = 1
        if index % 3 == 0:
            cells[0x66700048] = pattern(16, index)
        if index % 4 == 0:
            cells[0x68051003] = pattern(8, index)
        if index % 5 == 0:
            cells[0x6806101F] = multi([text("a"), text("bc")])
        if index % 7 == 0:
            cells[0x30130102] = b""
        rows.append((0x8022 + 0x20 * ((index * 7919) % count), 1 + index % 200, cells))
    return rows


def table_context(count=3, **options):
    """Returns a table context with rows in its heap."""
    return write_tc(TABLE_TAGS, table_rows(count), **options)


def message():
    """Returns a message with a recipient table, an attachment table and
    an attachment that is a message."""
    embedded = write_pc(
        [
            (0x001A, 0x001F, text("IPM.Note")),
            (0x1000, 0x001F, text("y" * 5000)),
        ]
    )
    embedded.sub_nodes.append(
        (
            0x692,
            write_tc(
                (0x0C150003, 0x3001001F),
                [(1, 7, {0x0C150003: 1, 0x3001001F: text("Recipient")})],
            ),
        )
    )
    attachment = write_pc(
        [
            (0x3705, 0x0003, 5),
            (0x3701, 0x000D, struct.pack("<II", 0x8044, 12345)),
            (0x3704, 0x001F, text("name")),
        ]
    )
    attachment.sub_nodes.append((0x8044, embedded))
    context = write_pc(
        [
            (0x001A, 0x001F, text("IPM.Note")),
            (0x0037, 0x001F, text("Subject")),
            (0x0E07, 0x0003, 0x11),
            (0x1000, 0x001F, text("z" * 20000)),
            (0x3007, 0x0040, pattern(8, 1)),
        ]
    )
    context.sub_nodes.append(
        (
            0x671,
            write_tc(
                (0x0E200003, 0x37050003, 0x3704001F),
                [
                    (
                        0x8025,
                        9,
                        {0x0E200003: 100, 0x37050003: 5, 0x3704001F: text("name")},
                    )
                ],
            ),
        )
    )
    context.sub_nodes.append(
        (
            0x692,
            write_tc(
                (0x0C150003, 0x3001001F, 0x0FF90102),
                [
                    (1, 3, {0x0C150003: 1, 0x3001001F: text("To"), 0x0FF90102: b""}),
                    (2, 4, {0x0C150003: 2, 0x3001001F: text("Cc")}),
                ],
            ),
        )
    )
    context.sub_nodes.append((0x8025, attachment))
    return context


def large_table():
    """Returns a table whose row matrix is a subnode with several blocks
    and whose heap has more than 136 pages, with a RowIndex of two levels
    and a cell in a subnode."""
    rows = table_rows(1200, 700)
    rows[5][2][0x30130102] = pattern(5000, 5)
    return write_tc(TABLE_TAGS, rows)


def large_property_context():
    """Returns a property context with a BTH of two levels on a heap of
    several pages."""
    return write_pc(
        [(0x1000 + index, 0x0102, pattern(40, index)) for index in range(1000)]
    )


def file_nodes():
    """Returns the nodes of a file with every structure of the LTP
    layer."""
    return {
        0x21: property_context(),
        0x61: large_property_context(),
        0x122: write_pc(
            [(0x3001, 0x001F, b""), (0x3602, 0x0003, 0), (0x360A, 0x000B, 1)]
        ),
        0x12D: table_context(),
        0x12E: write_tc(TABLE_TAGS, []),
        0x12F: write_tc((), []),
        0x1E1: None,
        0x201: b"\x23\x22\x00\x00",
        0x261: None,
        0x2223: write_pc([(0x3001, 0x001F, text("Search"))]),
        0x2226: None,
        0x2227: write_pc([(0x660B, 0x0003, 0)]),
        0x2230: write_tc(TABLE_TAGS[0:3], []),
        0x60D: write_tc(TABLE_TAGS, []),
        0x62B: write_tc(
            (0x001A001F, 0x66050003), [(1, 2, {0x001A001F: b"", 0x66050003: 0x122})]
        ),
        0x64C: write_tc((), []),
        0x671: write_tc(TABLE_TAGS[0:2], []),
        0x692: write_tc(TABLE_TAGS[0:5], []),
        0x6B6: write_tc(
            TABLE_TAGS[0:2], [(5, 1, {0x3001001F: text("View"), 0x0E080003: 7})]
        ),
        0x802E: large_table(),
        0x804E: write_tc(TABLE_TAGS, table_rows(20), rows_in_heap=False),
        0x200024: message(),
        0x200048: write_pc([(0x001A, 0x001F, text("IPM.Configuration"))]),
        # Raw data that starts like nothing in particular
        0x8001: pattern(600, 3),
    }


class LtpCase(CheckCase):
    """Base class with the check helpers of this level."""

    def check(self, image, tolerant=False, allowed=(), measure=False, lower=()):
        """Checks an image up to the LTP level. Returns ( report,
        output ). The level below must find nothing but the codes of
        lower."""
        path = image if isinstance(image, str) else self.write(image)
        stream = io.StringIO()
        report = ndb.Report(
            stream=stream, lines_per_code=5, tolerant=tolerant, allowed=allowed
        )
        with ndb.NdbFile(path) as ndb_file:
            ndb_file.check(report, measure=measure)
            if not isinstance(image, str):
                self.assertEqual(
                    set(report.violation_codes) - set(lower), set(), stream.getvalue()
                )
            if not report.fatal:
                ltp.check(ndb_file, report)
        return report, stream.getvalue()

    def expect(self, nodes, codes, also=(), tolerance=False, lower=(), **options):
        """Checks that exactly the given codes are violations of a file
        with the given nodes.

        A code that is a tolerance must be a warning in tolerant mode.
        lower names the codes of the NDB level that the fault raises as
        well.
        """
        image = build(nodes, **options) if isinstance(nodes, dict) else nodes
        also = tuple(also) + tuple(lower)
        result, output = self.check(image, lower=lower)
        report = result
        found = set(report.violation_codes)
        for code in codes:
            self.assertIn(code, found, output)
        self.assertEqual(found - set(codes) - set(also), set(), output)
        self.assertEqual(report.warnings, 0, output)
        if tolerance:
            for code in codes:
                self.assertIn(code, ltp.TOLERANCES)
            report, output = self.check(image, tolerant=True, lower=lower)
            self.assertEqual(set(report.violation_codes) - set(also), set(), output)
            for code in codes:
                self.assertIn(code, report.warning_codes, output)
            report, output = self.check(image, allowed=codes, lower=lower)
            self.assertEqual(set(report.violation_codes) - set(also), set(), output)
        else:
            for code in codes:
                self.assertNotIn(code, ltp.TOLERANCES)
        return result


class PrimitivesTest(unittest.TestCase):
    """Tests the functions without a file."""

    def test_fill_level(self):
        # [MS-PST] 2.3.1.2
        for free, level in (
            (8176, 0),
            (3584, 0),
            (3583, 1),
            (2560, 1),
            (2559, 2),
            (2048, 2),
            (2047, 3),
            (1792, 3),
            (1791, 4),
            (1536, 4),
            (1535, 5),
            (1280, 5),
            (1279, 6),
            (1024, 6),
            (1023, 7),
            (768, 7),
            (767, 8),
            (512, 8),
            (511, 9),
            (256, 9),
            (255, 10),
            (128, 10),
            (127, 11),
            (64, 11),
            (63, 12),
            (32, 12),
            (31, 13),
            (16, 13),
            (15, 14),
            (8, 14),
            (7, 15),
            (0, 15),
        ):
            self.assertEqual(ltp.fill_level(free), level, free)
            self.assertEqual(fill_level(free), level, free)

    def test_page_header_size(self):
        # [MS-PST] 2.3.1.6.2
        sizes = [ltp.page_header_size(index) for index in range(400)]
        self.assertEqual(sizes[0], 12)
        self.assertEqual(
            [index for index, size in enumerate(sizes) if size == 66],
            [8, 136, 264, 392],
        )
        self.assertEqual(sizes.count(2), 395)

    def test_context_shape(self):
        for context, kind in (
            (property_context(), "pc"),
            (write_pc([]), "pc"),
            (large_property_context(), "pc"),
            (table_context(), "tc"),
            (write_tc((), []), "tc"),
            (large_table(), "tc"),
        ):
            page = context.heap.build()[0]
            self.assertEqual(ltp.context_shape(page), kind)
            # The signatures do not count
            for signature in (b"\x00\x00", b"\xec\xb5", b"\xed\x7c", b"\xec\xac"):
                changed = bytearray(page)
                changed[2:4] = signature
                self.assertEqual(ltp.context_shape(changed), kind)
            # The page map and the user root do
            (position,) = struct.unpack_from("<H", page, 0)
            for offset, value in (
                (0, position + 2),
                (0, position + 1),
                (0, 0),
                (0, len(page)),
                (4, 0),
                (4, 0x21),
                (5, 0x100),
                (4, 0xFFE0),
                (position, 0),
                (position + 4, 14),
            ):
                changed = bytearray(page)
                struct.pack_into("<H", changed, offset, value)
                self.assertIsNone(ltp.context_shape(changed), "%d %d" % (offset, value))
            self.assertIsNone(ltp.context_shape(page[0 : position + 4]))
            self.assertIsNone(ltp.context_shape(page[0:16]))
            # The root is a BTHHEADER for keys of 2 and records of 6
            # bytes or a TCINFO with its columns
            root = context.heap.places[context.heap.user_root][1]
            for offset in (0, 1, 2) if kind == "pc" else (0, 1):
                changed = bytearray(page)
                changed[root + offset] ^= 0x01
                self.assertIsNone(ltp.context_shape(changed), offset)
        # A heap that holds something else, raw data
        heap = Heap(0xB5)
        heap.user_root = heap.allocate(bytes(8))
        write_bth(heap, heap.user_root, 4, 4, [])
        self.assertIsNone(ltp.context_shape(heap.build()[0]))
        for data in (
            b"",
            bytes(8176),
            b"\xff" * 8176,
            pattern(8176, 5),
            b"\x23\x22\x00\x00",
            b"\x00\x00\xec\xbc" + bytes(60),
        ):
            self.assertIsNone(ltp.context_shape(data))

    def test_cell_size(self):
        for ptype, size in (
            (0x0002, 2),
            (0x0003, 4),
            (0x0004, 4),
            (0x0005, 8),
            (0x0006, 8),
            (0x0007, 8),
            (0x000A, 4),
            (0x000B, 1),
            (0x000D, 4),
            (0x0014, 8),
            (0x001E, 4),
            (0x001F, 4),
            (0x0040, 8),
            (0x0048, 4),
            (0x0102, 4),
            (0x1003, 4),
            (0x101F, 4),
            (0x1102, 4),
            (0x0000, None),
            (0x0001, None),
            (0x0015, None),
        ):
            self.assertEqual(ltp.cell_size(ptype), size, ptype)

    def test_multi_value(self):
        self.assertIsNone(ltp.check_multi_value(0x1102, multi([])))
        self.assertIsNone(ltp.check_multi_value(0x1102, multi([b"a", b"", b"bcd"])))
        self.assertIsNone(
            ltp.check_multi_value(0x101F, multi([text("a"), b"", text("bcd")]))
        )
        self.assertIsNone(ltp.check_multi_value(0x101E, multi([b"abc"])))
        for ptype, data in (
            (0x1102, b""),
            (0x1102, b"\x01\x00\x00"),
            (0x1102, struct.pack("<I", 2) + bytes(4)),
            (0x1102, struct.pack("<II", 1, 4) + b"abcd"),
            (0x1102, struct.pack("<II", 1, 12) + b"abcd"),
            (0x1102, struct.pack("<III", 2, 12, 11) + b"abcd"),
            (0x1102, struct.pack("<III", 2, 12, 17) + b"abcd"),
            (0x1102, struct.pack("<I", 0) + b"a"),
            (0x101F, multi([b"abc"])),
            (0x101F, multi([b"abc", b"d"])),
            (0x101F, multi([b"ab", b"d"])),
        ):
            self.assertIsNotNone(ltp.check_multi_value(ptype, data), data)


class CleanFileTest(LtpCase):
    """Checks files without faults."""

    def test_file(self):
        nodes = file_nodes()
        image = build(nodes)
        report, output = self.check(image, measure=True)
        self.assertEqual((report.violations, report.warnings), (0, 0), output)
        # The file has what it is meant to have
        self.assertGreater(len(nodes[0x802E].page_bids), 137)
        self.assertGreater(len(nodes[0x802E].arrays), 3)
        self.assertGreater(len(dict(nodes[0x802E].sub_nodes)[0x3F]), 5)
        self.assertGreater(len(nodes[0x61].page_bids), 2)
        self.assertGreater(len(nodes[0x61].arrays), 3)
        match = re.search(
            r"M ltp-counts: property contexts (\d+) table contexts (\d+) "
            r"rows (\d+) heap pages (\d+) largest heap (\d+) pages",
            output,
        )
        self.assertIsNotNone(match, output)

        def pages(contents):
            return sum(
                len(content.page_bids)
                + pages(content for _, content in content.sub_nodes)
                for content in contents
                if isinstance(content, Context)
            )

        self.assertEqual(
            [int(value) for value in match.groups()],
            [9, 15, 1229, pages(nodes.values()), len(nodes[0x802E].page_bids)],
        )
        self.assertIn("M ltp-fill-levels: pages with a correct level", output)
        self.assertIn("with an outdated level 0\n", output)

    def test_encodings(self):
        nodes = {
            0x21: property_context(),
            0x12D: table_context(),
            0x802E: table_context(200),
            0x200024: message(),
        }
        for crypt_method in (ndb.CRYPT_PERMUTE, ndb.CRYPT_CYCLIC):
            self.assertClean(build(nodes, crypt_method=crypt_method))

    def test_empty_file(self):
        self.assertClean(build({}))
        self.assertClean(build({0x21: write_pc([]), 0x12D: write_tc((), [])}))

    def test_raw_nodes(self):
        # Nodes whose type promises nothing are taken for what they start
        # like; subnodes of type 0x1F and search update queues never
        heap = bytes(write_pc([(0x3001, 0x001F, text("raw"))]).heap.build()[0])
        garbage = b"\x00\x00\xec\xbc" + bytes(60)
        self.assertClean(build({0x201: heap, 0x8001: pattern(100, 1)}))
        self.assertClean(build({0x2226: garbage, 0x21F: garbage}))
        report, output = self.check(build({0x201: garbage}))
        self.assertTrue(report.has("HN.PAGEMAP-OFFSET"), output)
        context = write_pc([])
        context.sub_nodes.append((0x8001, garbage))
        report, output = self.check(build({0x21: context}))
        self.assertTrue(report.has("HN.PAGEMAP-OFFSET"), output)
        self.assertIn("node 0x21/0x8001:", output)

    def test_shared_blocks(self):
        # A context that several nodes share is checked once
        builder = Builder(ndb.CRYPT_NONE)
        context = write_pc([(0x3001, 0x0014, b"abcd")])
        data_bid, sub_bid = add_context(builder, context)
        for nid in (0x8022, 0x8042, 0x8062):
            builder.add_node(nid, data_bid, sub_bid)
        report, output = self.check(builder.finish())
        self.assertEqual(report.violation_codes, {"PC.VALUE-SIZE": 1}, output)

    def test_reference_nodes(self):
        # Nodes of the sample file of [MS-PST] section 3 and of an empty
        # file created by Outlook, see the tests of the library that
        # write them
        directory = os.path.join(
            os.path.dirname(os.path.abspath(__file__)), os.pardir, "data"
        )
        nodes = {}
        for nid, name in (
            (0x21, "write_property_context.1"),
            (0x61, "write_name_to_id_map.1"),
            (0x12D, "write_table_context.1"),
            (0x60D, "write_table_template.1"),
            (0x60E, "write_table_template.2"),
            (0x60F, "write_table_template.3"),
            (0x610, "write_table_template.4"),
            (0x671, "write_table_template.5"),
            (0x692, "write_table_template.6"),
            (0x62B, "write_receive_folder_table.1"),
            (0x802E, "write_contents_table.1"),
        ):
            path = os.path.join(directory, name)
            if not os.path.exists(path):
                self.skipTest("%s is not present" % path)
            with open(path, "rb") as stream:
                nodes[nid] = stream.read()
        report, output = self.check(build(nodes, unique=0x10000))
        self.assertEqual((report.violations, report.warnings), (0, 0), output)


class HeapTest(LtpCase):
    """Plants faults into heaps."""

    def test_no_data(self):
        self.expect({0x21: None}, ["LTP.NO-DATA"])
        self.expect({0x12D: None}, ["LTP.NO-DATA"])
        context = write_pc([])
        context.sub_nodes.append((0x692, b""))
        self.expect({0x200024: context}, ["LTP.NO-DATA"])

    def test_no_data_every_node(self):
        # Nodes without data share nothing: each of them is reported
        for nids in (
            (0x8022, 0x8042, 0x8062, 0x200024),
            (0x12D, 0x12E, 0x60D),
            (0x21, 0x61, 0x122, 0x12D),
        ):
            report, output = self.check(build(dict.fromkeys(nids)))
            self.assertEqual(report.violation_codes, {"LTP.NO-DATA": len(nids)}, output)
            for nid in nids:
                self.assertIn("node 0x%x:" % nid, output)
        # Also below one node and with a subnode tree in common
        context = write_pc([])
        context.sub_nodes.extend((nid, b"") for nid in (0x671, 0x692, 0x8024, 0x8044))
        report, output = self.check(build({0x200024: context}))
        self.assertEqual(report.violation_codes, {"LTP.NO-DATA": 4}, output)
        builder = Builder(ndb.CRYPT_NONE)
        sub_bid = builder.add_sub_nodes([(0x8001, builder.add_data(b"x"), 0)])
        for nid in (0x8022, 0x8042, 0x8062):
            builder.add_node(nid, 0, sub_bid)
        report, output = self.check(builder.finish())
        self.assertEqual(report.violation_codes, {"LTP.NO-DATA": 3}, output)

    def test_signature(self):
        context = property_context()
        context.patch(0, 2, b"\xed")
        self.expect({0x21: context}, ["HN.SIGNATURE"])

    def test_client_signature(self):
        for nid, context, signature in (
            (0x21, property_context(), 0x7C),
            (0x21, property_context(), 0xB5),
            (0x21, property_context(), 0x00),
            (0x12D, table_context(), 0xBC),
        ):
            context.patch(0, 3, bytes([signature]))
            self.expect({nid: context}, ["HN.CLIENT-SIGNATURE"])

    def test_client_signature_reserved(self):
        for signature in (0x6C, 0x8C, 0x9C, 0xA5, 0xAC, 0xCC):
            context = table_context(200)
            context.patch(0, 3, bytes([signature]))
            self.expect({0x2230: context}, ["HN.CLIENT-RESERVED"], tolerance=True)

    def other_contexts(self):
        """Returns ( nodes, context ) of files with a context in a node
        whose NID type does not say what the node holds."""
        for nid, function in (
            (0x6B6, lambda: write_tc(TABLE_TAGS[0:2], [])),
            (0x6D7, table_context),
            (0x6F8, lambda: write_tc((), [])),
            (0x201, property_context),
            (0xC01, lambda: write_pc([])),
            (0x8036, large_property_context),
        ):
            context = function()
            yield {nid: context}, context
            # The same as a subnode of a message
            context = function()
            parent = write_pc([])
            parent.sub_nodes.append((nid, context))
            yield {0x200024: parent}, context

    def test_signature_other_types(self):
        # A node of another type is a context by its structure: a wrong
        # signature does not make it raw data
        for nodes, context in self.other_contexts():
            context.patch(0, 2, b"\xed")
            self.expect(nodes, ["HN.SIGNATURE"])
        for nodes, context in self.other_contexts():
            context.patch(0, 2, b"\x00\x00")
            self.expect(nodes, ["HN.SIGNATURE"])
        for nodes, context in self.other_contexts():
            client = context.heap.client
            for signature in (client ^ 0x01, 0xB5, 0x00, client ^ 0xC0):
                context.patches = [
                    lambda pages, value=signature: pages[0].__setitem__(3, value)
                ]
                self.expect(nodes, ["HN.CLIENT-SIGNATURE"])
        for signature in (0x6C, 0x8C, 0x9C, 0xA5, 0xAC, 0xCC):
            for nodes, context in self.other_contexts():
                context.patch(0, 3, bytes([signature]))
                self.expect(nodes, ["HN.CLIENT-RESERVED"], tolerance=True)

    def test_signature_bits_other_types(self):
        # Every single bit of bSig and bClientSig is seen
        for offset in (2, 3):
            for bit in range(8):
                for nodes, context in self.other_contexts():
                    value = (0xEC, context.heap.client)[offset - 2]
                    context.patch(0, offset, bytes([value ^ (1 << bit)]))
                    report, output = self.check(build(nodes))
                    self.assertEqual(
                        len(report.violation_codes),
                        1,
                        "offset %d bit %d: %s" % (offset, bit, output),
                    )
                    self.assertIn(
                        list(report.violation_codes)[0],
                        ("HN.SIGNATURE", "HN.CLIENT-SIGNATURE", "HN.CLIENT-RESERVED"),
                        output,
                    )

    def test_page_too_small(self):
        self.expect({0x21: b"\x00\x00\xec\xbc"}, ["HN.PAGE-SIZE"])
        self.expect({0x21: bytes(17)}, ["HN.SIGNATURE"])
        context = large_property_context()
        context.patches.append(lambda pages: pages.__setitem__(1, pages[1][0:6]))
        self.expect(
            {0x21: context},
            ["HN.PAGE-SIZE"],
            also=["HN.FILL-LEVEL"],
            lower=["K.XBLOCK-FILL"],
        )

    def test_pages_limit(self):
        builder = Builder(ndb.CRYPT_NONE)
        builder.add_node(0x21, builder.add_data(bytes(8 * 65537), block_data=8))
        self.expect(builder.finish(), ["HN.PAGES"], lower=["K.XBLOCK-FILL"])

    def test_user_root(self):
        for value in (0, 0x21, 0x10020, 0x7E0, 0x1F):
            context = property_context()
            context.heap.user_root = value
            self.expect({0x21: context}, ["HN.USER-ROOT"])
        context = table_context()
        context.heap.user_root = 0x800
        self.expect({0x12D: context}, ["HN.USER-ROOT"])

    def test_page_map_offset(self):
        # ibHnpm that names another place than that of the HNPAGEMAP
        for delta in (2, -2, 4, -8):
            context = property_context()
            (position,) = struct.unpack_from("<H", context.heap.build()[0], 0)
            context.patch(0, 0, struct.pack("<H", position + delta))
            report, output = self.check(build({0x21: context}))
            self.assertTrue(
                set(report.violation_codes)
                & set(
                    (
                        "HN.PAGEMAP-SIZE",
                        "HN.PAGEMAP-FIRST",
                        "HN.PAGEMAP-ORDER",
                        "HN.PAGEMAP-END",
                        "HN.PAGEMAP-GAP",
                        "HN.PAGE-SLACK",
                    )
                ),
                output,
            )
        for value in (0, 10, 0xFFFE, 8176):
            context = property_context()
            context.patch(0, 0, struct.pack("<H", value))
            self.expect({0x21: context}, ["HN.PAGEMAP-OFFSET"])
        # In a page behind the first one
        context = large_property_context()
        context.patch(1, 0, struct.pack("<H", 0))
        self.expect({0x61: context}, ["HN.PAGEMAP-OFFSET"])

    def test_page_map_alignment(self):
        context = write_pc([(0x3001, 0x0102, b"abc")])

        def move(pages):
            # The pad byte becomes the first byte of the HNPAGEMAP
            page = pages[0]
            (position,) = struct.unpack_from("<H", page, 0)
            del page[position - 1]
            struct.pack_into("<H", page, 0, position - 1)

        context.patches.append(move)
        self.expect({0x21: context}, ["HN.PAGEMAP-ALIGN"])

    def test_page_map_count(self):
        def change(delta):
            def function(page, position):
                (count,) = struct.unpack_from("<H", page, position)
                struct.pack_into("<H", page, position, count + delta)

            return function

        context = property_context()
        context.patch_map(0, change(1))
        self.expect({0x21: context}, ["HN.PAGEMAP-SIZE"])
        # One less: the last allocation is taken for the gap in front of
        # the HNPAGEMAP and the last offset for something behind it
        context = property_context()
        context.patch_map(0, change(-1))
        self.expect(
            {0x21: context},
            ["HN.PAGE-SLACK"],
            also=["HN.PAGEMAP-GAP", "PC.VALUE-HID", "BTH.HID"],
            tolerance=True,
        )

    def test_page_map_first(self):
        for value in (10, 14):
            context = property_context()
            context.patch_map(
                0,
                lambda page, position, value=value: struct.pack_into(
                    "<H", page, position + 4, value
                ),
            )
            self.expect({0x21: context}, ["HN.PAGEMAP-FIRST"], also=["BTH.HEADER"])

    def test_page_map_order(self):
        context = property_context()
        context.patch_map(
            0,
            lambda page, position: struct.pack_into(
                "<H", page, position + 4 + 2 * 3, 0x10
            ),
        )
        self.expect({0x21: context}, ["HN.PAGEMAP-ORDER"])

    def test_page_map_end(self):
        context = property_context()

        def change(page, position):
            (count,) = struct.unpack_from("<H", page, position)
            struct.pack_into("<H", page, position + 4 + 2 * count, position + 2)

        context.patch_map(0, change)
        self.expect({0x21: context}, ["HN.PAGEMAP-END"])

    def test_page_map_gap(self):
        context = property_context()

        def change(page, position):
            (count,) = struct.unpack_from("<H", page, position)
            struct.pack_into("<H", page, position + 4 + 2 * count, position - 2)

        context.patch_map(0, change)
        self.expect(
            {0x21: context},
            ["HN.PAGEMAP-GAP"],
            also=["PC.VALUE-MULTI", "PC.VALUE-SIZE", "BTH.ARRAY-SIZE"],
        )
        # Two pad bytes
        context = write_pc([(0x3001, 0x0102, b"abcd")])

        def insert(pages):
            page = pages[0]
            (position,) = struct.unpack_from("<H", page, 0)
            page[position:position] = bytes(2)
            struct.pack_into("<H", page, 0, position + 2)

        context.patches.append(insert)
        self.expect({0x21: context}, ["HN.PAGEMAP-GAP"])

    def test_page_header_kind(self):
        # Page 8 with an HNPAGEHDR instead of an HNBITMAPHDR, page 1 with
        # an HNBITMAPHDR
        context = large_table()
        context.heap.header_sizes[8] = 2
        self.expect(
            {0x802E: context},
            ["HN.PAGEMAP-FIRST"],
            also=["HN.FILL-LEVEL", "HN.FILL-LEVEL-UNUSED"],
        )
        context = Context(0xBC)
        context.heap.header_sizes[1] = 66
        write_pc(
            [(0x1000 + index, 0x0102, pattern(40, index)) for index in range(1000)],
            context=context,
        )
        self.expect({0x61: context}, ["HN.PAGEMAP-FIRST"])

    def test_page_slack(self):
        # Bytes behind the HNPAGEMAP of the last page
        context = property_context()
        context.patches.append(lambda pages: pages[0].extend(bytes(10)))
        self.expect({0x21: context}, ["HN.PAGE-SLACK"], tolerance=True)
        # As Outlook leaves it: a block of the full size
        context = property_context()
        context.patches.append(
            lambda pages: pages[0].extend(bytes(PAGE_MAX - len(pages[0])))
        )
        self.expect({0x21: context}, ["HN.PAGE-SLACK"], tolerance=True)
        context = large_property_context()
        context.patches.append(lambda pages: pages[-1].extend(bytes(2)))
        self.expect({0x61: context}, ["HN.PAGE-SLACK"], tolerance=True)

    def test_page_fill(self):
        # The block of every page but the last one is full: zeros follow
        # the HNPAGEMAP
        context = large_property_context()
        pages = context.heap.build()
        self.assertGreater(len(pages), 2)
        for page in pages[:-1]:
            self.assertEqual(len(page), PAGE_MAX)
        (position,) = struct.unpack_from("<H", pages[-1], 0)
        (count,) = struct.unpack_from("<H", pages[-1], position)
        self.assertEqual(len(pages[-1]), position + 4 + 2 * (count + 1))
        self.expect({0x61: context}, [])
        # What Outlook leaves behind when a page shrinks
        context = large_property_context()

        def stain(pages):
            for page in pages[:-1]:
                (position,) = struct.unpack_from("<H", page, 0)
                (count,) = struct.unpack_from("<H", page, position)
                if position + 4 + 2 * (count + 1) < PAGE_MAX:
                    page[PAGE_MAX - 1] = 0x55
                    return
            raise AssertionError("no page with fill bytes")

        context.patches.append(stain)
        self.expect({0x61: context}, ["HN.PAGE-SLACK"], tolerance=True)
        # A page that ends with its HNPAGEMAP in the middle of the heap
        # is a fault of the data tree
        context = large_property_context()

        def cut(pages):
            for page in pages[:-1]:
                (position,) = struct.unpack_from("<H", page, 0)
                (count,) = struct.unpack_from("<H", page, position)
                if position + 4 + 2 * (count + 1) < PAGE_MAX:
                    del page[position + 4 + 2 * (count + 1) :]
                    return
            raise AssertionError("no page with fill bytes")

        context.patches.append(cut)
        report, output = self.check(build({0x61: context}), lower=["K.XBLOCK-FILL"])
        self.assertEqual(set(report.violation_codes), set(["K.XBLOCK-FILL"]), output)

    def test_free_count(self):
        context = property_context()
        context.patch_map(
            0, lambda page, position: struct.pack_into("<H", page, position + 2, 1)
        )
        self.expect(
            {0x21: context}, ["HN.FREE-COUNT", "HN.FREE-MISMATCH"], tolerance=True
        )

    def test_free_mismatch(self):
        # The Inbox Repair Tool of Outlook: "HN (nid=...) free alloc count
        # doesn't match (computed=2, expected=0)": cFree is the number of
        # allocations of 0 bytes, which are the freed ones
        for free, mismatch in ((0, True), (1, True), (2, False), (3, True)):
            context = property_context()
            context.heap.pages[0].append(bytearray())
            context.heap.pages[0].append(bytearray())
            context.patch_map(
                0,
                lambda page, position, free=free: struct.pack_into(
                    "<H", page, position + 2, free
                ),
            )
            codes = ["HN.ALLOC-EMPTY"]
            if free:
                codes.append("HN.FREE-COUNT")
            if mismatch:
                codes.append("HN.FREE-MISMATCH")
            report = self.expect({0x21: context}, codes, tolerance=True)
            self.assertEqual(report.violations, len(codes))
            report, output = self.check(
                build({0x21: context}), allowed=["HN.ALLOC-EMPTY", "HN.FREE-COUNT"]
            )
            self.assertEqual(
                list(report.violation_codes),
                ["HN.FREE-MISMATCH"] if mismatch else [],
                output,
            )
            if mismatch:
                self.assertIn(
                    "page 0: cFree is %d, the page has 2 allocations of 0 "
                    "bytes" % free,
                    output,
                )

    def test_fill_level(self):
        # Page 0 in the HNHDR
        context = property_context()
        context.patch(0, 8, b"\x01")
        self.expect({0x21: context}, ["HN.FILL-LEVEL"], tolerance=True)
        # Page 1 in the HNHDR: the upper half of the first byte
        context = large_property_context()
        level = context.heap.build()[0][8]
        self.assertNotEqual(level & 0xF, level >> 4)
        context.patch(0, 8, bytes([level ^ 0x30]))
        report = self.expect({0x61: context}, ["HN.FILL-LEVEL"], tolerance=True)
        self.assertEqual(report.violation_codes["HN.FILL-LEVEL"], 1)
        # Pages 9 and 136 in the HNBITMAPHDRs of the pages 8 and 136
        for page in (9, 136):
            context = large_table()
            base = 8 + 128 * ((page - 8) // 128)
            place = 2 + (page - base) // 2
            shift = 4 * ((page - base) % 2)
            level = context.heap.build()[base][place]
            context.patch(base, place, bytes([level ^ (1 << shift)]))
            report = self.expect({0x802E: context}, ["HN.FILL-LEVEL"], tolerance=True)
            self.assertEqual(report.violation_codes["HN.FILL-LEVEL"], 1)

    def test_fill_level_values(self):
        # A page at both ends of every fill level
        for free in sorted(
            set(FILL_LEVELS + tuple(free - 2 for free in FILL_LEVELS) + (0, 4000))
        ):
            # The page has the HNHDR, the BTHHEADER, a record and a value
            # per property and the HNPAGEMAP
            for count in (1, 2, 3):
                size = PAGE_MAX - free - 30 - 10 * count
                if 0 < size and (count - 1) * ALLOCATION_MAX < size <= (
                    count * ALLOCATION_MAX
                ):
                    break
            else:
                self.fail(free)
            sizes = [ALLOCATION_MAX] * (count - 1)
            sizes.append(size - sum(sizes))
            context = write_pc(
                [
                    (0x3001 + index, 0x0102, bytes(sizes[index]))
                    for index in range(count)
                ]
            )
            page = context.heap.build()[0]
            self.assertEqual(PAGE_MAX - len(page), free)
            self.assertEqual(page[8], fill_level(free))
            self.assertClean(build({0x21: context}))
            # The level next to it is not accepted
            context.patch(0, 8, bytes([(page[8] + 1) & 0xF]))
            self.expect({0x21: context}, ["HN.FILL-LEVEL"], tolerance=True)

    def test_fill_level_unused(self):
        # A level for a page that the heap does not have
        context = property_context()
        context.patch(0, 8, b"\x10")
        self.expect({0x21: context}, ["HN.FILL-LEVEL-UNUSED"])
        context = property_context()
        context.patch(0, 11, b"\x10")
        self.expect({0x21: context}, ["HN.FILL-LEVEL-UNUSED"])
        context = large_table()
        pages = len(context.heap.build())
        self.assertLess(pages, 264)
        context.patch(136, 2 + 63, b"\x10")
        self.expect({0x802E: context}, ["HN.FILL-LEVEL-UNUSED"])

    def test_allocation_size(self):
        self.assertClean(
            build({0x21: write_pc([(0x3001, 0x0102, bytes(ALLOCATION_MAX))])})
        )
        context = write_pc([(0x3001, 0x0102, bytes(ALLOCATION_MAX + 1))], in_heap=True)
        self.expect({0x21: context}, ["HN.ALLOC-SIZE"])

    def test_allocation_count(self):
        context = write_pc([])
        for _ in range(2047):
            context.heap.pages[0].append(bytearray(1))
        self.expect({0x21: context}, ["HN.ALLOC-COUNT"], also=["HN.ALLOC-UNUSED"])

    def test_allocation_unused(self):
        context = property_context()
        context.heap.allocate(b"lost")
        self.expect({0x21: context}, ["HN.ALLOC-UNUSED"], tolerance=True)
        context = large_table()
        context.heap.allocate(b"lost")
        self.expect({0x802E: context}, ["HN.ALLOC-UNUSED"], tolerance=True)

    def test_allocation_empty(self):
        # A freed allocation keeps its place
        context = property_context()
        context.heap.pages[0].append(bytearray())
        self.expect(
            {0x21: context}, ["HN.ALLOC-EMPTY", "HN.FREE-MISMATCH"], tolerance=True
        )

    def test_padding(self):
        context = write_pc([(0x3001, 0x0102, b"abc")])
        context.patch_map(
            0, lambda page, position: page.__setitem__(position - 1, 0x55)
        )
        self.expect({0x21: context}, ["HN.PADDING"], tolerance=True)


class TreeTest(LtpCase):
    """Plants faults into BTrees on heaps."""

    def small(self):
        """Returns a property context with a BTH of three levels."""
        return write_pc(
            [(0x3000 + index, 0x0003, index) for index in range(40)], capacity=4
        )

    def header(self, context):
        return context.heap.get(context.heap.user_root)

    def test_levels(self):
        context = self.small()
        self.assertEqual(self.header(context)[3], 2)
        self.assertClean(build({0x21: context}))

    def test_header(self):
        # hidUserRoot of a property context is not a BTHHEADER
        context = property_context()
        context.heap.user_root = context.values[0x0FF9]
        self.expect({0x21: context}, ["BTH.HEADER"])
        context = property_context()
        context.heap.user_root = context.values[0x6605]
        self.expect({0x21: context}, ["BTH.TYPE"])
        # hidRowIndex
        for value in (0, 0x21, 0x8000, 0x10020):
            context = table_context()
            context.write_info(row_index=value)
            self.expect({0x12D: context}, ["BTH.HEADER"])
        context = table_context()
        context.write_info(row_index=context.info)
        self.expect({0x12D: context}, ["BTH.SHARED"])

    def test_type(self):
        context = self.small()
        self.header(context)[0] = 0xBC
        self.expect({0x21: context}, ["BTH.TYPE"])

    def test_key_size(self):
        for value in (0, 1, 3, 32):
            context = self.small()
            self.header(context)[1] = value
            self.expect({0x21: context}, ["BTH.KEY-SIZE"])

    def test_entry_size(self):
        for value in (0, 33, 255):
            context = self.small()
            self.header(context)[2] = value
            self.expect({0x21: context}, ["BTH.ENTRY-SIZE"])

    def test_number_of_levels(self):
        context = self.small()
        self.header(context)[3] = 9
        self.expect({0x21: context}, ["BTH.LEVELS"])
        # One level less: index records are read as leaf records. One
        # level more: leaf records are read as index records
        context = self.small()
        self.header(context)[3] = 1
        self.expect(
            {0x21: context},
            ["BTH.ARRAY-SIZE"],
            also=["PC.VALUE-TYPE", "PC.VALUE-HID", "BTH.KEY-ORDER"],
        )
        context = self.small()
        self.header(context)[3] = 3
        self.expect(
            {0x21: context},
            ["BTH.ARRAY-SIZE"],
            also=["BTH.HID", "BTH.INDEX-KEY", "BTH.KEY-ORDER"],
        )

    def test_empty(self):
        # hidRoot is 0 if and only if there are no records
        context = write_pc([])
        self.header(context)[3] = 1
        self.expect({0x21: context}, ["BTH.LEVELS"])
        context = write_pc([])
        root = context.heap.allocate(b"")
        struct.pack_into("<I", self.header(context), 4, root)
        self.expect(
            {0x21: context},
            ["BTH.ARRAY-EMPTY"],
            also=["HN.ALLOC-EMPTY", "HN.FREE-MISMATCH"],
        )
        context = self.small()
        struct.pack_into("<I", self.header(context), 4, 0)
        self.expect({0x21: context}, ["BTH.LEVELS"])

    def test_root(self):
        for value in (0x21, 0x8000, 0x10020):
            context = self.small()
            struct.pack_into("<I", self.header(context), 4, value)
            self.expect({0x21: context}, ["BTH.HID"])
        context = self.small()
        struct.pack_into("<I", self.header(context), 4, context.heap.user_root)
        self.expect({0x21: context}, ["BTH.SHARED"])

    def test_key_order(self):
        # Two records of a leaf array swapped
        context = self.small()
        leaf = context.heap.get(context.arrays[2])
        leaf[0:8], leaf[8:16] = leaf[8:16], leaf[0:8]
        self.expect({0x21: context}, ["BTH.KEY-ORDER"], also=["BTH.INDEX-KEY"])
        context = self.small()
        leaf = context.heap.get(context.arrays[2])
        leaf[8:16], leaf[16:24] = leaf[16:24], leaf[8:16]
        self.expect({0x21: context}, ["BTH.KEY-ORDER"])
        # A key twice
        context = self.small()
        leaf = context.heap.get(context.arrays[2])
        leaf[8:10] = leaf[0:2]
        self.expect({0x21: context}, ["BTH.KEY-ORDER"])
        # Across arrays: the last key of an array is above the first of
        # the next
        context = self.small()
        leaf = context.heap.get(context.arrays[2])
        struct.pack_into("<H", leaf, 24, 0x300C)
        self.expect({0x21: context}, ["BTH.KEY-ORDER"])
        # In the single array of a property context and of a RowIndex
        context = property_context()
        leaf = context.heap.get(context.arrays[0])
        leaf[0:8], leaf[8:16] = leaf[8:16], leaf[0:8]
        self.expect({0x21: context}, ["BTH.KEY-ORDER"])
        context = table_context()
        leaf = context.heap.get(context.arrays[0])
        leaf[0:4], leaf[8:12] = leaf[8:12], leaf[0:4]
        self.expect({0x12D: context}, ["BTH.KEY-ORDER"], also=["TC.ROW-ID"])

    def test_key_order_index(self):
        # Two records of an index array swapped
        context = self.small()
        self.assertEqual(len(context.arrays), 14)
        index = context.heap.get(context.arrays[10])
        index[0:6], index[6:12] = index[6:12], index[0:6]
        self.expect({0x21: context}, ["BTH.KEY-ORDER"], also=["BTH.INDEX-KEY"])

    def test_index_key(self):
        # An index record whose key is not the first key below it
        for array, offset in ((10, 6), (13, 6), (13, 0)):
            context = self.small()
            index = context.heap.get(context.arrays[array])
            (key,) = struct.unpack_from("<H", index, offset)
            struct.pack_into("<H", index, offset, key - 1)
            self.expect({0x21: context}, ["BTH.INDEX-KEY"])
        # In the large trees
        context = large_property_context()
        index = context.heap.get(context.arrays[-1])
        struct.pack_into("<H", index, 6, 0x1001 + 447)
        self.expect({0x61: context}, ["BTH.INDEX-KEY"])
        context = large_table()
        index = context.heap.get(context.arrays[-1])
        (key,) = struct.unpack_from("<I", index, 8)
        struct.pack_into("<I", index, 8, key - 1)
        self.expect({0x802E: context}, ["BTH.INDEX-KEY"])

    def test_array_size(self):
        context = self.small()
        context.heap.get(context.arrays[3]).append(0)
        self.expect({0x21: context}, ["BTH.ARRAY-SIZE"])
        context = self.small()
        del context.heap.get(context.arrays[11])[-1]
        self.expect({0x21: context}, ["BTH.ARRAY-SIZE"])

    def test_array_empty(self):
        context = self.small()
        del context.heap.get(context.arrays[3])[:]
        self.expect(
            {0x21: context},
            ["BTH.ARRAY-EMPTY"],
            also=["HN.ALLOC-EMPTY", "HN.FREE-MISMATCH"],
        )

    def test_child(self):
        for value in (0, 0x21, 0x8000, 0x10020):
            context = self.small()
            index = context.heap.get(context.arrays[10])
            struct.pack_into("<I", index, 2, value)
            self.expect({0x21: context}, ["BTH.HID"])
        # A leaf array below two index records
        context = self.small()
        index = context.heap.get(context.arrays[10])
        index[8:12] = index[2:6]
        self.expect({0x21: context}, ["BTH.SHARED"])


class PropertyContextTest(LtpCase):
    """Plants faults into property contexts."""

    def record(self, context, identifier):
        """Returns ( array, offset ) of the record of a property."""
        for hid in context.arrays:
            array = context.heap.get(hid)
            for offset in range(0, len(array), 8):
                if struct.unpack_from("<H", array, offset)[0] == identifier:
                    return array, offset
        raise KeyError(identifier)

    def set_value(self, context, identifier, value, ptype=None):
        array, offset = self.record(context, identifier)
        struct.pack_into("<I", array, offset + 4, value)
        if ptype is not None:
            struct.pack_into("<H", array, offset + 2, ptype)

    def test_shape(self):
        for key_size, entry_size in ((2, 4), (4, 4), (2, 8), (4, 6)):
            context = Context(0xBC)
            header = context.heap.allocate(bytes(8))
            context.heap.user_root = header
            write_bth(
                context.heap, header, key_size, entry_size, [(1, bytes(entry_size))]
            )
            self.expect({0x21: context}, ["PC.BTH-SHAPE"])

    def test_table_as_property_context(self):
        context = table_context()
        context.patch(0, 3, b"\xbc")
        self.expect({0x21: context}, ["BTH.HEADER"])

    def test_inline(self):
        context = property_context()
        self.set_value(context, 0x6601, 2)
        self.expect({0x21: context}, ["PC.VALUE-INLINE"])
        context = property_context()
        self.set_value(context, 0x6601, 0x100)
        self.expect({0x21: context}, ["PC.VALUE-INLINE"])
        context = property_context()
        self.set_value(context, 0x6602, 0x10000)
        self.expect({0x21: context}, ["PC.VALUE-INLINE"])

    def test_type(self):
        for ptype in (0x0000, 0x0001, 0x0015, 0x1000, 0x2003, 0x100B):
            context = property_context()
            self.set_value(context, 0x35DF, 0, ptype)
            self.expect({0x21: context}, ["PC.VALUE-TYPE"])

    def test_type_rejected(self):
        # Types that SCANPST does not take for the type of a property:
        # "PC ... invalid HNID (FFFFFFFF)"
        for ptype in (0x00FB, 0x00FD, 0x00FE):
            context = write_pc(properties() + [(0x6615, ptype, pattern(21, 12))])
            self.expect({0x21: context}, ["PC.VALUE-TYPE-REJECTED"], tolerance=True)
        # An error is no value: SCANPST repairs a folder or a message
        # with such a property without a message and does not count it
        # in PidTagAttachSize ("missing or invalid PR_ATTACH_SIZE")
        context = write_pc(properties() + [(0x6604, 0x000A, 0x8004010F)])
        self.expect({0x21: context}, ["PC.VALUE-TYPE-REJECTED"], tolerance=True)
        # 0x0004 is the type of a property
        self.assertClean(build({0x21: property_context()}))

    def test_multi_empty(self):
        # A multi-valued type with variable size items has ulCount at
        # least: SCANPST "PC ... invalid HNID (0)"
        for ptype in (0x101E, 0x101F, 0x1102):
            context = write_pc(properties() + [(0x6615, ptype, b"")])
            self.expect({0x21: context}, ["PC.VALUE-MULTI-EMPTY"], tolerance=True)
            context = write_pc(properties() + [(0x6615, ptype, multi([]))])
            self.assertClean(build({0x21: context}))
        # A multi-valued type with fixed size items has no bytes
        context = write_pc(properties() + [(0x6615, 0x1003, b"")])
        self.assertClean(build({0x21: context}))

    def test_heap_identifier(self):
        for identifier in (0x0FF9, 0x6605, 0x660A, 0x6610):
            for value in (0x10020, 0x8000, 0x10000, 0x20000020):
                context = property_context()
                self.set_value(context, identifier, value)
                self.expect({0x21: context}, ["PC.VALUE-HID"])

    def test_sub_node(self):
        for identifier in (0x0FF9, 0x3002, 0x1000, 0x6610):
            context = property_context()
            self.set_value(context, identifier, 0x7FF)
            self.expect({0x21: context}, ["PC.VALUE-NID"])
        # The subnode of another node
        other = write_pc([(0x1000, 0x0102, bytes(4000))])
        context = write_pc([(0x1000, 0x0102, bytes(4000))])
        context.next_nid = 0x9F
        context.sub_nodes = []
        context.sub_nodes.append((0x9F, bytes(4000)))
        self.expect({0x21: context, 0x61: other}, ["PC.VALUE-NID"])

    def test_sub_node_type(self):
        context = write_pc([(0x1000, 0x0102, bytes(4000))])
        context.sub_nodes = [(0x8041, bytes(4000))]
        self.set_value(context, 0x1000, 0x8041)
        self.expect({0x21: context}, ["PC.VALUE-NID-TYPE"])
        # A value in what is the recipient table by its NID
        context = message()
        self.set_value(context, 0x1000, 0x692)
        self.expect(
            {0x200024: context},
            ["PC.VALUE-NID-TYPE"],
            also=["PC.VALUE-SUBNODE-SMALL", "LTP.SUBNODE-UNUSED"],
        )

    def test_sub_node_small(self):
        for size in (1, 100, 2047):
            context = write_pc([(0x1000, 0x0102, bytes(size))], in_heap=False)
            self.expect({0x21: context}, ["PC.VALUE-SUBNODE-SMALL"], tolerance=True)
        # A value that is a column of a table is in a subnode from 2048
        # bytes on, which the row shares
        for size in (2048, ALLOCATION_MAX):
            self.assertClean(
                build({0x21: write_pc([(0x1000, 0x0102, bytes(size))], in_heap=False)})
            )
        self.assertClean(
            build({0x21: write_pc([(0x1000, 0x0102, bytes(ALLOCATION_MAX + 1))])})
        )
        # A subnode without data
        context = write_pc([(0x1000, 0x0102, b"")])
        context.sub_nodes.append((0x5F, b""))
        self.set_value(context, 0x1000, 0x5F)
        self.expect({0x21: context}, ["PC.VALUE-SUBNODE-SMALL"], tolerance=True)

    def test_sub_node_unused(self):
        context = property_context()
        context.sub_nodes.append((context.new_nid(), bytes(5000)))
        self.expect({0x21: context}, ["LTP.SUBNODE-UNUSED"])
        # The value went, the subnode stayed
        context = property_context()
        self.set_value(context, 0x1009, 0)
        self.expect({0x21: context}, ["LTP.SUBNODE-UNUSED"])
        # Below a subnode
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        attachment.sub_nodes.append((0x5F, bytes(10)))
        report = self.expect({0x200024: context}, ["LTP.SUBNODE-UNUSED"])
        self.assertEqual(report.violations, 1)

    def test_storage(self):
        # A value of a fixed size in a subnode
        for identifier in (0x6605, 0x6606, 0x660A):
            context = property_context()
            self.set_value(context, identifier, context.values[0x1000])
            self.expect({0x21: context}, ["PC.VALUE-STORAGE"], also=["PC.VALUE-SHARED"])
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        self.set_value(attachment, 0x3701, 0x8044)
        self.expect({0x200024: context}, ["PC.VALUE-STORAGE"])

    def test_missing(self):
        for identifier in (0x6605, 0x6606, 0x6607, 0x6608, 0x6609, 0x660A):
            context = property_context()
            self.set_value(context, identifier, 0)
            self.expect({0x21: context}, ["PC.VALUE-MISSING"])
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        self.set_value(attachment, 0x3701, 0)
        self.expect({0x200024: context}, ["PC.VALUE-MISSING"])

    def test_size(self):
        for ptype, size in (
            (0x0040, 4),
            (0x0014, 9),
            (0x0005, 7),
            (0x0006, 16),
            (0x0007, 1),
            (0x0048, 8),
            (0x0048, 17),
            (0x000D, 4),
            (0x000D, 12),
            (0x001F, 1),
            (0x001F, 31),
            (0x1002, 3),
            (0x1003, 6),
            (0x1004, 7),
            (0x1005, 12),
            (0x1006, 4),
            (0x1007, 9),
            (0x1014, 20),
            (0x1040, 15),
            (0x1048, 24),
        ):
            context = write_pc([(0x3001, ptype, bytes(size))])
            self.expect({0x21: context}, ["PC.VALUE-SIZE"])
        # In a subnode
        for ptype, size in ((0x001F, 4001), (0x1003, 4002), (0x1048, 4008)):
            context = write_pc([(0x3001, ptype, bytes(size))])
            self.expect({0x21: context}, ["PC.VALUE-SIZE"])
        for ptype, size in (
            (0x001F, 4002),
            (0x1003, 4004),
            (0x1048, 4000),
            (0x001E, 4001),
            (0x0102, 4001),
        ):
            self.assertClean(build({0x21: write_pc([(0x3001, ptype, bytes(size))])}))

    def test_multi_value(self):
        value = multi([b"ab", b"cd"])
        for ptype, data in (
            (0x1102, value[0:3]),
            (0x1102, struct.pack("<I", 3) + value[4:]),
            (0x1102, struct.pack("<I", 1) + value[4:]),
            (0x101E, value[0:4] + struct.pack("<II", 14, 12) + b"abcd"),
            (0x101F, multi([b"abc", b"d"])),
            (0x1102, struct.pack("<I", 5000) + bytes(4000)),
            (0x101F, multi([bytes(2000), bytes(1999), bytes(1)])),
        ):
            context = write_pc([(0x3001, ptype, data)])
            self.expect({0x21: context}, ["PC.VALUE-MULTI"])

    def test_object(self):
        self.assertClean(build({0x200024: message()}))
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        value = attachment.heap.get(attachment.values[0x3701])
        struct.pack_into("<I", value, 0, 0x8064)
        self.expect({0x200024: context}, ["PC.VALUE-OBJECT"])
        # An object can be in a subnode of any type
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        attachment.sub_nodes = [(0x5F, pattern(100, 1))]
        value = attachment.heap.get(attachment.values[0x3701])
        struct.pack_into("<I", value, 0, 0x5F)
        self.assertClean(build({0x200024: context}))

    def test_empty(self):
        context = property_context()
        context.heap.pages[0].append(bytearray())
        self.set_value(context, 0x3002, len(context.heap.pages[0]) << 5)
        self.expect(
            {0x21: context},
            ["PC.VALUE-EMPTY"],
            also=["HN.ALLOC-EMPTY", "HN.FREE-MISMATCH"],
            tolerance=True,
        )

    def test_shared(self):
        context = property_context()
        self.set_value(context, 0x3002, context.values[0x3001])
        self.expect({0x21: context}, ["PC.VALUE-SHARED"])
        context = property_context()
        self.set_value(context, 0x3002, context.values[0x1000])
        self.expect({0x21: context}, ["PC.VALUE-SHARED"])
        # With the record array of the BTH
        context = property_context()
        self.set_value(context, 0x3002, context.arrays[0])
        self.expect({0x21: context}, ["PC.VALUE-SHARED"])

    def test_embedded_message(self):
        # Faults are found at any depth and named with their path
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        embedded = dict(attachment.sub_nodes)[0x8044]
        self.set_value(embedded, 0x001A, 0x8000)
        image = build({0x200024: context})
        self.expect(image, ["PC.VALUE-HID"])
        _, output = self.check(image)
        self.assertIn(
            "E PC.VALUE-HID node 0x200024/0x8025/0x8044: property 0x001a001f: ",
            output,
        )
        context = message()
        attachment = dict(context.sub_nodes)[0x8025]
        embedded = dict(attachment.sub_nodes)[0x8044]
        table = dict(embedded.sub_nodes)[0x692]
        table.write_info(index=0x20)
        image = build({0x200024: context})
        _, output = self.check(image)
        self.assertIn("E TC.INDEX node 0x200024/0x8025/0x8044/0x692: ", output)


class TableContextTest(LtpCase):
    """Plants faults into table contexts."""

    def row(self, context, number):
        """Returns ( matrix, offset ) of a row of a row matrix in the
        heap."""
        return context.heap.get(context.rows), number * context.ends[3]

    def set_bit(self, context, number, tag, value):
        matrix, offset = self.row(context, number)
        bit = context.column(tag)[3]
        place = offset + context.ends[2] + bit // 8
        if value:
            matrix[place] |= 0x80 >> (bit % 8)
        else:
            matrix[place] &= ~(0x80 >> (bit % 8)) & 0xFF

    def set_cell(self, context, number, tag, data):
        matrix, offset = self.row(context, number)
        offset += context.column(tag)[1]
        matrix[offset : offset + len(data)] = data

    def index_record(self, context, row_id):
        for hid in context.arrays:
            array = context.heap.get(hid)
            for offset in range(0, len(array), 8):
                if struct.unpack_from("<I", array, offset)[0] == row_id:
                    return array, offset
        raise KeyError(row_id)

    def test_clean(self):
        for count in (0, 1, 3, 60, 61, 448, 2000):
            self.assertClean(build({0x12D: table_context(count)}))
        self.assertClean(build({0x12D: table_context(5, capacity=2)}))
        self.assertClean(build({0x12D: table_context(5, rows_in_heap=False)}))

    def test_info_size(self):
        context = table_context()
        context.heap.user_root = context.row_index
        self.expect({0x12D: context}, ["TC.INFO-SIZE"])
        context = table_context()
        context.heap.get(context.info).extend(bytes(8))
        self.expect({0x12D: context}, ["TC.INFO-SIZE"])
        context = table_context()
        del context.heap.get(context.info)[-8:]
        self.expect({0x12D: context}, ["TC.INFO-SIZE"])
        context = table_context()
        context.heap.get(context.info)[1] += 1
        self.expect({0x12D: context}, ["TC.INFO-SIZE"])

    def test_type(self):
        context = table_context()
        context.heap.get(context.info)[0] = 0xBC
        self.expect({0x12D: context}, ["TC.TYPE"])
        # hidUserRoot names the row matrix
        context = table_context(1)
        context.heap.user_root = context.rows
        self.expect({0x12D: context}, ["TC.TYPE"])

    def test_row_groups(self):
        # rgib of a table with the groups 8..40, 40..42, 42..44 and a
        # cell existence block of 2 bytes
        self.assertEqual(table_context().ends, (40, 42, 44, 46))
        for ends, code in (
            ((44, 42, 44, 46), "TC.ROW-GROUPS"),
            ((40, 46, 44, 46), "TC.ROW-GROUPS"),
            ((40, 42, 48, 46), "TC.ROW-GROUPS"),
            ((38, 42, 44, 46), "TC.ROW-GROUPS"),
            ((40, 43, 44, 46), "TC.ROW-GROUPS"),
            ((40, 42, 44, 40), "TC.ROW-GROUPS"),
            ((36, 42, 44, 46), "TC.COLUMN-GROUP"),
            ((40, 44, 44, 46), "TC.COLUMN-GROUP"),
            ((40, 40, 44, 46), "TC.COLUMN-GROUP"),
            ((40, 42, 43, 46), "TC.CEB-SIZE"),
            ((40, 42, 46, 46), "TC.CEB-SIZE"),
        ):
            context = table_context()
            context.write_info(ends=ends)
            self.expect({0x12D: context}, [code])

    def test_cell_existence_block_size(self):
        for delta in (1, -1):
            context = table_context()
            ends = list(context.ends)
            ends[3] += delta
            context.write_info(ends=ends)
            self.expect({0x12D: context}, ["TC.CEB-SIZE"])
        # 16 columns need 2 bytes, 17 need 3
        tags = tuple(0x66000003 + (index << 16) for index in range(15))
        for count in (14, 15):
            context = write_tc(tags[0:count], [(1, 1, {tags[0]: 5})])
            self.assertEqual(context.ends[3] - context.ends[2], 2 + (count == 15))
            self.assertClean(build({0x12D: context}))

    def test_index(self):
        context = table_context()
        context.write_info(index=0x20)
        self.expect({0x12D: context}, ["TC.INDEX"], tolerance=True)

    def test_column_order(self):
        context = table_context()
        columns = list(context.columns)
        columns[2], columns[3] = columns[3], columns[2]
        context.write_info(columns=columns)
        self.expect({0x12D: context}, ["TC.COLUMN-ORDER"])
        context = table_context()
        columns = list(context.columns)
        columns.append(columns.pop(0))
        context.write_info(columns=columns)
        self.expect({0x12D: context}, ["TC.COLUMN-ORDER"])
        # A property twice
        context = table_context()
        context.column(0x0E1B000B)[0] = 0x0E17000B
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-ORDER"])

    def test_column_bit(self):
        context = table_context()
        context.column(0x0E080003)[3] = context.column(0x3001001F)[3]
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-BIT"])
        context = table_context()
        context.column(0x0E080003)[3] = len(context.columns)
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-BIT"])
        context = table_context()
        context.column(0x0E080003)[3] = 1
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-BIT"])

    def test_column_size(self):
        for tag, size in (
            (0x0E080003, 8),
            (0x0E080003, 2),
            (0x0E1B000B, 4),
            (0x00390040, 4),
            (0x67AA0002, 4),
            (0x66700048, 8),
            (0x66700048, 16),
            (0x3001001F, 8),
            (0x3001001F, 0),
            (0x30130102, 3),
        ):
            context = table_context()
            context.column(tag)[2] = size
            context.write_info()
            self.expect({0x12D: context}, ["TC.COLUMN-SIZE"])

    def test_column_type(self):
        context = write_tc(
            (0x30010001, 0x0E080003), [(1, 1, {0x30010001: 5, 0x0E080003: 6})]
        )
        self.expect({0x12D: context}, ["TC.COLUMN-TYPE"])

    def test_column_type_rejected(self):
        # Types that SCANPST does not take for the type of a column:
        # "TCINFO ... invalid type for tag", for 0x0004 "cell failed
        # addref"
        for ptype, value in (
            (0x0004, 0x3F800000),
            (0x000A, 0x8004010F),
            (0x00FB, pattern(21, 1)),
            (0x00FD, b"\x00"),
            (0x00FE, b"\x00\x00"),
        ):
            tag = 0x66030000 | ptype
            context = write_tc((tag, 0x0E080003), [(1, 1, {tag: value, 0x0E080003: 6})])
            self.expect({0x12D: context}, ["TC.COLUMN-TYPE-REJECTED"], tolerance=True)

    def test_column_group(self):
        context = table_context()
        end_4b, end_2b, end_1b, _ = context.ends
        for tag, offset in (
            (0x0E080003, end_4b),
            (0x0E080003, end_1b),
            (0x0E080003, 0xFFF0),
            (0x00390040, end_4b - 4),
            (0x67AA0002, end_4b - 2),
            (0x67AA0002, end_2b),
            (0x0E1B000B, end_1b),
            (0x0E1B000B, end_4b),
            (0x0E1B000B, 9),
            (0x0E080003, 10),
            (0x3001001F, 9),
        ):
            context = table_context()
            context.column(tag)[1] = offset
            context.write_info()
            self.expect({0x12D: context}, ["TC.COLUMN-GROUP"])

    def test_column_overlap(self):
        context = table_context()
        context.column(0x0E080003)[1] = context.column(0x3001001F)[1]
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-OVERLAP"])
        context = table_context()
        context.column(0x0E080003)[1] = context.column(0x00390040)[1] + 4
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-OVERLAP"])
        for offset in (0, 4):
            context = table_context()
            context.column(0x0E080003)[1] = offset
            context.write_info()
            self.expect({0x12D: context}, ["TC.COLUMN-OVERLAP"])
        context = table_context()
        context.column(0x0E1B000B)[1] = context.column(0x0E17000B)[1]
        context.write_info()
        self.expect({0x12D: context}, ["TC.COLUMN-OVERLAP"])

    def test_row_id_column(self):
        for position, value in ((1, 4), (2, 2), (3, 2)):
            context = table_context()
            context.column(TAG_ROW_ID)[position] = value
            context.write_info()
            self.expect(
                {0x12D: context},
                ["TC.ROW-ID-COLUMN"],
                also=[
                    "TC.COLUMN-OVERLAP",
                    "TC.COLUMN-SIZE",
                    "TC.COLUMN-BIT",
                    "TC.COLUMN-GROUP",
                ],
            )
        context = table_context()
        context.column(TAG_ROW_ID)[0] = 0x67F20014
        context.write_info()
        self.expect({0x12D: context}, ["TC.ROW-ID-COLUMN"], also=["TC.COLUMN-SIZE"])
        # Without the column
        context = table_context()
        columns = [column for column in context.columns if column[0] != TAG_ROW_ID]
        context.heap.get(context.info)[:] = bytes(22 + 8 * len(columns))
        context.write_info(columns=columns)
        self.expect({0x12D: context}, ["TC.ROW-ID-COLUMN"], also=["TC.COLUMN-BIT"])

    def test_row_version_column(self):
        for position, value in ((1, 0), (2, 2), (3, 0)):
            context = table_context()
            context.column(TAG_ROW_VERSION)[position] = value
            context.write_info()
            self.expect(
                {0x12D: context},
                ["TC.ROW-VERSION-COLUMN"],
                also=[
                    "TC.COLUMN-OVERLAP",
                    "TC.COLUMN-SIZE",
                    "TC.COLUMN-BIT",
                    "TC.COLUMN-GROUP",
                ],
            )
        context = table_context()
        context.column(TAG_ROW_VERSION)[0] = 0x67F40003
        context.write_info()
        self.expect({0x12D: context}, ["TC.ROW-VERSION-COLUMN"])

    def test_row_index_shape(self):
        for key_size, entry_size in ((4, 2), (2, 4), (4, 8), (8, 4)):
            context = table_context(0)
            write_bth(context.heap, context.row_index, key_size, entry_size, [])
            self.expect({0x12D: context}, ["TC.ROW-INDEX-SHAPE"])

    def test_row_index_entry(self):
        # dwRowIndex of a RowIndex record
        context = table_context()
        array, offset = self.index_record(context, 0x8022)
        struct.pack_into("<I", array, offset + 4, 3)
        self.expect({0x12D: context}, ["TC.ROW-INDEX-RANGE"])
        context = table_context()
        array, offset = self.index_record(context, 0x8022)
        struct.pack_into("<I", array, offset + 4, 1)
        self.expect({0x12D: context}, ["TC.ROW-INDEX-DUPLICATE"])
        context = large_table()
        array, offset = self.index_record(context, 0x8022 + 0x20 * 700)
        struct.pack_into("<I", array, offset + 4, 1200)
        self.expect({0x802E: context}, ["TC.ROW-INDEX-RANGE"])
        context = large_table()
        array, offset = self.index_record(context, 0x8022 + 0x20 * 700)
        struct.pack_into("<I", array, offset + 4, 0)
        self.expect({0x802E: context}, ["TC.ROW-INDEX-DUPLICATE"])
        # Two records with each other's row
        context = table_context()
        array, offset = self.index_record(context, 0x8022)
        other, other_offset = self.index_record(context, 0x8042)
        array[offset + 4 : offset + 8], other[other_offset + 4 : other_offset + 8] = (
            other[other_offset + 4 : other_offset + 8],
            array[offset + 4 : offset + 8],
        )
        self.expect({0x12D: context}, ["TC.ROW-ID"])

    def test_row_id(self):
        context = table_context()
        matrix, offset = self.row(context, 1)
        struct.pack_into("<I", matrix, offset, 0x8102)
        self.expect({0x12D: context}, ["TC.ROW-ID"])
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        block = bytearray(blocks[3])
        struct.pack_into("<I", block, 5 * context.ends[3], 0x8102)
        blocks[3] = bytes(block)
        self.expect({0x802E: context}, ["TC.ROW-ID"])

    def test_rows_missing(self):
        context = table_context()
        context.write_info(rows_hnid=0)
        self.expect({0x12D: context}, ["TC.ROWS-MISSING"])

    def test_rows_empty(self):
        context = table_context(0)
        context.write_info(rows_hnid=context.heap.allocate(bytes(context.ends[3])))
        self.expect({0x12D: context}, ["TC.ROWS-EMPTY"], also=["TC.MATRIX-SIZE"])
        context = table_context(0)
        context.sub_nodes.append((0x3F, bytes(context.ends[3])))
        context.write_info(rows_hnid=0x3F)
        self.expect({0x12D: context}, ["TC.ROWS-EMPTY"], also=["TC.MATRIX-SIZE"])

    def test_matrix_identifier(self):
        for value in (0x10020, 0x8000, 0x10000):
            context = table_context()
            context.write_info(rows_hnid=value)
            self.expect({0x12D: context}, ["TC.MATRIX-HID"])
        context = table_context()
        context.write_info(rows_hnid=context.info)
        self.expect({0x12D: context}, ["TC.MATRIX-HID"])
        context = table_context()
        context.write_info(rows_hnid=0x3F)
        self.expect({0x12D: context}, ["TC.MATRIX-NID"])
        context = large_table()
        context.write_info(rows_hnid=0x7FF)
        self.expect({0x802E: context}, ["TC.MATRIX-NID"])

    def test_matrix_identifier_value(self):
        for nid in (0x5F, 0x8041, 0x692):
            context = table_context(100, matrix_nid=nid)
            context.next_nid = 0x7F
            self.expect({0x12D: context}, ["TC.MATRIX-NID-VALUE"], tolerance=True)

    def test_matrix_size(self):
        # In the heap: half a row, a row too few, a row too many
        for delta in (1, -1):
            context = table_context()
            matrix = context.heap.get(context.rows)
            if delta > 0:
                matrix.append(0)
            else:
                del matrix[-1]
            self.expect({0x12D: context}, ["TC.MATRIX-SIZE"])
        context = table_context()
        del context.heap.get(context.rows)[-context.ends[3] :]
        self.expect({0x12D: context}, ["TC.MATRIX-SIZE"], also=["HN.ALLOC-UNUSED"])
        context = table_context()
        context.heap.get(context.rows).extend(
            context.heap.get(context.rows)[0 : context.ends[3]]
        )
        self.expect({0x12D: context}, ["TC.MATRIX-SIZE"])
        # In a subnode: a block too few, a row too many
        context = large_table()
        del dict(context.sub_nodes)[0x3F][-1]
        self.expect({0x802E: context}, ["TC.MATRIX-SIZE"])
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        blocks[-1] += blocks[-1][0 : context.ends[3]]
        self.expect({0x802E: context}, ["TC.MATRIX-SIZE"])
        # A subnode without data
        context = table_context()
        context.sub_nodes.append((0x3F, b""))
        context.write_info(rows_hnid=0x3F)
        self.expect({0x12D: context}, ["TC.MATRIX-SIZE"], also=["HN.ALLOC-UNUSED"])

    def test_matrix_block_size(self):
        # The blocks hold whole rows only: no block but the last one has
        # the full size
        context = write_tc(TABLE_TAGS, table_rows(1200, 700), pad_blocks=False)
        size = len(dict(context.sub_nodes)[0x3F][0])
        self.assertLess(size, PAGE_MAX)
        self.assertEqual(size % context.ends[3], 0)
        self.expect(
            {0x802E: context}, ["TC.MATRIX-BLOCK-SIZE"], lower=["K.XBLOCK-FILL"]
        )
        # One block in the middle is a row short
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        blocks[2] = blocks[2][0 : -context.ends[3]]
        self.expect(
            {0x802E: context},
            ["TC.MATRIX-BLOCK-SIZE"],
            also=["TC.MATRIX-SIZE", "TC.ROW-ID"],
            lower=["K.XBLOCK-FILL"],
        )
        # The last block ends within a row, or holds more than fits
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        blocks[-1] = blocks[-1][0:-1]
        self.expect(
            {0x802E: context}, ["TC.MATRIX-BLOCK-SIZE"], also=["TC.MATRIX-SIZE"]
        )
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        blocks[-1] += bytes(1)
        self.expect({0x802E: context}, ["TC.MATRIX-BLOCK-SIZE"])
        # A last block that is full: with the rows only, or of the full
        # size like the blocks before it
        context = table_context(354, rows_in_heap=False)
        blocks = dict(context.sub_nodes)[0x3F]
        self.assertEqual([len(block) for block in blocks], [PAGE_MAX, 8142])
        self.assertClean(build({0x802E: context}))
        blocks[1] += bytes(PAGE_MAX - 8142)
        self.assertClean(build({0x802E: context}))
        blocks[1] = blocks[1][0:-1] + b"\x01"
        self.expect({0x802E: context}, ["TC.MATRIX-DEAD-SPACE"], tolerance=True)

    def test_matrix_dead_space(self):
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        self.assertGreater(PAGE_MAX % context.ends[3], 0)
        blocks[1] = blocks[1][0:-1] + b"\x01"
        self.expect({0x802E: context}, ["TC.MATRIX-DEAD-SPACE"], tolerance=True)

    def test_row_bits(self):
        # The bits of PidTagLtpRowId and PidTagLtpRowVer
        for tag in (TAG_ROW_ID, TAG_ROW_VERSION):
            context = table_context()
            self.set_bit(context, 2, tag, False)
            self.expect({0x12D: context}, ["TC.ROW-CEB"])

    def test_cell_existence_bit(self):
        # The bit of a cell with a value is cleared
        for tag in (
            0x0E080003,
            0x00390040,
            0x67AA0002,
            0x0E1B000B,
            0x3001001F,
            0x66700048,
        ):
            context = table_context()
            self.set_bit(context, 0, tag, False)
            self.expect({0x12D: context}, ["TC.CELL-ABSENT"])
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        block = bytearray(blocks[4])
        block[7 * context.ends[3] + context.ends[2]] &= 0xDF
        blocks[4] = bytes(block)
        self.expect({0x802E: context}, ["TC.CELL-ABSENT"])

    def test_cell_existence_bit_set(self):
        # The bit of a cell without a value is set: legal for a variable
        # size type, which then has no bytes, and for the types whose
        # value is the cell
        for tag in (0x0E1B000B, 0x68051003):
            context = table_context()
            self.set_bit(context, 1, tag, True)
            self.assertClean(build({0x12D: context}))
        # A multi-valued type with variable size items has ulCount at
        # least: SCANPST "cell failed HNID validation (hnid=0)"
        context = table_context()
        self.set_bit(context, 1, 0x6806101F, True)
        self.expect({0x12D: context}, ["TC.CELL-MULTI-EMPTY"], tolerance=True)
        context = table_context()
        self.set_bit(context, 1, 0x66700048, True)
        self.expect({0x12D: context}, ["TC.CELL-MISSING"])

    def test_cell_existence_block_unused(self):
        context = table_context()
        matrix, offset = self.row(context, 1)
        self.assertEqual(len(context.columns), 12)
        matrix[offset + context.ends[3] - 1] |= 0x08
        self.expect({0x12D: context}, ["TC.CEB-UNUSED"], tolerance=True)
        context = table_context()
        matrix, offset = self.row(context, 2)
        matrix[offset + context.ends[3] - 1] |= 0x01
        self.expect({0x12D: context}, ["TC.CEB-UNUSED"], tolerance=True)

    def test_cell_inline(self):
        context = table_context()
        self.set_cell(context, 0, 0x0E1B000B, b"\x02")
        self.expect({0x12D: context}, ["TC.CELL-INLINE"])

    def test_cell_heap_identifier(self):
        for tag in (0x3001001F, 0x66700048, 0x68051003):
            for value in (0x10020, 0x8000, 0x10000):
                context = table_context()
                self.set_cell(context, 0, tag, struct.pack("<I", value))
                self.expect({0x12D: context}, ["TC.CELL-HID"], also=["HN.ALLOC-UNUSED"])

    def test_cell_sub_node(self):
        context = table_context()
        self.set_cell(context, 0, 0x3001001F, struct.pack("<I", 0x5F))
        self.expect({0x12D: context}, ["TC.CELL-NID"])
        context = table_context()
        context.sub_nodes.append((0x8041, bytes(4000)))
        self.set_cell(context, 0, 0x3001001F, struct.pack("<I", 0x8041))
        self.expect({0x12D: context}, ["TC.CELL-NID-TYPE"], also=["HN.ALLOC-UNUSED"])
        context = table_context()
        context.sub_nodes.append((0x5F, bytes(4000)))
        self.set_cell(context, 0, 0x66700048, struct.pack("<I", 0x5F))
        self.expect({0x12D: context}, ["TC.CELL-STORAGE"])
        # The row matrix as the value of a cell
        context = large_table()
        blocks = dict(context.sub_nodes)[0x3F]
        block = bytearray(blocks[0])
        struct.pack_into("<I", block, context.column(0x3001001F)[1], 0x3F)
        blocks[0] = bytes(block)
        self.expect({0x802E: context}, ["TC.CELL-SHARED"], also=["TC.CELL-SIZE"])

    def test_cell_sub_node_small(self):
        rows = table_rows(3)
        context = write_tc(TABLE_TAGS, rows, in_heap=False)
        self.expect(
            {0x12D: context},
            ["TC.CELL-SUBNODE-SMALL"],
            also=["TC.CELL-STORAGE"],
            tolerance=True,
        )

    def test_cell_sub_node_unused(self):
        context = large_table()
        context.sub_nodes.append((context.new_nid(), bytes(10)))
        self.expect({0x802E: context}, ["LTP.SUBNODE-UNUSED"])

    def test_cell_size(self):
        for tag, size in ((0x66700048, 15), (0x3001001F, 5), (0x68051003, 6)):
            rows = table_rows(3)
            rows[0][2][tag] = bytes(size)
            self.expect({0x12D: write_tc(TABLE_TAGS, rows)}, ["TC.CELL-SIZE"])

    def test_cell_multi_value(self):
        rows = table_rows(3)
        rows[0][2][0x6806101F] = multi([b"abc"])
        self.expect({0x12D: write_tc(TABLE_TAGS, rows)}, ["TC.CELL-MULTI"])

    def test_cell_object(self):
        tags = (0x3701000D,)
        context = write_tc(
            tags, [(1, 1, {0x3701000D: struct.pack("<II", 0x8044, 100)})]
        )
        self.expect({0x12D: context}, ["TC.CELL-OBJECT"])
        context.sub_nodes.append((0x8044, write_pc([])))
        self.assertClean(build({0x12D: context}))

    def test_cell_empty(self):
        context = table_context()
        context.heap.pages[0].append(bytearray())
        self.set_cell(
            context, 1, 0x68051003, struct.pack("<I", len(context.heap.pages[0]) << 5)
        )
        self.set_bit(context, 1, 0x68051003, True)
        self.expect(
            {0x12D: context},
            ["TC.CELL-EMPTY"],
            also=["HN.ALLOC-EMPTY", "HN.FREE-MISMATCH"],
            tolerance=True,
        )

    def test_cell_shared(self):
        context = table_context()
        self.set_cell(
            context, 1, 0x3001001F, struct.pack("<I", context.values[(0, 0x3001001F)])
        )
        self.expect({0x12D: context}, ["TC.CELL-SHARED"], also=["HN.ALLOC-UNUSED"])

    def test_row_version(self):
        nodes = {0x12D: table_context()}
        self.assertClean(build(nodes, unique=4))
        nodes = {0x12D: table_context()}
        self.expect(nodes, ["TC.ROW-VERSION"], tolerance=True, unique=3)
        nodes = {0x12D: table_context(), 0x802E: table_context(200)}
        report = self.expect(nodes, ["TC.ROW-VERSION"], tolerance=True, unique=100)
        self.assertEqual(report.violations, 1)

    def test_row_count(self):
        # The Inbox Repair Tool of Outlook counts the rows of a table in
        # 16 bits: "Row matrix (nidTC=..., hnidRM=...) bad row count
        # (cRow=65536, cRowBTH=0)"
        rows = [(0x200004 + 0x20 * index, 1, {}) for index in range(65536)]
        self.assertClean(
            build({0x802E: write_tc((0x0E080003,), rows[:65535])}, unique=4)
        )
        report = self.expect(
            {0x802E: write_tc((0x0E080003,), rows)},
            ["TC.ROW-COUNT"],
            tolerance=True,
            unique=4,
        )
        self.assertEqual(report.violations, 1)


class CommandLineTest(LtpCase):
    """Tests pstcheck.py with the LTP level."""

    def run_tool(self, *arguments):
        """Runs the tool. Returns ( exit status, output )."""
        script = os.path.join(os.path.dirname(os.path.abspath(__file__)), "pstcheck.py")
        process = subprocess.Popen(
            [sys.executable, script] + list(arguments),
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            universal_newlines=True,
        )
        output, _ = process.communicate()
        return process.returncode, output

    def test_levels(self):
        status, output = self.run_tool("--list-levels")
        self.assertEqual(status, 0)
        self.assertEqual(output.split()[0:2], ["ndb", "ltp"])
        self.assertIn("ltp", pstcheck.available_levels())

    def test_clean(self):
        path = self.write(build({0x21: property_context(), 0x12D: table_context()}))
        status, output = self.run_tool("--level", "ltp", path)
        self.assertEqual(status, 0, output)
        self.assertEqual(output, "%s: level ltp: 0 violations, 0 warnings\n" % path)
        status, output = self.run_tool("-l", "ltp", "--measure", path)
        self.assertEqual(status, 0, output)
        self.assertIn(
            "M ltp-counts: property contexts 1 table contexts 1 "
            "rows 3 heap pages 2 largest heap 1 pages",
            output,
        )

    def test_violations(self):
        context = property_context()
        context.patch(0, 8, b"\x01")
        context.heap.allocate(b"lost")
        table = table_context()
        table.write_info(row_index=0)
        path = self.write(build({0x21: context, 0x12D: table}))
        # The level below does not see them
        status, output = self.run_tool("-q", path)
        self.assertEqual((status, output), (0, ""))
        status, output = self.run_tool("--level", "ltp", path)
        self.assertEqual(status, 3, output)
        lines = output.splitlines()
        self.assertEqual(len(lines), 4, output)
        self.assertTrue(lines[0].startswith("E HN.FILL-LEVEL node 0x21: page 0: "))
        self.assertTrue(lines[1].startswith("E HN.ALLOC-UNUSED node 0x21: "))
        self.assertTrue(lines[2].startswith("E BTH.HEADER node 0x12d: RowIndex: "))
        self.assertTrue(lines[3].endswith("3 violations, 0 warnings"))
        status, output = self.run_tool("--level", "ltp", "--tolerant", path)
        self.assertEqual(status, 1, output)
        self.assertIn("W HN.FILL-LEVEL node 0x21: ", output)
        self.assertIn("1 violations, 2 warnings", output)
        status, output = self.run_tool(
            "--level", "ltp", "--allow", "HN.FILL-LEVEL", "-q", path
        )
        self.assertEqual(status, 2, output)

    def test_lower_level_fault(self):
        # A file that cannot be read at the NDB level is not checked
        # further
        image = bytearray(build({0x21: property_context()}))
        image[0:4] = b"!BDM"
        status, output = self.run_tool("--level", "ltp", self.write(image))
        self.assertEqual(status, 1, output)
        self.assertIn("E H.MAGIC", output)

    def test_tolerances(self):
        status, output = self.run_tool("--list-tolerances")
        self.assertEqual(status, 0)
        listed = set(
            line.split()[1].rstrip(":")
            for line in output.splitlines()
            if line.startswith("ltp ")
        )
        self.assertEqual(listed, set(ltp.TOLERANCES))
        path = self.write(build({0x21: property_context()}))
        for code in ltp.TOLERANCES:
            status, output = self.run_tool(
                "--level", "ltp", "--allow", code, "-q", path
            )
            self.assertEqual((status, output), (0, ""))
        status, output = self.run_tool(
            "--level", "ltp", "--allow", "PC.VALUE-HID", "-q", path
        )
        self.assertEqual(status, 125, output)

    def test_codes(self):
        # Every tolerance is reported as one and nothing else is, and
        # every code of the level is planted by a test of this file
        directory = os.path.dirname(os.path.abspath(__file__))
        with open(os.path.join(directory, "ltp.py")) as stream:
            source = stream.read()
        pattern_code = r'"((?:HN|BTH|PC|TC|LTP)\.[A-Z0-9-]+)"'
        warnings = set(re.findall(r"warn\(\s*" + pattern_code, source))
        errors = set(re.findall(r"error\(\s*" + pattern_code, source))
        errors.update(re.findall(pattern_code + r"\)?,\s*\n?\s*\"Pid", source))
        errors.update(re.findall(r", " + pattern_code + r", record\)", source))
        for prefix in ("PC.VALUE", "TC.CELL"):
            self.assertIn('"%s"' % prefix, source)
            warnings.update(
                prefix + suffix
                for suffix in re.findall(r'warn\(\s*prefix \+ "([A-Z-]+)"', source)
            )
            errors.update(
                prefix + suffix
                for suffix in re.findall(r'error\(\s*prefix \+ "([A-Z-]+)"', source)
            )
        self.assertEqual(warnings, set(ltp.TOLERANCES))
        self.assertEqual(warnings & errors, set())
        self.assertGreater(len(errors), 50)
        with open(os.path.abspath(__file__)) as stream:
            tests = stream.read()
        for code in sorted(warnings | errors):
            if code in (
                "LTP.DATA",
                "PC.VALUE-INLINE",
                "TC.CELL-INLINE",
                "PC.VALUE-STORAGE",
                "TC.CELL-STORAGE",
            ):
                # LTP.DATA needs a fault of the NDB level; the others are
                # the half of a pair that the other context cannot have
                continue
            self.assertIn('"%s"' % code, tests, code)

    def test_unreadable_data(self):
        # What the NDB level reports about a node is not repeated in a
        # way that hides it; the LTP level names the node
        context = property_context()
        builder = Builder(ndb.CRYPT_NONE)
        data_bid, sub_bid = add_context(builder, context)
        builder.nodes[0x21] = (data_bid + 0x400, builder._refer(sub_bid), 0)
        image = builder.finish()
        path = self.write(image)
        status, output = self.run_tool("--level", "ltp", path)
        self.assertGreater(status, 0, output)
        self.assertIn("E LTP.DATA node 0x21: ", output)
        self.assertNotIn("Traceback", output)
        self.assertNotIn("internal error", output)


class RobustnessTest(LtpCase):
    """Checks damaged files: whatever the bytes of a heap are, the check
    ends with a report."""

    def test_random_faults(self):
        image = build(
            {
                0x21: property_context(),
                0x61: write_pc(
                    [
                        (0x1000 + index, 0x0102, pattern(40, index))
                        for index in range(500)
                    ]
                ),
                0x12D: table_context(),
                0x802E: table_context(400),
                0x200024: message(),
            }
        )
        end = len(bytes(image).rstrip(b"\x00"))
        path = os.path.join(self.directory, "faults.pst")
        # A generator of its own, so that the faults are the same in
        # every run
        state = 12345
        found = set()
        for _ in range(400):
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
            found.update(report.violation_codes)
        # The faults reach every structure of the level
        for prefix in ("HN.", "BTH.", "PC.", "TC."):
            self.assertTrue([code for code in found if code.startswith(prefix)], found)


class SampleFileTest(LtpCase):
    """Checks files written by Outlook or other products."""

    def test_samples(self):
        names = os.environ.get("PSTCHECK_SAMPLE_FILES", "")
        paths = [name for name in names.split(os.pathsep) if name]
        if not paths:
            self.skipTest("PSTCHECK_SAMPLE_FILES is not set")
        for path in paths:
            report, output = self.check(path, tolerant=True)
            self.assertEqual(report.violations, 0, "%s:\n%s" % (path, output))
            # The tolerances are named, not passed over
            self.assertGreater(report.warnings, 0, path)


if __name__ == "__main__":
    unittest.main()
