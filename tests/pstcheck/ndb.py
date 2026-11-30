# Strict validator for Personal Storage Table (PST) files, NDB layer
#
# Checks the node database layer of a Unicode PST file (wVer 23) against
# [MS-PST] section 2.2 and 2.6.1: header, allocation pages, density list,
# node and block BTrees, blocks, data trees, subnode trees and reference
# counts. Written from the specification and from files written by Outlook;
# it shares no code with libpff.
#
# Every violated invariant is reported as one line with a stable code, such
# as "K.CRC". Deviations that Outlook or other products leave in their files
# and that readers cope with are named tolerances, see TOLERANCES: they are
# violations in a newly written file and warnings in tolerant mode.
#
# Besides the checks this module provides read access to nodes for the
# checkers of the upper layers, see NdbFile.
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

"""NDB layer checks and node access for pstcheck."""

import array
import bisect
import collections
import mmap
import struct
import sys
import zlib

# File map, [MS-PST] 1.3.2 and 2.2.2.7
HEADER_SIZE = 564
PAGE_SIZE = 512
PAGE_DATA_SIZE = 496
SLOT_SIZE = 64
DLIST_OFFSET = 0x4200
AMAP_FIRST = 0x4400
SECTION_SIZE = 0x3E000
SLOTS_PER_SECTION = SECTION_SIZE // SLOT_SIZE
PMAP_INTERVAL = 8
FMAP_FIRST_SECTION = 128
FMAP_INTERVAL = 496
FPMAP_FIRST_SECTION = 8192
FPMAP_INTERVAL = 31744
DLIST_MAX_ENTRIES = 119

# Page types, [MS-PST] 2.2.2.7.1
PTYPE_BBT = 0x80
PTYPE_NBT = 0x81
PTYPE_FMAP = 0x82
PTYPE_PMAP = 0x83
PTYPE_AMAP = 0x84
PTYPE_FPMAP = 0x85
PTYPE_DL = 0x86

# Blocks, [MS-PST] 2.2.2.8
BLOCK_TRAILER_SIZE = 16
BLOCK_MAX_SIZE = 8192
BLOCK_MAX_DATA = BLOCK_MAX_SIZE - BLOCK_TRAILER_SIZE
XBLOCK_MAX_ENTRIES = 1021
SLBLOCK_MAX_ENTRIES = 340
SIBLOCK_MAX_ENTRIES = 510

# BTree pages, [MS-PST] 2.2.2.7.7
BT_MAX_LEVEL = 8
BT_ENTRIES_SIZE = 488
BT_BRANCH_ENTRY_SIZE = 24
BT_BRANCH_MAX_ENTRIES = 20
BBT_LEAF_ENTRY_SIZE = 24
BBT_LEAF_MAX_ENTRIES = 20
NBT_LEAF_ENTRY_SIZE = 32
NBT_LEAF_MAX_ENTRIES = 15

CRYPT_NONE = 0x00
CRYPT_PERMUTE = 0x01
CRYPT_CYCLIC = 0x02

# Default cap on the number of lines printed per code
DEFAULT_LINES_PER_CODE = 20

# Maximum nesting of subnode trees that is followed: 2 for every message
# that is embedded in another one, of which there are at most 32, and 2 for
# an attachment of the innermost message and its data
MAX_SUBNODE_DEPTH = 66

# Maximum number of internal blocks of one data tree or of one subnode tree
# that are followed below one another. [MS-PST] 2.2.2.8.3 allows 2: an
# XXBLOCK above XBLOCKs, an SIBLOCK above SLBLOCKs. Blocks at a wrong level
# are still followed, so that one fault is reported once, but only this far
MAX_TREE_DEPTH = 4

# The named tolerances of this level: what files written by Outlook or by
# other products contain although [MS-PST] rules it out for a new file
TOLERANCES = collections.OrderedDict(
    (
        (
            "H.RESERVED",
            "reserved or unused header field is not zero; Outlook keeps private "
            "data there ([MS-PST] 2.2.2.6 <9> to <13>)",
        ),
        (
            "H.FMAP-CONTENT",
            "rgbFM is not 0xFF; older Outlook versions maintain the header FMap",
        ),
        (
            "H.FMAP-LOW",
            "a byte of rgbFM is below the longest free run of its AMap (at most "
            '255 slots); SCANPST: "AMap page <@...> has csFree of ..., but '
            'should have ...". It accepts a byte that is too high, such as '
            "0xFF; Outlook leaves bytes behind that are too low",
        ),
        (
            "H.FPMAP-CONTENT",
            "rgbFP is not 0xFF; older Outlook versions maintain the header FPMap",
        ),
        (
            "H.AMAP-VALID1",
            "fAMapValid is 1 (VALID_AMAP1), which [MS-PST] 2.2.2.6 lists as "
            "deprecated; older Outlook versions write it, newer ones write 2",
        ),
        (
            "H.AMAP-FREE",
            "cbAMapFree differs from the free space of the AMaps; SCANPST: "
            '"Computed cbAMapFree of ..., but header has ...". Seen in files '
            "of Outlook that are otherwise consistent",
        ),
        (
            "H.NID-COUNTER-SUBNODE",
            'a subnode NID lies above rgnid of its type; SCANPST: "Header NID '
            'high-water mark has incorrect value". [MS-PST] 2.2.2.1 does not '
            "say that subnode NIDs come from the header counters, and files of "
            "Outlook have such subnodes",
        ),
        (
            "P.AMAP-LEAK",
            "slots allocated in an AMap belong to no page or block; lost space "
            "that readers ignore",
        ),
        (
            "P.PMAP-FREE-PAGES",
            "PMap pages hold free pages and cbPMapFree is not 0; older Outlook "
            "versions set pages aside for the BTrees",
        ),
        (
            "P.FMAP-CONTENT",
            "FMap byte differs from the longest free run of its AMap; FMaps are "
            "deprecated and written as 0xFF or left outdated",
        ),
        (
            "P.FMAP-LOW",
            "a byte of an FMap page is below the longest free run of its AMap "
            '(at most 255 slots); SCANPST: "AMap page <@...> has csFree of ..., '
            'but should have ...". It accepts a byte that is too high, such as '
            "0xFF; Outlook leaves bytes behind that are too low",
        ),
        (
            "P.FPMAP-CONTENT",
            "FPMap page is not 0xFF; older Outlook versions maintain it",
        ),
        (
            "D.INVALID",
            "the DList page is zero or has no valid type or CRC; readers rebuild "
            "it ([MS-PST] 2.2.2.7.4.2)",
        ),
        (
            "D.STALE",
            "the DList page carries a bid below bidNextP: it was not rewritten "
            "with the last allocations",
        ),
        ("D.STALE-CONTENT", "an outdated DList disagrees with the AMaps"),
        ("D.PADDING", "wPadding or rgPadding of the DList page is not zero"),
        ("B.PAGE-PADDING", "BTPAGE dwPadding is not zero"),
        (
            "B.BBTENTRY-PADDING",
            "BBTENTRY dwPadding is not zero; Outlook leaves data there",
        ),
        (
            "B.NBTENTRY-PADDING",
            "NBTENTRY dwPadding is not zero; Outlook writes 2 ([MS-PST] 3.4)",
        ),
        (
            "B.BID-RESERVED-REF",
            "a reference to a block has the reserved bit 0 set; Outlook uses it "
            "internally ([MS-PST] 2.2.2.2 <4>)",
        ),
        (
            "B.UNREFERENCED",
            "a block with cRef 1 is not reachable from the NBT; it awaits its "
            'release (SCANPST: "Couldn\'t find BBT entry in the RBT")',
        ),
        ("K.SLBLOCK-PADDING", "SLBLOCK dwPadding is not zero"),
        ("K.SIBLOCK-PADDING", "SIBLOCK dwPadding is not zero"),
        (
            "K.SUBNODE-NID-RANGE",
            "the upper 32 bits of a subnode NID are not zero; Outlook leaves "
            "data there",
        ),
    )
)

_PAGE_TRAILER = struct.Struct("<BBHIQ")
_BLOCK_TRAILER = struct.Struct("<HHIQ")
_BT_FOOTER = struct.Struct("<BBBBI")
_BTENTRY = struct.Struct("<QQQ")
_BBTENTRY = struct.Struct("<QQHHI")
_NBTENTRY = struct.Struct("<QQQII")
_SLENTRY = struct.Struct("<QQQ")
_SIENTRY = struct.Struct("<QQ")
_TREE_HEADER = struct.Struct("<BBHI")

# mpbbCrypt of [MS-PST] 5.1: mpbbR (encode), mpbbS, mpbbI (decode)
_MPBB_CRYPT = bytes(
    bytearray.fromhex(
        "41361362a8216ebbf416cc047f64e85d1ef2cb2a74c55e35d295479e962d9a88"
        "4c7d843fdbac31b6485ff6c4d8398be7233b388ec8c1df25b120a546604e9cfb"
        "aad35651457c550007c92b9d859b09a08fadb30f63ab894bd7a7155a716642bf"
        "264a6b98faea7753b270052cfd593a867ece06eb827857c78d43afb41cd45bcd"
        "e2e9274fc3087280cfb0eff5286dbe304d3492d50e3c2232e5e4f99fc2d10a81"
        "12e1ee918376e397e6618a1779a4b7dc907a5c8c02a6ca69de501a1193b95287"
        "58fced1d37491b6ae0293399bd6cd994f340546ff0c673b8d63e6518441fdd67"
        "10f10c19ecae03a1147ba90bfff8a3c0a201f72ebc2468750dfeba2fb5d0da3d"
        "14530f56b3c87a9ceb65481716159f02cc547c83000d0c0ba262a876dbd9edc7"
        "c5a4dcac8574d6d0a79bae9a967166c36399b8dd73928e847da55ed15d93b157"
        "5150808952944f4e0a6bbc8d7f6e47464140440111cb033ff7f4e1a98f3c3af9"
        "fbf0193082092ec99da08649ee6f4d6dc42d813425871b88aafc06a11238fd4c"
        "4272641337246a757743ffe6b44b365ce4d8353d45b92cecb7312b290768a30e"
        "697b189e2139be281a5b78f523ca2ab0af3efe048ce7e5983295d3f64ae8a6ea"
        "e9f3d52f7020f21f0567ad5510cecde3273bdabad7c226d4911dd21c2233f8fa"
        "f15aefcf90b68bb5bdc0bf08971e6ce261e0c6c159abbb58de5fdf60797eb28a"
        "47f1b4e60b6a7248854e9eebe2f89453e0bba002e85a09abdbe3bac67cc310dd"
        "39059630f53760828cc9134a6b1df3fb8f2697ca911701c4322d6e3195ffd923"
        "d1005e79dc443b1a28c5615720903d83b943be67d2464276c06d5b7eb20f1629"
        "3ca903540dda5ddff6b7c762cd8d06d3695c86d614f7a56675acb1e94521700c"
        "879f74a4224c6fbf1f56aa2eb3783350b0a392bccf191ca763cb1e4d3e4b1b9b"
        "4fe7f0eead3ab55904ea40552551e57a893868527bfc27aed7bdfa07f4cc8e5f"
        "ef359c842b15d5773449b6120a7f7188fd9d18417d93d8582ccefe24afdeb836"
        "c8a180a69998a82f0e816573e4c2a28ad4e111d0088b2af2ed9a643fc16cf9ec"
    )
)
_MPBB_R = _MPBB_CRYPT[0:256]
_MPBB_S = _MPBB_CRYPT[256:512]
_MPBB_I = _MPBB_CRYPT[512:768]


def compute_crc(data):
    """Computes the CRC of [MS-PST] 5.3: CRC-32 with seed 0 and no final
    inversion."""
    return (zlib.crc32(data, 0xFFFFFFFF) ^ 0xFFFFFFFF) & 0xFFFFFFFF


def compute_sig(ib, bid):
    """Computes the page or block signature of [MS-PST] 5.5."""
    value = (ib ^ bid) & 0xFFFFFFFF
    return ((value >> 16) ^ value) & 0xFFFF


def crypt_permute(data, encode):
    """Encodes or decodes data with NDB_CRYPT_PERMUTE, [MS-PST] 5.1."""
    return bytes(data).translate(_MPBB_R if encode else _MPBB_I)


def crypt_cyclic(data, key):
    """Encodes or decodes data with NDB_CRYPT_CYCLIC, [MS-PST] 5.2.

    The key is the lower 32 bits of the BID of the block.
    """
    result = bytearray(data)
    key &= 0xFFFFFFFF
    w = (key ^ (key >> 16)) & 0xFFFF
    for index, b in enumerate(result):
        low = w & 0xFF
        high = w >> 8
        b = _MPBB_R[(b + low) & 0xFF]
        b = _MPBB_S[(b + high) & 0xFF]
        b = _MPBB_I[(b - high) & 0xFF]
        result[index] = (b - low) & 0xFF
        w = (w + 1) & 0xFFFF
    return bytes(result)


def align64(size):
    """Rounds a size up to a multiple of 64."""
    return (size + 63) & ~63


def block_size(cb):
    """Returns the size on disk of a block with cb data bytes."""
    return align64(cb + BLOCK_TRAILER_SIZE)


def section_offset(index):
    """Returns the file offset of the AMap page of a section."""
    return AMAP_FIRST + index * SECTION_SIZE


def has_pmap(index):
    """Tells whether a section starts with a PMap page behind the AMap."""
    return index % PMAP_INTERVAL == 0


def has_fmap(index):
    """Tells whether a section holds an FMap page."""
    return (
        index >= FMAP_FIRST_SECTION
        and (index - FMAP_FIRST_SECTION) % FMAP_INTERVAL == 0
    )


def has_fpmap(index):
    """Tells whether a section holds an FPMap page."""
    return (
        index >= FPMAP_FIRST_SECTION
        and (index - FPMAP_FIRST_SECTION) % FPMAP_INTERVAL == 0
    )


def _count_bits(data):
    """Counts the 1 bits of a byte string."""
    value = int.from_bytes(data, "big")
    try:
        return value.bit_count()
    except AttributeError:
        return bin(value).count("1")


def _longest_free_run(bitmap):
    """Returns the longest run of 0 bits of an AMap in slot order."""
    bits = bin(int.from_bytes(b"\x01" + bytes(bitmap), "big"))[3:]
    return max(len(run) for run in bits.split("1"))


class NdbError(Exception):
    """Raised by the access functions when a structure cannot be read."""


class Report(object):
    """Collects violations, warnings and measurements.

    A violation is an invariant of the file format that does not hold.

    A tolerance is a named deviation that files written by Outlook or by
    other products contain and that readers cope with, but that a newly
    written file must not contain. By default a tolerance is a violation.
    In tolerant mode, or if its code is in the set of allowed codes, it is
    a warning.
    """

    def __init__(
        self,
        stream=None,
        lines_per_code=DEFAULT_LINES_PER_CODE,
        tolerant=False,
        allowed=(),
        show_warnings=True,
    ):
        self.stream = stream if stream is not None else sys.stdout
        self.lines_per_code = lines_per_code
        self.tolerant = tolerant
        self.allowed = frozenset(allowed)
        self.show_warnings = show_warnings
        self.violations = 0
        self.warnings = 0
        self.violation_codes = collections.OrderedDict()
        self.warning_codes = collections.OrderedDict()
        self.fatal = False

    def _emit(self, prefix, codes, code, where, message, visible):
        count = codes.get(code, 0) + 1
        codes[code] = count
        if not visible:
            return
        if self.lines_per_code and count > self.lines_per_code:
            if count == self.lines_per_code + 1:
                self.stream.write(
                    "%s %s: further lines of this kind are not shown\n" % (prefix, code)
                )
            return
        self.stream.write("%s %s %s: %s\n" % (prefix, code, where, message))

    def error(self, code, where, message):
        """Reports a violated invariant."""
        self.violations += 1
        self._emit("E", self.violation_codes, code, where, message, True)

    def warn(self, code, where, message):
        """Reports a named tolerance: a violation, unless the report is
        tolerant or the code is allowed."""
        if not self.tolerant and code not in self.allowed:
            self.error(code, where, message)
            return
        self.warnings += 1
        self._emit("W", self.warning_codes, code, where, message, self.show_warnings)

    def abort(self, code, where, message):
        """Reports a violation after which the file cannot be checked."""
        self.fatal = True
        self.error(code, where, message)

    def measure(self, name, text):
        """Prints a measurement."""
        self.stream.write("M %s: %s\n" % (name, text))

    def has(self, code):
        """Tells whether a code was reported, as violation or warning."""
        return code in self.violation_codes or code in self.warning_codes


class NdbFile(object):
    """A PST file at the NDB layer.

    check() validates the file and builds the block and node indexes. After
    it has returned without Report.fatal, the access functions can be used:

    nodes()               iterates over ( nid, bidData, bidSub, nidParent )
    node( nid )           returns ( bidData, bidSub, nidParent ) or None
    block( bid )          returns ( ib, cb, cRef ) or None
    read_block( bid )     returns the stored bytes of a block
    data_blocks( bid )    returns the BIDs of the external blocks of a data
                          tree in order
    read_data( bid )      returns the decoded data of a data tree, one bytes
                          object per external block
    sub_nodes( bid )      returns the ( nid, bidData, bidSub ) of a subnode
                          tree in order

    The access functions raise NdbError on structures they cannot read.
    """

    def __init__(self, path):
        self.path = path
        self._file = open(path, "rb")
        self._file.seek(0, 2)
        self.size = self._file.tell()
        self.data = None
        if self.size > 0:
            self.data = mmap.mmap(self._file.fileno(), 0, access=mmap.ACCESS_READ)
        self.header = {}
        self.crypt_method = CRYPT_NONE
        self.sections = 0
        self.options = {}

        # Block index, ordered by BID
        self.block_bids = array.array("Q")
        self.block_offsets = array.array("Q")
        self.block_sizes = array.array("H")
        self.block_crefs = array.array("H")
        self.block_references = None
        self.block_states = None

        # Node index, ordered by NID
        self.node_nids = array.array("Q")
        self.node_data_bids = array.array("Q")
        self.node_sub_bids = array.array("Q")
        self.node_parents = array.array("L")

        # Offsets of the BT pages reachable from the roots
        self.page_offsets = array.array("Q")
        self.max_page_bid = 0

        # BTrees of which a page could not be read: what follows from
        # their missing entries is not reported
        self._damaged = set()

        self._expected = None
        self._tree_totals = {}
        self._sub_node_max = [0] * 32
        self._fill = collections.OrderedDict()
        self._leaf_crefs = collections.Counter()

    def close(self):
        """Releases the mapping and the file."""
        if self.data is not None:
            self.data.close()
            self.data = None
        if self._file is not None:
            self._file.close()
            self._file = None

    def __enter__(self):
        return self

    def __exit__(self, exc_type, exc_value, traceback):
        self.close()
        return False

    # ------------------------------------------------------------------
    # Access functions

    def nodes(self):
        """Iterates over the nodes of the NBT in NID order."""
        for index in range(len(self.node_nids)):
            yield (
                self.node_nids[index],
                self.node_data_bids[index],
                self.node_sub_bids[index],
                self.node_parents[index],
            )

    def node(self, nid):
        """Returns ( bidData, bidSub, nidParent ) of a node or None."""
        index = bisect.bisect_left(self.node_nids, nid)
        if index >= len(self.node_nids) or self.node_nids[index] != nid:
            return None
        return (
            self.node_data_bids[index],
            self.node_sub_bids[index],
            self.node_parents[index],
        )

    def _block_index(self, bid):
        bid &= ~1
        index = bisect.bisect_left(self.block_bids, bid)
        if index >= len(self.block_bids) or self.block_bids[index] != bid:
            return -1
        return index

    def block(self, bid):
        """Returns ( ib, cb, cRef ) of a block or None."""
        index = self._block_index(bid)
        if index < 0:
            return None
        return (
            self.block_offsets[index],
            self.block_sizes[index],
            self.block_crefs[index],
        )

    def read_block(self, bid):
        """Returns the bytes of a block as stored, without trailer."""
        entry = self.block(bid)
        if entry is None:
            raise NdbError("block 0x%x is not in the BBT" % bid)
        ib, cb, _ = entry
        if cb < 1 or cb > BLOCK_MAX_DATA or ib + block_size(cb) > self.size:
            raise NdbError("block 0x%x has no valid extent" % bid)
        return self.data[ib : ib + cb]

    def decode(self, bid, data):
        """Decodes the data of an external block."""
        if self.crypt_method == CRYPT_PERMUTE:
            return crypt_permute(data, False)
        if self.crypt_method == CRYPT_CYCLIC:
            return crypt_cyclic(data, bid)
        return bytes(data)

    def data_blocks(self, bid):
        """Returns the BIDs of the external blocks of a data tree."""
        if bid == 0:
            return []
        if not bid & 2:
            return [bid]
        data = self.read_block(bid)
        if len(data) < 8:
            raise NdbError("data tree block 0x%x is too small" % bid)
        btype, level, count, _ = _TREE_HEADER.unpack_from(data, 0)
        if btype != 1 or level not in (1, 2) or 8 + 8 * count > len(data):
            raise NdbError("block 0x%x is not an XBLOCK or XXBLOCK" % bid)
        children = struct.unpack_from("<%dQ" % count, data, 8)
        if level == 1:
            return list(children)
        result = []
        for child in children:
            if not child & 2:
                raise NdbError(
                    "XXBLOCK 0x%x refers to external block 0x%x" % (bid, child)
                )
            data = self.read_block(child)
            if len(data) < 8:
                raise NdbError("data tree block 0x%x is too small" % child)
            btype, level, count, _ = _TREE_HEADER.unpack_from(data, 0)
            if btype != 1 or level != 1 or 8 + 8 * count > len(data):
                raise NdbError("block 0x%x is not an XBLOCK" % child)
            result.extend(struct.unpack_from("<%dQ" % count, data, 8))
        return result

    def read_data(self, bid):
        """Returns the decoded data of a data tree as a list of bytes
        objects, one per external block."""
        return [
            self.decode(leaf, self.read_block(leaf)) for leaf in self.data_blocks(bid)
        ]

    def sub_nodes(self, bid):
        """Returns the ( nid, bidData, bidSub ) of a subnode tree."""
        if bid == 0:
            return []
        data = self.read_block(bid)
        if len(data) < 8:
            raise NdbError("subnode block 0x%x is too small" % bid)
        btype, level, count, _ = _TREE_HEADER.unpack_from(data, 0)
        if btype != 2 or level not in (0, 1):
            raise NdbError("block 0x%x is not an SLBLOCK or SIBLOCK" % bid)
        result = []
        if level == 0:
            if 8 + 24 * count > len(data):
                raise NdbError("SLBLOCK 0x%x is truncated" % bid)
            for index in range(count):
                nid, data_bid, sub_bid = _SLENTRY.unpack_from(data, 8 + 24 * index)
                result.append((nid & 0xFFFFFFFF, data_bid, sub_bid))
            return result
        if 8 + 16 * count > len(data):
            raise NdbError("SIBLOCK 0x%x is truncated" % bid)
        for index in range(count):
            _, child = _SIENTRY.unpack_from(data, 8 + 16 * index)
            leaf = self.read_block(child)
            if len(leaf) < 8:
                raise NdbError("subnode block 0x%x is too small" % child)
            btype, level, entries, _ = _TREE_HEADER.unpack_from(leaf, 0)
            if btype != 2 or level != 0 or 8 + 24 * entries > len(leaf):
                raise NdbError("block 0x%x is not an SLBLOCK" % child)
            for entry in range(entries):
                nid, data_bid, sub_bid = _SLENTRY.unpack_from(leaf, 8 + 24 * entry)
                result.append((nid & 0xFFFFFFFF, data_bid, sub_bid))
        return result

    # ------------------------------------------------------------------
    # Checks

    def check(self, report, check_block_crc=True, measure=False):
        """Checks every NDB invariant and builds the indexes.

        check_block_crc can be cleared to skip the CRC of the block data,
        which is the only check that reads the whole file. measure prints
        the BT page fill histogram, the form of the DList, the reference
        counts of SLBLOCKs below SIBLOCKs and the FMap pages.
        """
        self.options = {"check_block_crc": check_block_crc, "measure": measure}
        if not self._check_header(report):
            return
        self._expected = bytearray(self.sections * PAGE_DATA_SIZE)
        self._mark_map_pages()
        self._walk_tree(report, "BBT")
        self._walk_tree(report, "NBT")
        self._check_blocks(report)
        self._check_references(report)
        self._check_counters(report)
        free_slots = self._check_maps(report)
        self._check_density_list(report, free_slots)
        if measure:
            self._print_measurements(report)

    def _check_header(self, report):
        """Checks the HEADER and ROOT, [MS-PST] 2.2.2.6 and 2.2.2.5."""
        where = "header"
        if self.size < HEADER_SIZE:
            report.abort(
                "H.SIZE",
                where,
                "file of %d bytes is too small for a header" % (self.size),
            )
            return False
        data = self.data[0:HEADER_SIZE]
        if data[0:4] != b"!BDN":
            report.abort("H.MAGIC", where, "dwMagic is not '!BDN'")
            return False
        (
            crc_partial,
            magic_client,
            version,
            client_version,
            platform_create,
            platform_access,
            reserved1,
            reserved2,
            bid_unused,
            bid_next_page,
            unique,
        ) = struct.unpack_from("<I2sHHBBIIQQI", data, 4)
        node_counters = struct.unpack_from("<32I", data, 44)
        (unused,) = struct.unpack_from("<Q", data, 172)
        (
            root_reserved,
            file_eof,
            amap_last,
            amap_free,
            pmap_free,
            nbt_bid,
            nbt_ib,
            bbt_bid,
            bbt_ib,
            amap_valid,
            root_reserved2,
            root_reserved3,
            align,
        ) = struct.unpack_from("<IQQQQQQQQBBHI", data, 180)
        sentinel, crypt_method, reserved, bid_next_block, crc_full = struct.unpack_from(
            "<BBHQI", data, 512
        )

        if magic_client != b"SM":
            report.error("H.CLIENT-MAGIC", where, "wMagicClient is not 'SM'")
        if version != 23:
            if version in (14, 15):
                kind = "an ANSI file"
            elif version == 36:
                kind = "a file with 4096 byte pages"
            else:
                kind = "an unknown format"
            report.abort(
                "H.VERSION",
                where,
                "wVer %d is %s, only Unicode files (wVer 23) are "
                "checked" % (version, kind),
            )
            return False
        if client_version != 19:
            report.error(
                "H.CLIENT-VERSION",
                where,
                "wVerClient is %d instead of 19" % client_version,
            )
        if platform_create != 1 or platform_access != 1:
            report.error(
                "H.PLATFORM",
                where,
                "bPlatformCreate %d, bPlatformAccess %d instead of "
                "1, 1" % (platform_create, platform_access),
            )
        if compute_crc(data[8:479]) != crc_partial:
            report.error(
                "H.CRC-PARTIAL",
                where,
                "dwCRCPartial is 0x%08x, computed 0x%08x"
                % (crc_partial, compute_crc(data[8:479])),
            )
        if compute_crc(data[8:524]) != crc_full:
            report.error(
                "H.CRC-FULL",
                where,
                "dwCRCFull is 0x%08x, computed 0x%08x"
                % (crc_full, compute_crc(data[8:524])),
            )
        for name, value in (
            ("dwReserved1", reserved1),
            ("dwReserved2", reserved2),
            ("bidUnused", bid_unused),
            ("qwUnused", unused),
            ("ROOT.dwReserved", root_reserved),
            ("ROOT.bReserved", root_reserved2),
            ("ROOT.wReserved", root_reserved3),
            ("dwAlign", align),
            ("rgbReserved", reserved),
            ("rgbReserved2, bReserved", int.from_bytes(data[528:532], "little")),
            ("rgbReserved3", int.from_bytes(data[532:564], "little")),
        ):
            if value != 0:
                report.warn(
                    "H.RESERVED", where, "%s is 0x%x instead of 0" % (name, value)
                )
        if data[256:384] != b"\xff" * 128:
            report.warn("H.FMAP-CONTENT", where, "rgbFM is not filled with 0xFF")
        if data[384:512] != b"\xff" * 128:
            report.warn("H.FPMAP-CONTENT", where, "rgbFP is not filled with 0xFF")
        if sentinel != 0x80:
            report.error(
                "H.SENTINEL", where, "bSentinel is 0x%02x instead of 0x80" % sentinel
            )
        if crypt_method not in (CRYPT_NONE, CRYPT_PERMUTE, CRYPT_CYCLIC):
            report.error(
                "H.CRYPT-METHOD",
                where,
                "bCryptMethod 0x%02x is not 0, 1 or 2" % (crypt_method),
            )

        self.sections = 0
        if self.size > AMAP_FIRST:
            self.sections = (self.size - AMAP_FIRST + SECTION_SIZE - 1) // SECTION_SIZE
        if (
            self.size < AMAP_FIRST + SECTION_SIZE
            or (self.size - AMAP_FIRST) % SECTION_SIZE != 0
        ):
            report.error(
                "H.FILE-SIZE",
                where,
                "file size 0x%x is not 0x4400 + N * 0x3e000 with N >= 1" % self.size,
            )
        if file_eof != self.size:
            report.error(
                "H.EOF",
                where,
                "ibFileEof is 0x%x, the file size is 0x%x" % (file_eof, self.size),
            )
        if amap_last != self.size - SECTION_SIZE:
            report.error(
                "H.AMAP-LAST",
                where,
                "ibAMapLast is 0x%x instead of 0x%x"
                % (amap_last, self.size - SECTION_SIZE),
            )
        if amap_valid == 1:
            report.warn(
                "H.AMAP-VALID1", where, "fAMapValid is 1 (VALID_AMAP1) instead of 2"
            )
        elif amap_valid != 2:
            report.error(
                "H.AMAP-VALID", where, "fAMapValid is %d instead of 2" % amap_valid
            )

        self.header = {
            "bidNextP": bid_next_page,
            "bidNextB": bid_next_block,
            "dwUnique": unique,
            "rgnid": node_counters,
            "ibFileEof": file_eof,
            "ibAMapLast": amap_last,
            "cbAMapFree": amap_free,
            "cbPMapFree": pmap_free,
            "BREFNBT": (nbt_bid, nbt_ib),
            "BREFBBT": (bbt_bid, bbt_ib),
            "fAMapValid": amap_valid,
            "bCryptMethod": crypt_method,
        }
        self.crypt_method = crypt_method
        if self.sections == 0:
            report.abort("H.FILE-SIZE", where, "the file has no data section")
            return False
        return True

    def _prefix_size(self, index):
        """Returns the size of the allocation pages at the start of a
        section."""
        size = PAGE_SIZE
        if has_pmap(index):
            size += PAGE_SIZE
        if has_fmap(index) or has_fpmap(index):
            size += PAGE_SIZE
        return size

    def _mark(self, ib, size):
        """Marks the slots of an allocation in the expected AMap.

        Returns False if one of the slots was marked already.
        """
        bitmap = self._expected
        first = (ib - AMAP_FIRST) >> 6
        last = first + (size >> 6)
        first_byte, first_bit = divmod(first, 8)
        last_byte, last_bit = divmod(last, 8)
        free = True
        if first_byte == last_byte:
            mask = (0xFF >> first_bit) & ~(0xFF >> last_bit) & 0xFF
            if bitmap[first_byte] & mask:
                free = False
            bitmap[first_byte] |= mask
            return free
        if first_bit:
            mask = 0xFF >> first_bit
            if bitmap[first_byte] & mask:
                free = False
            bitmap[first_byte] |= mask
            first_byte += 1
        if last_byte > first_byte:
            count = last_byte - first_byte
            if bitmap.count(0, first_byte, last_byte) != count:
                free = False
            bitmap[first_byte:last_byte] = b"\xff" * count
        if last_bit:
            mask = ~(0xFF >> last_bit) & 0xFF
            if bitmap[last_byte] & mask:
                free = False
            bitmap[last_byte] |= mask
        return free

    def _mark_map_pages(self):
        """Marks the allocation pages of every section."""
        for index in range(self.sections):
            self._mark(section_offset(index), self._prefix_size(index))

    def _in_file(self, ib, size):
        return ib >= AMAP_FIRST and ib + size <= self.size

    def _check_page_trailer(self, report, ib, ptype, where, prefix):
        """Checks the PAGETRAILER of the page at ib, [MS-PST] 2.2.2.7.1.

        Returns ( usable, bid ). The page is not usable if its type is not
        the expected one.
        """
        data = self.data[ib : ib + PAGE_SIZE]
        page_type, type_repeat, sig, crc, bid = _PAGE_TRAILER.unpack_from(
            data, PAGE_DATA_SIZE
        )
        if page_type != ptype or type_repeat != ptype:
            report.error(
                prefix + ".TYPE",
                where,
                "ptype 0x%02x, ptypeRepeat 0x%02x instead of "
                "0x%02x" % (page_type, type_repeat, ptype),
            )
            return False, bid
        computed = compute_crc(data[0:PAGE_DATA_SIZE])
        if crc != computed:
            report.error(
                prefix + ".CRC",
                where,
                "dwCRC is 0x%08x, computed 0x%08x" % (crc, computed),
            )
        if ptype in (PTYPE_BBT, PTYPE_NBT, PTYPE_DL):
            computed = compute_sig(ib, bid)
            if sig != computed:
                report.error(
                    prefix + ".SIG",
                    where,
                    "wSig is 0x%04x, computed 0x%04x for bid "
                    "0x%x" % (sig, computed, bid),
                )
        else:
            if sig != 0:
                report.error(
                    prefix + ".SIG", where, "wSig is 0x%04x instead of 0" % sig
                )
            if bid != ib:
                report.error(
                    prefix + ".BID",
                    where,
                    "bid is 0x%x instead of the page offset" % bid,
                )
        return True, bid

    def _walk_tree(self, report, kind):
        """Walks the NBT or the BBT from its root, [MS-PST] 2.2.2.7.7."""
        if kind == "BBT":
            ptype = PTYPE_BBT
            root_bid, root_ib = self.header["BREFBBT"]
            leaf_size, leaf_max = BBT_LEAF_ENTRY_SIZE, BBT_LEAF_MAX_ENTRIES
            root_code = "H.ROOT-BBT"
        else:
            ptype = PTYPE_NBT
            root_bid, root_ib = self.header["BREFNBT"]
            leaf_size, leaf_max = NBT_LEAF_ENTRY_SIZE, NBT_LEAF_MAX_ENTRIES
            root_code = "H.ROOT-NBT"
        data = self.data
        visited = set()
        last_key = -1
        ordered = True
        fill_leaf = collections.Counter()
        fill_branch = collections.Counter()

        # ( ib, bid, expected level, key of the referring entry )
        stack = [(root_ib, root_bid, None, None)]
        while stack:
            ib, entry_bid, expected_level, entry_key = stack.pop()
            is_root = expected_level is None
            where = "%s page @0x%x" % (kind, ib)
            if ib % PAGE_SIZE != 0:
                report.error("P.ALIGN", where, "page offset is not a multiple of 512")
                self._damaged.add(kind)
                continue
            if not self._in_file(ib, PAGE_SIZE):
                report.error("P.RANGE", where, "page lies outside the data sections")
                self._damaged.add(kind)
                continue
            if ib in visited:
                report.error("B.CYCLE", where, "page is referenced more than once")
                self._damaged.add(kind)
                continue
            visited.add(ib)
            usable, bid = self._check_page_trailer(report, ib, ptype, where, "P")
            if not usable:
                self._damaged.add(kind)
                continue
            if bid != entry_bid:
                if is_root:
                    report.error(
                        root_code,
                        where,
                        "the root BREF has bid 0x%x, the page "
                        "trailer 0x%x" % (entry_bid, bid),
                    )
                else:
                    report.error(
                        "B.BACK-POINTER",
                        where,
                        "the BTENTRY has bid 0x%x, the page "
                        "trailer 0x%x" % (entry_bid, bid),
                    )
            if not self._mark(ib, PAGE_SIZE):
                report.error("P.OVERLAP", where, "page overlaps another page")
            self.page_offsets.append(ib)
            if bid > self.max_page_bid:
                self.max_page_bid = bid

            count, count_max, entry_size, level, padding = _BT_FOOTER.unpack_from(
                data, ib + BT_ENTRIES_SIZE
            )
            if padding != 0:
                report.warn(
                    "B.PAGE-PADDING",
                    where,
                    "BTPAGE dwPadding is 0x%x instead of 0" % (padding),
                )
            if is_root:
                if level > BT_MAX_LEVEL:
                    report.error(
                        "B.LEVEL", where, "cLevel %d exceeds %d" % (level, BT_MAX_LEVEL)
                    )
                    self._damaged.add(kind)
                    continue
            elif level != expected_level:
                report.error(
                    "B.LEVEL",
                    where,
                    "cLevel is %d, the depth below the root "
                    "requires %d" % (level, expected_level),
                )
                self._damaged.add(kind)
                continue
            if level == 0:
                good_size, good_max = leaf_size, leaf_max
            else:
                good_size, good_max = (BT_BRANCH_ENTRY_SIZE, BT_BRANCH_MAX_ENTRIES)
            if entry_size != good_size or count_max != good_max:
                report.error(
                    "B.ENTRY-SIZE",
                    where,
                    "cbEnt %d, cEntMax %d instead of %d, %d at "
                    "cLevel %d" % (entry_size, count_max, good_size, good_max, level),
                )
                self._damaged.add(kind)
                continue
            if count > count_max:
                report.error(
                    "B.COUNT", where, "cEnt %d exceeds cEntMax %d" % (count, count_max)
                )
                self._damaged.add(kind)
                continue
            if count == 0 and not is_root:
                report.error("B.COUNT", where, "page without entries below the root")
                self._damaged.add(kind)
                continue
            (fill_leaf if level == 0 else fill_branch)[count] += 1

            if level > 0:
                children = []
                previous = -1
                for index in range(count):
                    key, child_bid, child_ib = _BTENTRY.unpack_from(
                        data, ib + index * BT_BRANCH_ENTRY_SIZE
                    )
                    if key <= previous:
                        report.error(
                            "B.KEY-ORDER",
                            where,
                            "BTENTRY %d has key 0x%x after "
                            "0x%x" % (index, key, previous),
                        )
                    previous = key
                    if index == 0 and entry_key is not None and key != entry_key:
                        report.error(
                            "B.FIRST-KEY",
                            where,
                            "first key is 0x%x, the BTENTRY of "
                            "the page has 0x%x" % (key, entry_key),
                        )
                    children.append((child_ib, child_bid, level - 1, key))
                stack.extend(reversed(children))
                continue

            for index in range(count):
                offset = ib + index * leaf_size
                if kind == "BBT":
                    key, block_ib, cb, cref, padding = _BBTENTRY.unpack_from(
                        data, offset
                    )
                else:
                    key, data_bid, sub_bid, parent, padding = _NBTENTRY.unpack_from(
                        data, offset
                    )
                if key <= last_key:
                    ordered = False
                    report.error(
                        "B.KEY-ORDER",
                        where,
                        "entry %d has key 0x%x after 0x%x" % (index, key, last_key),
                    )
                last_key = key
                if index == 0 and entry_key is not None and key != entry_key:
                    report.error(
                        "B.FIRST-KEY",
                        where,
                        "first key is 0x%x, the BTENTRY of the "
                        "page has 0x%x" % (key, entry_key),
                    )
                if kind == "BBT":
                    if padding != 0:
                        report.warn(
                            "B.BBTENTRY-PADDING",
                            where,
                            "BBTENTRY 0x%x has dwPadding 0x%x "
                            "instead of 0" % (key, padding),
                        )
                    if key & 1:
                        report.error(
                            "B.BID-RESERVED",
                            where,
                            "BBTENTRY 0x%x has the reserved bit 0 set" % key,
                        )
                    self.block_bids.append(key & ~1)
                    self.block_offsets.append(block_ib)
                    self.block_sizes.append(cb)
                    self.block_crefs.append(cref)
                else:
                    if padding != 0:
                        report.warn(
                            "B.NBTENTRY-PADDING",
                            where,
                            "NBTENTRY 0x%x has dwPadding 0x%x "
                            "instead of 0" % (key, padding),
                        )
                    if key >> 32:
                        report.error(
                            "B.NID-RANGE",
                            where,
                            "NBTENTRY key 0x%x exceeds 32 bits" % (key),
                        )
                    self.node_nids.append(key)
                    self.node_data_bids.append(data_bid)
                    self.node_sub_bids.append(sub_bid)
                    self.node_parents.append(parent)

        self._fill[kind] = (fill_leaf, fill_branch)
        if not ordered:
            self._sort_index(kind)

    def _sort_index(self, kind):
        """Restores the key order of an index that was read from pages
        with misplaced keys, so that lookups work."""
        if kind == "BBT":
            columns = [
                self.block_bids,
                self.block_offsets,
                self.block_sizes,
                self.block_crefs,
            ]
        else:
            columns = [
                self.node_nids,
                self.node_data_bids,
                self.node_sub_bids,
                self.node_parents,
            ]
        keys = columns[0]
        order = sorted(range(len(keys)), key=keys.__getitem__)
        for column in columns:
            values = array.array(column.typecode, (column[index] for index in order))
            del column[:]
            column.extend(values)

    def _check_blocks(self, report):
        """Checks the extent and trailer of every block of the BBT,
        [MS-PST] 2.2.2.8."""
        data = self.data
        check_crc = self.options.get("check_block_crc", True)
        for index in range(len(self.block_bids)):
            bid = self.block_bids[index]
            ib = self.block_offsets[index]
            cb = self.block_sizes[index]
            where = "block 0x%x @0x%x" % (bid, ib)
            if cb < 1 or cb > BLOCK_MAX_DATA:
                report.error("K.SIZE", where, "BBTENTRY cb %d is not in 1..8176" % cb)
                continue
            size = block_size(cb)
            if ib % SLOT_SIZE != 0:
                report.error("K.ALIGN", where, "block offset is not a multiple of 64")
                continue
            if not self._in_file(ib, size):
                report.error("K.RANGE", where, "block lies outside the data sections")
                continue
            if (ib - AMAP_FIRST) // SECTION_SIZE != (
                ib + size - 1 - AMAP_FIRST
            ) // SECTION_SIZE:
                report.error(
                    "K.SECTION",
                    where,
                    "block of %d bytes crosses a section boundary" % size,
                )
            if not self._mark(ib, size):
                report.error(
                    "K.OVERLAP",
                    where,
                    "block of %d bytes overlaps a page or another block" % size,
                )
            trailer_cb, sig, crc, trailer_bid = _BLOCK_TRAILER.unpack_from(
                data, ib + size - BLOCK_TRAILER_SIZE
            )
            if trailer_cb != cb:
                report.error(
                    "K.TRAILER-CB",
                    where,
                    "trailer cb is %d, BBTENTRY cb is %d" % (trailer_cb, cb),
                )
            if trailer_bid != bid:
                report.error(
                    "K.TRAILER-BID", where, "trailer bid is 0x%x" % trailer_bid
                )
            computed = compute_sig(ib, trailer_bid)
            if sig != computed:
                report.error(
                    "K.SIG", where, "wSig is 0x%04x, computed 0x%04x" % (sig, computed)
                )
            if check_crc:
                computed = compute_crc(data[ib : ib + cb])
                if crc != computed:
                    report.error(
                        "K.CRC",
                        where,
                        "dwCRC is 0x%08x, computed 0x%08x" % (crc, computed),
                    )

    # Block states of the reference walk
    _STATE_NEW = 0
    _STATE_BUSY = 1
    _STATE_DATA = 2
    _STATE_SUB = 3
    _STATE_BAD = 4

    def _reference(self, report, bid, where):
        """Counts a reference to a block. Returns its index or -1."""
        index = self._block_index(bid)
        if index < 0:
            if "BBT" not in self._damaged:
                report.error("B.UNRESOLVED", where, "bid 0x%x is not in the BBT" % bid)
            return -1
        if bid & 1:
            report.warn(
                "B.BID-RESERVED-REF",
                where,
                "reference 0x%x has the reserved bit 0 set" % bid,
            )
        self.block_references[index] += 1
        return index

    def _readable(self, index):
        cb = self.block_sizes[index]
        ib = self.block_offsets[index]
        return (
            1 <= cb <= BLOCK_MAX_DATA
            and ib % SLOT_SIZE == 0
            and self._in_file(ib, block_size(cb))
        )

    def _walk_data_tree(self, report, bid, where, top=True, depth=0):
        """Follows a reference to a data block or data tree, [MS-PST]
        2.2.2.8.3.1 and 2.2.2.8.3.2.

        The depth is the number of internal blocks of this tree above the
        block.

        Returns ( level, total size ) or None if the tree is damaged.
        """
        index = self._reference(report, bid, where)
        if index < 0:
            return None
        cb = self.block_sizes[index]
        if not bid & 2:
            return 0, cb
        bid &= ~1
        state = self.block_states[index]
        if state == self._STATE_DATA:
            return self._tree_totals.get(bid)
        if state != self._STATE_NEW:
            if state == self._STATE_SUB:
                report.error(
                    "K.BLOCK-TYPE",
                    where,
                    "block 0x%x is used as a data tree and as a subnode tree" % bid,
                )
            elif state == self._STATE_BUSY:
                report.error("K.CYCLE", where, "block 0x%x refers to itself" % bid)
            return None
        self.block_states[index] = self._STATE_BAD
        if not self._readable(index):
            return None
        if depth >= MAX_TREE_DEPTH:
            report.error(
                "K.TREE-DEPTH",
                where,
                "internal blocks of a data tree are nested deeper "
                "than %d" % MAX_TREE_DEPTH,
            )
            return None
        ib = self.block_offsets[index]
        here = "XBLOCK 0x%x @0x%x" % (bid, ib)
        if cb < 8:
            report.error("K.XBLOCK-SIZE", here, "cb %d is too small for a header" % cb)
            return None
        btype, level, count, total = _TREE_HEADER.unpack_from(self.data, ib)
        if btype != 1 or level not in (1, 2):
            report.error(
                "K.BLOCK-TYPE",
                here,
                "internal data block has btype 0x%02x, cLevel "
                "0x%02x instead of 01 01 or 01 02" % (btype, level),
            )
            return None
        if level == 2:
            here = "X" + here
        if count < 1 or count > XBLOCK_MAX_ENTRIES:
            report.error("K.XBLOCK-COUNT", here, "cEnt %d is not in 1..1021" % count)
            return None
        if cb != 8 + 8 * count:
            report.error(
                "K.XBLOCK-SIZE",
                here,
                "cb is %d, cEnt %d requires %d" % (cb, count, 8 + 8 * count),
            )
            if cb < 8 + 8 * count:
                return None
        self.block_states[index] = self._STATE_BUSY
        children = struct.unpack_from("<%dQ" % count, self.data, ib + 8)
        computed = 0
        damaged = False
        # What every entry but the last one holds: a full block below an
        # XBLOCK, a full XBLOCK of full blocks below an XXBLOCK
        full = BLOCK_MAX_DATA
        if level == 2:
            full *= XBLOCK_MAX_ENTRIES
        for position, child in enumerate(children):
            if level == 1 and child & 2:
                report.error(
                    "K.XBLOCK-CHILD",
                    here,
                    "entry 0x%x of an XBLOCK is an internal block" % child,
                )
                self._reference(report, child, here)
                damaged = True
                continue
            if level == 2 and not child & 2:
                report.error(
                    "K.XBLOCK-CHILD",
                    here,
                    "entry 0x%x of an XXBLOCK is an external block" % child,
                )
                self._reference(report, child, here)
                damaged = True
                continue
            result = self._walk_data_tree(report, child, here, False, depth + 1)
            if result is None:
                damaged = True
                continue
            if result[0] != level - 1:
                report.error(
                    "K.XBLOCK-CHILD",
                    here,
                    "entry 0x%x has cLevel %d" % (child, result[0]),
                )
                damaged = True
                continue
            if position + 1 < count and result[1] != full:
                report.error(
                    "K.XBLOCK-FILL",
                    here,
                    "entry %d (0x%x) holds %d bytes, every entry "
                    "but the last one holds %d" % (position, child, result[1], full),
                )
            computed += result[1]
        self.block_states[index] = self._STATE_DATA
        if damaged:
            return None
        if total != computed:
            report.error(
                "K.XBLOCK-TOTAL",
                here,
                "lcbTotal is %d, the blocks below hold %d bytes" % (total, computed),
            )
        self._tree_totals[bid] = (level, computed)
        return level, computed

    def _walk_sub_tree(self, report, bid, where, depth, below_index=None, tree_depth=0):
        """Follows a reference to a subnode tree, [MS-PST] 2.2.2.8.3.3.

        The depth is the nesting of subnode trees, the tree depth the number
        of internal blocks of this subnode tree above the block.

        Returns ( level, first NID, last NID ) or None if damaged.
        """
        index = self._reference(report, bid, where)
        if index < 0:
            return None
        if not bid & 2:
            report.error(
                "K.BLOCK-TYPE", where, "subnode tree 0x%x is an external block" % bid
            )
            return None
        bid &= ~1
        state = self.block_states[index]
        if state == self._STATE_SUB:
            return self._tree_totals.get(bid)
        if state != self._STATE_NEW:
            if state == self._STATE_DATA:
                report.error(
                    "K.BLOCK-TYPE",
                    where,
                    "block 0x%x is used as a data tree and as a subnode tree" % bid,
                )
            elif state == self._STATE_BUSY:
                report.error("K.CYCLE", where, "block 0x%x refers to itself" % bid)
            return None
        self.block_states[index] = self._STATE_BAD
        if not self._readable(index):
            return None
        if depth > MAX_SUBNODE_DEPTH:
            report.error(
                "K.SUBNODE-DEPTH",
                where,
                "subnode trees are nested deeper than %d" % (MAX_SUBNODE_DEPTH),
            )
            return None
        if tree_depth >= MAX_TREE_DEPTH:
            report.error(
                "K.TREE-DEPTH",
                where,
                "internal blocks of a subnode tree are nested "
                "deeper than %d" % MAX_TREE_DEPTH,
            )
            return None
        data = self.data
        ib = self.block_offsets[index]
        cb = self.block_sizes[index]
        here = "SLBLOCK 0x%x @0x%x" % (bid, ib)
        if cb < 8:
            report.error("K.SLBLOCK-SIZE", here, "cb %d is too small for a header" % cb)
            return None
        btype, level, count, padding = _TREE_HEADER.unpack_from(data, ib)
        if btype != 2 or level not in (0, 1):
            report.error(
                "K.BLOCK-TYPE",
                here,
                "subnode block has btype 0x%02x, cLevel 0x%02x "
                "instead of 02 00 or 02 01" % (btype, level),
            )
            return None
        if level == 1:
            here = "SIBLOCK 0x%x @0x%x" % (bid, ib)
            entry_size, count_max = 16, SIBLOCK_MAX_ENTRIES
        else:
            entry_size, count_max = 24, SLBLOCK_MAX_ENTRIES
        prefix = "K.SIBLOCK" if level == 1 else "K.SLBLOCK"
        if padding != 0:
            report.warn(
                prefix + "-PADDING", here, "dwPadding is 0x%x instead of 0" % padding
            )
        if count < 1 or count > count_max:
            report.error(
                prefix + "-COUNT", here, "cEnt %d is not in 1..%d" % (count, count_max)
            )
            return None
        if cb != 8 + entry_size * count:
            report.error(
                prefix + "-SIZE",
                here,
                "cb is %d, cEnt %d requires %d" % (cb, count, 8 + entry_size * count),
            )
            if cb < 8 + entry_size * count:
                return None
        if level == 0 and below_index is not None:
            self._leaf_crefs[self.block_crefs[index]] += 1
        self.block_states[index] = self._STATE_BUSY
        previous = -1
        first = None
        for entry in range(count):
            offset = ib + 8 + entry * entry_size
            if level == 0:
                nid, data_bid, sub_bid = _SLENTRY.unpack_from(data, offset)
            else:
                nid, child = _SIENTRY.unpack_from(data, offset)
            if nid >> 32:
                report.warn(
                    "K.SUBNODE-NID-RANGE",
                    here,
                    "subnode NID 0x%x exceeds 32 bits" % nid,
                )
                nid &= 0xFFFFFFFF
            if nid <= previous:
                report.error(
                    prefix + "-ORDER",
                    here,
                    "entry %d has NID 0x%x after 0x%x" % (entry, nid, previous),
                )
            if first is None:
                first = nid
            if level == 0:
                previous = nid
                if (nid >> 5) > self._sub_node_max[nid & 0x1F]:
                    self._sub_node_max[nid & 0x1F] = nid >> 5
                entry_where = "subnode 0x%x of %s" % (nid, here)
                if data_bid != 0:
                    self._walk_data_tree(report, data_bid, entry_where)
                if sub_bid != 0:
                    self._walk_sub_tree(report, sub_bid, entry_where, depth + 1)
                continue
            result = self._walk_sub_tree(
                report, child, here, depth, index, tree_depth + 1
            )
            if result is None:
                previous = nid
                continue
            if result[0] != 0:
                report.error(
                    "K.SIBLOCK-CHILD",
                    here,
                    "entry 0x%x refers to a block with cLevel "
                    "%d" % (child, result[0]),
                )
                previous = nid
                continue
            if result[1] != nid:
                report.error(
                    "K.SIBLOCK-KEY",
                    here,
                    "SIENTRY has NID 0x%x, SLBLOCK 0x%x starts "
                    "with 0x%x" % (nid, child, result[1]),
                )
            if result[1] <= previous and nid > previous:
                report.error(
                    "K.SIBLOCK-ORDER",
                    here,
                    "SLBLOCK 0x%x starts with NID 0x%x after "
                    "0x%x" % (child, result[1], previous),
                )
            previous = max(nid, result[2])
        self.block_states[index] = self._STATE_SUB
        self._tree_totals[bid] = (level, first, previous)
        return level, first, previous

    def _check_references(self, report):
        """Follows every reference from the NBT and compares the reference
        counts, [MS-PST] 2.2.2.7.7.3.1."""
        count = len(self.block_bids)
        self.block_references = array.array(
            "L", bytes(count * array.array("L").itemsize)
        )
        self.block_states = bytearray(count)
        for index in range(len(self.node_nids)):
            nid = self.node_nids[index]
            data_bid = self.node_data_bids[index]
            sub_bid = self.node_sub_bids[index]
            where = "node 0x%x" % nid
            if data_bid != 0:
                self._walk_data_tree(report, data_bid, where)
            if sub_bid != 0:
                self._walk_sub_tree(report, sub_bid, where, 0)

        if "NBT" in self._damaged:
            return
        for index in range(count):
            references = self.block_references[index]
            bid = self.block_bids[index]
            where = "block 0x%x @0x%x" % (bid, self.block_offsets[index])
            if references == 0:
                # A block that awaits its release has cRef 1,
                # [MS-PST] 2.2.2.7.7.3.1
                if self.block_crefs[index] == 1:
                    report.warn(
                        "B.UNREFERENCED",
                        where,
                        "block with cRef 1 is not reachable from "
                        "the NBT and was not released",
                    )
                else:
                    report.error(
                        "B.ORPHAN",
                        where,
                        "block of the BBT is not reachable from "
                        "the NBT (cRef %d)" % (self.block_crefs[index]),
                    )
                continue
            if self.block_crefs[index] != references + 1:
                report.error(
                    "B.CREF",
                    where,
                    "cRef is %d, the block has %d referrers"
                    % (self.block_crefs[index], references),
                )

    def _check_counters(self, report):
        """Checks the allocation counters of the header against the
        identifiers in use, [MS-PST] 2.2.2.6."""
        where = "header"
        header = self.header
        if len(self.block_bids) > 0:
            highest = max(self.block_bids)
            if (header["bidNextB"] >> 2) <= (highest >> 2):
                report.error(
                    "H.BID-NEXT-B",
                    where,
                    "bidNextB 0x%x is not above block 0x%x"
                    % (header["bidNextB"], highest),
                )
        if header["bidNextP"] <= self.max_page_bid:
            report.error(
                "H.BID-NEXT-P",
                where,
                "bidNextP 0x%x is not above page bid 0x%x"
                % (header["bidNextP"], self.max_page_bid),
            )
        highest = [0] * 32
        for nid in self.node_nids:
            if (nid >> 5) & 0x7FFFFFF > highest[nid & 0x1F]:
                highest[nid & 0x1F] = (nid >> 5) & 0x7FFFFFF
        counters = header["rgnid"]
        for node_type in range(32):
            if counters[node_type] < highest[node_type]:
                report.error(
                    "H.NID-COUNTER",
                    where,
                    "rgnid[0x%02x] is 0x%x, the NBT holds "
                    "nidIndex 0x%x"
                    % (node_type, counters[node_type], highest[node_type]),
                )
            elif counters[node_type] < self._sub_node_max[node_type]:
                report.warn(
                    "H.NID-COUNTER-SUBNODE",
                    where,
                    "rgnid[0x%02x] is 0x%x, a subnode has "
                    "nidIndex 0x%x"
                    % (node_type, counters[node_type], self._sub_node_max[node_type]),
                )

    def _check_map_page(self, report, ib, ptype, where):
        """Checks an allocation page that has a fixed position."""
        if ib + PAGE_SIZE > self.size:
            report.error("P.MAP-MISSING", where, "the file ends before the page")
            return False
        usable, _ = self._check_page_trailer(report, ib, ptype, where, "P")
        return usable

    def _check_maps(self, report):
        """Checks the AMap, PMap, FMap and FPMap pages, [MS-PST] 2.2.2.7.2,
        .3, .5, .6, and compares every AMap with the allocations found.

        Returns the list of free slot counts per section.
        """
        data = self.data
        expected = self._expected
        free_slots = []
        free_total = 0
        fmap_base = None
        fmap_bytes = None
        measure = self.options.get("measure", False)
        free_pages = 0
        for index in range(self.sections):
            ib = section_offset(index)
            if has_pmap(index):
                free_pages += self._check_pmap(report, index)
            where = "AMap %d @0x%x" % (index, ib)
            free = None
            if self._check_map_page(report, ib, PTYPE_AMAP, where):
                actual = data[ib : ib + PAGE_DATA_SIZE]
                free = SLOTS_PER_SECTION - _count_bits(actual)
                free_total += free
                wanted = expected[index * PAGE_DATA_SIZE : (index + 1) * PAGE_DATA_SIZE]
                if has_fpmap(index) and wanted[3] == 0 and actual[3] == 0xFF:
                    # The page behind an FPMap page may be reserved
                    wanted[3] = 0xFF
                if actual != wanted:
                    self._report_amap_difference(report, index, where, actual, wanted)
            free_slots.append(free)

            # The FMap of the first sections is in the header. SCANPST
            # reports a byte that is below the longest free run of the
            # AMap, not one that is above it
            if (
                index < FMAP_FIRST_SECTION
                and free is not None
                and data[256 + index] != 0xFF
            ):
                run = min(255, _longest_free_run(data[ib : ib + PAGE_DATA_SIZE]))
                if data[256 + index] < run:
                    report.warn(
                        "H.FMAP-LOW",
                        "header",
                        "rgbFM[%d] is %d, the longest free run of "
                        "AMap %d @0x%x is %d slots"
                        % (index, data[256 + index], index, ib, run),
                    )

            if has_fmap(index):
                if fmap_base is not None:
                    self._check_fmap(report, fmap_base, fmap_bytes)
                fmap_base = index
                fmap_bytes = bytearray(PAGE_DATA_SIZE)
            if fmap_base is not None and free is not None:
                fmap_bytes[index - fmap_base] = min(
                    255, _longest_free_run(data[ib : ib + PAGE_DATA_SIZE])
                )
            if has_fpmap(index):
                where = "FPMap @0x%x" % (ib + 2 * PAGE_SIZE)
                if self._check_map_page(report, ib + 2 * PAGE_SIZE, PTYPE_FPMAP, where):
                    page = data[
                        ib + 2 * PAGE_SIZE : ib + 2 * PAGE_SIZE + PAGE_DATA_SIZE
                    ]
                    if page != b"\xff" * PAGE_DATA_SIZE:
                        report.warn(
                            "P.FPMAP-CONTENT",
                            where,
                            "rgbFPMapBits is not filled with 0xFF",
                        )
        if fmap_base is not None:
            self._check_fmap(report, fmap_base, fmap_bytes)
        if measure and self.sections <= FMAP_FIRST_SECTION:
            report.measure("fmap", "no FMap page (%d sections)" % (self.sections))

        if self.header["cbAMapFree"] != free_total * SLOT_SIZE:
            report.warn(
                "H.AMAP-FREE",
                "header",
                "cbAMapFree is 0x%x, the AMaps have 0x%x free "
                "bytes" % (self.header["cbAMapFree"], free_total * SLOT_SIZE),
            )
        if self.header["cbPMapFree"] != free_pages * PAGE_SIZE:
            report.error(
                "H.PMAP-FREE",
                "header",
                "cbPMapFree is 0x%x, the PMaps have 0x%x free "
                "bytes" % (self.header["cbPMapFree"], free_pages * PAGE_SIZE),
            )
        elif free_pages != 0:
            report.warn(
                "P.PMAP-FREE-PAGES",
                "header",
                "the PMaps hold %d free pages, cbPMapFree is 0x%x "
                "instead of 0" % (free_pages, self.header["cbPMapFree"]),
            )
        return free_slots

    def _check_pmap(self, report, section):
        """Checks the PMap page of a section, [MS-PST] 2.2.2.7.3.

        A 0 bit names a free page that is set aside for BT pages: bit n
        stands for the 512 bytes at n * 512 from the start of the section
        and its slots are allocated in the AMap. The slots of such pages
        are added to the expected AMap.

        Returns the number of free pages.
        """
        base = section_offset(section)
        ib = base + PAGE_SIZE
        where = "PMap @0x%x" % ib
        if not self._check_map_page(report, ib, PTYPE_PMAP, where):
            return 0
        bits = self.data[ib : ib + PAGE_DATA_SIZE]
        if bits == b"\xff" * PAGE_DATA_SIZE:
            return 0
        free_pages = 0
        for index in range(PAGE_DATA_SIZE):
            value = bits[index]
            if value == 0xFF:
                continue
            for bit in range(8):
                if value & (0x80 >> bit):
                    continue
                page = base + (index * 8 + bit) * PAGE_SIZE
                free_pages += 1
                if page + PAGE_SIZE > self.size:
                    report.error(
                        "P.PMAP-RANGE",
                        where,
                        "free page 0x%x lies behind the end of the file" % page,
                    )
                elif not self._mark(page, PAGE_SIZE):
                    report.error(
                        "P.PMAP-IN-USE", where, "free page 0x%x is in use" % page
                    )
        return free_pages

    def _check_fmap(self, report, base, wanted):
        """Checks the FMap page of the sections base .. base + 495."""
        ib = section_offset(base) + 2 * PAGE_SIZE
        where = "FMap @0x%x" % ib
        if not self._check_map_page(report, ib, PTYPE_FMAP, where):
            return
        actual = self.data[ib : ib + PAGE_DATA_SIZE]
        if self.options.get("measure", False):
            report.measure(
                "fmap", "@0x%x sections %d..: %s" % (ib, base, bytes(actual).hex())
            )
        if actual != wanted:
            for index in range(PAGE_DATA_SIZE):
                if actual[index] != wanted[index]:
                    break
            report.warn(
                "P.FMAP-CONTENT",
                where,
                "byte %d (section %d) is %d, the longest free run "
                "of the AMap is %d slots"
                % (index, base + index, actual[index], wanted[index]),
            )
            # What SCANPST reports: a byte below the longest free run
            low = [
                index
                for index in range(PAGE_DATA_SIZE)
                if actual[index] < wanted[index]
            ]
            if low:
                report.warn(
                    "P.FMAP-LOW",
                    where,
                    "%d bytes are below the longest free run of "
                    "their AMap, the first: byte %d (section %d) "
                    "is %d, the run is %d slots"
                    % (len(low), low[0], base + low[0], actual[low[0]], wanted[low[0]]),
                )

    def _report_amap_difference(self, report, section, where, actual, wanted):
        """Reports the slots of one section whose AMap bit is wrong."""
        leaked = 0
        missing = 0
        first_leaked = None
        first_missing = None
        base = section_offset(section)
        for index in range(PAGE_DATA_SIZE):
            have = actual[index]
            want = wanted[index]
            if have == want:
                continue
            for bit in range(8):
                mask = 0x80 >> bit
                if (have ^ want) & mask == 0:
                    continue
                offset = base + (index * 8 + bit) * SLOT_SIZE
                if have & mask:
                    leaked += 1
                    if first_leaked is None:
                        first_leaked = offset
                else:
                    missing += 1
                    if first_missing is None:
                        first_missing = offset
        if missing:
            report.error(
                "P.AMAP-FREE-IN-USE",
                where,
                "%d slots in use are marked free, first at "
                "0x%x" % (missing, first_missing),
            )
        if leaked and not self._damaged:
            report.warn(
                "P.AMAP-LEAK",
                where,
                "%d slots are marked allocated but belong to no "
                "page or block, first at 0x%x" % (leaked, first_leaked),
            )

    def _check_density_list(self, report, free_slots):
        """Checks the DList page, [MS-PST] 2.2.2.7.4."""
        where = "DList @0x%x" % DLIST_OFFSET
        data = self.data[DLIST_OFFSET : DLIST_OFFSET + PAGE_SIZE]
        measure = self.options.get("measure", False)
        page_type, type_repeat, sig, crc, bid = _PAGE_TRAILER.unpack_from(
            data, PAGE_DATA_SIZE
        )
        flags, count, padding, current = struct.unpack_from("<BBHI", data, 0)
        entries = struct.unpack_from("<%dI" % DLIST_MAX_ENTRIES, data, 8)

        # An invalid DList must not be used and is rebuilt by the reader,
        # [MS-PST] 2.2.2.7.4.2: the file remains valid
        problem = None
        if data == b"\0" * PAGE_SIZE:
            problem = "the page is zero"
        elif page_type != PTYPE_DL or type_repeat != PTYPE_DL:
            problem = "ptype 0x%02x, ptypeRepeat 0x%02x instead of 0x86" % (
                page_type,
                type_repeat,
            )
        elif crc != compute_crc(data[0:PAGE_DATA_SIZE]):
            problem = "dwCRC is 0x%08x, computed 0x%08x" % (
                crc,
                compute_crc(data[0:PAGE_DATA_SIZE]),
            )
        if measure:
            report.measure(
                "dlist",
                "%s bFlags %d cEntDList %d ulCurrentPage %d bid "
                "0x%x (bidNextP 0x%x) wSig 0x%04x (computed 0x%04x) "
                "sections %d"
                % (
                    "invalid" if problem else "valid",
                    flags,
                    count,
                    current,
                    bid,
                    self.header["bidNextP"],
                    sig,
                    compute_sig(DLIST_OFFSET, bid),
                    self.sections,
                ),
            )
            if not problem and count <= DLIST_MAX_ENTRIES:
                report.measure(
                    "dlist-entries",
                    " ".join(
                        "%d:%d" % (entry & 0xFFFFF, entry >> 20)
                        for entry in entries[:count]
                    ),
                )
        if problem:
            report.warn(
                "D.INVALID",
                where,
                "%s; the list must be rebuilt by the reader" % (problem),
            )
            return
        if sig != compute_sig(DLIST_OFFSET, bid):
            report.error(
                "D.SIG",
                where,
                "wSig is 0x%04x, computed 0x%04x for bid 0x%x"
                % (sig, compute_sig(DLIST_OFFSET, bid), bid),
            )
        if bid > self.header["bidNextP"]:
            report.error(
                "D.BID",
                where,
                "bid 0x%x is above bidNextP 0x%x" % (bid, self.header["bidNextP"]),
            )

        # Outlook stamps the page with bidNextP when it writes the list. A
        # lower bid tells that pages were allocated since: the list is
        # out of date and its content is a tolerance, not a violation
        if bid < self.header["bidNextP"]:
            report.warn(
                "D.STALE",
                where,
                "bid 0x%x is below bidNextP 0x%x, the list was "
                "not updated with the last allocations"
                % (bid, self.header["bidNextP"]),
            )
            complain = self._stale_density_list(report)
        else:
            complain = report.error
        if flags not in (0, 1):
            report.error("D.FLAGS", where, "bFlags is 0x%02x instead of 0 or 1" % flags)
        if padding != 0 or data[484:496] != b"\0" * 12:
            report.warn("D.PADDING", where, "wPadding or rgPadding is not zero")
        if count > DLIST_MAX_ENTRIES:
            report.error(
                "D.COUNT", where, "cEntDList %d exceeds %d" % (count, DLIST_MAX_ENTRIES)
            )
            return
        if current >= self.sections:
            complain(
                "D.CURRENT-PAGE",
                where,
                "ulCurrentPage %d is not below the number of "
                "AMaps %d" % (current, self.sections),
            )
        seen = set()
        previous = None
        for position in range(count):
            section = entries[position] & 0xFFFFF
            free = entries[position] >> 20
            if section in seen:
                report.error(
                    "D.DUPLICATE", where, "AMap %d is listed more than once" % section
                )
                continue
            seen.add(section)
            if section >= self.sections:
                complain(
                    "D.PAGE-NUMBER",
                    where,
                    "entry %d names AMap %d, the file has %d"
                    % (position, section, self.sections),
                )
                continue
            if free_slots[section] is not None and free != free_slots[section]:
                complain(
                    "D.FREE-SLOTS",
                    where,
                    "entry %d gives AMap %d %d free slots, its "
                    "bitmap has %d" % (position, section, free, free_slots[section]),
                )
            if previous is not None and free > previous:
                complain(
                    "D.ORDER",
                    where,
                    "entry %d (AMap %d, %d free slots) follows an "
                    "entry with %d" % (position, section, free, previous),
                )
            previous = free

    @staticmethod
    def _stale_density_list(report):
        """Returns the function that reports what an outdated DList
        says about the AMaps."""

        def complain(code, where, message):
            report.warn("D.STALE-CONTENT", where, "%s: %s" % (code, message))

        return complain

    def _print_measurements(self, report):
        """Prints what a writer needs to know about the files of others."""
        for kind, (leaf, branch) in self._fill.items():
            for name, counter in (("leaf", leaf), ("branch", branch)):
                if not counter:
                    continue
                report.measure(
                    "bt-fill",
                    "%s %s cEnt:pages %s"
                    % (
                        kind,
                        name,
                        " ".join(
                            "%d:%d" % (fill, counter[fill]) for fill in sorted(counter)
                        ),
                    ),
                )
        if self._leaf_crefs:
            report.measure(
                "sl-under-si-cref",
                "cRef:blocks %s"
                % " ".join(
                    "%d:%d" % (cref, self._leaf_crefs[cref])
                    for cref in sorted(self._leaf_crefs)
                ),
            )
        else:
            report.measure("sl-under-si-cref", "no SIBLOCK in the file")
        report.measure(
            "counts",
            "sections %d nodes %d blocks %d BT pages "
            "%d"
            % (
                self.sections,
                len(self.node_nids),
                len(self.block_bids),
                len(self.page_offsets),
            ),
        )


def check(ndb_file, report, check_block_crc=True, measure=False):
    """Runs the NDB level on an NdbFile."""
    ndb_file.check(report, check_block_crc=check_block_crc, measure=measure)
