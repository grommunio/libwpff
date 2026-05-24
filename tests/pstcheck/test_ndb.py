#!/usr/bin/env python3
#
# Tests of the NDB level of pstcheck
#
# The tests build small PST files at the NDB layer with a writer of their
# own, check that they are clean and that every single fault that is planted
# into them is reported under its code.
#
# Files written by Outlook or other products are checked if the environment
# variable PSTCHECK_SAMPLE_FILES names them (separated by the path separator
# of the platform): they must be clean in tolerant mode.
#
# PSTCHECK_LARGE_FILE=1 enables a test with a sparse file of more than 2 GiB
# that reaches the first FPMap page.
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

"""Tests of the NDB level of pstcheck."""

import io
import mmap
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import ndb  # noqa: E402  pylint: disable=wrong-import-position
import pstcheck  # noqa: E402  pylint: disable=wrong-import-position


def section_prefix(index):
    """Returns the bytes reserved at the start of a section by the test
    writer: AMap, PMap, FMap or FPMap and the page behind an FPMap."""
    size = ndb.PAGE_SIZE
    if ndb.has_pmap(index):
        size += ndb.PAGE_SIZE
    if ndb.has_fmap(index):
        size += ndb.PAGE_SIZE
    if ndb.has_fpmap(index):
        size += 2 * ndb.PAGE_SIZE
    return size


class Builder(object):
    """Writes a PST file that consists of raw nodes.

    The file is laid out front to back: blocks, then the NBT and BBT pages,
    then the allocation pages, the density list and the header.
    """

    def __init__(
        self,
        crypt_method=ndb.CRYPT_PERMUTE,
        path=None,
        sections=0,
        bbt_leaf_fill=18,
        nbt_leaf_fill=14,
        branch_fill=18,
    ):
        self.crypt_method = crypt_method
        self.bbt_leaf_fill = bbt_leaf_fill
        self.nbt_leaf_fill = nbt_leaf_fill
        self.branch_fill = branch_fill
        self.cursor = ndb.AMAP_FIRST
        self.next_block = 4
        self.next_page = 1
        self.unique = 0x100
        self.blocks = {}
        self.references = {}
        self.nodes = {}
        self.sub_node_ids = set()
        self.pages = []
        self.bitmaps = {}
        self.sections = 0
        self.file = None
        if path is None:
            self.image = bytearray(ndb.AMAP_FIRST)
        else:
            self.file = open(path, "w+b")
            self.file.truncate(ndb.section_offset(sections))
            self.image = mmap.mmap(self.file.fileno(), 0)

    def close(self):
        """Releases the mapping of a file backed image."""
        if self.file is not None:
            self.image.close()
            self.file.close()
            self.file = None

    def _put(self, offset, data):
        if self.file is None and len(self.image) < offset + len(data):
            self.image.extend(bytes(offset + len(data) - len(self.image)))
        self.image[offset : offset + len(data)] = data

    def _mark(self, offset, size):
        section = (offset - ndb.AMAP_FIRST) // ndb.SECTION_SIZE
        bitmap = self.bitmaps.setdefault(section, bytearray(ndb.PAGE_DATA_SIZE))
        first = (offset - ndb.section_offset(section)) // ndb.SLOT_SIZE
        for slot in range(first, first + size // ndb.SLOT_SIZE):
            assert not bitmap[slot // 8] & (0x80 >> (slot % 8))
            bitmap[slot // 8] |= 0x80 >> (slot % 8)

    def skip_to_section(self, index):
        """Leaves the sections up to the given one unused."""
        self.cursor = max(self.cursor, ndb.section_offset(index))

    def allocate(self, size, alignment):
        """Returns the offset of the next free extent."""
        offset = (self.cursor + alignment - 1) // alignment * alignment
        section = (offset - ndb.AMAP_FIRST) // ndb.SECTION_SIZE
        start = ndb.section_offset(section) + section_prefix(section)
        if offset < start:
            offset = start
        if offset + size > ndb.section_offset(section + 1):
            section += 1
            offset = ndb.section_offset(section) + section_prefix(section)
        self.cursor = offset + size
        self._mark(offset, size)
        return offset

    def add_block(self, data, internal=False):
        """Writes a block and returns its BID."""
        assert 1 <= len(data) <= ndb.BLOCK_MAX_DATA
        bid = self.next_block | (2 if internal else 0)
        self.next_block += 4
        if not internal:
            if self.crypt_method == ndb.CRYPT_PERMUTE:
                data = ndb.crypt_permute(data, True)
            elif self.crypt_method == ndb.CRYPT_CYCLIC:
                data = ndb.crypt_cyclic(data, bid)
        size = ndb.block_size(len(data))
        offset = self.allocate(size, ndb.SLOT_SIZE)
        trailer = struct.pack(
            "<HHIQ", len(data), ndb.compute_sig(offset, bid), ndb.compute_crc(data), bid
        )
        self._put(
            offset,
            bytes(data) + bytes(size - len(data) - ndb.BLOCK_TRAILER_SIZE) + trailer,
        )
        self.blocks[bid] = (offset, len(data))
        self.references[bid] = 0
        return bid

    def _refer(self, bid):
        if bid:
            self.references[bid] += 1
        return bid

    def add_data(
        self, data, block_data=ndb.BLOCK_MAX_DATA, entries=ndb.XBLOCK_MAX_ENTRIES
    ):
        """Writes a data tree and returns the BID of its root.

        block_data and entries can be lowered to get XBLOCKs and XXBLOCKs
        from little data.
        """
        if not data:
            return 0
        leaves = []
        for offset in range(0, len(data), block_data):
            chunk = data[offset : offset + block_data]
            leaves.append((self.add_block(chunk), len(chunk)))
        if len(leaves) == 1:
            return leaves[0][0]
        groups = [
            leaves[index : index + entries] for index in range(0, len(leaves), entries)
        ]
        roots = []
        for group in groups:
            total = sum(size for _, size in group)
            payload = struct.pack("<BBHI", 1, 1, len(group), total)
            for bid, _ in group:
                payload += struct.pack("<Q", self._refer(bid))
            roots.append((self.add_block(payload, True), total))
        if len(roots) == 1:
            return roots[0][0]
        assert len(roots) <= ndb.XBLOCK_MAX_ENTRIES
        payload = struct.pack("<BBHI", 1, 2, len(roots), len(data))
        for bid, _ in roots:
            payload += struct.pack("<Q", self._refer(bid))
        return self.add_block(payload, True)

    def add_sub_nodes(self, entries, leaf_entries=ndb.SLBLOCK_MAX_ENTRIES):
        """Writes a subnode tree of ( nid, bidData, bidSub ) and returns
        the BID of its root."""
        if not entries:
            return 0
        entries = sorted(entries)
        self.sub_node_ids.update(nid for nid, _, _ in entries)
        leaves = []
        for index in range(0, len(entries), leaf_entries):
            group = entries[index : index + leaf_entries]
            payload = struct.pack("<BBHI", 2, 0, len(group), 0)
            for nid, data_bid, sub_bid in group:
                payload += struct.pack(
                    "<QQQ", nid, self._refer(data_bid), self._refer(sub_bid)
                )
            leaves.append((group[0][0], self.add_block(payload, True)))
        if len(leaves) == 1:
            return leaves[0][1]
        assert len(leaves) <= ndb.SIBLOCK_MAX_ENTRIES
        payload = struct.pack("<BBHI", 2, 1, len(leaves), 0)
        for nid, bid in leaves:
            payload += struct.pack("<QQ", nid, self._refer(bid))
        return self.add_block(payload, True)

    def add_node(self, nid, data_bid=0, sub_bid=0, parent=0):
        """Adds a node to the NBT."""
        assert nid not in self.nodes
        self.nodes[nid] = (self._refer(data_bid), self._refer(sub_bid), parent)

    def _add_page(self, ptype, level, entries, entry_size, entry_max):
        offset = self.allocate(ndb.PAGE_SIZE, ndb.PAGE_SIZE)
        bid = self.next_page
        self.next_page += 1
        data = b"".join(entries)
        data += bytes(ndb.BT_ENTRIES_SIZE - len(data))
        data += struct.pack("<BBBBI", len(entries), entry_max, entry_size, level, 0)
        data += struct.pack(
            "<BBHIQ",
            ptype,
            ptype,
            ndb.compute_sig(offset, bid),
            ndb.compute_crc(data),
            bid,
        )
        self._put(offset, data)
        self.pages.append(
            {
                "ptype": ptype,
                "level": level,
                "offset": offset,
                "bid": bid,
                "count": len(entries),
            }
        )
        return bid, offset

    def _add_tree(self, ptype, entries, entry_size, entry_max, leaf_fill):
        """Writes a BTree from ( key, packed leaf entry ) in key order
        and returns the BREF of its root."""
        level = 0
        fill = leaf_fill
        while True:
            parents = []
            for index in range(0, max(len(entries), 1), fill):
                group = entries[index : index + fill]
                bid, offset = self._add_page(
                    ptype, level, [entry for _, entry in group], entry_size, entry_max
                )
                key = group[0][0] if group else 0
                parents.append((key, struct.pack("<QQQ", key, bid, offset)))
            if len(parents) == 1:
                return bid, offset
            entries = parents
            level += 1
            fill = self.branch_fill
            entry_size = ndb.BT_BRANCH_ENTRY_SIZE
            entry_max = ndb.BT_BRANCH_MAX_ENTRIES

    def finish(self):
        """Writes the BTrees, the allocation pages, the density list and
        the header. Returns the image."""
        entries = [
            (nid, struct.pack("<QQQII", nid, data_bid, sub_bid, parent, 0))
            for nid, (data_bid, sub_bid, parent) in sorted(self.nodes.items())
        ]
        nbt = self._add_tree(
            ndb.PTYPE_NBT,
            entries,
            ndb.NBT_LEAF_ENTRY_SIZE,
            ndb.NBT_LEAF_MAX_ENTRIES,
            self.nbt_leaf_fill,
        )
        entries = [
            (bid, struct.pack("<QQHHI", bid, offset, size, 1 + self.references[bid], 0))
            for bid, (offset, size) in sorted(self.blocks.items())
        ]
        bbt = self._add_tree(
            ndb.PTYPE_BBT,
            entries,
            ndb.BBT_LEAF_ENTRY_SIZE,
            ndb.BBT_LEAF_MAX_ENTRIES,
            self.bbt_leaf_fill,
        )

        sections = (self.cursor - 1 - ndb.AMAP_FIRST) // ndb.SECTION_SIZE + 1
        self.sections = sections
        size = ndb.section_offset(sections)
        if self.file is None:
            self.image.extend(bytes(size - len(self.image)))
        else:
            self.image.resize(size)

        free_total = 0
        candidates = []
        fmap_base = None
        fmap = None
        full = bytes([0xFF]) * ndb.PAGE_DATA_SIZE
        for index in range(sections):
            offset = ndb.section_offset(index)
            bitmap = self.bitmaps.get(index)
            if bitmap is None:
                bitmap = bytearray(ndb.PAGE_DATA_SIZE)
            prefix = section_prefix(index) // ndb.SLOT_SIZE // 8
            bitmap[0:prefix] = bytes([0xFF]) * prefix
            free = ndb.SLOTS_PER_SECTION - sum(
                bin(value).count("1") for value in bitmap
            )
            free_total += free
            self._put_map_page(offset, ndb.PTYPE_AMAP, bitmap)
            if ndb.has_pmap(index):
                self._put_map_page(offset + ndb.PAGE_SIZE, ndb.PTYPE_PMAP, full)
            if ndb.has_fmap(index):
                if fmap_base is not None:
                    self._put_fmap(fmap_base, fmap)
                fmap_base = index
                fmap = bytearray(ndb.PAGE_DATA_SIZE)
            if fmap_base is not None:
                bits = "".join("{:08b}".format(value) for value in bitmap)
                fmap[index - fmap_base] = min(
                    255, max(len(run) for run in bits.split("1"))
                )
            if ndb.has_fpmap(index):
                self._put_map_page(offset + 2 * ndb.PAGE_SIZE, ndb.PTYPE_FPMAP, full)
            if index < sections - 1 and free > 0:
                candidates.append((-free, index))
        if fmap_base is not None:
            self._put_fmap(fmap_base, fmap)

        # Density list
        if sections == 1:
            data = struct.pack("<BBHI", 0, 0, 0, 0)
        else:
            candidates = sorted(candidates)[: ndb.DLIST_MAX_ENTRIES]
            data = struct.pack("<BBHI", 1, len(candidates), 0, sections - 1)
            for free, index in candidates:
                data += struct.pack("<I", index | (-free << 20))
        data += bytes(ndb.PAGE_DATA_SIZE - len(data))
        data += struct.pack(
            "<BBHIQ",
            ndb.PTYPE_DL,
            ndb.PTYPE_DL,
            ndb.compute_sig(ndb.DLIST_OFFSET, self.next_page),
            ndb.compute_crc(data),
            self.next_page,
        )
        self._put(ndb.DLIST_OFFSET, data)

        # Header
        counters = [0x400] * 32
        counters[3] = 0x4000
        counters[4] = 0x10000
        counters[8] = 0x8000
        for nid in set(self.nodes) | self.sub_node_ids:
            counters[nid & 0x1F] = max(counters[nid & 0x1F], nid >> 5)
        header = bytearray(ndb.HEADER_SIZE)
        struct.pack_into("<4sI2sHHBB", header, 0, b"!BDN", 0, b"SM", 23, 19, 1, 1)
        struct.pack_into("<QI", header, 32, self.next_page, self.unique)
        struct.pack_into("<32I", header, 44, *counters)
        struct.pack_into(
            "<IQQQQQQQQBBH",
            header,
            180,
            0,
            size,
            size - ndb.SECTION_SIZE,
            free_total * ndb.SLOT_SIZE,
            0,
            nbt[0],
            nbt[1],
            bbt[0],
            bbt[1],
            2,
            0,
            0,
        )
        header[256:512] = bytes([0xFF]) * 256
        struct.pack_into(
            "<BBHQ", header, 512, 0x80, self.crypt_method, 0, self.next_block
        )
        self._put(0, header)
        fix_header(self.image)
        return self.image

    def _put_map_page(self, offset, ptype, data):
        self._put(
            offset,
            bytes(data)
            + struct.pack(
                "<BBHIQ", ptype, ptype, 0, ndb.compute_crc(bytes(data)), offset
            ),
        )

    def _put_fmap(self, base, data):
        self._put_map_page(
            ndb.section_offset(base) + 2 * ndb.PAGE_SIZE, ndb.PTYPE_FMAP, data
        )


def fix_header(image):
    """Recomputes both CRCs of the header."""
    struct.pack_into("<I", image, 4, ndb.compute_crc(bytes(image[8:479])))
    struct.pack_into("<I", image, 524, ndb.compute_crc(bytes(image[8:524])))


def fix_page(image, offset):
    """Recomputes the CRC of a page."""
    struct.pack_into(
        "<I",
        image,
        offset + 500,
        ndb.compute_crc(bytes(image[offset : offset + ndb.PAGE_DATA_SIZE])),
    )


def fix_block(image, offset, size):
    """Recomputes the CRC of a block with size data bytes."""
    trailer = offset + ndb.block_size(size) - ndb.BLOCK_TRAILER_SIZE
    struct.pack_into(
        "<I", image, trailer + 4, ndb.compute_crc(bytes(image[offset : offset + size]))
    )


def pattern(size, seed):
    """Returns size bytes that differ from block to block."""
    # The values repeat after 65536 bytes
    period = bytes(
        (seed + index * 7 + (index >> 8)) & 0xFF for index in range(min(size, 0x10000))
    )
    if size <= 0x10000:
        return period
    return (period * (size // 0x10000 + 1))[:size]


class Fixture(object):
    """A file with every structure of the NDB layer and where to find
    them."""

    def __init__(self, crypt_method=ndb.CRYPT_PERMUTE):
        builder = Builder(crypt_method, bbt_leaf_fill=6, nbt_leaf_fill=5, branch_fill=4)
        self.contents = {}

        # One block
        self.contents[0x21] = pattern(300, 1)
        self.small = builder.add_data(self.contents[0x21])
        builder.add_node(0x21, self.small)

        # XBLOCK
        self.contents[0x61] = pattern(20000, 2)
        self.xblock = builder.add_data(self.contents[0x61])
        builder.add_node(0x61, self.xblock)

        # The parent of most nodes. An XXBLOCK needs more than 8 MiB of
        # data, see LargeFixture
        self.contents[0x122] = pattern(5000, 3)
        builder.add_node(0x122, builder.add_data(self.contents[0x122]))

        # SLBLOCK with a nested subnode tree
        inner = builder.add_sub_nodes([(0x8025, builder.add_data(pattern(64, 4)), 0)])
        self.sub_nodes = [
            (0x671, builder.add_data(pattern(100, 5)), 0),
            (0x692, builder.add_data(pattern(200, 6)), 0),
            (0x8045, builder.add_data(pattern(9000, 7)), inner),
        ]
        self.slblock = builder.add_sub_nodes(self.sub_nodes)
        builder.add_node(
            0x200024, builder.add_data(pattern(500, 8)), self.slblock, 0x122
        )

        # SIBLOCK over 3 SLBLOCKs
        self.many_sub_nodes = [
            (0x8005 + 0x20 * index, builder.add_data(pattern(40 + index, 9 + index)), 0)
            for index in range(6)
        ]
        self.siblock = builder.add_sub_nodes(self.many_sub_nodes, leaf_entries=2)
        builder.add_node(
            0x200044, builder.add_data(pattern(700, 20)), self.siblock, 0x122
        )

        # A block that two nodes share
        self.shared = builder.add_data(pattern(128, 21))
        builder.add_node(0x200064, self.shared, 0, 0x122)
        builder.add_node(0x200084, self.shared, 0, 0x122)

        # A node without data
        builder.add_node(0x1E1)

        # Enough nodes for three levels in both BTrees and a second
        # section
        for index in range(60):
            builder.add_node(
                0x8022 + 0x20 * index,
                builder.add_data(pattern(4000 + 150 * index, 30 + index)),
                0,
                0x122,
            )

        self.image = builder.finish()
        self.builder = builder
        self.sections = builder.sections

    def block(self, bid):
        """Returns ( offset, size ) of a block."""
        return self.builder.blocks[bid]

    def pages(self, ptype, level):
        """Returns the pages of a tree at a level."""
        return [
            page
            for page in self.builder.pages
            if page["ptype"] == ptype and page["level"] == level
        ]


class CheckCase(unittest.TestCase):
    """Base class with a temporary directory and the check helper."""

    def setUp(self):
        self.directory = tempfile.mkdtemp(prefix="pstcheck")
        self.addCleanup(shutil.rmtree, self.directory, True)

    def write(self, image, name="test.pst"):
        """Writes an image and returns its path."""
        path = os.path.join(self.directory, name)
        with open(path, "wb") as stream:
            stream.write(image)
        return path

    def check(self, image, tolerant=False, allowed=(), measure=False):
        """Checks an image. Returns ( report, output )."""
        path = image if isinstance(image, str) else self.write(image)
        stream = io.StringIO()
        report = ndb.Report(
            stream=stream, lines_per_code=5, tolerant=tolerant, allowed=allowed
        )
        with ndb.NdbFile(path) as ndb_file:
            ndb_file.check(report, measure=measure)
        return report, stream.getvalue()

    def assertClean(self, image, tolerant=False):
        """Asserts that an image has neither violations nor warnings."""
        report, output = self.check(image, tolerant)
        self.assertEqual(report.violations, 0, output)
        if not tolerant:
            self.assertEqual(report.warnings, 0, output)
        return report


class PrimitivesTest(unittest.TestCase):
    """Tests the checksum, signature and encoding functions."""

    def test_signature(self):
        # [MS-PST] 3.6 and 3.7
        self.assertEqual(ndb.compute_sig(0x5A6600, 0x162), 0x6738)
        self.assertEqual(ndb.compute_sig(0x594D80, 0x1386), 0x5E5F)
        self.assertEqual(ndb.compute_sig(0x4200, 0x4200), 0)

    def test_crc(self):
        self.assertEqual(ndb.compute_crc(b""), 0)
        # CRC-32 without initial and final inversion
        self.assertEqual(ndb.compute_crc(b"\x01"), 0x77073096)
        # [MS-PST] 3.7, SLBLOCK with one entry
        data = struct.pack("<BBHIQQQ", 2, 0, 1, 0, 0x817F, 0x1380, 0)
        self.assertEqual(ndb.compute_crc(data), 0xD9D45E50)

    def test_permute(self):
        data = bytes(range(256))
        encoded = ndb.crypt_permute(data, True)
        self.assertEqual(encoded[0:4], bytes([65, 54, 19, 98]))
        self.assertEqual(sorted(encoded), list(data))
        self.assertEqual(ndb.crypt_permute(encoded, False), data)

    def test_cyclic(self):
        data = bytes(range(256)) * 3
        for key in (0x4, 0x12345678, 0xFFFF0001FFFE):
            encoded = ndb.crypt_cyclic(data, key)
            self.assertNotEqual(encoded, data)
            self.assertEqual(ndb.crypt_cyclic(encoded, key), data)

    def test_sizes(self):
        self.assertEqual(ndb.block_size(1), 64)
        self.assertEqual(ndb.block_size(48), 64)
        self.assertEqual(ndb.block_size(49), 128)
        self.assertEqual(ndb.block_size(8176), 8192)
        self.assertTrue(ndb.has_pmap(0) and ndb.has_pmap(8))
        self.assertFalse(ndb.has_pmap(1))
        self.assertTrue(ndb.has_fmap(128) and ndb.has_fmap(624))
        self.assertFalse(ndb.has_fmap(0) or ndb.has_fmap(496))
        self.assertTrue(ndb.has_fpmap(8192) and ndb.has_fpmap(39936))
        self.assertFalse(ndb.has_fpmap(0) or ndb.has_fpmap(128))
        # 0x1F04800 and 0x7C004800 are the first FMap and FPMap pages
        self.assertEqual(ndb.section_offset(128) + 0x400, 0x1F04800)
        self.assertEqual(ndb.section_offset(8192) + 0x400, 0x7C004800)


class CleanFileTest(CheckCase):
    """Tests files without faults."""

    def test_fixture(self):
        for crypt_method in (ndb.CRYPT_NONE, ndb.CRYPT_PERMUTE, ndb.CRYPT_CYCLIC):
            fixture = Fixture(crypt_method)
            self.assertGreaterEqual(fixture.sections, 2)
            self.assertClean(fixture.image)
            # The fixture has what the mutations need
            self.assertTrue(fixture.pages(ndb.PTYPE_NBT, 2))
            self.assertTrue(fixture.pages(ndb.PTYPE_BBT, 2))

    def test_access(self):
        for crypt_method in (ndb.CRYPT_NONE, ndb.CRYPT_PERMUTE, ndb.CRYPT_CYCLIC):
            fixture = Fixture(crypt_method)
            path = self.write(fixture.image)
            with ndb.NdbFile(path) as ndb_file:
                report = ndb.Report(stream=io.StringIO())
                ndb_file.check(report)
                self.assertEqual(report.violations, 0)
                for nid, content in fixture.contents.items():
                    data_bid, sub_bid, parent = ndb_file.node(nid)
                    self.assertEqual(b"".join(ndb_file.read_data(data_bid)), content)
                    self.assertEqual((sub_bid, parent), (0, 0))
                self.assertIsNone(ndb_file.node(0x23))
                self.assertEqual(ndb_file.node(0x1E1), (0, 0, 0))
                self.assertEqual(ndb_file.read_data(0), [])
                _, sub_bid, parent = ndb_file.node(0x200024)
                self.assertEqual(parent, 0x122)
                self.assertEqual(ndb_file.sub_nodes(sub_bid), fixture.sub_nodes)
                self.assertEqual(
                    b"".join(ndb_file.read_data(fixture.sub_nodes[2][1])),
                    pattern(9000, 7),
                )
                _, sub_bid, _ = ndb_file.node(0x200044)
                self.assertEqual(ndb_file.sub_nodes(sub_bid), fixture.many_sub_nodes)
                self.assertEqual(ndb_file.sub_nodes(0), [])
                self.assertEqual(len(list(ndb_file.nodes())), 68)
                self.assertIsNone(ndb_file.block(0x7FFFFFF0))
                self.assertEqual(ndb_file.block(fixture.shared)[2], 3)
                with self.assertRaises(ndb.NdbError):
                    ndb_file.read_block(0x7FFFFFF0)
                with self.assertRaises(ndb.NdbError):
                    ndb_file.sub_nodes(fixture.xblock)
                with self.assertRaises(ndb.NdbError):
                    ndb_file.data_blocks(fixture.slblock)

    def test_empty_trees(self):
        builder = Builder()
        self.assertClean(builder.finish())

    def test_one_section(self):
        builder = Builder()
        builder.add_node(0x21, builder.add_data(pattern(100, 1)))
        image = builder.finish()
        self.assertEqual(len(image), ndb.AMAP_FIRST + ndb.SECTION_SIZE)
        self.assertClean(image)

    def test_fmap(self):
        builder = Builder(ndb.CRYPT_NONE)
        builder.add_node(0x21, builder.add_data(pattern(100, 1)))
        builder.skip_to_section(127)
        builder.add_node(0x61, builder.add_data(bytes(600000)))
        image = builder.finish()
        self.assertGreater(builder.sections, ndb.FMAP_FIRST_SECTION + 1)
        report, output = self.check(image, measure=True)
        self.assertEqual(report.violations, 0, output)
        self.assertIn("M fmap: @0x1f04800", output)
        self.assertIn("M dlist: valid bFlags 1 cEntDList 119", output)

        # FMap page: content, missing page, CRC
        offset = ndb.section_offset(128) + 2 * ndb.PAGE_SIZE
        mutant = bytearray(image)
        mutant[offset] ^= 0x10
        fix_page(mutant, offset)
        report, output = self.check(mutant)
        self.assertEqual(list(report.violation_codes), ["P.FMAP-CONTENT"], output)

        # What the Inbox Repair Tool of Outlook reports ("AMap page <@...>
        # has csFree of ..., but should have ..."): a byte below the
        # longest free run of its AMap, not one above it
        last = builder.sections - 1 - 128
        self.assertEqual(image[offset + last], 255)
        for value, codes in (
            (254, ["P.FMAP-CONTENT", "P.FMAP-LOW"]),
            (0, ["P.FMAP-CONTENT", "P.FMAP-LOW"]),
        ):
            mutant = bytearray(image)
            mutant[offset + last] = value
            fix_page(mutant, offset)
            report, output = self.check(mutant)
            self.assertEqual(sorted(report.violation_codes), codes, output)
            self.assertIn("1 bytes are below the longest free run", output)
            report, output = self.check(mutant, tolerant=True)
            self.assertEqual(report.violations, 0, output)
            self.assertEqual(sorted(report.warning_codes), codes, output)
            report, output = self.check(mutant, allowed=["P.FMAP-CONTENT"])
            self.assertEqual(list(report.violation_codes), ["P.FMAP-LOW"], output)
        mutant = bytearray(image)
        mutant[offset : offset + last + 1] = b"\xff" * (last + 1)
        fix_page(mutant, offset)
        report, output = self.check(mutant)
        self.assertEqual(list(report.violation_codes), ["P.FMAP-CONTENT"], output)
        mutant = bytearray(image)
        mutant[offset + 496] = mutant[offset + 497] = 0
        report, output = self.check(mutant)
        self.assertEqual(list(report.violation_codes), ["P.TYPE"], output)
        mutant = bytearray(image)
        mutant[offset + 500] ^= 1
        report, output = self.check(mutant)
        self.assertEqual(list(report.violation_codes), ["P.CRC"], output)

    @unittest.skipUnless(
        os.environ.get("PSTCHECK_LARGE_FILE"), "PSTCHECK_LARGE_FILE is not set"
    )
    def test_fpmap(self):
        path = os.path.join(self.directory, "large.pst")
        builder = Builder(ndb.CRYPT_NONE, path=path, sections=8200)
        builder.add_node(0x21, builder.add_data(pattern(100, 1)))
        builder.skip_to_section(8191)
        builder.add_node(0x61, builder.add_data(bytes(600000)))
        builder.finish()
        sections = builder.sections
        builder.close()
        self.assertGreater(sections, ndb.FPMAP_FIRST_SECTION + 1)
        report, output = self.check(path)
        self.assertEqual(report.violations, 0, output)

        with open(path, "r+b") as stream:
            stream.seek(ndb.section_offset(8192) + 2 * ndb.PAGE_SIZE + 496)
            stream.write(b"\0\0")
        report, output = self.check(path)
        self.assertEqual(list(report.violation_codes), ["P.TYPE"], output)


class MutationTest(CheckCase):
    """Plants one fault per test into a clean file and expects its code.

    Every test names the codes that the fault must raise and the codes it
    may raise in addition, where one fault breaks two invariants.
    """

    @classmethod
    def setUpClass(cls):
        cls.fixture = Fixture()

    def mutant(self):
        """Returns a copy of the clean image."""
        return bytearray(self.fixture.image)

    def expect(self, image, codes, also=(), tolerance=False):
        """Checks that exactly the given codes are violations.

        A code that is a tolerance must be a warning in tolerant mode.
        """
        report, output = self.check(image)
        found = set(report.violation_codes)
        for code in codes:
            self.assertIn(code, found, output)
        self.assertEqual(found - set(codes) - set(also), set(), output)
        self.assertEqual(report.warnings, 0, output)
        if tolerance:
            report, output = self.check(image, tolerant=True)
            self.assertEqual(set(report.violation_codes) - set(also), set(), output)
            for code in codes:
                self.assertIn(code, report.warning_codes, output)
            report, output = self.check(image, allowed=codes)
            self.assertEqual(set(report.violation_codes) - set(also), set(), output)
        return report

    def leaf_entry(self, ptype, key):
        """Returns ( page offset, entry offset ) of a leaf entry."""
        image = self.fixture.image
        size = (
            ndb.BBT_LEAF_ENTRY_SIZE
            if ptype == ndb.PTYPE_BBT
            else ndb.NBT_LEAF_ENTRY_SIZE
        )
        for page in self.fixture.pages(ptype, 0):
            for index in range(page["count"]):
                offset = page["offset"] + index * size
                if struct.unpack_from("<Q", image, offset)[0] == key:
                    return page["offset"], offset
        raise KeyError(key)

    def free_slot(self, section=None):
        """Returns the offset of a free slot of a section, by default of
        the last one, which the density list does not name."""
        image = self.fixture.image
        if section is None:
            section = self.fixture.sections - 1
        base = ndb.section_offset(section)
        for slot in range(ndb.SLOTS_PER_SECTION - 1, 0, -1):
            if not image[base + slot // 8] & (0x80 >> (slot % 8)):
                return base + slot * ndb.SLOT_SIZE
        raise ValueError("section %d is full" % section)

    def set_amap_bit(self, image, offset, value):
        """Sets the AMap bit of the slot at offset and keeps cbAMapFree
        and the page CRC right."""
        section = (offset - ndb.AMAP_FIRST) // ndb.SECTION_SIZE
        base = ndb.section_offset(section)
        slot = (offset - base) // ndb.SLOT_SIZE
        mask = 0x80 >> (slot % 8)
        self.assertNotEqual(bool(image[base + slot // 8] & mask), value)
        image[base + slot // 8] ^= mask
        fix_page(image, base)
        (free,) = struct.unpack_from("<Q", image, 200)
        free += -ndb.SLOT_SIZE if value else ndb.SLOT_SIZE
        struct.pack_into("<Q", image, 200, free)
        fix_header(image)

    # Header

    def test_header_magic(self):
        image = self.mutant()
        image[0:4] = b"!BDM"
        self.expect(image, ["H.MAGIC"])

    def test_header_client_magic(self):
        image = self.mutant()
        image[8:10] = b"SO"
        fix_header(image)
        self.expect(image, ["H.CLIENT-MAGIC"])

    def test_header_version(self):
        image = self.mutant()
        struct.pack_into("<H", image, 10, 14)
        fix_header(image)
        self.expect(image, ["H.VERSION"])

    def test_header_client_version(self):
        image = self.mutant()
        struct.pack_into("<H", image, 12, 18)
        fix_header(image)
        self.expect(image, ["H.CLIENT-VERSION"])

    def test_header_platform(self):
        image = self.mutant()
        image[14] = 2
        fix_header(image)
        self.expect(image, ["H.PLATFORM"])

    def test_header_crc_partial(self):
        image = self.mutant()
        image[4] ^= 0x01
        self.expect(image, ["H.CRC-PARTIAL"])

    def test_header_crc_full(self):
        image = self.mutant()
        image[524] ^= 0x01
        self.expect(image, ["H.CRC-FULL"])

    def test_header_crc_content(self):
        # dwUnique without new checksums
        image = self.mutant()
        image[40] ^= 0x01
        self.expect(image, ["H.CRC-PARTIAL", "H.CRC-FULL"])

    def test_header_reserved(self):
        image = self.mutant()
        image[16] = 1
        fix_header(image)
        self.expect(image, ["H.RESERVED"], tolerance=True)
        image = self.mutant()
        image[540] = 1
        self.expect(image, ["H.RESERVED"], tolerance=True)

    def test_header_fmap(self):
        image = self.mutant()
        image[300] = 0
        image[400] = 0
        fix_header(image)
        self.expect(image, ["H.FMAP-CONTENT", "H.FPMAP-CONTENT"], tolerance=True)

    def test_header_fmap_low(self):
        # What the Inbox Repair Tool of Outlook reports ("AMap page
        # <@17408> has csFree of 254, but should have 255"): a byte of
        # rgbFM below the longest free run of its AMap, at most 255 slots
        runs = []
        for index in range(self.fixture.builder.sections):
            offset = ndb.section_offset(index)
            runs.append(
                min(
                    255,
                    ndb._longest_free_run(
                        self.fixture.image[offset : offset + ndb.PAGE_DATA_SIZE]
                    ),
                )
            )
        self.assertEqual(runs, [32, 104, 255])
        for index, value in ((0, 0), (0, 31), (1, 103), (2, 254)):
            image = self.mutant()
            image[256 + index] = value
            fix_header(image)
            self.expect(image, ["H.FMAP-CONTENT", "H.FMAP-LOW"], tolerance=True)
            report, output = self.check(image, allowed=["H.FMAP-CONTENT"])
            self.assertEqual(list(report.violation_codes), ["H.FMAP-LOW"], output)
            self.assertIn(
                "rgbFM[%d] is %d, the longest free run of AMap %d @0x%x is "
                "%d slots"
                % (index, value, index, ndb.section_offset(index), runs[index]),
                output,
            )
        # The run itself and anything above it pass, as does a byte of a
        # section that the file does not have
        for index, value in ((0, 32), (0, 33), (1, 254), (3, 0)):
            image = self.mutant()
            image[256 + index] = value
            fix_header(image)
            self.expect(image, ["H.FMAP-CONTENT"], tolerance=True)

    def test_header_sentinel(self):
        image = self.mutant()
        image[512] = 0
        fix_header(image)
        self.expect(image, ["H.SENTINEL"])

    def test_header_crypt_method(self):
        image = self.mutant()
        image[513] = 3
        fix_header(image)
        self.expect(image, ["H.CRYPT-METHOD"])

    def test_header_file_eof(self):
        image = self.mutant()
        struct.pack_into("<Q", image, 184, len(image) + 64)
        fix_header(image)
        self.expect(image, ["H.EOF"])

    def test_file_truncated(self):
        image = self.mutant()[: -ndb.PAGE_SIZE]
        self.expect(image, ["H.FILE-SIZE", "H.EOF"], also=["H.AMAP-LAST"])

    def test_file_extended(self):
        image = self.mutant() + bytes(ndb.SECTION_SIZE)
        self.expect(image, ["H.EOF"], also=["H.AMAP-LAST", "P.TYPE", "H.AMAP-FREE"])

    def test_header_only(self):
        self.expect(
            self.mutant()[: ndb.AMAP_FIRST],
            ["H.FILE-SIZE"],
            also=["H.EOF", "H.AMAP-LAST"],
        )
        self.expect(self.mutant()[:100], ["H.SIZE"])
        self.expect(b"", ["H.SIZE"])

    def test_header_amap_last(self):
        image = self.mutant()
        struct.pack_into("<Q", image, 192, ndb.AMAP_FIRST)
        fix_header(image)
        self.expect(image, ["H.AMAP-LAST"])

    def test_header_amap_free(self):
        image = self.mutant()
        (free,) = struct.unpack_from("<Q", image, 200)
        struct.pack_into("<Q", image, 200, free + ndb.SLOT_SIZE)
        fix_header(image)
        self.expect(image, ["H.AMAP-FREE"], tolerance=True)

    def test_header_pmap_free(self):
        image = self.mutant()
        struct.pack_into("<Q", image, 208, ndb.PAGE_SIZE)
        fix_header(image)
        self.expect(image, ["H.PMAP-FREE"])

    def test_header_amap_valid(self):
        for value in (0, 3):
            image = self.mutant()
            image[248] = value
            fix_header(image)
            self.expect(image, ["H.AMAP-VALID"])
        # VALID_AMAP1 of older Outlook versions
        image = self.mutant()
        image[248] = 1
        fix_header(image)
        self.expect(image, ["H.AMAP-VALID1"], tolerance=True)

    def test_header_bid_next_block(self):
        image = self.mutant()
        highest = max(self.fixture.builder.blocks)
        struct.pack_into("<Q", image, 516, highest & ~3)
        fix_header(image)
        self.expect(image, ["H.BID-NEXT-B"])

    def test_header_bid_next_page(self):
        image = self.mutant()
        highest = max(page["bid"] for page in self.fixture.builder.pages)
        struct.pack_into("<Q", image, 32, highest)
        fix_header(image)
        # The DList carries the former bidNextP
        self.expect(image, ["H.BID-NEXT-P"], also=["D.BID"])

    def test_header_node_counter(self):
        image = self.mutant()
        # rgnid[4] below the nidIndex of node 0x200084
        struct.pack_into("<I", image, 44 + 4 * 4, 0x10003)
        fix_header(image)
        self.expect(image, ["H.NID-COUNTER"])

    def test_header_node_counter_sub_node(self):
        image = self.mutant()
        # rgnid[5] below the nidIndex of subnode 0x8045
        struct.pack_into("<I", image, 44 + 4 * 5, 0x401)
        fix_header(image)
        self.expect(image, ["H.NID-COUNTER-SUBNODE"], tolerance=True)

    def test_header_root(self):
        image = self.mutant()
        image[216] ^= 0x40
        fix_header(image)
        self.expect(image, ["H.ROOT-NBT"])
        image = self.mutant()
        image[232] ^= 0x40
        fix_header(image)
        self.expect(image, ["H.ROOT-BBT"])

    def test_header_root_offset(self):
        image = self.mutant()
        (offset,) = struct.unpack_from("<Q", image, 224)
        struct.pack_into("<Q", image, 224, offset + 64)
        fix_header(image)
        self.expect(image, ["P.ALIGN"], also=["P.AMAP-LEAK"])
        image = self.mutant()
        struct.pack_into("<Q", image, 240, len(image))
        fix_header(image)
        self.expect(image, ["P.RANGE"], also=["P.AMAP-LEAK", "B.UNRESOLVED"])

    # Pages

    def test_page_crc(self):
        image = self.mutant()
        page = self.fixture.pages(ndb.PTYPE_NBT, 0)[1]
        image[page["offset"] + 480] ^= 0x01
        self.expect(image, ["P.CRC"])
        image = self.mutant()
        image[ndb.AMAP_FIRST + 500] ^= 0x80
        self.expect(image, ["P.CRC"])
        image = self.mutant()
        image[ndb.AMAP_FIRST + ndb.PAGE_SIZE + 500] ^= 0x80
        self.expect(image, ["P.CRC"])

    def test_page_signature(self):
        for ptype in (ndb.PTYPE_BBT, ndb.PTYPE_NBT):
            for level in (0, 1):
                image = self.mutant()
                page = self.fixture.pages(ptype, level)[0]
                image[page["offset"] + 498] ^= 0x01
                self.expect(image, ["P.SIG"])
        image = self.mutant()
        image[ndb.section_offset(1) + 498] = 1
        self.expect(image, ["P.SIG"])

    def test_page_type(self):
        image = self.mutant()
        page = self.fixture.pages(ndb.PTYPE_BBT, 0)[0]
        image[page["offset"] + 497] = ndb.PTYPE_NBT
        self.expect(image, ["P.TYPE"], also=["B.UNRESOLVED", "P.AMAP-LEAK"])
        image = self.mutant()
        image[ndb.section_offset(1) + 496] = ndb.PTYPE_PMAP
        self.expect(image, ["P.TYPE"], also=["H.AMAP-FREE", "D.FREE-SLOTS"])
        image = self.mutant()
        image[ndb.AMAP_FIRST + ndb.PAGE_SIZE + 496] = ndb.PTYPE_AMAP
        self.expect(image, ["P.TYPE"])

    def test_map_page_bid(self):
        image = self.mutant()
        image[ndb.section_offset(1) + 504] ^= 0x01
        self.expect(image, ["P.BID"])

    def test_amap_bit_clear(self):
        image = self.mutant()
        offset, _ = self.fixture.block(self.fixture.small)
        self.set_amap_bit(image, offset, False)
        self.expect(image, ["P.AMAP-FREE-IN-USE"], also=["D.FREE-SLOTS"])

    def test_amap_bit_clear_page(self):
        image = self.mutant()
        page = self.fixture.pages(ndb.PTYPE_NBT, 0)[0]
        self.set_amap_bit(image, page["offset"] + 64, False)
        self.expect(image, ["P.AMAP-FREE-IN-USE"], also=["D.FREE-SLOTS"])

    def test_amap_bit_clear_map(self):
        image = self.mutant()
        self.set_amap_bit(image, ndb.section_offset(1), False)
        self.expect(image, ["P.AMAP-FREE-IN-USE"], also=["D.FREE-SLOTS"])

    def test_amap_bit_set(self):
        image = self.mutant()
        self.set_amap_bit(image, self.free_slot(), True)
        self.expect(image, ["P.AMAP-LEAK"], also=["D.FREE-SLOTS"], tolerance=True)

    def test_pmap_free_page(self):
        # A page set aside in the PMap, as Outlook does: allocated in the
        # AMap, counted in cbPMapFree
        image = self.mutant()
        page = self.free_slot() & ~(ndb.PAGE_SIZE - 1)
        for slot in range(8):
            self.set_amap_bit(image, page + slot * ndb.SLOT_SIZE, True)
        index = (page - ndb.AMAP_FIRST) // ndb.PAGE_SIZE
        offset = ndb.AMAP_FIRST + ndb.PAGE_SIZE
        image[offset + index // 8] &= ~(0x80 >> (index % 8))
        fix_page(image, offset)
        self.expect(image, ["H.PMAP-FREE"])
        struct.pack_into("<Q", image, 208, ndb.PAGE_SIZE)
        fix_header(image)
        self.expect(image, ["P.PMAP-FREE-PAGES"], tolerance=True)

    def test_pmap_free_page_range(self):
        # The last bit of the PMap stands for a page behind the file
        image = self.mutant()
        offset = ndb.AMAP_FIRST + ndb.PAGE_SIZE
        image[offset + ndb.PAGE_DATA_SIZE - 1] &= 0xFE
        fix_page(image, offset)
        struct.pack_into("<Q", image, 208, ndb.PAGE_SIZE)
        fix_header(image)
        self.expect(image, ["P.PMAP-RANGE"], also=["P.PMAP-FREE-PAGES"])

    def test_pmap_free_page_in_use(self):
        image = self.mutant()
        page = self.fixture.pages(ndb.PTYPE_NBT, 0)[0]["offset"]
        index = (page - ndb.AMAP_FIRST) // ndb.PAGE_SIZE
        offset = ndb.AMAP_FIRST + ndb.PAGE_SIZE
        image[offset + index // 8] &= ~(0x80 >> (index % 8))
        fix_page(image, offset)
        struct.pack_into("<Q", image, 208, ndb.PAGE_SIZE)
        fix_header(image)
        self.expect(image, ["P.PMAP-IN-USE"], also=["P.PMAP-FREE-PAGES"])

    # Density list

    def test_density_list_invalid(self):
        image = self.mutant()
        image[ndb.DLIST_OFFSET + 500] ^= 0x01
        self.expect(image, ["D.INVALID"], tolerance=True)
        image = self.mutant()
        image[ndb.DLIST_OFFSET : ndb.DLIST_OFFSET + ndb.PAGE_SIZE] = bytes(
            ndb.PAGE_SIZE
        )
        self.expect(image, ["D.INVALID"], tolerance=True)

    def test_density_list_signature(self):
        image = self.mutant()
        image[ndb.DLIST_OFFSET + 498] ^= 0x01
        self.expect(image, ["D.SIG"])

    def test_density_list_bid(self):
        image = self.mutant()
        (bid,) = struct.unpack_from("<Q", image, ndb.DLIST_OFFSET + 504)
        struct.pack_into("<Q", image, ndb.DLIST_OFFSET + 504, bid + 1)
        struct.pack_into(
            "<H",
            image,
            ndb.DLIST_OFFSET + 498,
            ndb.compute_sig(ndb.DLIST_OFFSET, bid + 1),
        )
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.BID"])

    def test_density_list_entry(self):
        image = self.mutant()
        (entry,) = struct.unpack_from("<I", image, ndb.DLIST_OFFSET + 8)
        struct.pack_into("<I", image, ndb.DLIST_OFFSET + 8, entry + (1 << 20))
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.FREE-SLOTS"])

        image = self.mutant()
        struct.pack_into(
            "<I",
            image,
            ndb.DLIST_OFFSET + 8,
            (entry & ~0xFFFFF) | self.fixture.sections,
        )
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.PAGE-NUMBER"])

        image = self.mutant()
        image[ndb.DLIST_OFFSET + 1] = 2
        struct.pack_into("<I", image, ndb.DLIST_OFFSET + 12, entry)
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.DUPLICATE"])

    def test_density_list_fields(self):
        image = self.mutant()
        image[ndb.DLIST_OFFSET] = 2
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.FLAGS"])
        image = self.mutant()
        image[ndb.DLIST_OFFSET + 1] = 120
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.COUNT"])
        image = self.mutant()
        struct.pack_into("<I", image, ndb.DLIST_OFFSET + 4, self.fixture.sections)
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.CURRENT-PAGE"])
        image = self.mutant()
        image[ndb.DLIST_OFFSET + 490] = 1
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.PADDING"], tolerance=True)

    def test_density_list_order(self):
        image = self.mutant()
        first, second = struct.unpack_from("<II", image, ndb.DLIST_OFFSET + 8)
        self.assertGreater(first >> 20, second >> 20)
        struct.pack_into("<II", image, ndb.DLIST_OFFSET + 8, second, first)
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.ORDER"])

    def test_density_list_stale(self):
        # A list with an older stamp may disagree with the AMaps
        image = self.mutant()
        (bid,) = struct.unpack_from("<Q", image, ndb.DLIST_OFFSET + 504)
        (entry,) = struct.unpack_from("<I", image, ndb.DLIST_OFFSET + 8)
        struct.pack_into("<I", image, ndb.DLIST_OFFSET + 8, entry + (1 << 20))
        struct.pack_into(
            "<HIQ",
            image,
            ndb.DLIST_OFFSET + 498,
            ndb.compute_sig(ndb.DLIST_OFFSET, bid - 1),
            0,
            bid - 1,
        )
        fix_page(image, ndb.DLIST_OFFSET)
        self.expect(image, ["D.STALE", "D.STALE-CONTENT"], tolerance=True)

    # BTree pages

    def test_btree_key_order(self):
        for ptype, size in (
            (ndb.PTYPE_NBT, ndb.NBT_LEAF_ENTRY_SIZE),
            (ndb.PTYPE_BBT, ndb.BBT_LEAF_ENTRY_SIZE),
        ):
            image = self.mutant()
            offset = self.fixture.pages(ptype, 0)[1]["offset"]
            first = bytes(image[offset + size : offset + 2 * size])
            second = bytes(image[offset + 2 * size : offset + 3 * size])
            image[offset + size : offset + 3 * size] = second + first
            fix_page(image, offset)
            self.expect(image, ["B.KEY-ORDER"])

    def test_btree_key_order_branch(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 1)[0]["offset"]
        first = bytes(image[offset + 24 : offset + 48])
        second = bytes(image[offset + 48 : offset + 72])
        image[offset + 24 : offset + 72] = second + first
        fix_page(image, offset)
        self.expect(image, ["B.KEY-ORDER"])

    def test_btree_duplicate_node(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 0)[1]["offset"]
        (key,) = struct.unpack_from("<Q", image, offset)
        struct.pack_into("<Q", image, offset + ndb.NBT_LEAF_ENTRY_SIZE, key)
        fix_page(image, offset)
        self.expect(image, ["B.KEY-ORDER"])

    def test_btree_first_key(self):
        for level in (0, 1):
            image = self.mutant()
            offset = self.fixture.pages(ndb.PTYPE_NBT, level + 1)[0]["offset"]
            (key,) = struct.unpack_from("<Q", image, offset + 24)
            struct.pack_into("<Q", image, offset + 24, key - 1)
            fix_page(image, offset)
            self.expect(image, ["B.FIRST-KEY"])

    def test_btree_back_pointer(self):
        for ptype in (ndb.PTYPE_NBT, ndb.PTYPE_BBT):
            for level in (1, 2):
                image = self.mutant()
                offset = self.fixture.pages(ptype, level)[0]["offset"]
                image[offset + 24 + 8] ^= 0x80
                fix_page(image, offset)
                self.expect(image, ["B.BACK-POINTER"])

    def test_btree_level(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_BBT, 1)[0]["offset"]
        image[offset + 491] = 2
        fix_page(image, offset)
        self.expect(image, ["B.LEVEL"], also=["B.UNRESOLVED", "P.AMAP-LEAK"])
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 2)[0]["offset"]
        image[offset + 491] = 9
        fix_page(image, offset)
        self.expect(
            image, ["B.LEVEL"], also=["B.ORPHAN", "P.AMAP-LEAK", "H.NID-COUNTER"]
        )

    def test_btree_entry_size(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 0)[0]["offset"]
        image[offset + 490] = 24
        fix_page(image, offset)
        self.expect(image, ["B.ENTRY-SIZE"], also=["B.ORPHAN"])
        image = self.mutant()
        image[offset + 489] = 20
        fix_page(image, offset)
        self.expect(image, ["B.ENTRY-SIZE"], also=["B.ORPHAN"])

    def test_btree_count(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 0)[0]["offset"]
        image[offset + 488] = 16
        fix_page(image, offset)
        self.expect(image, ["B.COUNT"], also=["B.ORPHAN"])
        image = self.mutant()
        image[offset + 488] = 0
        fix_page(image, offset)
        self.expect(image, ["B.COUNT"], also=["B.ORPHAN"])

    def test_btree_cycle(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 1)[0]["offset"]
        image[offset + 24 : offset + 48] = image[offset : offset + 24]
        fix_page(image, offset)
        self.expect(
            image,
            ["B.CYCLE"],
            also=["B.KEY-ORDER", "B.ORPHAN", "P.AMAP-LEAK", "H.NID-COUNTER"],
        )

    def test_btree_padding(self):
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_NBT, 0)[0]["offset"]
        image[offset + 492] = 1
        fix_page(image, offset)
        self.expect(image, ["B.PAGE-PADDING"], tolerance=True)
        image = self.mutant()
        image[offset + 28] = 2
        fix_page(image, offset)
        self.expect(image, ["B.NBTENTRY-PADDING"], tolerance=True)
        image = self.mutant()
        offset = self.fixture.pages(ndb.PTYPE_BBT, 0)[0]["offset"]
        image[offset + 20] = 2
        fix_page(image, offset)
        self.expect(image, ["B.BBTENTRY-PADDING"], tolerance=True)

    def test_node_data_unresolved(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_NBT, 0x21)
        struct.pack_into("<Q", image, offset + 8, 0x7FFFFFF0)
        fix_page(image, page)
        self.expect(image, ["B.UNRESOLVED"], also=["B.ORPHAN"])

    def test_node_sub_node_external(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_NBT, 0x1E1)
        struct.pack_into("<Q", image, offset + 16, self.fixture.small)
        fix_page(image, page)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.CREF"])

    def test_node_identifier_range(self):
        image = self.mutant()
        page = self.fixture.pages(ndb.PTYPE_NBT, 0)[-1]
        offset = page["offset"] + (page["count"] - 1) * ndb.NBT_LEAF_ENTRY_SIZE
        image[offset + 4] = 1
        fix_page(image, page["offset"])
        self.expect(image, ["B.NID-RANGE"])

    def test_block_bid_reserved(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_BBT, self.fixture.small)
        image[offset] |= 1
        fix_page(image, page)
        self.expect(image, ["B.BID-RESERVED"], also=["B.FIRST-KEY"])

    def test_reference_bid_reserved(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_NBT, 0x21)
        image[offset + 8] |= 1
        fix_page(image, page)
        self.expect(image, ["B.BID-RESERVED-REF"], tolerance=True)

    def test_reference_count(self):
        for bid, delta in (
            (self.fixture.small, 1),
            (self.fixture.shared, -1),
            (self.fixture.slblock, 1),
            (self.fixture.xblock, -1),
        ):
            image = self.mutant()
            page, offset = self.leaf_entry(ndb.PTYPE_BBT, bid)
            (count,) = struct.unpack_from("<H", image, offset + 18)
            struct.pack_into("<H", image, offset + 18, count + delta)
            fix_page(image, page)
            self.expect(image, ["B.CREF"])

    def test_reference_count_sub_node_leaf(self):
        # An SLBLOCK below an SIBLOCK counts the SIENTRY
        image = self.mutant()
        offset, _ = self.fixture.block(self.fixture.siblock)
        (child,) = struct.unpack_from("<Q", image, offset + 8 + 8)
        page, offset = self.leaf_entry(ndb.PTYPE_BBT, child)
        self.assertEqual(struct.unpack_from("<H", image, offset + 18)[0], 2)
        struct.pack_into("<H", image, offset + 18, 1)
        fix_page(image, page)
        self.expect(image, ["B.CREF"])

    def add_block_entry(self, image, bid, offset, size, count):
        """Adds a BBTENTRY behind the last one."""
        page = self.fixture.pages(ndb.PTYPE_BBT, 0)[-1]
        self.assertLess(page["count"], ndb.BBT_LEAF_MAX_ENTRIES)
        struct.pack_into(
            "<QQHHI",
            image,
            page["offset"] + page["count"] * ndb.BBT_LEAF_ENTRY_SIZE,
            bid,
            offset,
            size,
            count,
            0,
        )
        image[page["offset"] + 488] += 1
        fix_page(image, page["offset"])

    def add_orphan(self, count):
        """Returns an image with a well formed block that no node uses."""
        image = self.mutant()
        offset = self.free_slot()
        (bid,) = struct.unpack_from("<Q", image, 516)
        data = pattern(40, 99)
        image[offset : offset + 64] = (
            data
            + bytes(8)
            + struct.pack(
                "<HHIQ",
                len(data),
                ndb.compute_sig(offset, bid),
                ndb.compute_crc(data),
                bid,
            )
        )
        self.add_block_entry(image, bid, offset, len(data), count)
        struct.pack_into("<Q", image, 516, bid + 4)
        self.set_amap_bit(image, offset, True)
        return image

    def test_orphan_block(self):
        self.expect(self.add_orphan(2), ["B.ORPHAN"])

    def test_unreferenced_block(self):
        # Outlook leaves blocks with cRef 1 in the BBT
        self.expect(self.add_orphan(1), ["B.UNREFERENCED"], tolerance=True)

    # Blocks

    def test_block_crc(self):
        for bid in (self.fixture.small, self.fixture.xblock, self.fixture.siblock):
            image = self.mutant()
            offset, size = self.fixture.block(bid)
            trailer = offset + ndb.block_size(size) - 16
            image[trailer + 4] ^= 0x01
            self.expect(image, ["K.CRC"])

    def test_block_data(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        image[offset + size - 1] ^= 0x01
        self.expect(image, ["K.CRC"])

    def test_block_crc_not_computed(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        image[offset] ^= 0x01
        path = self.write(image)
        report = ndb.Report(stream=io.StringIO())
        with ndb.NdbFile(path) as ndb_file:
            ndb_file.check(report, check_block_crc=False)
        self.assertEqual(report.violations, 0)

    def test_block_padding_is_free(self):
        # The bytes between data and trailer are not covered by the CRC
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        self.assertGreater(ndb.block_size(size) - 16, size)
        image[offset + size] ^= 0xFF
        self.expect(image, [])

    def test_block_signature(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        image[offset + ndb.block_size(size) - 16 + 2] ^= 0x01
        self.expect(image, ["K.SIG"])

    def test_block_trailer_bid(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        trailer = offset + ndb.block_size(size) - 16
        bid = self.fixture.small + 4
        struct.pack_into("<Q", image, trailer + 8, bid)
        struct.pack_into("<H", image, trailer + 2, ndb.compute_sig(offset, bid))
        self.expect(image, ["K.TRAILER-BID"])

    def test_block_trailer_size(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        trailer = offset + ndb.block_size(size) - 16
        struct.pack_into("<H", image, trailer, size - 1)
        self.expect(image, ["K.TRAILER-CB"])

    def test_block_entry_size(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_BBT, self.fixture.small)
        struct.pack_into("<H", image, offset + 16, 0)
        fix_page(image, page)
        self.expect(image, ["K.SIZE"], also=["P.AMAP-LEAK"])
        image = self.mutant()
        struct.pack_into("<H", image, offset + 16, 8177)
        fix_page(image, page)
        self.expect(image, ["K.SIZE"], also=["P.AMAP-LEAK"])

    def test_block_offset(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_BBT, self.fixture.small)
        (position,) = struct.unpack_from("<Q", image, offset + 8)
        struct.pack_into("<Q", image, offset + 8, position + 1)
        fix_page(image, page)
        self.expect(image, ["K.ALIGN"], also=["P.AMAP-LEAK"])
        image = self.mutant()
        struct.pack_into("<Q", image, offset + 8, len(image))
        fix_page(image, page)
        self.expect(image, ["K.RANGE"], also=["P.AMAP-LEAK"])
        image = self.mutant()
        struct.pack_into("<Q", image, offset + 8, 0x4000)
        fix_page(image, page)
        self.expect(image, ["K.RANGE"], also=["P.AMAP-LEAK"])

    def test_block_overlap(self):
        # Two BBT entries for the same bytes
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.small)
        (bid,) = struct.unpack_from("<Q", image, 516)
        self.add_block_entry(image, bid, offset, size, 2)
        struct.pack_into("<Q", image, 516, bid + 4)
        fix_header(image)
        self.expect(image, ["K.OVERLAP"], also=["K.TRAILER-BID", "K.SIG", "B.ORPHAN"])

    def test_block_on_map_page(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_BBT, self.fixture.small)
        struct.pack_into("<Q", image, offset + 8, ndb.section_offset(1))
        fix_page(image, page)
        self.expect(
            image,
            ["K.OVERLAP"],
            also=["K.TRAILER-BID", "K.SIG", "K.CRC", "K.TRAILER-CB", "P.AMAP-LEAK"],
        )

    def test_block_crosses_section(self):
        image = self.mutant()
        data = pattern(100, 98)
        (bid,) = struct.unpack_from("<Q", image, 516)
        offset = ndb.section_offset(1) - 64
        self.assertEqual(image[offset : offset + 64], bytes(64))
        image[offset : offset + 128] = (
            data
            + bytes(12)
            + struct.pack(
                "<HHIQ",
                len(data),
                ndb.compute_sig(offset, bid),
                ndb.compute_crc(data),
                bid,
            )
        )
        self.add_block_entry(image, bid, offset, len(data), 2)
        struct.pack_into("<Q", image, 516, bid + 4)
        fix_header(image)
        self.expect(
            image,
            ["K.SECTION"],
            also=[
                "K.OVERLAP",
                "B.ORPHAN",
                "P.AMAP-FREE-IN-USE",
                "P.CRC",
                "H.AMAP-FREE",
                "D.FREE-SLOTS",
            ],
        )

    # Data trees

    def set_block_field(self, image, bid, position, fmt, value):
        """Changes a field of a block and recomputes its CRC."""
        offset, size = self.fixture.block(bid)
        struct.pack_into(fmt, image, offset + position, value)
        fix_block(image, offset, size)

    def test_xblock_total(self):
        image = self.mutant()
        offset, _ = self.fixture.block(self.fixture.xblock)
        (total,) = struct.unpack_from("<I", image, offset + 4)
        self.set_block_field(image, self.fixture.xblock, 4, "<I", total + 1)
        self.expect(image, ["K.XBLOCK-TOTAL"])

    def test_xblock_fill(self):
        # Every block but the last one of a data tree is full; Outlook
        # writes them so and its Inbox Repair Tool reports an XBLOCK that
        # differs ("Middle page not full")
        builder = Builder()
        builder.add_node(
            0x21, builder.add_data(pattern(20000, 1), block_data=ndb.BLOCK_MAX_DATA - 1)
        )
        report, output = self.check(builder.finish())
        self.assertEqual(dict(report.violation_codes), {"K.XBLOCK-FILL": 2}, output)
        # The last block may be full as well
        builder = Builder()
        builder.add_node(0x21, builder.add_data(pattern(3 * ndb.BLOCK_MAX_DATA, 1)))
        self.assertClean(builder.finish())

    def test_xblock_fill_below_xxblock(self):
        # An XBLOCK below an XXBLOCK that is not the last one has 1021
        # entries
        builder = Builder()
        builder.add_node(
            0x21, builder.add_data(pattern(5 * ndb.BLOCK_MAX_DATA, 1), entries=2)
        )
        report, output = self.check(builder.finish())
        self.assertEqual(dict(report.violation_codes), {"K.XBLOCK-FILL": 2}, output)

    def test_xblock_type(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 0, "<B", 2)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.ORPHAN"])
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 1, "<B", 3)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.ORPHAN"])

    def test_xblock_level(self):
        # An XBLOCK that claims to be an XXBLOCK
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 1, "<B", 2)
        self.expect(image, ["K.XBLOCK-CHILD"])

    def test_xblock_count(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 2, "<H", 2)
        self.expect(image, ["K.XBLOCK-SIZE"], also=["K.XBLOCK-TOTAL", "B.ORPHAN"])
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 2, "<H", 0)
        self.expect(image, ["K.XBLOCK-COUNT"], also=["B.ORPHAN"])
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 2, "<H", 1022)
        self.expect(image, ["K.XBLOCK-COUNT"], also=["B.ORPHAN"])

    def test_xblock_entry_unresolved(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.xblock, 8, "<Q", 0x7FFFFFF0)
        self.expect(image, ["B.UNRESOLVED"], also=["B.ORPHAN"])

    def test_internal_bit(self):
        # An external block that carries the bit of internal blocks
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_NBT, 0x21)
        (bid,) = struct.unpack_from("<Q", image, 516)
        position, size = self.fixture.block(self.fixture.small)
        bid |= 2
        data = bytes(image[position : position + size])
        target = self.free_slot() - ndb.block_size(size) + 64
        image[target : target + ndb.block_size(size)] = (
            data
            + bytes(ndb.block_size(size) - size - 16)
            + struct.pack(
                "<HHIQ", size, ndb.compute_sig(target, bid), ndb.compute_crc(data), bid
            )
        )
        self.add_block_entry(image, bid, target, size, 2)
        struct.pack_into("<Q", image, 516, bid + 4)
        struct.pack_into("<Q", image, offset + 8, bid)
        fix_page(image, page)
        for slot in range(ndb.block_size(size) // 64):
            self.set_amap_bit(image, target + slot * 64, True)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.ORPHAN"])

    # Subnode trees

    def test_slblock_order(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.slblock)
        first = bytes(image[offset + 8 : offset + 32])
        second = bytes(image[offset + 32 : offset + 56])
        image[offset + 8 : offset + 56] = second + first
        fix_block(image, offset, size)
        self.expect(image, ["K.SLBLOCK-ORDER"])

    def test_slblock_duplicate(self):
        image = self.mutant()
        offset, _ = self.fixture.block(self.fixture.slblock)
        (nid,) = struct.unpack_from("<Q", image, offset + 8)
        self.set_block_field(image, self.fixture.slblock, 32, "<Q", nid)
        self.expect(image, ["K.SLBLOCK-ORDER"])

    def test_slblock_count(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 2, "<H", 0)
        self.expect(image, ["K.SLBLOCK-COUNT"], also=["B.ORPHAN"])
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 2, "<H", 341)
        self.expect(image, ["K.SLBLOCK-COUNT"], also=["B.ORPHAN"])
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 2, "<H", 2)
        self.expect(image, ["K.SLBLOCK-SIZE"], also=["B.ORPHAN"])

    def test_slblock_type(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 0, "<B", 1)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.ORPHAN"])
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 1, "<B", 2)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.ORPHAN"])

    def test_slblock_padding(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 4, "<I", 1)
        self.expect(image, ["K.SLBLOCK-PADDING"], tolerance=True)

    def test_slblock_identifier_range(self):
        # Outlook leaves data in the upper half of the 8 byte NID
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 12, "<I", 0x30001)
        self.expect(image, ["K.SUBNODE-NID-RANGE"], tolerance=True)

    def test_slblock_entry_unresolved(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.slblock, 16, "<Q", 0x7FFFFFF0)
        self.expect(image, ["B.UNRESOLVED"], also=["B.ORPHAN"])

    def test_slblock_cycle(self):
        image = self.mutant()
        self.set_block_field(
            image, self.fixture.slblock, 24, "<Q", self.fixture.slblock
        )
        self.expect(image, ["K.CYCLE"], also=["B.CREF"])

    def test_siblock_key(self):
        image = self.mutant()
        offset, _ = self.fixture.block(self.fixture.siblock)
        (nid,) = struct.unpack_from("<Q", image, offset + 8 + 16)
        self.set_block_field(image, self.fixture.siblock, 8 + 16, "<Q", nid - 1)
        self.expect(image, ["K.SIBLOCK-KEY"])

    def test_siblock_order(self):
        image = self.mutant()
        offset, size = self.fixture.block(self.fixture.siblock)
        first = bytes(image[offset + 8 : offset + 24])
        second = bytes(image[offset + 24 : offset + 40])
        image[offset + 8 : offset + 40] = second + first
        fix_block(image, offset, size)
        self.expect(image, ["K.SIBLOCK-ORDER"])

    def test_siblock_child(self):
        image = self.mutant()
        self.set_block_field(
            image, self.fixture.siblock, 8 + 8, "<Q", self.fixture.siblock
        )
        self.expect(image, ["K.CYCLE"], also=["B.CREF", "B.ORPHAN"])
        image = self.mutant()
        offset, _ = self.fixture.block(self.fixture.siblock)
        (child,) = struct.unpack_from("<Q", image, offset + 8 + 8)
        self.set_block_field(image, child, 1, "<B", 1)
        self.expect(
            image,
            ["K.SIBLOCK-SIZE", "K.SIBLOCK-CHILD"],
            also=[
                "B.UNRESOLVED",
                "B.ORPHAN",
                "K.SIBLOCK-KEY",
                "K.SIBLOCK-ORDER",
                "K.BLOCK-TYPE",
            ],
        )

    def test_siblock_count(self):
        image = self.mutant()
        self.set_block_field(image, self.fixture.siblock, 2, "<H", 511)
        self.expect(image, ["K.SIBLOCK-COUNT"], also=["B.ORPHAN"])

    def test_block_used_as_both_trees(self):
        image = self.mutant()
        page, offset = self.leaf_entry(ndb.PTYPE_NBT, 0x1E1)
        struct.pack_into("<Q", image, offset + 16, self.fixture.xblock)
        fix_page(image, page)
        self.expect(image, ["K.BLOCK-TYPE"], also=["B.CREF"])

    def chain(self, length, sub_nodes):
        """Returns an image with a node whose data tree, or subnode tree, is
        a chain of XXBLOCKs, or SIBLOCKs, that each refer to the next."""
        builder = Builder()
        leaf = builder.add_block(pattern(100, 1))
        bid = leaf
        for _ in range(length):
            if sub_nodes:
                payload = struct.pack(
                    "<BBHIQQ", 2, 1, 1, 0, 0x8005, builder._refer(bid)
                )
            else:
                payload = struct.pack("<BBHIQ", 1, 2, 1, 100, builder._refer(bid))
            bid = builder.add_block(payload, True)
        if sub_nodes:
            builder.add_node(0x21, leaf, bid)
        else:
            builder.add_node(0x21, bid)
        return builder.finish()

    def test_tree_depth(self):
        # Blocks at a wrong level are followed as far as the limit
        for sub_nodes, code in ((False, "K.XBLOCK-CHILD"), (True, "K.BLOCK-TYPE")):
            report, output = self.check(self.chain(ndb.MAX_TREE_DEPTH, sub_nodes))
            self.assertTrue(report.has(code), output)
            self.assertFalse(report.has("K.TREE-DEPTH"), output)
            self.assertFalse(report.has("B.ORPHAN"), output)
        # Beyond it the walk ends, however long the chain is
        for sub_nodes in (False, True):
            for length in (ndb.MAX_TREE_DEPTH + 1, 3000):
                report, output = self.check(self.chain(length, sub_nodes))
                self.assertTrue(report.has("K.TREE-DEPTH"), output)
                self.assertEqual(report.violation_codes["K.TREE-DEPTH"], 1, output)

    def test_tree_depth_tool(self):
        path = self.write(self.chain(3000, True))
        status, output = CommandLineTest.run_tool(self, "-q", path)
        self.assertGreater(status, 1, output)
        self.assertLessEqual(status, 100, output)
        self.assertIn("E K.TREE-DEPTH", output)
        self.assertNotIn("Traceback", output)


class LargeTreeTest(CheckCase):
    """Tests a data tree with an XXBLOCK, which takes more than 8 MiB of
    data: every XBLOCK but the last one has 1021 full blocks."""

    @classmethod
    def setUpClass(cls):
        builder = Builder()
        cls.content = pattern(
            (ndb.XBLOCK_MAX_ENTRIES + 2) * ndb.BLOCK_MAX_DATA + 500, 3
        )
        cls.xxblock = builder.add_data(cls.content)
        builder.add_node(0x21, cls.xxblock)
        cls.image = builder.finish()
        cls.builder = builder

    def mutant(self, bid, position, fmt, value):
        """Returns a copy of the image with a changed field of a block."""
        image = bytearray(self.image)
        offset, size = self.builder.blocks[bid]
        struct.pack_into(fmt, image, offset + position, value)
        fix_block(image, offset, size)
        return image

    def violations(self, image):
        report, output = self.check(image)
        self.assertEqual(report.warnings, 0, output)
        return set(report.violation_codes)

    def first_xblock(self):
        offset, _ = self.builder.blocks[self.xxblock]
        return struct.unpack_from("<Q", self.image, offset + 8)[0]

    def test_clean(self):
        self.assertClean(self.image)
        path = self.write(self.image)
        with ndb.NdbFile(path) as ndb_file:
            report = ndb.Report(stream=io.StringIO())
            ndb_file.check(report)
            self.assertEqual(report.violations, 0)
            self.assertEqual(
                len(ndb_file.data_blocks(self.xxblock)), ndb.XBLOCK_MAX_ENTRIES + 3
            )
            data_bid, _, _ = ndb_file.node(0x21)
            self.assertEqual(b"".join(ndb_file.read_data(data_bid)), self.content)

    def test_xxblock_total(self):
        self.assertEqual(
            self.violations(self.mutant(self.xxblock, 4, "<I", len(self.content) + 1)),
            set(["K.XBLOCK-TOTAL"]),
        )

    def test_xblock_total_below_xxblock(self):
        # lcbTotal of the full XBLOCK
        self.assertEqual(
            self.violations(
                self.mutant(
                    self.first_xblock(),
                    4,
                    "<I",
                    ndb.XBLOCK_MAX_ENTRIES * ndb.BLOCK_MAX_DATA - 1,
                )
            ),
            set(["K.XBLOCK-TOTAL"]),
        )

    def test_xxblock_level(self):
        # An XXBLOCK that claims to be an XBLOCK
        self.assertEqual(
            self.violations(self.mutant(self.xxblock, 1, "<B", 1)) - set(["B.ORPHAN"]),
            set(["K.XBLOCK-CHILD"]),
        )


class MeasurementTest(CheckCase):
    """Tests the measurements."""

    def test_measurements(self):
        fixture = Fixture()
        report, output = self.check(fixture.image, measure=True)
        self.assertEqual(report.violations, 0, output)
        self.assertIn("M bt-fill: BBT leaf cEnt:pages", output)
        self.assertIn("M bt-fill: NBT branch cEnt:pages", output)
        self.assertIn("M sl-under-si-cref: cRef:blocks 2:3", output)
        self.assertIn(
            "M dlist: valid bFlags 1 cEntDList %d ulCurrentPage "
            "%d" % (fixture.sections - 1, fixture.sections - 1),
            output,
        )
        self.assertIn("M dlist-entries: 1:", output)
        self.assertIn("M fmap: no FMap page", output)


class CommandLineTest(CheckCase):
    """Tests pstcheck.py."""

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

    def test_clean(self):
        path = self.write(Fixture().image)
        status, output = self.run_tool(path)
        self.assertEqual(status, 0, output)
        self.assertEqual(output, "%s: level ndb: 0 violations, 0 warnings\n" % path)
        status, output = self.run_tool("--level", "ndb", "-q", path)
        self.assertEqual((status, output), (0, ""))
        status, output = self.run_tool("--measure", path)
        self.assertEqual(status, 0, output)
        self.assertIn("M bt-fill", output)

    def test_violations(self):
        image = bytearray(Fixture().image)
        struct.pack_into("<H", image, 12, 18)
        image[16] = 1
        fix_header(image)
        image[ndb.DLIST_OFFSET + 500] ^= 1
        path = self.write(image)
        status, output = self.run_tool(path)
        self.assertEqual(status, 3, output)
        lines = output.splitlines()
        self.assertEqual(len(lines), 4)
        self.assertTrue(lines[0].startswith("E H.CLIENT-VERSION header: "))
        self.assertTrue(lines[1].startswith("E H.RESERVED header: "))
        self.assertTrue(lines[2].startswith("E D.INVALID DList @0x4200: "))
        self.assertTrue(lines[3].endswith("3 violations, 0 warnings"))

        status, output = self.run_tool("--tolerant", path)
        self.assertEqual(status, 1, output)
        self.assertIn("W H.RESERVED header: ", output)
        self.assertIn("1 violations, 2 warnings", output)

        status, output = self.run_tool("--allow", "D.INVALID,H.RESERVED", path)
        self.assertEqual(status, 1, output)
        status, output = self.run_tool("-a", "D.INVALID", "-q", path)
        self.assertEqual(status, 2, output)
        self.assertEqual(len(output.splitlines()), 2)
        status, output = self.run_tool("-a", " D.INVALID, ,H.RESERVED ,", "-q", path)
        self.assertEqual(status, 1, output)

    def test_allow_unknown(self):
        path = self.write(Fixture().image)
        # A code that does not exist, a code that is not a tolerance, and
        # a known code next to an unknown one
        for value in (
            "NOPE",
            "K.CRC",
            "H.CLIENT-VERSION",
            "H.RESERVED,NOPE",
            "h.reserved",
        ):
            status, output = self.run_tool("--allow", value, "-q", path)
            self.assertEqual(status, 125, output)
            self.assertIn(
                "--allow: %s: not a tolerance" % (value.split(",")[-1]), output
            )
        status, output = self.run_tool(
            "--allow", "H.RESERVED", "--allow", "NOPE", "-q", path
        )
        self.assertEqual(status, 125, output)
        for code in ndb.TOLERANCES:
            status, output = self.run_tool("--allow", code, "-q", path)
            self.assertEqual((status, output), (0, ""))

    def test_internal_error(self):
        # A failure of the check itself is not a number of violations
        path = self.write(Fixture().image)
        stream = io.StringIO()
        original = pstcheck.check_file, sys.stderr

        def fail(*_arguments, **_keywords):
            raise RecursionError("maximum recursion depth exceeded")

        pstcheck.check_file, sys.stderr = fail, stream
        try:
            status = pstcheck.main(["-q", path])
        finally:
            pstcheck.check_file, sys.stderr = original
        self.assertEqual(status, 126)
        self.assertIn("internal error: RecursionError", stream.getvalue())

    def test_violations_capped(self):
        # Every BBT entry gets a wrong reference count
        fixture = Fixture()
        image = bytearray(fixture.image)
        for page in fixture.pages(ndb.PTYPE_BBT, 0):
            for index in range(page["count"]):
                image[page["offset"] + index * 24 + 18] += 5
            fix_page(image, page["offset"])
        path = self.write(image)
        status, output = self.run_tool(path)
        self.assertEqual(status, 100, output)
        self.assertEqual(output.count("E B.CREF block"), 20)
        self.assertIn("further lines of this kind are not shown", output)
        status, output = self.run_tool("--max-lines", "0", path)
        self.assertEqual(status, 100, output)
        self.assertEqual(output.count("E B.CREF block"), len(fixture.builder.blocks))

    def test_tolerances(self):
        status, output = self.run_tool("--list-tolerances")
        self.assertEqual(status, 0)
        listed = set(
            line.split()[1].rstrip(":")
            for line in output.splitlines()
            if line.startswith("ndb ")
        )
        self.assertEqual(listed, set(ndb.TOLERANCES))
        # Every tolerance the level reports has a description
        path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ndb.py")
        with open(path) as stream:
            source = stream.read()
        used = set(re.findall(r'warn\(\s*"([A-Z]\.[A-Z0-9-]+)"', source))
        used.update(code for code in ndb.TOLERANCES if "PADDING" in code)
        self.assertEqual(used, set(ndb.TOLERANCES))
        for code in ndb.TOLERANCES:
            self.assertNotIn('error("%s"' % code, source)

    def test_errors(self):
        status, _ = self.run_tool()
        self.assertEqual(status, 125)
        status, _ = self.run_tool("--level", "none", "file")
        self.assertEqual(status, 125)
        status, output = self.run_tool(os.path.join(self.directory, "missing.pst"))
        self.assertEqual(status, 125, output)
        status, output = self.run_tool("--list-levels")
        self.assertEqual(status, 0)
        self.assertEqual(output.split()[0], "ndb")

    def test_level_not_implemented(self):
        path = self.write(Fixture().image)
        for level in pstcheck.LEVELS:
            if level in pstcheck.available_levels():
                continue
            status, output = self.run_tool("--level", level, path)
            self.assertEqual(status, 124, output)

    def test_other_formats(self):
        image = bytearray(Fixture().image)
        struct.pack_into("<H", image, 10, 36)
        fix_header(image)
        status, output = self.run_tool(self.write(image))
        self.assertEqual(status, 1, output)
        self.assertIn("E H.VERSION", output)


class SampleFileTest(CheckCase):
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
