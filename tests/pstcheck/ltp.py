# Strict validator for Personal Storage Table (PST) files, LTP layer
#
# Checks the lists, tables and properties layer of a Unicode PST file against
# [MS-PST] section 2.3 and 2.6.2: heaps on nodes, BTrees on heaps, property
# contexts and table contexts, for every node and subnode whose NID type says
# that it holds one. Written from the specification and from files written
# by Outlook; it shares no code with libpff.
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

"""LTP layer checks for pstcheck.

check( ndb_file, report ) walks the node BTree and the subnode trees of an
ndb.NdbFile that passed the NDB level. What a node holds follows from the
type of its NID ([MS-PST] 2.2.2.1):

    property context   folders, search folders, messages, associated
                       messages, attachments, search criteria objects and
                       the nodes 0x21 and 0x61
    table context      hierarchy, contents, associated contents, search
                       contents, attachment, recipient, receive folder and
                       outgoing queue tables
    raw data           search update queues and nodes of type 0x1F
    anything else      checked if its data is a heap that holds a property
                       or table context: if it has the signatures of one
                       or if its page map and its user root have the shape
                       of one, whatever the signatures are

The codes are grouped by structure: HN heap on node, BTH BTree on heap, PC
property context, TC table context, LTP what concerns the node itself.
"""

import array
import collections
import struct

import ndb

# Heap on node, [MS-PST] 2.3.1
HN_SIGNATURE = 0xEC
HN_HEADER_SIZE = 12
HN_PAGE_HEADER_SIZE = 2
HN_BITMAP_HEADER_SIZE = 66
HN_BITMAP_FIRST_PAGE = 8
HN_BITMAP_INTERVAL = 128
HN_MAX_PAGES = 65536
HN_MAX_ALLOCATIONS = 2047
HN_MAX_ALLOCATION_SIZE = 3580
# The smallest value that is kept in a subnode instead of the heap: a
# value of a property that is a column of a table shares its data block
# with the row from this size on, see MESSAGE.ROW-CELL-COPY of the
# messaging level
SUBNODE_MIN_VALUE_SIZE = 2048

CLIENT_TC = 0x7C
CLIENT_BTH = 0xB5
CLIENT_PC = 0xBC
CLIENT_RESERVED = frozenset((0x6C, 0x8C, 0x9C, 0xA5, 0xAC, 0xCC))

# BTree on heap, [MS-PST] 2.3.2
BTH_HEADER_SIZE = 8
BTH_KEY_SIZES = (2, 4, 8, 16)
BTH_MAX_ENTRY_SIZE = 32

# Highest bIdxLevels that is followed. A tree of 8 levels whose index
# arrays hold two records each would have 256 leaf arrays; real trees have
# 596 or 447 records per index array and at most 3 levels
BTH_MAX_LEVELS = 8

# Table context, [MS-PST] 2.3.4
TCINFO_SIZE = 22
TCOLDESC_SIZE = 8
TAG_ROW_ID = 0x67F20003
# The Inbox Repair Tool of Outlook (SCANPST) counts the records of a
# RowIndex in 16 bits
TC_MAX_ROWS = 65535
TAG_ROW_VERSION = 0x67F30003
NID_ROW_MATRIX = 0x3F

NID_TYPE_LTP = 0x1F

# What the type of a NID says about the data of the node, [MS-PST] 2.2.2.1
# and 2.4. Type 0x07 is the search criteria object, a property context in
# every file of Outlook
_PC_NID_TYPES = frozenset((0x02, 0x03, 0x04, 0x05, 0x07, 0x08))
_TC_NID_TYPES = frozenset((0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12))
_RAW_NID_TYPES = frozenset((0x06, NID_TYPE_LTP))

# Nodes of type 0x01 that are property contexts, [MS-PST] 2.4.1
_PC_NODES = frozenset((0x21, 0x61))

# Property types, [MS-OXCDATA] 2.11.1, with the size of a value
_FIXED_SIZES = {
    0x0002: 2,
    0x0003: 4,
    0x0004: 4,
    0x0005: 8,
    0x0006: 8,
    0x0007: 8,
    0x000A: 4,
    0x000B: 1,
    0x0014: 8,
    0x0040: 8,
    0x0048: 16,
}
_VARIABLE_TYPES = frozenset((0x001E, 0x001F, 0x00FB, 0x00FD, 0x00FE, 0x0102))
_MULTI_FIXED_SIZES = {
    0x1002: 2,
    0x1003: 4,
    0x1004: 4,
    0x1005: 8,
    0x1006: 8,
    0x1007: 8,
    0x1014: 8,
    0x1040: 8,
    0x1048: 16,
}
_MULTI_VARIABLE_TYPES = frozenset((0x101E, 0x101F, 0x1102))
# Types that [MS-OXCDATA] defines and that SCANPST takes for an error: as
# the type of a property ("PC ... invalid HNID (FFFFFFFF)") and as the
# type of a column ("TCINFO ... invalid type for tag"; a column of type
# 0x0004 passes that and its cells are then read as HNIDs: "cell failed
# addref")
_REJECTED_PROPERTY_TYPES = frozenset((0x000A, 0x00FB, 0x00FD, 0x00FE))
_REJECTED_COLUMN_TYPES = frozenset((0x0004, 0x000A, 0x00FB, 0x00FD, 0x00FE))
PTYPE_INTEGER16 = 0x0002
PTYPE_BOOLEAN = 0x000B
PTYPE_OBJECT = 0x000D
PTYPE_STRING = 0x001F
PTYPE_MULTIPLE_STRING = 0x101F

# Number of heap pages kept decoded per heap
_PAGE_CACHE_SIZE = 16

# The named tolerances of this level: what files written by Outlook or by
# other products contain although [MS-PST] rules it out for a new file
TOLERANCES = collections.OrderedDict(
    (
        (
            "HN.CLIENT-RESERVED",
            "the heap has one of the reserved client signatures; Outlook keeps "
            "private structures in such nodes, they are not checked "
            "([MS-PST] 2.3.1.2)",
        ),
        (
            "HN.PAGE-SLACK",
            "bytes follow the HNPAGEMAP of the last page of a heap, or the bytes "
            "that fill the block of another page are not 0; Outlook keeps the "
            "block size and the old content when a page shrinks",
        ),
        (
            "HN.FILL-LEVEL",
            "a fill level differs from the free space of its heap page; Outlook "
            "does not keep them up to date",
        ),
        (
            "HN.FREE-COUNT",
            "cFree of an HNPAGEMAP is not 0; the page holds freed allocations",
        ),
        (
            "HN.FREE-MISMATCH",
            "cFree of an HNPAGEMAP is not the number of allocations of 0 bytes of "
            "the page; SCANPST: \"HN (nid=...) free alloc count doesn't match "
            '(computed=..., expected=...)", and it then takes the heap for '
            "damaged. Other products empty an allocation and leave cFree as it "
            "is",
        ),
        (
            "HN.ALLOC-EMPTY",
            "a heap allocation of 0 bytes; freed allocations keep their place in "
            "the page map",
        ),
        (
            "HN.ALLOC-UNUSED",
            "a heap allocation that nothing refers to; lost space that readers "
            "ignore",
        ),
        ("HN.PADDING", "the pad byte in front of an HNPAGEMAP is not zero"),
        (
            "PC.VALUE-TYPE-REJECTED",
            "a property of type 0x000a (PtypErrorCode), 0x00fb (PtypServerId), "
            "0x00fd (PtypRestriction) or 0x00fe (PtypRuleAction); SCANPST "
            "repairs an object with a property of the first type without a "
            "message, or reports its PidTagAttachSize, and reports the other "
            "types as an invalid HNID; Outlook stores no such property in a PST",
        ),
        (
            "PC.VALUE-MULTI-EMPTY",
            "a multi-valued property with variable size items has HNID 0 "
            "instead of a value with ulCount 0 ([MS-PST] 2.3.3.4.2); SCANPST "
            "reports it as an invalid HNID (0)",
        ),
        (
            "PC.VALUE-EMPTY",
            "a value refers to a heap allocation of 0 bytes instead of having "
            "HNID 0",
        ),
        (
            "PC.VALUE-SUBNODE-SMALL",
            "a value of less than 2048 bytes is in a subnode instead of the "
            "heap; Outlook keeps values of more than about 1020 bytes in "
            "subnodes",
        ),
        (
            "TC.INDEX",
            "hidIndex of the TCINFO is not 0; deprecated field that readers "
            "ignore ([MS-PST] 2.3.4.1)",
        ),
        (
            "TC.MATRIX-NID-VALUE",
            "the row matrix is in a subnode other than 0x3F; any NID is valid, "
            "Outlook uses 0x3F",
        ),
        (
            "TC.MATRIX-DEAD-SPACE",
            "the space behind the last row of a row matrix block is not zero; "
            "readers ignore it ([MS-PST] 2.3.4.4)",
        ),
        (
            "TC.CEB-UNUSED",
            "a bit of the cell existence block that belongs to no column is set; "
            "readers ignore it ([MS-PST] 2.3.4.4.1)",
        ),
        (
            "TC.COLUMN-TYPE-REJECTED",
            "a column of type 0x0004, 0x000a, 0x00fb, 0x00fd or 0x00fe; SCANPST "
            "reports an invalid type for the tag or, for 0x0004, takes the "
            "cells for HNIDs, and then drops the table",
        ),
        (
            "TC.CELL-MULTI-EMPTY",
            "a cell of a multi-valued type with variable size items has HNID 0 "
            "instead of a value with ulCount 0; SCANPST reports that the cell "
            "failed HNID validation",
        ),
        (
            "TC.CELL-EMPTY",
            "a cell refers to a heap allocation of 0 bytes instead of having HNID 0",
        ),
        (
            "TC.CELL-SUBNODE-SMALL",
            "a value of less than 2048 bytes is in a subnode instead of the "
            "heap; Outlook keeps values of more than about 1020 bytes in "
            "subnodes",
        ),
        (
            "TC.ROW-COUNT",
            'a table has more than 65535 rows; SCANPST: "Row matrix (nidTC=..., '
            'hnidRM=...) bad row count (cRow=65536, cRowBTH=0)" (the number of '
            "rows modulo 65536), it then drops the table, adds every message of "
            "the folder back and reports the table it has written itself the "
            "same way. Outlook lists and opens all items of such a folder",
        ),
        ("TC.ROW-VERSION", "a row version is not below dwUnique of the header"),
    )
)

# Fill level n is the first one whose number of free bytes is reached,
# level 15 is a page with less than 8 free bytes, [MS-PST] 2.3.1.2
_FILL_LEVEL_LIMITS = (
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

_HNHDR = struct.Struct("<HBBI4s")
_HNPAGEMAP = struct.Struct("<HH")
_BTHHEADER = struct.Struct("<BBBBI")
_PC_RECORD = struct.Struct("<HI")
_TCINFO = struct.Struct("<BB4HIII")
_TCOLDESC = struct.Struct("<IHBB")
_UINT32 = struct.Struct("<I")
_ROW_HEAD = struct.Struct("<II")
_OBJECT = struct.Struct("<II")


class _Invalid(Exception):
    """Raised when a heap identifier does not name an allocation."""


class _Skip(Exception):
    """Raised when a heap identifier names an allocation of a page that
    could not be read; the page was reported already."""


def fill_level(free):
    """Returns the fill level of a heap page with the given number of free
    bytes, [MS-PST] 2.3.1.2."""
    for level, limit in enumerate(_FILL_LEVEL_LIMITS):
        if free >= limit:
            return level
    return len(_FILL_LEVEL_LIMITS)


def context_shape(data):
    """Tells what the first page of a heap holds, by its structure alone
    and not by bSig and bClientSig: "pc", "tc" or None.

    The HNPAGEMAP must be consistent and hidUserRoot must name an
    allocation of the page that is the BTHHEADER of a property context
    ([MS-PST] 2.3.3.1: keys of 2, records of 6 bytes) or a TCINFO with
    its column descriptions ([MS-PST] 2.3.4.1).
    """
    size = len(data)
    if size < HN_HEADER_SIZE + _HNPAGEMAP.size + 4:
        return None
    position, _, _, user_root, _ = _HNHDR.unpack_from(data, 0)
    if (
        position < HN_HEADER_SIZE
        or position & 1
        or position + _HNPAGEMAP.size + 4 > size
    ):
        return None
    count, _ = _HNPAGEMAP.unpack_from(data, position)
    if (
        count < 1
        or count > HN_MAX_ALLOCATIONS
        or position + _HNPAGEMAP.size + 2 * (count + 1) > size
    ):
        return None
    offsets = struct.unpack_from("<%dH" % (count + 1), data, position + _HNPAGEMAP.size)
    if offsets[0] != HN_HEADER_SIZE or offsets[count] > position:
        return None
    for number in range(count):
        if offsets[number + 1] < offsets[number]:
            return None
    index = user_root >> 5
    if user_root & 0x1F or index < 1 or index > count:
        return None
    root = bytes(data[offsets[index - 1] : offsets[index]])
    if (
        len(root) == BTH_HEADER_SIZE
        and root[0] == CLIENT_BTH
        and root[1] == 2
        and root[2] == 6
        and root[3] <= BTH_MAX_LEVELS
    ):
        return "pc"
    if (
        len(root) >= TCINFO_SIZE
        and root[0] == CLIENT_TC
        and len(root) == TCINFO_SIZE + TCOLDESC_SIZE * root[1]
    ):
        return "tc"
    return None


def page_header_size(index):
    """Returns the size of the header of heap page index: HNHDR, HNPAGEHDR
    or HNBITMAPHDR, [MS-PST] 2.3.1.6.2."""
    if index == 0:
        return HN_HEADER_SIZE
    if (
        index >= HN_BITMAP_FIRST_PAGE
        and (index - HN_BITMAP_FIRST_PAGE) % HN_BITMAP_INTERVAL == 0
    ):
        return HN_BITMAP_HEADER_SIZE
    return HN_PAGE_HEADER_SIZE


def cell_size(ptype):
    """Returns the size of the cell of a column of the given type in a row
    of a table context, [MS-PST] 2.3.4.4.2, or None for an unknown type."""
    size = _FIXED_SIZES.get(ptype)
    if size is not None:
        return size if size <= 8 else 4
    if (
        ptype in _VARIABLE_TYPES
        or ptype in _MULTI_FIXED_SIZES
        or ptype in _MULTI_VARIABLE_TYPES
        or ptype == PTYPE_OBJECT
    ):
        return 4
    return None


def check_multi_value(ptype, data):
    """Checks a multi-valued property with variable size items, [MS-PST]
    2.3.3.4.2. Returns the description of the fault or None."""
    size = len(data)
    if size < 4:
        return "%d bytes are too few for ulCount" % size
    (count,) = _UINT32.unpack_from(data, 0)
    if 4 + 4 * count > size:
        return "ulCount %d needs more than the %d bytes of the value" % (count, size)
    offsets = struct.unpack_from("<%dI" % count, data, 4)
    if count and offsets[0] != 4 + 4 * count:
        return "the first item is at offset %d instead of %d" % (
            offsets[0],
            4 + 4 * count,
        )
    previous = 4 + 4 * count
    for index, offset in enumerate(offsets):
        if offset < previous:
            return "the offset of item %d lies before item %d" % (index, index - 1)
        if offset > size:
            return "item %d starts behind the end of the value" % index
        if ptype == PTYPE_MULTIPLE_STRING and (offset - previous) & 1:
            return "item %d has an odd number of bytes" % (index - 1)
        previous = offset
    if not count and size != 4:
        return "%d bytes follow an ulCount of 0" % (size - 4)
    if ptype == PTYPE_MULTIPLE_STRING and (size - previous) & 1:
        return "item %d has an odd number of bytes" % (count - 1)
    return None


class _Heap(object):
    """The heap on a node: its pages and the allocations in them."""

    def __init__(self, ndb_file, blocks):
        self.ndb = ndb_file
        self.blocks = blocks
        self.client = 0
        self.user_root = 0
        # Per page: the rgibAlloc of its HNPAGEMAP, None if unusable
        self.maps = [None] * len(blocks)
        # Per page: how often each allocation is referred to
        self.counts = [None] * len(blocks)
        self._cache = collections.OrderedDict()

    def page(self, index):
        """Returns the decoded data of a page."""
        data = self._cache.get(index)
        if data is None:
            bid = self.blocks[index]
            data = self.ndb.decode(bid, self.ndb.read_block(bid))
            if len(self._cache) >= _PAGE_CACHE_SIZE:
                self._cache.popitem(last=False)
            self._cache[index] = data
        return data

    def resolve(self, hid):
        """Returns ( page, allocation ) of an HID, both counted from 0."""
        if hid & 0x1F:
            raise _Invalid("is not an HID")
        page = hid >> 16
        index = (hid >> 5) & 0x7FF
        if index == 0:
            raise _Invalid("has hidIndex 0")
        if page >= len(self.blocks):
            raise _Invalid(
                "names page %d of a heap of %d pages" % (page, len(self.blocks))
            )
        offsets = self.maps[page]
        if offsets is None:
            raise _Skip()
        if index >= len(offsets):
            raise _Invalid(
                "names allocation %d of page %d, which has %d"
                % (index, page, len(offsets) - 1)
            )
        return page, index - 1

    def size(self, page, index):
        """Returns the size of an allocation."""
        offsets = self.maps[page]
        return offsets[index + 1] - offsets[index]

    def read(self, page, index):
        """Returns the bytes of an allocation."""
        offsets = self.maps[page]
        return self.page(page)[offsets[index] : offsets[index + 1]]

    def refer(self, page, index):
        """Counts a reference to an allocation. Returns the number of
        references before this one."""
        counts = self.counts[page]
        count = counts[index]
        if count < 255:
            counts[index] = count + 1
        return count


class _Node(object):
    """A node of the NBT or a subnode with what the checks note about it."""

    __slots__ = (
        "nid",
        "where",
        "data_bid",
        "sub_bid",
        "depth",
        "sub_nodes",
        "used",
        "objects",
    )

    def __init__(self, nid, where, data_bid, sub_bid, depth):
        self.nid = nid
        self.where = where
        self.data_bid = data_bid
        self.sub_bid = sub_bid
        self.depth = depth
        # NID -> ( bidData, bidSub ) of the subnodes
        self.sub_nodes = {}
        # NIDs of the subnodes that hold raw data of this node: values and
        # the row matrix
        self.used = set()
        # NIDs of the subnodes that PtypObject values refer to
        self.objects = set()


class _Column(object):
    """A TCOLDESC and what follows from it."""

    __slots__ = (
        "tag",
        "offset",
        "size",
        "bit",
        "ceb_byte",
        "ceb_mask",
        "ptype",
        "kind",
        "what",
    )

    INLINE = 0
    BOOLEAN = 1
    HNID = 2
    UNKNOWN = 3


class Checker(object):
    """Checks the LTP layer of a file."""

    def __init__(self, ndb_file, report):
        self.ndb = ndb_file
        self.report = report
        self.max_row_version = -1
        self.max_row_version_where = None
        self.stats = collections.Counter()
        # ( kind, bidData, bidSub ) of what was checked: blocks that
        # several nodes share are checked once. A node without data that
        # must hold a context shares nothing and is never in here
        self._seen = set()
        # Number of violations that are not tolerances
        self._faults = 0

    def _error(self, code, where, message):
        """Reports a violated invariant."""
        self._faults += 1
        self.report.error(code, where, message)

    # ------------------------------------------------------------------
    # Nodes

    def run(self):
        """Checks every node of the NBT and its subnodes."""
        for nid, data_bid, sub_bid, _ in self.ndb.nodes():
            self._check_node(_Node(nid, "node 0x%x" % nid, data_bid, sub_bid, 0), None)
        unique = self.ndb.header.get("dwUnique")
        if unique is not None and self.max_row_version >= unique:
            self.report.warn(
                "TC.ROW-VERSION",
                self.max_row_version_where,
                "row version 0x%x is not below dwUnique 0x%x of the "
                "header" % (self.max_row_version, unique),
            )
        if self.ndb.options.get("measure"):
            self._print_measurements()

    def _print_measurements(self):
        stats = self.stats
        self.report.measure(
            "ltp-counts",
            "property contexts %d table contexts %d rows %d "
            "heap pages %d largest heap %d pages"
            % (
                stats["pc"],
                stats["tc"],
                stats["rows"],
                stats["pages"],
                stats["max-pages"],
            ),
        )
        self.report.measure(
            "ltp-fill-levels",
            "pages with a correct level %d, with an "
            "outdated level %d" % (stats["fill-right"], stats["fill-wrong"]),
        )

    def _kind(self, node, parent):
        """Tells what the data of a node is: "pc", "tc" or None.

        The type of the NID decides. Nodes of the other types, which
        [MS-PST] does not describe or describes as internal, are taken
        for what their data is: a heap with the signatures of a context
        or, so that a wrong bSig or bClientSig does not hide the node,
        a heap that has the structure of one.
        """
        nid_type = node.nid & 0x1F
        if nid_type in _PC_NID_TYPES or (parent is None and node.nid in _PC_NODES):
            return "pc"
        if nid_type in _TC_NID_TYPES:
            return "tc"
        if nid_type in _RAW_NID_TYPES or not node.data_bid:
            return None
        try:
            blocks = self.ndb.data_blocks(node.data_bid)
            if not blocks:
                return None
            data = self.ndb.decode(blocks[0], self.ndb.read_block(blocks[0]))
        except ndb.NdbError:
            return None
        if len(data) < HN_HEADER_SIZE:
            return None
        kind = context_shape(data)
        if kind is None and data[2] == HN_SIGNATURE:
            # Not the structure of a context, but it claims to be one
            if data[3] == CLIENT_PC:
                kind = "pc"
            elif data[3] == CLIENT_TC:
                kind = "tc"
        return kind

    def _check_node(self, node, parent):
        """Checks a node and the subnodes below it."""
        kind = self._kind(node, parent)
        if kind is None or node.data_bid:
            key = (kind, node.data_bid, node.sub_bid)
            if key in self._seen:
                return
            self._seen.add(key)

        if node.sub_bid:
            try:
                for nid, data_bid, sub_bid in self.ndb.sub_nodes(node.sub_bid):
                    node.sub_nodes[nid] = (data_bid, sub_bid)
            except ndb.NdbError as exception:
                self._error(
                    "LTP.DATA",
                    node.where,
                    "the subnode tree cannot be read: %s" % exception,
                )
        checked = kind is not None and self._check_context(node, kind)
        if not node.sub_nodes:
            return
        if node.depth >= ndb.MAX_SUBNODE_DEPTH:
            return
        for nid in sorted(node.sub_nodes):
            if nid in node.used:
                continue
            data_bid, sub_bid = node.sub_nodes[nid]
            if checked and nid & 0x1F == NID_TYPE_LTP and nid not in node.objects:
                self._error(
                    "LTP.SUBNODE-UNUSED",
                    node.where,
                    "no value refers to subnode 0x%x" % nid,
                )
            self._check_node(
                _Node(
                    nid,
                    "%s/0x%x" % (node.where, nid),
                    data_bid,
                    sub_bid,
                    node.depth + 1,
                ),
                node,
            )

    def _check_context(self, node, kind):
        """Checks the property or table context of a node. Returns True
        if all of it could be read, so that what it does not refer to is
        unused."""
        if not node.data_bid:
            self._error(
                "LTP.NO-DATA",
                node.where,
                "the node has no data, it must hold a %s context"
                % ("property" if kind == "pc" else "table"),
            )
            return False
        try:
            heap = self._load_heap(node, CLIENT_PC if kind == "pc" else CLIENT_TC)
            if heap is None:
                return False
            faults = self._faults
            if kind == "pc":
                self.stats["pc"] += 1
                self._check_property_context(node, heap)
            else:
                self.stats["tc"] += 1
                self._check_table_context(node, heap)
            if self._faults != faults:
                # What a fault leaves unread would be reported as unused
                return False
            self._check_unused(node, heap)
        except ndb.NdbError as exception:
            self._error(
                "LTP.DATA", node.where, "the data cannot be read: %s" % exception
            )
            return False
        return True

    # ------------------------------------------------------------------
    # Heap on node, [MS-PST] 2.3.1

    def _load_heap(self, node, client):
        """Checks the pages of a heap. Returns the heap or None if it
        cannot be used."""
        report = self.report
        where = node.where
        blocks = self.ndb.data_blocks(node.data_bid)
        if not blocks:
            self._error("LTP.NO-DATA", where, "the data tree has no blocks")
            return None
        if len(blocks) > HN_MAX_PAGES:
            self._error(
                "HN.PAGES",
                where,
                "the heap has %d pages, the limit is "
                "%d" % (len(blocks), HN_MAX_PAGES),
            )
            return None
        heap = _Heap(self.ndb, blocks)
        data = heap.page(0)
        if len(data) < HN_HEADER_SIZE:
            self._error(
                "HN.PAGE-SIZE",
                where,
                "page 0: %d bytes are too few for an HNHDR" % len(data),
            )
            return None
        _, signature, heap.client, heap.user_root, levels = _HNHDR.unpack_from(data, 0)
        if signature != HN_SIGNATURE:
            self._error(
                "HN.SIGNATURE",
                where,
                "bSig is 0x%02x instead of 0x%02x" % (signature, HN_SIGNATURE),
            )
            return None
        if heap.client != client:
            if heap.client in CLIENT_RESERVED:
                report.warn(
                    "HN.CLIENT-RESERVED",
                    where,
                    "bClientSig is the reserved value 0x%02x instead of "
                    "0x%02x" % (heap.client, client),
                )
            else:
                self._error(
                    "HN.CLIENT-SIGNATURE",
                    where,
                    "bClientSig is 0x%02x, the %s context of the node "
                    "demands 0x%02x"
                    % (
                        heap.client,
                        "property" if client == CLIENT_PC else "table",
                        client,
                    ),
                )
            return None

        count = len(blocks)
        self.stats["pages"] += count
        if count > self.stats["max-pages"]:
            self.stats["max-pages"] = count
        # Fill levels as stored: the HNHDR holds those of the pages 0 to
        # 7, the HNBITMAPHDR of page 8 + 128 k those of the 128 pages
        # from itself on
        stored = levels
        stored_base = 0
        for index in range(count):
            data = heap.page(index)
            if (
                index >= HN_BITMAP_FIRST_PAGE
                and (index - HN_BITMAP_FIRST_PAGE) % HN_BITMAP_INTERVAL == 0
            ):
                self._check_fill_tail(where, stored, stored_base, count)
                stored = bytes(data[2:HN_BITMAP_HEADER_SIZE])
                stored_base = index
            used = self._check_page(where, heap, index, data)
            position = index - stored_base
            if used is not None and position >> 1 < len(stored):
                level = (stored[position >> 1] >> (4 * (position & 1))) & 0xF
                expected = fill_level(ndb.BLOCK_MAX_DATA - used)
                if level != expected:
                    self.stats["fill-wrong"] += 1
                    report.warn(
                        "HN.FILL-LEVEL",
                        where,
                        "page %d: fill level %d, %d free bytes are level "
                        "%d" % (index, level, ndb.BLOCK_MAX_DATA - used, expected),
                    )
                else:
                    self.stats["fill-right"] += 1
        self._check_fill_tail(where, stored, stored_base, count)

        try:
            heap.resolve(heap.user_root)
        except _Invalid as exception:
            self._error(
                "HN.USER-ROOT",
                where,
                "hidUserRoot 0x%x %s" % (heap.user_root, exception),
            )
            return None
        except _Skip:
            return None
        return heap

    def _check_fill_tail(self, where, stored, base, count):
        """Checks that the fill levels of pages that do not exist are 0,
        [MS-PST] 2.3.1.2 and 2.3.1.4."""
        for position in range(count - base, 2 * len(stored)):
            if (stored[position >> 1] >> (4 * (position & 1))) & 0xF:
                self._error(
                    "HN.FILL-LEVEL-UNUSED",
                    where,
                    "page %d: the fill level of page %d is not 0, the heap "
                    "has %d pages" % (base, base + position, count),
                )
                return

    def _check_page(self, where, heap, index, data):
        """Checks the header and the HNPAGEMAP of a heap page, [MS-PST]
        2.3.1.3 to 2.3.1.5. Returns the number of bytes in use up to the
        end of the HNPAGEMAP or None if the page has no valid one."""
        report = self.report
        size = len(data)
        header_size = page_header_size(index)
        if size < header_size + _HNPAGEMAP.size + 2:
            self._error(
                "HN.PAGE-SIZE",
                where,
                "page %d: %d bytes are too few for a header of %d bytes and "
                "an HNPAGEMAP" % (index, size, header_size),
            )
            return None
        (position,) = struct.unpack_from("<H", data, 0)
        if position < header_size or position + _HNPAGEMAP.size + 2 > size:
            self._error(
                "HN.PAGEMAP-OFFSET",
                where,
                "page %d: ibHnpm 0x%x is outside of the %d bytes behind the "
                "header" % (index, position, size - header_size),
            )
            return None
        if position & 1:
            self._error(
                "HN.PAGEMAP-ALIGN",
                where,
                "page %d: ibHnpm 0x%x is odd" % (index, position),
            )
        count, free = _HNPAGEMAP.unpack_from(data, position)
        end = position + _HNPAGEMAP.size + 2 * (count + 1)
        if end > size:
            self._error(
                "HN.PAGEMAP-SIZE",
                where,
                "page %d: an HNPAGEMAP with cAlloc %d at 0x%x ends at 0x%x, "
                "the page has 0x%x bytes" % (index, count, position, end, size),
            )
            return None
        if end != size:
            # Every block of a data tree but the last one is full (ndb
            # level, K.XBLOCK-FILL): Outlook fills the block of such a
            # page with zeros behind the HNPAGEMAP
            if index + 1 == len(heap.blocks):
                report.warn(
                    "HN.PAGE-SLACK",
                    where,
                    "page %d: the HNPAGEMAP ends at 0x%x, the block has "
                    "0x%x bytes" % (index, end, size),
                )
            elif any(data[end:]):
                report.warn(
                    "HN.PAGE-SLACK",
                    where,
                    "page %d: the bytes between the HNPAGEMAP, which ends "
                    "at 0x%x, and the end of the block are not 0" % (index, end),
                )
        if count > HN_MAX_ALLOCATIONS:
            self._error(
                "HN.ALLOC-COUNT",
                where,
                "page %d: cAlloc %d, an HID can name %d allocations"
                % (index, count, HN_MAX_ALLOCATIONS),
            )
        if free:
            report.warn("HN.FREE-COUNT", where, "page %d: cFree is %d" % (index, free))
        offsets = array.array("H")
        offsets.frombytes(bytes(data[position + _HNPAGEMAP.size : end]))
        if array.array("H", [1]).tobytes() != b"\x01\x00":
            offsets.byteswap()
        if offsets[0] != header_size:
            self._error(
                "HN.PAGEMAP-FIRST",
                where,
                "page %d: the first allocation is at 0x%x, the header ends "
                "at 0x%x" % (index, offsets[0], header_size),
            )
            if offsets[0] < header_size:
                return None
        previous = offsets[0]
        empty = 0
        for number in range(1, count + 1):
            offset = offsets[number]
            if offset < previous:
                self._error(
                    "HN.PAGEMAP-ORDER",
                    where,
                    "page %d: rgibAlloc[%d] 0x%x is below rgibAlloc[%d] "
                    "0x%x" % (index, number, offset, number - 1, previous),
                )
                return None
            if offset - previous > HN_MAX_ALLOCATION_SIZE:
                self._error(
                    "HN.ALLOC-SIZE",
                    where,
                    "page %d: allocation %d has %d bytes, the limit is "
                    "%d" % (index, number, offset - previous, HN_MAX_ALLOCATION_SIZE),
                )
            if offset == previous:
                empty += 1
            previous = offset
        if previous > position:
            self._error(
                "HN.PAGEMAP-END",
                where,
                "page %d: the allocations end at 0x%x, behind ibHnpm "
                "0x%x" % (index, previous, position),
            )
            return end
        if empty:
            report.warn(
                "HN.ALLOC-EMPTY",
                where,
                "page %d: %d allocations of 0 bytes" % (index, empty),
            )
        if free != empty:
            report.warn(
                "HN.FREE-MISMATCH",
                where,
                "page %d: cFree is %d, the page has %d allocations of 0 "
                "bytes" % (index, free, empty),
            )
        if position != ((previous + 1) & ~1 if not position & 1 else previous):
            self._error(
                "HN.PAGEMAP-GAP",
                where,
                "page %d: %d bytes between the last allocation and the "
                "HNPAGEMAP" % (index, position - previous),
            )
        elif position != previous and data[previous] != 0:
            report.warn(
                "HN.PADDING",
                where,
                "page %d: the pad byte at 0x%x is 0x%02x"
                % (index, previous, data[previous]),
            )
        heap.maps[index] = offsets
        heap.counts[index] = bytearray(count)
        return end

    def _check_unused(self, node, heap):
        """Reports the allocations that nothing refers to."""
        unused = 0
        first = None
        for page, counts in enumerate(heap.counts):
            if counts is None or 0 not in counts:
                continue
            offsets = heap.maps[page]
            for index, count in enumerate(counts):
                # An allocation of 0 bytes is a freed one
                if count == 0 and offsets[index + 1] != offsets[index]:
                    unused += 1
                    if first is None:
                        first = (page << 16) | ((index + 1) << 5)
        if unused:
            self.report.warn(
                "HN.ALLOC-UNUSED",
                node.where,
                "%d allocations are not referred to, the first is HID "
                "0x%x" % (unused, first),
            )

    # ------------------------------------------------------------------
    # BTree on heap, [MS-PST] 2.3.2

    def _walk_bth(self, where, heap, hid, what, shape, shape_code, callback):
        """Checks a BTH and calls callback( key, data ) for every leaf
        record in key order. Returns False if the BTH cannot be read."""
        try:
            page, index = heap.resolve(hid)
        except _Invalid as exception:
            self._error(
                "BTH.HEADER",
                where,
                "%s: HID 0x%x of the BTHHEADER %s" % (what, hid, exception),
            )
            return False
        except _Skip:
            return False
        if heap.refer(page, index):
            self._error(
                "BTH.SHARED",
                where,
                "%s: the BTHHEADER at HID 0x%x is in use otherwise" % (what, hid),
            )
            return False
        data = heap.read(page, index)
        if len(data) != BTH_HEADER_SIZE:
            self._error(
                "BTH.HEADER",
                where,
                "%s: the BTHHEADER at HID 0x%x has %d bytes instead of "
                "%d" % (what, hid, len(data), BTH_HEADER_SIZE),
            )
            return False
        btype, key_size, entry_size, levels, root = _BTHHEADER.unpack_from(data, 0)
        if btype != CLIENT_BTH:
            self._error(
                "BTH.TYPE",
                where,
                "%s: bType is 0x%02x instead of 0x%02x" % (what, btype, CLIENT_BTH),
            )
            return False
        if key_size not in BTH_KEY_SIZES:
            self._error("BTH.KEY-SIZE", where, "%s: cbKey is %d" % (what, key_size))
            return False
        if not 1 <= entry_size <= BTH_MAX_ENTRY_SIZE:
            self._error("BTH.ENTRY-SIZE", where, "%s: cbEnt is %d" % (what, entry_size))
            return False
        if shape is not None and (key_size, entry_size) != shape:
            self._error(
                shape_code,
                where,
                "%s: cbKey %d and cbEnt %d instead of %d and %d"
                % (what, key_size, entry_size, shape[0], shape[1]),
            )
            return False
        if levels > BTH_MAX_LEVELS:
            self._error("BTH.LEVELS", where, "%s: bIdxLevels is %d" % (what, levels))
            return False
        if root == 0:
            if levels:
                self._error(
                    "BTH.LEVELS",
                    where,
                    "%s: bIdxLevels is %d and hidRoot is 0" % (what, levels),
                )
            return True
        last = [-1] * (levels + 1)
        self._walk_bth_array(
            where, heap, what, key_size, entry_size, root, levels, None, last, callback
        )
        return True

    def _walk_bth_array(
        self,
        where,
        heap,
        what,
        key_size,
        entry_size,
        hid,
        level,
        first_key,
        last,
        callback,
    ):
        """Checks one array of records of a BTH and what is below it."""
        try:
            page, index = heap.resolve(hid)
        except _Invalid as exception:
            self._error(
                "BTH.HID",
                where,
                "%s: HID 0x%x of a record array of level %d %s"
                % (what, hid, level, exception),
            )
            return
        except _Skip:
            return
        if heap.refer(page, index):
            self._error(
                "BTH.SHARED",
                where,
                "%s: the record array at HID 0x%x is in use otherwise" % (what, hid),
            )
            return
        data = heap.read(page, index)
        record_size = key_size + (4 if level else entry_size)
        if not data:
            self._error(
                "BTH.ARRAY-EMPTY",
                where,
                "%s: the record array at HID 0x%x of level %d is empty; "
                "hidRoot of a BTH without records is 0" % (what, hid, level),
            )
            return
        if len(data) % record_size:
            self._error(
                "BTH.ARRAY-SIZE",
                where,
                "%s: the record array at HID 0x%x has %d bytes, records of "
                "level %d have %d" % (what, hid, len(data), level, record_size),
            )
        from_bytes = int.from_bytes
        for offset in range(0, len(data) - record_size + 1, record_size):
            key = from_bytes(data[offset : offset + key_size], "little")
            if offset == 0 and first_key is not None and key != first_key:
                self._error(
                    "BTH.INDEX-KEY",
                    where,
                    "%s: the record array at HID 0x%x starts with key 0x%x, "
                    "its index record has key 0x%x" % (what, hid, key, first_key),
                )
            if key <= last[level]:
                self._error(
                    "BTH.KEY-ORDER",
                    where,
                    "%s: key 0x%x of level %d at HID 0x%x follows key "
                    "0x%x" % (what, key, level, hid, last[level]),
                )
            else:
                last[level] = key
            if level:
                (child,) = _UINT32.unpack_from(data, offset + key_size)
                self._walk_bth_array(
                    where,
                    heap,
                    what,
                    key_size,
                    entry_size,
                    child,
                    level - 1,
                    key,
                    last,
                    callback,
                )
            else:
                callback(key, data[offset + key_size : offset + record_size])

    # ------------------------------------------------------------------
    # Values, [MS-PST] 2.3.3.2 to 2.3.3.5

    def _data_size(self, bid):
        """Returns the size of the data of a data tree."""
        size = 0
        for leaf in self.ndb.data_blocks(bid):
            entry = self.ndb.block(leaf)
            if entry is None:
                raise ndb.NdbError("block 0x%x is not in the BBT" % leaf)
            size += entry[1]
        return size

    def _check_value(self, node, heap, ptype, hnid, prefix, what):
        """Checks a value that is stored by HNID: in the heap or in a
        subnode of the node."""
        report = self.report
        where = node.where
        fixed = _FIXED_SIZES.get(ptype)
        in_heap_only = fixed is not None or ptype == PTYPE_OBJECT
        if hnid == 0:
            # A variable size value without bytes
            if in_heap_only:
                self._error(
                    prefix + "-MISSING",
                    where,
                    "%s: HNID 0 for a value of a fixed size type" % what,
                )
            elif ptype in _MULTI_VARIABLE_TYPES:
                report.warn(
                    prefix + "-MULTI-EMPTY",
                    where,
                    "%s: HNID 0 for a multi-valued type with variable size "
                    "items, which has ulCount at least" % what,
                )
            return
        if hnid & 0x1F == 0:
            try:
                page, index = heap.resolve(hnid)
            except _Invalid as exception:
                self._error(
                    prefix + "-HID", where, "%s: HID 0x%x %s" % (what, hnid, exception)
                )
                return
            except _Skip:
                return
            if heap.refer(page, index):
                self._error(
                    prefix + "-SHARED",
                    where,
                    "%s: the allocation at HID 0x%x is in use otherwise" % (what, hnid),
                )
            size = heap.size(page, index)
            if size == 0:
                report.warn(
                    prefix + "-EMPTY",
                    where,
                    "%s: the allocation at HID 0x%x has 0 bytes" % (what, hnid),
                )
                if not in_heap_only:
                    return

            def read():
                return heap.read(page, index)

        else:
            if in_heap_only:
                self._error(
                    prefix + "-STORAGE",
                    where,
                    "%s: a value of a fixed size type is in subnode 0x%x "
                    "instead of the heap" % (what, hnid),
                )
                return
            entry = node.sub_nodes.get(hnid)
            if entry is None:
                self._error(
                    prefix + "-NID",
                    where,
                    "%s: subnode 0x%x does not exist" % (what, hnid),
                )
                return
            if hnid in node.used:
                self._error(
                    prefix + "-SHARED",
                    where,
                    "%s: subnode 0x%x is in use otherwise" % (what, hnid),
                )
            node.used.add(hnid)
            if hnid & 0x1F != NID_TYPE_LTP:
                self._error(
                    prefix + "-NID-TYPE",
                    where,
                    "%s: subnode 0x%x is not of type 0x1F" % (what, hnid),
                )
            data_bid = entry[0]
            try:
                size = self._data_size(data_bid)
            except ndb.NdbError:
                # Reported by the NDB level
                return
            if size < SUBNODE_MIN_VALUE_SIZE:
                report.warn(
                    prefix + "-SUBNODE-SMALL",
                    where,
                    "%s: subnode 0x%x holds %d bytes, less than %d belong "
                    "in the heap" % (what, hnid, size, SUBNODE_MIN_VALUE_SIZE),
                )

            def read():
                return b"".join(self.ndb.read_data(data_bid))

        if in_heap_only:
            expected = 8 if fixed is None else fixed
            if size != expected:
                self._error(
                    prefix + "-SIZE",
                    where,
                    "%s: %d bytes for a type of %d bytes" % (what, size, expected),
                )
                return
            if ptype == PTYPE_OBJECT:
                nid, _ = _OBJECT.unpack(read())
                if nid not in node.sub_nodes:
                    self._error(
                        prefix + "-OBJECT",
                        where,
                        "%s: subnode 0x%x of the object does not exist" % (what, nid),
                    )
                else:
                    node.objects.add(nid)
            return
        if ptype == PTYPE_STRING:
            if size & 1:
                self._error(
                    prefix + "-SIZE", where, "%s: a string of %d bytes" % (what, size)
                )
            return
        element = _MULTI_FIXED_SIZES.get(ptype)
        if element is not None:
            if size % element:
                self._error(
                    prefix + "-SIZE",
                    where,
                    "%s: %d bytes for elements of %d bytes" % (what, size, element),
                )
            return
        if ptype in _MULTI_VARIABLE_TYPES:
            try:
                fault = check_multi_value(ptype, read())
            except ndb.NdbError:
                return
            if fault is not None:
                self._error(prefix + "-MULTI", where, "%s: %s" % (what, fault))

    # ------------------------------------------------------------------
    # Property context, [MS-PST] 2.3.3

    def _check_property_context(self, node, heap):
        where = node.where

        def record(key, data):
            ptype, value = _PC_RECORD.unpack(data)
            what = "property 0x%04x%04x" % (key, ptype)
            size = _FIXED_SIZES.get(ptype)
            if ptype in _REJECTED_PROPERTY_TYPES:
                self.report.warn(
                    "PC.VALUE-TYPE-REJECTED",
                    where,
                    "%s: a property type that SCANPST rejects" % what,
                )
            if size is not None and size <= 4:
                # The value itself
                if ptype == PTYPE_BOOLEAN and value > 1:
                    self._error(
                        "PC.VALUE-INLINE",
                        where,
                        "%s: a Boolean of 0x%08x" % (what, value),
                    )
                elif ptype == PTYPE_INTEGER16 and value >> 16:
                    self._error(
                        "PC.VALUE-INLINE",
                        where,
                        "%s: a 16-bit integer of 0x%08x" % (what, value),
                    )
                return
            if cell_size(ptype) is None:
                self._error("PC.VALUE-TYPE", where, "%s: unknown property type" % what)
                return
            self._check_value(node, heap, ptype, value, "PC.VALUE", what)

        self._walk_bth(
            where, heap, heap.user_root, "properties", (2, 6), "PC.BTH-SHAPE", record
        )

    # ------------------------------------------------------------------
    # Table context, [MS-PST] 2.3.4

    def _check_table_context(self, node, heap):
        report = self.report
        where = node.where
        page, index = heap.resolve(heap.user_root)
        heap.refer(page, index)
        info = heap.read(page, index)
        if len(info) < TCINFO_SIZE:
            self._error(
                "TC.INFO-SIZE",
                where,
                "the allocation of hidUserRoot 0x%x has %d bytes, a TCINFO "
                "has at least %d" % (heap.user_root, len(info), TCINFO_SIZE),
            )
            return
        (
            btype,
            count,
            end_4b,
            end_2b,
            end_1b,
            row_size,
            row_index_hid,
            rows_hnid,
            index_hid,
        ) = _TCINFO.unpack_from(info, 0)
        if btype != CLIENT_TC:
            self._error(
                "TC.TYPE",
                where,
                "bType of the TCINFO is 0x%02x instead of 0x%02x" % (btype, CLIENT_TC),
            )
            return
        if len(info) != TCINFO_SIZE + TCOLDESC_SIZE * count:
            self._error(
                "TC.INFO-SIZE",
                where,
                "the TCINFO has %d bytes, %d columns need %d"
                % (len(info), count, TCINFO_SIZE + TCOLDESC_SIZE * count),
            )
            if len(info) < TCINFO_SIZE + TCOLDESC_SIZE * count:
                return
        usable = True
        if (
            not end_4b <= end_2b <= end_1b <= row_size
            or end_4b & 3
            or (end_2b - end_4b) & 1
        ):
            self._error(
                "TC.ROW-GROUPS",
                where,
                "rgib %d, %d, %d, %d: the ends of the groups of 4, 2 and 1 "
                "byte cells and of the row are not ascending or not "
                "aligned" % (end_4b, end_2b, end_1b, row_size),
            )
            usable = False
        elif row_size - end_1b != (count + 7) // 8:
            self._error(
                "TC.CEB-SIZE",
                where,
                "the cell existence block has %d bytes, %d columns need "
                "%d" % (row_size - end_1b, count, (count + 7) // 8),
            )
            usable = False
        if index_hid:
            report.warn("TC.INDEX", where, "hidIndex is 0x%x" % index_hid)

        columns = self._check_columns(
            where, info, count, (end_4b, end_2b, end_1b, row_size), usable
        )

        # RowIndex, [MS-PST] 2.3.4.3
        row_ids = array.array("L")
        row_indexes = array.array("L")

        def record(key, data):
            row_ids.append(key)
            row_indexes.append(_UINT32.unpack(data)[0])

        if not self._walk_bth(
            where, heap, row_index_hid, "RowIndex", (4, 4), "TC.ROW-INDEX-SHAPE", record
        ):
            return
        number_of_rows = len(row_ids)
        self.stats["rows"] += number_of_rows
        if number_of_rows > TC_MAX_ROWS:
            report.warn(
                "TC.ROW-COUNT",
                where,
                "the table has %d rows, the Inbox Repair Tool of "
                "Outlook accepts %d" % (number_of_rows, TC_MAX_ROWS),
            )
        # Row id by position in the row matrix, -1 if no record of the
        # RowIndex names the position, -2 if several do
        ids_by_index = [-1] * number_of_rows
        for position in range(number_of_rows):
            row_index = row_indexes[position]
            if row_index >= number_of_rows:
                self._error(
                    "TC.ROW-INDEX-RANGE",
                    where,
                    "row 0x%x: dwRowIndex %d, the table has %d rows"
                    % (row_ids[position], row_index, number_of_rows),
                )
            elif ids_by_index[row_index] != -1:
                self._error(
                    "TC.ROW-INDEX-DUPLICATE",
                    where,
                    "row 0x%x: dwRowIndex %d is that of another row "
                    "too" % (row_ids[position], row_index),
                )
                ids_by_index[row_index] = -2
            else:
                ids_by_index[row_index] = row_ids[position]

        if rows_hnid == 0:
            if number_of_rows:
                self._error(
                    "TC.ROWS-MISSING",
                    where,
                    "hnidRows is 0, the RowIndex has %d rows" % (number_of_rows),
                )
            return
        if not number_of_rows:
            self._error(
                "TC.ROWS-EMPTY",
                where,
                "hnidRows is 0x%x, the RowIndex has no rows" % rows_hnid,
            )
        if columns is None or not usable or row_size == 0:
            # Without a valid layout the rows cannot be read; the row
            # matrix still counts as used
            if rows_hnid & 0x1F and rows_hnid in node.sub_nodes:
                node.used.add(rows_hnid)
            elif rows_hnid & 0x1F == 0:
                try:
                    heap.refer(*heap.resolve(rows_hnid))
                except (_Invalid, _Skip):
                    pass
            return
        self._check_rows(
            node, heap, columns, (end_1b, row_size), rows_hnid, ids_by_index
        )

    def _check_columns(self, where, info, count, ends, usable):
        """Checks the TCOLDESCs, [MS-PST] 2.3.4.2 and 2.3.4.4.1. Returns
        the columns or None if rows cannot be read with them."""
        end_4b, end_2b, end_1b, row_size = ends
        columns = []
        valid = usable
        previous = -1
        bits = set()
        taken = bytearray(row_size) if usable else None
        for number in range(count):
            column = _Column()
            column.tag, column.offset, column.size, column.bit = _TCOLDESC.unpack_from(
                info, TCINFO_SIZE + TCOLDESC_SIZE * number
            )
            column.ptype = column.tag & 0xFFFF
            column.what = "column 0x%08x" % column.tag
            column.ceb_byte = end_1b + (column.bit >> 3)
            column.ceb_mask = 0x80 >> (column.bit & 7)
            what = column.what
            if column.tag <= previous:
                self._error(
                    "TC.COLUMN-ORDER",
                    where,
                    "%s follows column 0x%08x" % (what, previous),
                )
            previous = column.tag
            if column.bit >= count or column.bit in bits:
                self._error(
                    "TC.COLUMN-BIT",
                    where,
                    "%s: iBit %d is %s"
                    % (
                        what,
                        column.bit,
                        (
                            "used twice"
                            if column.bit in bits
                            else "not below cCols %d" % count
                        ),
                    ),
                )
                valid = False
            bits.add(column.bit)
            expected = cell_size(column.ptype)
            if column.ptype in _REJECTED_COLUMN_TYPES:
                self.report.warn(
                    "TC.COLUMN-TYPE-REJECTED",
                    where,
                    "%s: a column type that SCANPST rejects" % what,
                )
            if expected is None:
                self._error("TC.COLUMN-TYPE", where, "%s: unknown property type" % what)
                column.kind = _Column.UNKNOWN
            elif column.ptype == PTYPE_BOOLEAN:
                column.kind = _Column.BOOLEAN
            elif column.ptype in _FIXED_SIZES and _FIXED_SIZES[column.ptype] <= 8:
                column.kind = _Column.INLINE
            else:
                column.kind = _Column.HNID
            if column.size not in (1, 2, 4, 8) or (
                expected is not None and column.size != expected
            ):
                self._error(
                    "TC.COLUMN-SIZE",
                    where,
                    "%s: cbData is %d%s"
                    % (
                        what,
                        column.size,
                        "" if expected is None else ", the type needs %d" % expected,
                    ),
                )
                valid = False
                columns.append(column)
                continue
            if not usable:
                columns.append(column)
                continue
            if column.size >= 4:
                inside = column.offset + column.size <= end_4b and not column.offset & 3
            elif column.size == 2:
                inside = (
                    end_4b <= column.offset
                    and column.offset + 2 <= end_2b
                    and not (column.offset - end_4b) & 1
                )
            else:
                inside = end_2b <= column.offset < end_1b
            if not inside:
                self._error(
                    "TC.COLUMN-GROUP",
                    where,
                    "%s: a cell of %d bytes at ibData %d is outside of its "
                    "group or not aligned (rgib %d, %d, %d)"
                    % (what, column.size, column.offset, end_4b, end_2b, end_1b),
                )
                valid = False
            elif (
                taken.count(0, column.offset, column.offset + column.size)
                != column.size
            ):
                self._error(
                    "TC.COLUMN-OVERLAP",
                    where,
                    "%s: the cell at ibData %d overlaps the cell of another "
                    "column" % (what, column.offset),
                )
                valid = False
            else:
                taken[column.offset : column.offset + column.size] = (
                    b"\x01" * column.size
                )
            columns.append(column)

        for tag, offset, bit, code, name in (
            (TAG_ROW_ID, 0, 0, "TC.ROW-ID-COLUMN", "PidTagLtpRowId"),
            (TAG_ROW_VERSION, 4, 1, "TC.ROW-VERSION-COLUMN", "PidTagLtpRowVer"),
        ):
            for column in columns:
                if column.tag == tag:
                    if (column.offset, column.size, column.bit) != (offset, 4, bit):
                        self._error(
                            code,
                            where,
                            "%s: ibData %d, cbData %d, iBit %d instead of "
                            "%d, 4, %d"
                            % (
                                column.what,
                                column.offset,
                                column.size,
                                column.bit,
                                offset,
                                bit,
                            ),
                        )
                        valid = False
                    break
            else:
                self._error(code, where, "the table has no column %s" % name)
                valid = False
        return columns if valid else None

    def _matrix_blocks(self, node, heap, rows_hnid, row_size, number_of_rows):
        """Checks where the row matrix is, [MS-PST] 2.3.4.4. Returns a
        list of ( read function, number of rows, has dead space ) per
        block or None."""
        report = self.report
        where = node.where
        if rows_hnid & 0x1F == 0:
            try:
                page, index = heap.resolve(rows_hnid)
            except _Invalid as exception:
                self._error(
                    "TC.MATRIX-HID", where, "hnidRows 0x%x %s" % (rows_hnid, exception)
                )
                return None
            except _Skip:
                return None
            if heap.refer(page, index):
                self._error(
                    "TC.MATRIX-HID",
                    where,
                    "the allocation of hnidRows 0x%x is in use "
                    "otherwise" % rows_hnid,
                )
                return None
            size = heap.size(page, index)
            if size % row_size:
                self._error(
                    "TC.MATRIX-SIZE",
                    where,
                    "the row matrix has %d bytes, a row has %d" % (size, row_size),
                )
            return [(lambda: heap.read(page, index), size // row_size, False)]

        entry = node.sub_nodes.get(rows_hnid)
        if entry is None:
            self._error(
                "TC.MATRIX-NID",
                where,
                "subnode 0x%x of hnidRows does not exist" % rows_hnid,
            )
            return None
        node.used.add(rows_hnid)
        if rows_hnid != NID_ROW_MATRIX:
            report.warn("TC.MATRIX-NID-VALUE", where, "hnidRows is 0x%x" % rows_hnid)
        try:
            leaves = self.ndb.data_blocks(entry[0])
        except ndb.NdbError:
            return None
        rows_per_block = ndb.BLOCK_MAX_DATA // row_size
        if rows_per_block == 0:
            self._error(
                "TC.MATRIX-SIZE",
                where,
                "a row of %d bytes does not fit a block" % row_size,
            )
            return None
        blocks = []
        for position, leaf in enumerate(leaves):
            block = self.ndb.block(leaf)
            if block is None:
                return None
            size = block[1]
            rows = min(size // row_size, rows_per_block)
            if position < len(leaves) - 1:
                # Rows are found by block number and position in the
                # block: every block but the last has the full size
                if size != ndb.BLOCK_MAX_DATA:
                    self._error(
                        "TC.MATRIX-BLOCK-SIZE",
                        where,
                        "block %d of %d of the row matrix has %d bytes "
                        "instead of %d"
                        % (position, len(leaves), size, ndb.BLOCK_MAX_DATA),
                    )
            elif size != ndb.BLOCK_MAX_DATA and (
                size % row_size or size > rows_per_block * row_size
            ):
                # A last block of the full size holds as many rows as
                # fit, like the blocks before it
                self._error(
                    "TC.MATRIX-BLOCK-SIZE",
                    where,
                    "the last block of the row matrix has %d bytes, which "
                    "is not 1 to %d rows of %d bytes"
                    % (size, rows_per_block, row_size),
                )

            def read(leaf=leaf):
                return self.ndb.decode(leaf, self.ndb.read_block(leaf))

            blocks.append(
                (read, rows, size == ndb.BLOCK_MAX_DATA and rows == rows_per_block)
            )
            if rows < rows_per_block and position < len(leaves) - 1:
                # The positions of the rows behind this block are not
                # known
                break
        if not leaves:
            self._error(
                "TC.MATRIX-SIZE",
                where,
                "subnode 0x%x of the row matrix has no data" % rows_hnid,
            )
            return None
        return blocks

    def _check_rows(self, node, heap, columns, ends, rows_hnid, ids_by_index):
        """Checks the rows of the row matrix, [MS-PST] 2.3.4.4.1."""
        report = self.report
        where = node.where
        end_1b, row_size = ends
        number_of_rows = len(ids_by_index)
        blocks = self._matrix_blocks(node, heap, rows_hnid, row_size, number_of_rows)
        if blocks is None:
            return
        available = sum(block[1] for block in blocks)
        if available < number_of_rows:
            self._error(
                "TC.MATRIX-SIZE",
                where,
                "the row matrix holds %d rows, the RowIndex has %d"
                % (available, number_of_rows),
            )
        elif available > number_of_rows:
            self._error(
                "TC.MATRIX-SIZE",
                where,
                "the row matrix holds %d rows, the RowIndex has %d"
                % (available, number_of_rows),
            )

        unused = bytearray(b"\xff" * (row_size - end_1b))
        for column in columns:
            unused[column.ceb_byte - end_1b] &= ~column.ceb_mask & 0xFF
        unused = int.from_bytes(bytes(unused), "big")
        zeros = bytes(8)
        other = [
            column
            for column in columns
            if column.tag not in (TAG_ROW_ID, TAG_ROW_VERSION)
        ]
        max_version = self.max_row_version
        row_number = 0
        for read, rows, has_dead_space in blocks:
            data = read()
            tail = data[rows * row_size :] if has_dead_space else b""
            if tail.count(0) != len(tail):
                report.warn(
                    "TC.MATRIX-DEAD-SPACE",
                    where,
                    "the %d bytes behind row %d are not zero"
                    % (len(tail), row_number + rows - 1),
                )
            for offset in range(0, rows * row_size, row_size):
                if row_number >= number_of_rows:
                    break
                row = data[offset : offset + row_size]
                row_id, version = _ROW_HEAD.unpack_from(row, 0)
                expected = ids_by_index[row_number]
                what = "row %d (0x%x)" % (row_number, row_id)
                row_number += 1
                if expected < 0:
                    # Reported with the RowIndex
                    continue
                if row_id != expected:
                    self._error(
                        "TC.ROW-ID",
                        where,
                        "row %d starts with dwRowID 0x%x, the RowIndex "
                        "has 0x%x for it" % (row_number - 1, row_id, expected),
                    )
                if row[end_1b] & 0xC0 != 0xC0:
                    self._error(
                        "TC.ROW-CEB",
                        where,
                        "%s: the bits of PidTagLtpRowId and PidTagLtpRowVer "
                        "are not set in the cell existence block" % what,
                    )
                if version > max_version:
                    max_version = version
                    self.max_row_version_where = where
                if unused and int.from_bytes(row[end_1b:], "big") & unused:
                    report.warn(
                        "TC.CEB-UNUSED",
                        where,
                        "%s: cell existence block %s has bits that belong "
                        "to no column" % (what, bytes(row[end_1b:]).hex()),
                    )
                for column in other:
                    start = column.offset
                    if not row[column.ceb_byte] & column.ceb_mask:
                        if row[start : start + column.size] != zeros[0 : column.size]:
                            self._error(
                                "TC.CELL-ABSENT",
                                where,
                                "%s %s: the cell is %s, its bit is not "
                                "set"
                                % (
                                    what,
                                    column.what,
                                    bytes(row[start : start + column.size]).hex(),
                                ),
                            )
                    elif column.kind == _Column.HNID:
                        (hnid,) = _UINT32.unpack_from(row, start)
                        if (
                            hnid
                            or column.ptype in _FIXED_SIZES
                            or (column.ptype == PTYPE_OBJECT)
                            or (column.ptype in _MULTI_VARIABLE_TYPES)
                        ):
                            self._check_value(
                                node,
                                heap,
                                column.ptype,
                                hnid,
                                "TC.CELL",
                                "%s %s" % (what, column.what),
                            )
                    elif column.kind == _Column.BOOLEAN and row[start] > 1:
                        self._error(
                            "TC.CELL-INLINE",
                            where,
                            "%s %s: a Boolean of 0x%02x"
                            % (what, column.what, row[start]),
                        )
        self.max_row_version = max_version


def check(ndb_file, report):
    """Runs the LTP level on an NdbFile that passed the NDB level."""
    Checker(ndb_file, report).run()
