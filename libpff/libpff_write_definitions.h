/*
 * The internal definitions of the write support
 *
 * Copyright (C) 2026, grommunio GmbH
 *
 * Refer to AUTHORS for acknowledgements.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU Lesser General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#if !defined( _LIBPFF_WRITE_DEFINITIONS_H )
#define _LIBPFF_WRITE_DEFINITIONS_H

#include <common.h>
#include <types.h>

/* The file layout, also see [MS-PST] 1.3.2.2 and 2.2.2.7
 * A section is the range of the file described by one (data) allocation table
 */
#define LIBPFF_WRITE_PAGE_SIZE					512
#define LIBPFF_WRITE_PAGE_DATA_SIZE				496
#define LIBPFF_WRITE_SLOT_SIZE					64
#define LIBPFF_WRITE_FILE_HEADER_SIZE				564
#define LIBPFF_WRITE_FILE_HEADER_SIGNATURE_SIZE			4
#define LIBPFF_WRITE_DENSITY_LIST_OFFSET			0x4200
#define LIBPFF_WRITE_FIRST_SECTION_OFFSET			0x4400
#define LIBPFF_WRITE_SECTION_SIZE				0x3e000
#define LIBPFF_WRITE_SLOTS_PER_SECTION				3968

/* The intervals of the page allocation table, the data free map
 * and the page free map in number of sections
 */
#define LIBPFF_WRITE_PAGE_MAP_INTERVAL				8
#define LIBPFF_WRITE_FREE_MAP_FIRST_SECTION			128
#define LIBPFF_WRITE_FREE_MAP_INTERVAL				496
#define LIBPFF_WRITE_FREE_PAGE_MAP_FIRST_SECTION		8192
#define LIBPFF_WRITE_FREE_PAGE_MAP_INTERVAL			31744

/* The density list, also see [MS-PST] 2.2.2.7.4
 */
#define LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES		119
#define LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_SECTION		0x000fffffUL

/* The blocks, also see [MS-PST] 2.2.2.8
 * The data array is stored in a XBLOCK or XXBLOCK,
 * the sub nodes in SLBLOCK (leaf) and SIBLOCK (branch)
 */
#define LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE				8192
#define LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE			8176
#define LIBPFF_WRITE_BLOCK_TRAILER_SIZE				16
#define LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES			1021
#define LIBPFF_WRITE_SUB_NODE_LEAF_MAXIMUM_ENTRIES		340
#define LIBPFF_WRITE_SUB_NODE_BRANCH_MAXIMUM_ENTRIES		510
#define LIBPFF_WRITE_MAXIMUM_SUB_NODES				173400
#define LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE			0xffffffffUL
#define LIBPFF_WRITE_MAXIMUM_NODE_INDEX				0x07ffffffUL

/* The descriptors (NBT) and offsets (BBT) index, also see [MS-PST] 2.2.2.7.7
 * The fill values are the number of entries written per page,
 * of a maximum of 20 for branch and offsets index leaf pages
 * and of 15 for descriptors index leaf pages
 */
#define LIBPFF_WRITE_INDEX_BRANCH_FILL				18
#define LIBPFF_WRITE_OFFSETS_INDEX_LEAF_FILL			18
#define LIBPFF_WRITE_DESCRIPTORS_INDEX_LEAF_FILL		14
#define LIBPFF_WRITE_INDEX_MAXIMUM_LEVELS			8

/* The heap-on-node and the b-tree-on-heap, also see [MS-PST] 2.3.1 and 2.3.2
 * With a fill of 90 percent the b-tree-on-heap arrays are cut at 402 records of 8 bytes
 */
#define LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE		3580
#define LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS			2047
#define LIBPFF_WRITE_HEAP_MAXIMUM_PAGES				65536
#define LIBPFF_WRITE_BTH_FILL_PERCENTAGE			90

/* The table context, also see [MS-PST] 2.3.4
 * The soft maximum values leave a safety margin: 65536 - 512 heap pages
 * and 173400 - 64 sub nodes, for a table of which a row can have more
 * sub nodes than that the margin is the number of its heap columns
 * A staged (small) table must fit a single heap page
 */
#define LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS			255
#define LIBPFF_WRITE_TABLE_ROW_MATRIX_IDENTIFIER		0x0000003fUL
#define LIBPFF_WRITE_TABLE_HEAP_PAGES_SOFT_MAXIMUM		65024
#define LIBPFF_WRITE_TABLE_SUB_NODES_SOFT_MAXIMUM		173336
#define LIBPFF_WRITE_TABLE_ROW_MATRIX_SOFT_MAXIMUM		0xff000000UL
#define LIBPFF_WRITE_TABLE_SMALL_MAXIMUM_SIZE			8176

/* The messaging layer limits
 * The mirror value is the retained copy of a column property,
 * the retained value that of a folder, message store or recipient value
 * The display names are the display to, cc and bcc values of a message,
 * which the library creates from the recipients
 * The root folder has depth 0
 * The named properties use the entry types 0x8000 up to 0xfffe
 */
#define LIBPFF_WRITE_MIRROR_VALUE_MAXIMUM_SIZE			262144

#define LIBPFF_WRITE_RETAINED_VALUE_MAXIMUM_SIZE		1048576
#define LIBPFF_WRITE_MAXIMUM_FOLDER_DEPTH			200
#define LIBPFF_WRITE_MAXIMUM_NAMED_PROPERTIES			0x7fff
#define LIBPFF_WRITE_DISPLAY_NAMES_MAXIMUM_SIZE			0x7fffffffUL

/* The data of a mirror value of this size and more is the data of a sub node,
 * which the row of the table shares with the item, as written by Outlook
 * The Inbox Repair Tool reports a row of which a value of this size and more
 * is a copy ("row doesn't match sub-object")
 */
#define LIBPFF_WRITE_MIRROR_VALUE_SUB_NODE_MINIMUM_SIZE		2048

/* The memory use
 * A block index chunk of 131072 entries is 1 MiB,
 * a node index chunk of 52428 entries is about 1 MiB
 */
#define LIBPFF_WRITE_IO_BUFFER_SIZE				1048576
#define LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES			131072
#define LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES			52428

/* The start values of the node identifier counters, also see [MS-PST] 2.2.2.6
 */
#define LIBPFF_WRITE_NODE_INDEX_START_DEFAULT			0x00000400UL
#define LIBPFF_WRITE_NODE_INDEX_START_SEARCH_FOLDER		0x00004000UL
#define LIBPFF_WRITE_NODE_INDEX_START_MESSAGE			0x00010000UL
#define LIBPFF_WRITE_NODE_INDEX_START_ASSOCIATED		0x00008000UL

/* The write states
 * CONFIGURING: after open, parameters can be set
 * WRITING:     the skeleton was created
 * FINALIZED:   the file was finalized
 * FAILED:      an IO or memory failure occurred, no valid file can result
 * ABORTED:     abort was signaled
 */
enum LIBPFF_WRITE_STATES
{
	LIBPFF_WRITE_STATE_CONFIGURING					= 1,
	LIBPFF_WRITE_STATE_WRITING					= 2,
	LIBPFF_WRITE_STATE_FINALIZED					= 3,
	LIBPFF_WRITE_STATE_FAILED					= 4,
	LIBPFF_WRITE_STATE_ABORTED					= 5
};

/* The (internal) write options
 * Which are used by the tests to write the variants of a file that other
 * implementations write and read, every variant is a valid file
 * MESSAGE_STATUS_IN_PC:       also store 0x0e17 in the message property context
 * OMIT_EMPTY_RECIPIENT_TABLE: do not write a recipient table without recipients
 * STORE_REPLICATION_VALUES:   write 0x0e380003, 0x6633000b and 0x66fa0003
 *                             in the message store
 * DENSITY_LIST_EMPTY:         write a density list without flags and entries
 * TEMPLATE_CONTENTS_COLUMNS:  write the contents tables with the columns of
 *                             the template of [MS-PST] 2.4.4.5.1 only,
 *                             without the columns Outlook adds to
 *                             the contents table of a folder it shows
 * INDEX_FULL_PAGES:           fill the index pages up to their maximum
 */
enum LIBPFF_WRITE_OPTIONS
{
	LIBPFF_WRITE_OPTION_MESSAGE_STATUS_IN_PC			= 0x00000001UL,
	LIBPFF_WRITE_OPTION_OMIT_EMPTY_RECIPIENT_TABLE			= 0x00000002UL,
	LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES			= 0x00000004UL,
	LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY				= 0x00000008UL,
	LIBPFF_WRITE_OPTION_TEMPLATE_CONTENTS_COLUMNS			= 0x00000010UL,
	LIBPFF_WRITE_OPTION_INDEX_FULL_PAGES				= 0x00000020UL
};

#endif /* !defined( _LIBPFF_WRITE_DEFINITIONS_H ) */

