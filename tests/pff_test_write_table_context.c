/*
 * Library write table context functions test program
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

#include <common.h>
#include <byte_stream.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcdata.h"
#include "pff_test_libcerror.h"
#include "pff_test_libfcache.h"
#include "pff_test_libfdata.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_functions.h"
#include "pff_test_write_ltp.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_record_entry.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_columns.h"
#include "../libpff/libpff_write_data_tree.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_heap.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_sub_node_tree.h"
#include "../libpff/libpff_write_table_context.h"
#include "../libpff/libpff_write_transaction.h"
#include "../libpff/libpff_write_value.h"

#define PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

/* The size of the buffer of the value data of the cells of a row
 */
#define PFF_TEST_WRITE_TABLE_CONTEXT_DATA_SIZE			1048576

/* The maximum memory usage of a table context in streaming mode
 */
#define PFF_TEST_WRITE_TABLE_CONTEXT_MAXIMUM_MEMORY_USAGE		( 64 * 1024 )

/* The maximum number of nodes of the test file
 */
#define PFF_TEST_WRITE_TABLE_CONTEXT_MAXIMUM_NUMBER_OF_NODES	64

/* The column sets of the nodes of the test file
 * WIDE:      the contents table template with 5 more columns,
 *            which contains every kind of cell
 * NARROW:    the receive folder table template
 * MAXIMUM:   255 columns
 */
enum PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SETS
{
	PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE		= 1,
	PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW		= 2,
	PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_MAXIMUM		= 3
};

/* The profiles of the rows of the nodes of the test file
 * SMALL:  3 of 4 cells exist, the values of variable size are 0 to 47 bytes
 * LARGE:  as SMALL, but the binary data column 0x7005 has a value
 *         of 0, 1, 3580, 3581 or 100000 bytes
 * EMPTY:  no cell exists
 * FIXED:  only the string column 0x001a exists with a value of 100 bytes
 */
enum PFF_TEST_WRITE_TABLE_CONTEXT_PROFILES
{
	PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL		= 1,
	PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_LARGE		= 2,
	PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_EMPTY		= 3,
	PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_FIXED		= 4
};

/* The layouts of the nodes of the test file
 * ANY:         the layout is determined by the values
 * SINGLE_PAGE: the table consists of a single heap page
 * SUB_NODE:    the row matrix is a sub node
 */
enum PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUTS
{
	PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_ANY			= 0,
	PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SINGLE_PAGE		= 1,
	PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE		= 2
};

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_table_context_node pff_test_write_table_context_node_t;

/* A node of the test file
 */
struct pff_test_write_table_context_node
{
	/* The (node) identifier
	 */
	uint32_t identifier;

	/* The column set
	 */
	int column_set_type;

	/* The table mode
	 */
	uint8_t mode;

	/* The profile of the rows
	 */
	int profile;

	/* The number of rows
	 */
	uint32_t number_of_rows;

	/* The expected layout
	 */
	int layout;

	/* The seed of the values
	 */
	uint32_t seed;

	/* The row version of the rows
	 * Which is a unique value of the file
	 */
	uint32_t row_version;

	/* The data size the table context determined when it was written
	 */
	uint64_t data_size;
};

/* The directory the test files are kept in, NULL to remove the test files
 */
const char *pff_test_write_table_context_output_directory = NULL;

/* The buffers of the value data
 */
uint8_t *pff_test_write_table_context_data          = NULL;
uint8_t *pff_test_write_table_context_expected_data = NULL;

/* The data of the table template nodes of a message store created by Outlook:
 * the hierarchy table 0x60d, the contents table 0x60e, the associated contents
 * table 0x60f, the search contents table 0x610, the attachment table 0x671
 * and the recipient table 0x692
 * The data of the nodes of a message store created by Outlook is that of
 * Empty.pst of outlook-pst-rs (https://github.com/microsoft/outlook-pst-rs,
 * MIT license, Copyright (c) Microsoft Corporation)
 */
uint8_t pff_test_write_table_context_data1[ 156 ] = {
	0x92, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x0d, 0x34, 0x00, 0x34, 0x00, 0x35, 0x00, 0x37, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x30, 0x0e, 0x14, 0x00,
	0x04, 0x06, 0x14, 0x00, 0x33, 0x0e, 0x18, 0x00, 0x08, 0x07, 0x02, 0x01, 0x34, 0x0e, 0x20, 0x00,
	0x04, 0x08, 0x03, 0x00, 0x38, 0x0e, 0x24, 0x00, 0x04, 0x09, 0x1f, 0x00, 0x01, 0x30, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0x02, 0x36, 0x0c, 0x00, 0x04, 0x03, 0x03, 0x00, 0x03, 0x36, 0x10, 0x00,
	0x04, 0x04, 0x0b, 0x00, 0x0a, 0x36, 0x34, 0x00, 0x01, 0x05, 0x1f, 0x00, 0x13, 0x36, 0x28, 0x00,
	0x04, 0x0a, 0x03, 0x00, 0x35, 0x66, 0x2c, 0x00, 0x04, 0x0b, 0x03, 0x00, 0x36, 0x66, 0x30, 0x00,
	0x04, 0x0c, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x92, 0x00 };

uint8_t pff_test_write_table_context_data2[ 276 ] = {
	0x0a, 0x01, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x1c, 0x78, 0x00, 0x78, 0x00, 0x7a, 0x00, 0x7e, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x17, 0x00, 0x14, 0x00,
	0x04, 0x05, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00, 0x04, 0x03, 0x03, 0x00, 0x36, 0x00, 0x3c, 0x00,
	0x04, 0x0f, 0x1f, 0x00, 0x37, 0x00, 0x1c, 0x00, 0x04, 0x07, 0x40, 0x00, 0x39, 0x00, 0x28, 0x00,
	0x08, 0x09, 0x1f, 0x00, 0x42, 0x00, 0x18, 0x00, 0x04, 0x06, 0x0b, 0x00, 0x57, 0x00, 0x78, 0x00,
	0x01, 0x0d, 0x0b, 0x00, 0x58, 0x00, 0x79, 0x00, 0x01, 0x0e, 0x1f, 0x00, 0x70, 0x00, 0x44, 0x00,
	0x04, 0x11, 0x02, 0x01, 0x71, 0x00, 0x48, 0x00, 0x04, 0x12, 0x1f, 0x00, 0x03, 0x0e, 0x38, 0x00,
	0x04, 0x0c, 0x1f, 0x00, 0x04, 0x0e, 0x34, 0x00, 0x04, 0x0b, 0x40, 0x00, 0x06, 0x0e, 0x20, 0x00,
	0x08, 0x08, 0x03, 0x00, 0x07, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x03, 0x00, 0x08, 0x0e, 0x30, 0x00,
	0x04, 0x0a, 0x03, 0x00, 0x17, 0x0e, 0x08, 0x00, 0x04, 0x02, 0x02, 0x01, 0x30, 0x0e, 0x5c, 0x00,
	0x04, 0x16, 0x14, 0x00, 0x33, 0x0e, 0x60, 0x00, 0x08, 0x17, 0x02, 0x01, 0x34, 0x0e, 0x68, 0x00,
	0x04, 0x18, 0x03, 0x00, 0x38, 0x0e, 0x74, 0x00, 0x04, 0x1b, 0x02, 0x01, 0x3c, 0x0e, 0x70, 0x00,
	0x04, 0x1a, 0x02, 0x01, 0x3d, 0x0e, 0x6c, 0x00, 0x04, 0x19, 0x03, 0x00, 0x97, 0x10, 0x40, 0x00,
	0x04, 0x10, 0x40, 0x00, 0x08, 0x30, 0x54, 0x00, 0x08, 0x15, 0x02, 0x01, 0x13, 0x30, 0x4c, 0x00,
	0x04, 0x13, 0x03, 0x00, 0xc6, 0x65, 0x50, 0x00, 0x04, 0x14, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x0a, 0x01 };

uint8_t pff_test_write_table_context_data3[ 172 ] = {
	0xa2, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x0f, 0x38, 0x00, 0x38, 0x00, 0x39, 0x00, 0x3b, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00,
	0x04, 0x03, 0x03, 0x00, 0x07, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x03, 0x00, 0x17, 0x0e, 0x08, 0x00,
	0x04, 0x02, 0x1f, 0x00, 0x01, 0x30, 0x14, 0x00, 0x04, 0x05, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x1f, 0x00, 0x00, 0x68, 0x2c, 0x00,
	0x04, 0x0b, 0x0b, 0x00, 0x03, 0x68, 0x38, 0x00, 0x01, 0x0c, 0x03, 0x10, 0x05, 0x68, 0x30, 0x00,
	0x04, 0x0d, 0x1f, 0x00, 0x2f, 0x68, 0x34, 0x00, 0x04, 0x0e, 0x03, 0x00, 0x03, 0x70, 0x18, 0x00,
	0x04, 0x06, 0x02, 0x01, 0x04, 0x70, 0x1c, 0x00, 0x04, 0x07, 0x02, 0x01, 0x05, 0x70, 0x20, 0x00,
	0x04, 0x08, 0x1f, 0x00, 0x06, 0x70, 0x24, 0x00, 0x04, 0x09, 0x03, 0x00, 0x07, 0x70, 0x28, 0x00,
	0x04, 0x0a, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0xa2, 0x00 };

uint8_t pff_test_write_table_context_data4[ 204 ] = {
	0xc2, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x13, 0x48, 0x00, 0x48, 0x00, 0x4b, 0x00, 0x4e, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x17, 0x00, 0x1c, 0x00,
	0x04, 0x07, 0x1f, 0x00, 0x1a, 0x00, 0x14, 0x00, 0x04, 0x05, 0x03, 0x00, 0x36, 0x00, 0x3c, 0x00,
	0x04, 0x10, 0x1f, 0x00, 0x37, 0x00, 0x24, 0x00, 0x04, 0x09, 0x1f, 0x00, 0x42, 0x00, 0x20, 0x00,
	0x04, 0x08, 0x0b, 0x00, 0x57, 0x00, 0x48, 0x00, 0x01, 0x0e, 0x0b, 0x00, 0x58, 0x00, 0x49, 0x00,
	0x01, 0x0f, 0x1f, 0x00, 0x03, 0x0e, 0x38, 0x00, 0x04, 0x0d, 0x1f, 0x00, 0x04, 0x0e, 0x34, 0x00,
	0x04, 0x0c, 0x1f, 0x00, 0x05, 0x0e, 0x0c, 0x00, 0x04, 0x03, 0x40, 0x00, 0x06, 0x0e, 0x28, 0x00,
	0x08, 0x0a, 0x03, 0x00, 0x07, 0x0e, 0x18, 0x00, 0x04, 0x06, 0x03, 0x00, 0x08, 0x0e, 0x30, 0x00,
	0x04, 0x0b, 0x03, 0x00, 0x17, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x0b, 0x00, 0x2a, 0x0e, 0x4a, 0x00,
	0x01, 0x11, 0x40, 0x00, 0x08, 0x30, 0x40, 0x00, 0x08, 0x12, 0x03, 0x00, 0xf1, 0x67, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0xc2, 0x00 };

uint8_t pff_test_write_table_context_data5[ 100 ] = {
	0x5a, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x06, 0x18, 0x00, 0x18, 0x00, 0x18, 0x00, 0x19, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x20, 0x0e, 0x0c, 0x00,
	0x04, 0x03, 0x1f, 0x00, 0x04, 0x37, 0x14, 0x00, 0x04, 0x05, 0x03, 0x00, 0x05, 0x37, 0x10, 0x00,
	0x04, 0x04, 0x03, 0x00, 0x0b, 0x37, 0x08, 0x00, 0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x5a, 0x00 };

uint8_t pff_test_write_table_context_data6[ 164 ] = {
	0x9a, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x0e, 0x30, 0x00, 0x30, 0x00, 0x32, 0x00, 0x34, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x15, 0x0c, 0x18, 0x00,
	0x04, 0x07, 0x0b, 0x00, 0x0f, 0x0e, 0x30, 0x00, 0x01, 0x02, 0x02, 0x01, 0xf9, 0x0f, 0x20, 0x00,
	0x04, 0x09, 0x03, 0x00, 0xfe, 0x0f, 0x24, 0x00, 0x04, 0x0a, 0x02, 0x01, 0xff, 0x0f, 0x10, 0x00,
	0x04, 0x05, 0x1f, 0x00, 0x01, 0x30, 0x14, 0x00, 0x04, 0x06, 0x1f, 0x00, 0x02, 0x30, 0x08, 0x00,
	0x04, 0x03, 0x1f, 0x00, 0x03, 0x30, 0x0c, 0x00, 0x04, 0x04, 0x02, 0x01, 0x0b, 0x30, 0x1c, 0x00,
	0x04, 0x08, 0x03, 0x00, 0x00, 0x39, 0x28, 0x00, 0x04, 0x0b, 0x1f, 0x00, 0xff, 0x39, 0x2c, 0x00,
	0x04, 0x0d, 0x0b, 0x00, 0x40, 0x3a, 0x31, 0x00, 0x01, 0x0c, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x9a, 0x00 };

/* The data of the receive folder table 0x62b of a message store created
 * by Outlook: one row with a zero-length message class
 */
uint8_t pff_test_write_table_context_data7[ 114 ] = {
	0x64, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x60, 0x00, 0x00, 0x00, 0x7c, 0x04, 0x10, 0x00, 0x10, 0x00, 0x10, 0x00, 0x11, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00,
	0x04, 0x03, 0x03, 0x00, 0x05, 0x66, 0x08, 0x00, 0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x22, 0x01, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0xf0, 0x00, 0x04, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x4a, 0x00, 0x52, 0x00,
	0x63, 0x00 };

/* The data of the hierarchy table of [MS-PST] 3.11
 */
uint8_t pff_test_write_table_context_data8[ 464 ] = {
	0xbc, 0x01, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x60, 0x00, 0x00, 0x00, 0x7c, 0x0d, 0x34, 0x00, 0x34, 0x00, 0x35, 0x00, 0x37, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x30, 0x0e, 0x14, 0x00,
	0x04, 0x06, 0x14, 0x00, 0x33, 0x0e, 0x18, 0x00, 0x08, 0x07, 0x02, 0x01, 0x34, 0x0e, 0x20, 0x00,
	0x04, 0x08, 0x03, 0x00, 0x38, 0x0e, 0x24, 0x00, 0x04, 0x09, 0x1f, 0x00, 0x01, 0x30, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0x02, 0x36, 0x0c, 0x00, 0x04, 0x03, 0x03, 0x00, 0x03, 0x36, 0x10, 0x00,
	0x04, 0x04, 0x0b, 0x00, 0x0a, 0x36, 0x34, 0x00, 0x01, 0x05, 0x1f, 0x00, 0x13, 0x36, 0x28, 0x00,
	0x04, 0x0a, 0x03, 0x00, 0x35, 0x66, 0x2c, 0x00, 0x04, 0x0b, 0x03, 0x00, 0x36, 0x66, 0x30, 0x00,
	0x04, 0x0c, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x23, 0x22, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x22, 0x80, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x42, 0x80, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x22, 0x80, 0x00, 0x00, 0x0e, 0x00,
	0x00, 0x00, 0xa0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0xfc,
	0x00, 0x42, 0x80, 0x00, 0x00, 0x06, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfc, 0x00, 0x23, 0x22, 0x00, 0x00, 0x0b, 0x00, 0x00, 0x00,
	0xe0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfc, 0x00, 0x54,
	0x00, 0x6f, 0x00, 0x70, 0x00, 0x20, 0x00, 0x6f, 0x00, 0x66, 0x00, 0x20, 0x00, 0x50, 0x00, 0x65,
	0x00, 0x72, 0x00, 0x73, 0x00, 0x6f, 0x00, 0x6e, 0x00, 0x61, 0x00, 0x6c, 0x00, 0x20, 0x00, 0x46,
	0x00, 0x6f, 0x00, 0x6c, 0x00, 0x64, 0x00, 0x65, 0x00, 0x72, 0x00, 0x73, 0x00, 0x53, 0x00, 0x65,
	0x00, 0x61, 0x00, 0x72, 0x00, 0x63, 0x00, 0x68, 0x00, 0x20, 0x00, 0x52, 0x00, 0x6f, 0x00, 0x6f,
	0x00, 0x74, 0x00, 0x53, 0x00, 0x50, 0x00, 0x41, 0x00, 0x4d, 0x00, 0x20, 0x00, 0x53, 0x00, 0x65,
	0x00, 0x61, 0x00, 0x72, 0x00, 0x63, 0x00, 0x68, 0x00, 0x20, 0x00, 0x46, 0x00, 0x6f, 0x00, 0x6c,
	0x00, 0x64, 0x00, 0x65, 0x00, 0x72, 0x00, 0x20, 0x00, 0x32, 0x00, 0x00, 0x07, 0x00, 0x00, 0x00,
	0x0c, 0x00, 0x14, 0x00, 0x92, 0x00, 0xaa, 0x00, 0x4f, 0x01, 0x7d, 0x01, 0x93, 0x01, 0xbb, 0x01 };

/* The data of the contents table 0x802e of a message store created by Outlook:
 * the contents table template with 31 more columns
 */
uint8_t pff_test_write_table_context_data9[ 524 ] = {
	0x02, 0x02, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x3b, 0xf0, 0x00, 0xf0, 0x00, 0xf8, 0x00, 0x00, 0x01, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x15, 0x00, 0xe0, 0x00,
	0x08, 0x38, 0x03, 0x00, 0x17, 0x00, 0x14, 0x00, 0x04, 0x05, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00,
	0x04, 0x03, 0x40, 0x00, 0x30, 0x00, 0xd8, 0x00, 0x08, 0x37, 0x03, 0x00, 0x36, 0x00, 0x3c, 0x00,
	0x04, 0x0f, 0x1f, 0x00, 0x37, 0x00, 0x1c, 0x00, 0x04, 0x07, 0x40, 0x00, 0x39, 0x00, 0x28, 0x00,
	0x08, 0x09, 0x1f, 0x00, 0x42, 0x00, 0x18, 0x00, 0x04, 0x06, 0x0b, 0x00, 0x57, 0x00, 0xf0, 0x00,
	0x01, 0x0d, 0x0b, 0x00, 0x58, 0x00, 0xf1, 0x00, 0x01, 0x0e, 0x1f, 0x00, 0x70, 0x00, 0x44, 0x00,
	0x04, 0x11, 0x02, 0x01, 0x71, 0x00, 0x48, 0x00, 0x04, 0x12, 0x1f, 0x00, 0x03, 0x0e, 0x38, 0x00,
	0x04, 0x0c, 0x1f, 0x00, 0x04, 0x0e, 0x34, 0x00, 0x04, 0x0b, 0x40, 0x00, 0x06, 0x0e, 0x20, 0x00,
	0x08, 0x08, 0x03, 0x00, 0x07, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x03, 0x00, 0x08, 0x0e, 0x30, 0x00,
	0x04, 0x0a, 0x03, 0x00, 0x17, 0x0e, 0x08, 0x00, 0x04, 0x02, 0x03, 0x00, 0x2b, 0x0e, 0xbc, 0x00,
	0x04, 0x2f, 0x02, 0x01, 0x30, 0x0e, 0x5c, 0x00, 0x04, 0x16, 0x14, 0x00, 0x33, 0x0e, 0x60, 0x00,
	0x08, 0x17, 0x02, 0x01, 0x34, 0x0e, 0x68, 0x00, 0x04, 0x18, 0x03, 0x00, 0x38, 0x0e, 0x74, 0x00,
	0x04, 0x1b, 0x02, 0x01, 0x3c, 0x0e, 0x70, 0x00, 0x04, 0x1a, 0x02, 0x01, 0x3d, 0x0e, 0x6c, 0x00,
	0x04, 0x19, 0x03, 0x00, 0xa2, 0x0e, 0xc4, 0x00, 0x04, 0x31, 0x1f, 0x00, 0x35, 0x10, 0x9c, 0x00,
	0x04, 0x29, 0x03, 0x00, 0x80, 0x10, 0x78, 0x00, 0x04, 0x1c, 0x03, 0x00, 0x90, 0x10, 0x8c, 0x00,
	0x04, 0x21, 0x03, 0x00, 0x95, 0x10, 0x88, 0x00, 0x04, 0x20, 0x03, 0x00, 0x97, 0x10, 0x40, 0x00,
	0x04, 0x10, 0x40, 0x00, 0x08, 0x30, 0x54, 0x00, 0x08, 0x15, 0x02, 0x01, 0x0b, 0x30, 0x98, 0x00,
	0x04, 0x28, 0x02, 0x01, 0x13, 0x30, 0x4c, 0x00, 0x04, 0x13, 0x03, 0x00, 0x02, 0x36, 0x84, 0x00,
	0x04, 0x1f, 0x03, 0x00, 0xc6, 0x65, 0x50, 0x00, 0x04, 0x14, 0x1f, 0x00, 0x19, 0x66, 0xec, 0x00,
	0x04, 0x3a, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x03, 0x00, 0x01, 0x6e, 0xc0, 0x00, 0x04, 0x30, 0x03, 0x00, 0x10, 0x80, 0x7c, 0x00,
	0x04, 0x1d, 0x03, 0x00, 0x11, 0x80, 0x80, 0x00, 0x04, 0x1e, 0x0b, 0x00, 0x12, 0x80, 0xf2, 0x00,
	0x01, 0x22, 0x1f, 0x10, 0x13, 0x80, 0x90, 0x00, 0x04, 0x23, 0x03, 0x00, 0x14, 0x80, 0x94, 0x00,
	0x04, 0x24, 0x0b, 0x00, 0x15, 0x80, 0xf3, 0x00, 0x01, 0x25, 0x0b, 0x00, 0x16, 0x80, 0xf4, 0x00,
	0x01, 0x26, 0x0b, 0x00, 0x17, 0x80, 0xf5, 0x00, 0x01, 0x27, 0x02, 0x01, 0x18, 0x80, 0xa0, 0x00,
	0x04, 0x2a, 0x40, 0x00, 0x19, 0x80, 0xa4, 0x00, 0x08, 0x2b, 0x40, 0x00, 0x1a, 0x80, 0xac, 0x00,
	0x08, 0x2c, 0x40, 0x00, 0x1b, 0x80, 0xb4, 0x00, 0x08, 0x2d, 0x0b, 0x00, 0x1c, 0x80, 0xf6, 0x00,
	0x01, 0x2e, 0x1f, 0x00, 0x1d, 0x80, 0xc8, 0x00, 0x04, 0x32, 0x0b, 0x00, 0x1e, 0x80, 0xf7, 0x00,
	0x01, 0x33, 0x03, 0x00, 0x1f, 0x80, 0xcc, 0x00, 0x04, 0x34, 0x03, 0x00, 0x20, 0x80, 0xd0, 0x00,
	0x04, 0x35, 0x03, 0x00, 0x21, 0x80, 0xd4, 0x00, 0x04, 0x36, 0x03, 0x00, 0x22, 0x80, 0xe8, 0x00,
	0x04, 0x39, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x02, 0x02 };

/* The row identifier and the row version column
 */
libpff_write_column_t pff_test_write_table_context_columns1[ 2 ] = {
	{ 0x67f20003UL, 0, 4, 0 },
	{ 0x67f30003UL, 4, 4, 1 } };

uint16_t pff_test_write_table_context_end_offsets1[ 4 ] = { 8, 8, 8, 9 };

/* Creates the column set of a column set type
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_create_column_set(
     libpff_write_column_set_t **column_set,
     int column_set_type )
{
	uint32_t wide_tags[ 5 ]      = { 0x70010002UL, 0x70020048UL, 0x70031003UL, 0x7004001eUL, 0x70050102UL };
	uint16_t maximum_types[ 8 ]  = { 0x0003, 0x000b, 0x0040, 0x0002, 0x001f, 0x0014, 0x0102, 0x0048 };

	libcerror_error_t *error     = NULL;
	int result                   = 0;
	int tag_index                = 0;

	switch( column_set_type )
	{
		case PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE:
			result = libpff_write_column_set_initialize_from_template(
			          column_set,
			          LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			for( tag_index = 0;
			     tag_index < 5;
			     tag_index++ )
			{
				result = libpff_write_column_set_add_column(
				          *column_set,
				          wide_tags[ tag_index ],
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );
			}
			break;

		case PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW:
			result = libpff_write_column_set_initialize_from_template(
			          column_set,
			          LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			break;

		default:
			result = libpff_write_column_set_initialize(
			          column_set,
			          pff_test_write_table_context_columns1,
			          2,
			          pff_test_write_table_context_end_offsets1,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			for( tag_index = 2;
			     tag_index < 255;
			     tag_index++ )
			{
				result = libpff_write_column_set_add_column(
				          *column_set,
				          ( (uint32_t) ( 0x1000 + tag_index ) << 16 ) | maximum_types[ tag_index % 8 ],
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );
			}
			break;
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( *column_set != NULL )
	{
		libpff_write_column_set_free(
		 column_set,
		 NULL );
	}
	return( 0 );
}

/* Determines the cell of a column in a row of a node
 * The cell is a function of the seed, the row identifier and the tag
 * The data is the value data as it is expected to be read
 * Returns 1 if the cell exists or 0 if not
 */
int pff_test_write_table_context_get_cell(
     pff_test_write_table_context_node_t *node,
     uint32_t row_identifier,
     uint32_t tag,
     uint8_t *data,
     size_t *data_size )
{
	uint32_t large_sizes[ 5 ] = { 0, 1, 3580, 3581, 100000 };

	size_t data_offset        = 0;
	size_t fixed_size         = 0;
	size_t safe_data_size     = 0;
	uint32_t hash             = 0;
	int exists                = 0;

	hash  = ( node->seed * 0x9e3779b1UL ) ^ ( row_identifier * 0x85ebca77UL ) ^ ( tag * 0xc2b2ae3dUL );
	hash ^= hash >> 15;
	hash *= 0x85ebca77UL;
	hash ^= hash >> 13;

	switch( tag & 0x0000ffffUL )
	{
		case 0x0002:
			fixed_size = 2;
			break;

		case 0x0003:
			fixed_size = 4;
			break;

		case 0x000b:
			fixed_size = 1;
			break;

		case 0x0014:
		case 0x0040:
			fixed_size = 8;
			break;

		case 0x0048:
			fixed_size = 16;
			break;

		default:
			break;
	}
	safe_data_size = fixed_size;

	switch( node->profile )
	{
		case PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL:
		case PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_LARGE:
			exists = ( ( hash % 4 ) != 0 );

			if( fixed_size == 0 )
			{
				if( ( ( hash >> 4 ) % 8 ) == 0 )
				{
					safe_data_size = 0;
				}
				else
				{
					safe_data_size = ( hash >> 8 ) % 48;
				}
				if( ( node->profile == PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_LARGE )
				 && ( tag == 0x70050102UL ) )
				{
					exists         = 1;
					safe_data_size = large_sizes[ ( row_identifier / 0x20 ) % 5 ];
				}
			}
			break;

		case PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_FIXED:
			if( tag == 0x001a001fUL )
			{
				exists         = 1;
				safe_data_size = 100;
			}
			break;

		default:
			break;
	}
	if( ( tag & 0x0000ffffUL ) == 0x001f )
	{
		safe_data_size &= ~( (size_t) 1 );
	}
	else if( ( tag & 0x0000ffffUL ) == 0x1003 )
	{
		safe_data_size &= ~( (size_t) 3 );
	}
	if( exists == 0 )
	{
		/* The cell of a value that is stored in the row consists of 0-byte values
		 */
		if( ( fixed_size == 0 )
		 || ( fixed_size == 16 ) )
		{
			safe_data_size = 0;
		}
		memory_set(
		 data,
		 0,
		 safe_data_size );
	}
	else if( ( tag & 0x0000ffffUL ) == 0x000b )
	{
		data[ 0 ] = (uint8_t) ( hash & 1 );
	}
	else
	{
		for( data_offset = 0;
		     data_offset < safe_data_size;
		     data_offset++ )
		{
			data[ data_offset ] = (uint8_t) ( hash + ( data_offset * 7 ) + ( data_offset >> 8 ) );
		}
	}
	*data_size = safe_data_size;

	return( exists );
}

/* Retrieves the row identifier of the row with a specific number in the order
 * the rows are appended: in batch mode the row identifiers descend
 * Returns the row identifier
 */
uint32_t pff_test_write_table_context_get_row_identifier(
          pff_test_write_table_context_node_t *node,
          uint32_t row_number )
{
	if( node->mode == LIBPFF_WRITE_TABLE_MODE_BATCH )
	{
		return( 0x20 * ( node->number_of_rows - row_number ) );
	}
	return( 0x20 * ( row_number + 1 ) );
}

/* Reads the data of a block
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_read_block(
     pff_test_write_ltp_file_t *file,
     uint64_t data_identifier,
     uint8_t *block_data,
     uint16_t block_data_size )
{
	libcerror_error_t *error = NULL;
	ssize_t read_count       = 0;
	off64_t file_offset      = 0;
	uint64_t entry_index     = 0;
	uint64_t identifier      = 0;
	uint16_t data_size       = 0;
	uint8_t flags            = 0;
	int result               = 0;

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "file->ndb->block_index->number_of_entries",
	 (int) file->ndb->block_index->number_of_entries,
	 0 );

	for( entry_index = file->ndb->block_index->number_of_entries;
	     entry_index > 0;
	     entry_index-- )
	{
		result = libpff_write_block_index_get_entry(
		          file->ndb->block_index,
		          entry_index - 1,
		          &identifier,
		          &file_offset,
		          &data_size,
		          &flags,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		if( identifier == data_identifier )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 data_identifier );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 block_data_size );

	result = libpff_write_io_flush(
	          file->ndb->io,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	read_count = libbfio_handle_read_buffer_at_offset(
	              file->file_io_handle,
	              block_data,
	              (size_t) block_data_size,
	              file_offset,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) block_data_size );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Retrieves the number of blocks that are not deleted
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_get_number_of_live_blocks(
     libpff_write_ndb_t *ndb,
     uint64_t *number_of_live_blocks )
{
	libcerror_error_t *error = NULL;
	off64_t file_offset      = 0;
	uint64_t entry_index     = 0;
	uint64_t identifier      = 0;
	uint16_t data_size       = 0;
	uint8_t flags            = 0;
	int result               = 0;

	*number_of_live_blocks = 0;

	for( entry_index = 0;
	     entry_index < ndb->block_index->number_of_entries;
	     entry_index++ )
	{
		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          entry_index,
		          &identifier,
		          &file_offset,
		          &data_size,
		          &flags,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		if( ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) == 0 )
		{
			*number_of_live_blocks += 1;
		}
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Checks the blocks of the row matrix of a table context that was written
 * Every block but the last one has the maximum size and the last block
 * consists of the remaining rows, also see [MS-PST] 2.3.4.4.2
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_check_row_matrix(
     libpff_write_ndb_t *ndb,
     libpff_write_table_context_t *table_context )
{
	uint8_t block_data[ 8192 ];

	libcerror_error_t *error      = NULL;
	ssize_t read_count            = 0;
	off64_t file_offset           = 0;
	uint64_t data_identifier      = 0;
	uint64_t entry_identifier     = 0;
	uint64_t entry_index          = 0;
	uint64_t identifier           = 0;
	uint64_t number_of_blocks     = 0;
	uint64_t number_of_last_rows  = 0;
	uint64_t row_matrix_size      = 0;
	uint32_t total_size           = 0;
	uint16_t block_size           = 0;
	uint16_t data_size            = 0;
	uint16_t number_of_entries    = 0;
	uint8_t flags                 = 0;
	int is_root                   = 1;
	int result                    = 0;
	int sub_node_index            = 0;

	for( sub_node_index = 0;
	     sub_node_index < table_context->sub_node_tree->number_of_entries;
	     sub_node_index++ )
	{
		if( table_context->sub_node_tree->entries[ sub_node_index ].identifier == LIBPFF_WRITE_TABLE_ROW_MATRIX_IDENTIFIER )
		{
			data_identifier = table_context->sub_node_tree->entries[ sub_node_index ].data_identifier;

			break;
		}
	}
	if( sub_node_index >= table_context->sub_node_tree->number_of_entries )
	{
		/* The row matrix is stored in the heap
		 */
		return( 1 );
	}
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "table_context->number_of_rows",
	 (int) ( table_context->number_of_rows != 0 ),
	 0 );

	result = libpff_write_table_context_get_row_matrix_size(
	          table_context,
	          &row_matrix_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	number_of_blocks    = ( ( table_context->number_of_rows - 1 ) / table_context->rows_per_block ) + 1;
	number_of_last_rows = table_context->number_of_rows - ( ( number_of_blocks - 1 ) * table_context->rows_per_block );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "row_matrix_size",
	 row_matrix_size,
	 ( ( number_of_blocks - 1 ) * 8176 ) + ( number_of_last_rows * table_context->row_size ) );

	result = libpff_write_io_flush(
	          ndb->io,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Follow the last entries of the data tree (XXBLOCK, XBLOCK) to the last block
	 */
	while( ( data_identifier & 0x02 ) != 0 )
	{
		for( entry_index = ndb->block_index->number_of_entries;
		     entry_index > 0;
		     entry_index-- )
		{
			result = libpff_write_block_index_get_entry(
			          ndb->block_index,
			          entry_index - 1,
			          &identifier,
			          &file_offset,
			          &data_size,
			          &flags,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			if( identifier == data_identifier )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifier",
		 identifier,
		 data_identifier );

		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "data_size",
		 (int) data_size,
		 8 );

		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "data_size",
		 (int) data_size,
		 8177 );

		read_count = libbfio_handle_read_buffer_at_offset(
		              ndb->io->file_io_handle,
		              block_data,
		              (size_t) data_size,
		              file_offset,
		              &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) data_size );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "block_data[ 0 ]",
		 block_data[ 0 ],
		 0x01 );

		byte_stream_copy_to_uint16_little_endian(
		 &( block_data[ 2 ] ),
		 number_of_entries );

		byte_stream_copy_to_uint32_little_endian(
		 &( block_data[ 4 ] ),
		 total_size );

		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_entries",
		 (int) number_of_entries,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "data_size",
		 data_size,
		 8 + ( 8 * number_of_entries ) );

		if( is_root != 0 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "total_size",
			 (uint64_t) total_size,
			 row_matrix_size );

			is_root = 0;
		}
		if( block_data[ 1 ] == 0x01 )
		{
			/* Every block but the last one has the maximum size
			 */
			for( entry_index = 0;
			     entry_index < (uint64_t) ( number_of_entries - 1 );
			     entry_index++ )
			{
				byte_stream_copy_to_uint64_little_endian(
				 &( block_data[ 8 + ( 8 * entry_index ) ] ),
				 entry_identifier );

				result = libpff_write_block_index_get_data_size_by_identifier(
				          ndb->block_index,
				          entry_identifier,
				          &block_size,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT16(
				 "block_size",
				 block_size,
				 8176 );
			}
		}
		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ 8 + ( 8 * ( number_of_entries - 1 ) ) ] ),
		 data_identifier );
	}
	result = libpff_write_block_index_get_data_size_by_identifier(
	          ndb->block_index,
	          data_identifier,
	          &block_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_size",
	 (uint64_t) block_size,
	 number_of_last_rows * table_context->row_size );

	if( is_root != 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_blocks",
		 number_of_blocks,
		 (uint64_t) 1 );
	}
	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "number of rows: %" PRIu64 " row size: %" PRIu16 " data identifier: 0x%08" PRIx64 "\n",
	 table_context->number_of_rows,
	 table_context->row_size,
	 data_identifier );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Writes a table context without rows of a column set and
 * compares the block with the expected data
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_write_empty_sample(
     pff_test_write_ltp_file_t *file,
     libpff_write_column_set_t *column_set,
     const uint8_t *expected_data,
     uint16_t expected_data_size )
{
	uint8_t block_data[ 1024 ];

	libcerror_error_t *error                    = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint64_t data_identifier                    = 0;
	uint64_t sub_nodes_identifier               = 0;
	int mode                                    = 0;
	int result                                  = 0;

	for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
	     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
	     mode++ )
	{
		result = libpff_write_table_context_initialize(
		          &table_context,
		          file->ndb,
		          NULL,
		          column_set,
		          (uint8_t) mode,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->staged_size",
		 (uint64_t) table_context->staged_size,
		 (uint64_t) expected_data_size );

		sub_nodes_identifier = 1;

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 (uint64_t) 0 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_context->state",
		 table_context->state,
		 LIBPFF_WRITE_TABLE_STATE_WRITTEN );

		result = libpff_write_table_context_free(
		          &table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_table_context_read_block(
		          file,
		          data_identifier,
		          block_data,
		          expected_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "block_data",
		 memory_compare( block_data, expected_data, expected_data_size ),
		 0 );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_table_context_write function with the table templates,
 * the receive folder table and the contents table of a message store created
 * by Outlook and with the hierarchy table of [MS-PST] 3.11
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_write_samples(
     void )
{
	libpff_write_cell_t cells[ 4 ];
	uint8_t block_data[ 1024 ];
	uint8_t boolean_data[ 1 ];
	uint8_t integer_data[ 4 ];

	pff_test_write_ltp_file_t file;

	/* The table templates: the template type and the size of the node
	 */
	int test_templates[ 6 ][ 2 ] = {
		{ LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,           156 },
		{ LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,            276 },
		{ LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS, 172 },
		{ LIBPFF_WRITE_TABLE_TEMPLATE_SEARCH_CONTENTS,     204 },
		{ LIBPFF_WRITE_TABLE_TEMPLATE_ATTACHMENTS,         100 },
		{ LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,          164 } };

	const uint8_t *test_templates_data[ 6 ] = {
		pff_test_write_table_context_data1,
		pff_test_write_table_context_data2,
		pff_test_write_table_context_data3,
		pff_test_write_table_context_data4,
		pff_test_write_table_context_data5,
		pff_test_write_table_context_data6 };

	/* The rows of the hierarchy table of [MS-PST] 3.11: the row identifier,
	 * the row version, the offset and the size of the display name
	 * and the value of the has sub folders column
	 */
	uint32_t test_rows[ 3 ][ 5 ] = {
		{ 0x00008022UL, 0x0000000eUL, 335, 46, 1 },
		{ 0x00008042UL, 0x00000006UL, 381, 22, 0 },
		{ 0x00002223UL, 0x0000000bUL, 403, 40, 0 } };

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint64_t data_identifier                    = 0;
	uint64_t sub_nodes_identifier               = 0;
	int mode                                    = 0;
	int result                                  = 0;
	int row_index                               = 0;
	int tag_index                               = 0;
	int template_index                          = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test the table templates
	 */
	for( template_index = 0;
	     template_index < 6;
	     template_index++ )
	{
		result = libpff_write_column_set_initialize_from_template(
		          &column_set,
		          test_templates[ template_index ][ 0 ],
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_table_context_write_empty_sample(
		          &file,
		          column_set,
		          test_templates_data[ template_index ],
		          (uint16_t) test_templates[ template_index ][ 1 ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_column_set_free(
		          &column_set,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Test the contents table with the extended set of columns
	 */
	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( tag_index = 0;
	     tag_index < LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS;
	     tag_index++ )
	{
		result = libpff_write_column_set_add_column(
		          column_set,
		          libpff_write_columns_extended_contents_tags[ tag_index ],
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = pff_test_write_table_context_write_empty_sample(
	          &file,
	          column_set,
	          pff_test_write_table_context_data9,
	          524 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test the receive folder table: a row with the row identifier 1,
	 * the row version 2, a zero-length message class and the folder 0x122
	 */
	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
	     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
	     mode++ )
	{
		result = libpff_write_table_context_initialize(
		          &table_context,
		          file.ndb,
		          NULL,
		          column_set,
		          (uint8_t) mode,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		byte_stream_copy_from_uint32_little_endian(
		 integer_data,
		 0x00000122UL );

		cells[ 0 ].tag       = 0x66050003UL;
		cells[ 0 ].data      = integer_data;
		cells[ 0 ].data_size = 4;
		cells[ 1 ].tag       = 0x001a001fUL;
		cells[ 1 ].data      = NULL;
		cells[ 1 ].data_size = 0;

		result = libpff_write_table_context_append_row(
		          table_context,
		          1,
		          2,
		          cells,
		          2,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->staged_size",
		 (uint64_t) table_context->staged_size,
		 (uint64_t) 114 );

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 (uint64_t) 0 );

		result = libpff_write_table_context_free(
		          &table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_table_context_read_block(
		          &file,
		          data_identifier,
		          block_data,
		          114 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "block_data",
		 memory_compare( block_data, pff_test_write_table_context_data7, 114 ),
		 0 );
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test the hierarchy table of [MS-PST] 3.11: the rows are not
	 * in the order of the row identifiers
	 */
	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_BATCH,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( row_index = 0;
	     row_index < 3;
	     row_index++ )
	{
		byte_stream_copy_from_uint32_little_endian(
		 integer_data,
		 0 );

		boolean_data[ 0 ] = (uint8_t) test_rows[ row_index ][ 4 ];

		/* The cells are not in the order of the columns
		 */
		cells[ 0 ].tag       = 0x360a000bUL;
		cells[ 0 ].data      = boolean_data;
		cells[ 0 ].data_size = 1;
		cells[ 1 ].tag       = 0x36030003UL;
		cells[ 1 ].data      = integer_data;
		cells[ 1 ].data_size = 4;
		cells[ 2 ].tag       = 0x3001001fUL;
		cells[ 2 ].data      = &( pff_test_write_table_context_data8[ test_rows[ row_index ][ 2 ] ] );
		cells[ 2 ].data_size = (size_t) test_rows[ row_index ][ 3 ];
		cells[ 3 ].tag       = 0x36020003UL;
		cells[ 3 ].data      = integer_data;
		cells[ 3 ].data_size = 4;

		result = libpff_write_table_context_append_row(
		          table_context,
		          test_rows[ row_index ][ 0 ],
		          test_rows[ row_index ][ 1 ],
		          cells,
		          4,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_context->staged_size",
	 (uint64_t) table_context->staged_size,
	 (uint64_t) 464 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->rows_are_sorted",
	 table_context->rows_are_sorted,
	 0 );

	result = libpff_write_table_context_write(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 0 );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_read_block(
	          &file,
	          data_identifier,
	          block_data,
	          464 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "block_data",
	 memory_compare( block_data, pff_test_write_table_context_data8, 464 ),
	 0 );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "template: %d mode: %d row: %d\n",
	 template_index,
	 mode,
	 row_index );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Writes a node with the table context of the node
 * The maximum memory usage of the table context is returned if requested
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_write_node(
     libpff_write_ndb_t *ndb,
     pff_test_write_table_context_node_t *node,
     size64_t *maximum_memory_usage )
{
	libpff_write_cell_t cells[ 255 ];

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *data                               = pff_test_write_table_context_data;
	size64_t memory_usage                       = 0;
	size64_t staged_size                        = 0;
	size_t data_offset                          = 0;
	size_t data_size                            = 0;
	uint64_t data_identifier                    = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t row_identifier                     = 0;
	uint32_t row_number                         = 0;
	uint32_t tag                                = 0;
	uint16_t block_size                         = 0;
	uint8_t state                               = 0;
	int column_index                            = 0;
	int number_of_cells                         = 0;
	int result                                  = 0;

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          node->column_set_type );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_table_context_initialize(
	          &table_context,
	          ndb,
	          NULL,
	          column_set,
	          node->mode,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &( node->row_version ),
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( row_number = 0;
	     row_number < node->number_of_rows;
	     row_number++ )
	{
		row_identifier = pff_test_write_table_context_get_row_identifier(
		                  node,
		                  row_number );

		data_offset     = 0;
		number_of_cells = 0;

		/* The cells are provided in the reversed order of the columns
		 */
		for( column_index = column_set->number_of_columns - 1;
		     column_index >= 0;
		     column_index-- )
		{
			tag = column_set->columns[ column_index ].tag;

			if( ( tag == LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER )
			 || ( tag == LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION ) )
			{
				continue;
			}
			if( pff_test_write_table_context_get_cell(
			     node,
			     row_identifier,
			     tag,
			     &( data[ data_offset ] ),
			     &data_size ) == 0 )
			{
				continue;
			}
			/* A boolean is stored as 0 or 1
			 */
			if( ( ( tag & 0x0000ffffUL ) == 0x000b )
			 && ( data[ data_offset ] != 0 ) )
			{
				data[ data_offset ] = (uint8_t) ( 0x02 + ( row_number & 0x7f ) );
			}
			cells[ number_of_cells ].tag       = tag;
			cells[ number_of_cells ].data      = ( data_size > 0 ) ? &( data[ data_offset ] ) : NULL;
			cells[ number_of_cells ].data_size = data_size;

			data_offset += data_size;

			number_of_cells++;
		}
		state = table_context->state;

		result = libpff_write_table_context_append_row(
		          table_context,
		          row_identifier,
		          node->row_version,
		          cells,
		          number_of_cells,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* A table in batch mode stays staged, a streamed table stays streamed
		 */
		if( ( node->mode == LIBPFF_WRITE_TABLE_MODE_BATCH )
		 || ( state == LIBPFF_WRITE_TABLE_STATE_STREAMED ) )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "table_context->state",
			 table_context->state,
			 state );
		}
		if( maximum_memory_usage != NULL )
		{
			result = libpff_write_table_context_get_memory_usage(
			          table_context,
			          &memory_usage,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			if( memory_usage > *maximum_memory_usage )
			{
				*maximum_memory_usage = memory_usage;
			}
		}
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_context->number_of_rows",
	 table_context->number_of_rows,
	 (uint64_t) node->number_of_rows );

	if( ( node->layout == PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE )
	 && ( node->mode == LIBPFF_WRITE_TABLE_MODE_STREAMING ) )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_context->state",
		 table_context->state,
		 LIBPFF_WRITE_TABLE_STATE_STREAMED );
	}
	else if( node->layout != PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_ANY )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_context->state",
		 table_context->state,
		 LIBPFF_WRITE_TABLE_STATE_STAGED );
	}
	state       = table_context->state;
	staged_size = table_context->staged_size;

	result = libpff_write_table_context_write(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->state",
	 table_context->state,
	 LIBPFF_WRITE_TABLE_STATE_WRITTEN );

	result = libpff_write_table_context_can_append_row(
	          table_context,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = pff_test_write_table_context_check_row_matrix(
	          ndb,
	          table_context );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The data size is that of the heap, of the row matrix and of the values
	 * that are stored as the data of a sub node, it is compared with the nodes
	 * of the file after the file was written
	 */
	result = libpff_write_table_context_get_data_size(
	          table_context,
	          &( node->data_size ),
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_get_data_size(
	          table_context,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	if( node->layout == PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SINGLE_PAGE )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "node->data_size",
		 node->data_size,
		 (uint64_t) staged_size );
	}
	if( node->layout == PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SINGLE_PAGE )
	{
		/* The size the table context determined for the single page layout
		 * is the size of the heap page
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 (uint64_t) 0 );

		result = libpff_write_block_index_get_data_size_by_identifier(
		          ndb->block_index,
		          data_identifier,
		          &block_size,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "staged_size",
		 (uint64_t) staged_size,
		 (uint64_t) block_size );
	}
	else if( node->layout == PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE )
	{
		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "sub_nodes_identifier",
		 (int) ( sub_nodes_identifier != 0 ),
		 0 );
	}
	else if( ( state == LIBPFF_WRITE_TABLE_STATE_STAGED )
	      && ( node->mode == LIBPFF_WRITE_TABLE_MODE_STREAMING )
	      && ( sub_nodes_identifier == 0 ) )
	{
		/* A table in streaming mode that is staged has the single page layout
		 */
		result = libpff_write_block_index_get_data_size_by_identifier(
		          ndb->block_index,
		          data_identifier,
		          &block_size,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "staged_size",
		 (uint64_t) staged_size,
		 (uint64_t) block_size );
	}
	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          0x12,
	          &( node->identifier ),
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          node->identifier,
	          0,
	          data_identifier,
	          sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "column set: %d mode: %d profile: %d number of rows: %" PRIu32 " row: %" PRIu32 "\n",
	 node->column_set_type,
	 node->mode,
	 node->profile,
	 node->number_of_rows,
	 row_number );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	return( 0 );
}

/* Reads the table context of a node and compares the rows with the expected ones
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_check_node(
     pff_test_write_ltp_file_t *file,
     pff_test_write_table_context_node_t *node )
{
	libcerror_error_t *error                     = NULL;
	libpff_internal_record_entry_t *record_entry = NULL;
	libpff_table_t *table                        = NULL;
	libpff_write_column_set_t *column_set        = NULL;
	libpff_write_column_t *column                = NULL;
	uint8_t *expected_data                       = pff_test_write_table_context_expected_data;
	size_t expected_data_size                    = 0;
	uint32_t row_identifier                      = 0;
	int column_index                             = 0;
	int number_of_entries                        = 0;
	int number_of_record_sets                    = 0;
	int result                                   = 0;
	int set_index                                = 0;

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          node->column_set_type );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_ltp_file_read_table(
	          file,
	          node->identifier,
	          &table,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_get_number_of_record_sets(
	          table,
	          &number_of_record_sets,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_record_sets",
	 number_of_record_sets,
	 (int) node->number_of_rows );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "table->flags & LIBPFF_TABLE_FLAG_MISSING_RECORD_ENTRY_DATA",
	 ( table->flags & LIBPFF_TABLE_FLAG_MISSING_RECORD_ENTRY_DATA ),
	 0 );

	if( number_of_record_sets > 0 )
	{
		result = libpff_table_get_number_of_entries(
		          table,
		          &number_of_entries,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_entries",
		 number_of_entries,
		 column_set->number_of_columns );
	}
	/* The record sets are in the order of the row identifiers
	 */
	for( set_index = 0;
	     set_index < number_of_record_sets;
	     set_index++ )
	{
		row_identifier = 0x20 * ( (uint32_t) set_index + 1 );

		for( column_index = 0;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			column = &( column_set->columns[ column_index ] );

			if( column->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER )
			{
				byte_stream_copy_from_uint32_little_endian(
				 expected_data,
				 row_identifier );

				expected_data_size = 4;
			}
			else if( column->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION )
			{
				byte_stream_copy_from_uint32_little_endian(
				 expected_data,
				 node->row_version );

				expected_data_size = 4;
			}
			else
			{
				pff_test_write_table_context_get_cell(
				 node,
				 row_identifier,
				 column->tag,
				 expected_data,
				 &expected_data_size );
			}
			/* The entries are in the order of the cell existence bits
			 */
			result = libpff_table_get_record_entry_by_index(
			          table,
			          set_index,
			          (int) column->bit_index,
			          (libpff_record_entry_t **) &record_entry,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "record_entry->identifier.entry_type",
			 record_entry->identifier.entry_type,
			 (uint32_t) ( column->tag >> 16 ) );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "record_entry->identifier.value_type",
			 record_entry->identifier.value_type,
			 (uint32_t) ( column->tag & 0x0000ffffUL ) );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "record_entry->value_data_size",
			 record_entry->value_data_size,
			 expected_data_size );

			if( expected_data_size == 0 )
			{
				continue;
			}
			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "record_entry->value_data",
			 record_entry->value_data );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "record_entry->value_data",
			 memory_compare( record_entry->value_data, expected_data, expected_data_size ),
			 0 );
		}
	}
	result = libpff_table_free(
	          &table,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "node: 0x%08" PRIx32 " column set: %d mode: %d profile: %d number of rows: %" PRIu32 " set: %d column: %d",
	 node->identifier,
	 node->column_set_type,
	 node->mode,
	 node->profile,
	 node->number_of_rows,
	 set_index,
	 column_index );

	if( column != NULL )
	{
		fprintf(
		 stdout,
		 " tag: 0x%08" PRIx32 " expected size: %" PRIzd "",
		 column->tag,
		 expected_data_size );
	}
	fprintf(
	 stdout,
	 "\n" );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table != NULL )
	{
		libpff_table_free(
		 &table,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	return( 0 );
}

/* Tests writing a file with table contexts and reading the table contexts
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_file(
     uint8_t encryption_type )
{
	char filename[ 1024 ];

	pff_test_write_ltp_file_t file;
	pff_test_write_table_context_node_t nodes[ PFF_TEST_WRITE_TABLE_CONTEXT_MAXIMUM_NUMBER_OF_NODES ];

	/* The numbers of rows: 447 and 448 are the limits of
	 * a single array of row index records
	 */
	uint32_t test_numbers_of_rows[ 8 ] = { 0, 1, 28, 29, 64, 65, 447, 448 };

	/* The other nodes: the column set, the profile, the number of rows
	 * and the layout
	 * The single page layout fits 63 rows with a value of 100 bytes in
	 * the receive folder table, the row matrix of 210 rows of this table
	 * is 3570 bytes of size
	 */
	int test_nodes[ 9 ][ 4 ] = {
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW,  PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL, 200000, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE,    PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_LARGE,     10, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE,    PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_LARGE,    300, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_MAXIMUM, PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL,      2, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_ANY },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_MAXIMUM, PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL,     40, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW,  PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_FIXED,     63, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SINGLE_PAGE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW,  PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_FIXED,     64, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW,  PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_EMPTY,    210, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SINGLE_PAGE },
		{ PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_NARROW,  PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_EMPTY,    211, PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE } };

	libcerror_error_t *error                  = NULL;
	pff_test_write_table_context_node_t *node = NULL;
	size64_t maximum_memory_usage             = 0;
	uint64_t node_size                        = 0;
	int mode                                  = 0;
	int node_index                            = 0;
	int number_of_nodes                       = 0;
	int print_count                           = 0;
	int result                                = 0;
	int test_index                            = 0;

	memory_set(
	 nodes,
	 0,
	 sizeof( pff_test_write_table_context_node_t ) * PFF_TEST_WRITE_TABLE_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	print_count = narrow_string_snprintf(
	               filename,
	               sizeof( filename ),
	               "%s%spff_test_write_table_context.%s.pst",
	               ( pff_test_write_table_context_output_directory != NULL ) ? pff_test_write_table_context_output_directory : "",
	               ( pff_test_write_table_context_output_directory != NULL ) ? "/" : "",
	               ( encryption_type == LIBPFF_ENCRYPTION_TYPE_NONE ) ? "none" : "compressible" );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "print_count",
	 print_count,
	 (int) sizeof( filename ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          filename,
	          encryption_type,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Every node is written in batch and in streaming mode,
	 * both contain the same rows
	 */
	for( test_index = 0;
	     test_index < 8 + 9;
	     test_index++ )
	{
		for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
		     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
		     mode++ )
		{
			node = &( nodes[ number_of_nodes++ ] );

			node->mode = (uint8_t) mode;
			node->seed = (uint32_t) test_index + 1;

			if( test_index < 8 )
			{
				node->column_set_type = PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE;
				node->profile         = PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL;
				node->number_of_rows  = test_numbers_of_rows[ test_index ];
				node->layout          = PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_ANY;

				if( node->number_of_rows < 2 )
				{
					node->layout = PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SINGLE_PAGE;
				}
				else if( node->number_of_rows >= 64 )
				{
					node->layout = PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE;
				}
			}
			else
			{
				node->column_set_type = test_nodes[ test_index - 8 ][ 0 ];
				node->profile         = test_nodes[ test_index - 8 ][ 1 ];
				node->number_of_rows  = (uint32_t) test_nodes[ test_index - 8 ][ 2 ];
				node->layout          = test_nodes[ test_index - 8 ][ 3 ];
			}
			maximum_memory_usage = 0;

			result = pff_test_write_table_context_write_node(
			          file.ndb,
			          node,
			          &maximum_memory_usage );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			if( mode == LIBPFF_WRITE_TABLE_MODE_STREAMING )
			{
				/* The memory usage of a table in streaming mode is bounded: 3 pages
				 * of the heap, the block of the row matrix, the pending arrays of
				 * the row index, the buffers of the data tree of the row matrix,
				 * 8 bytes per page of the heap and 24 bytes per sub node, here
				 * less than 1024 pages and 256 sub nodes
				 */
				PFF_TEST_ASSERT_LESS_THAN_UINT64(
				 "maximum_memory_usage",
				 (uint64_t) maximum_memory_usage,
				 (uint64_t) ( PFF_TEST_WRITE_TABLE_CONTEXT_MAXIMUM_MEMORY_USAGE + ( 8 * 1024 ) + ( 24 * 256 ) ) );
			}
		}
	}
	/* Read the nodes
	 */
	result = pff_test_write_ltp_file_open_read(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		result = pff_test_write_table_context_check_node(
		          &file,
		          &( nodes[ node_index ] ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* The data size of a table context is the size of the data of its node
	 * and of the data of its sub nodes in the file
	 */
	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		result = pff_test_write_functions_get_node_size(
		          filename,
		          &( nodes[ node_index ].identifier ),
		          1,
		          &node_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "node_size",
		 node_size,
		 nodes[ node_index ].data_size );
	}
	/* The tables of more than 65535 rows test the levels of the row index
	 * and of the data tree of the row matrix, the Inbox Repair Tool of Outlook
	 * counts the rows of a table in 16 bits
	 */
	result = pff_test_write_ltp_run_validator(
	          filename,
	          "ltp",
	          "--allow TC.ROW-COUNT" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_table_context_output_directory == NULL )
	{
		remove(
		 filename );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests writing a file without encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_file_none(
     void )
{
	return( pff_test_write_table_context_file(
	         LIBPFF_ENCRYPTION_TYPE_NONE ) );
}

/* Tests writing a file with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_file_compressible(
     void )
{
	return( pff_test_write_table_context_file(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE ) );
}

/* Tests the libpff_write_table_context_write_table_information_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_write_table_information_data(
     void )
{
	uint8_t data[ 256 ];

	libcerror_error_t *error              = NULL;
	libpff_write_column_set_t *column_set = NULL;
	size_t data_size                      = 0;
	int result                            = 0;

	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test regular cases: the table information of the table template and
	 * that of the hierarchy table of [MS-PST] 3.11
	 */
	memory_set(
	 data,
	 0xff,
	 256 );

	result = libpff_write_table_context_write_table_information_data(
	          column_set,
	          data,
	          256,
	          0x00000020UL,
	          0,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_size",
	 data_size,
	 (size_t) 126 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "data",
	 memory_compare( data, &( pff_test_write_table_context_data1[ 20 ] ), 126 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 126 ]",
	 data[ 126 ],
	 0xff );

	result = libpff_write_table_context_write_table_information_data(
	          column_set,
	          data,
	          126,
	          0x00000020UL,
	          0x00000080UL,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "data",
	 memory_compare( data, &( pff_test_write_table_context_data8[ 20 ] ), 126 ),
	 0 );

	/* Test error cases
	 */
	result = libpff_write_table_context_write_table_information_data(
	          NULL,
	          data,
	          256,
	          0x00000020UL,
	          0,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_table_information_data(
	          column_set,
	          NULL,
	          256,
	          0x00000020UL,
	          0,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_table_information_data(
	          column_set,
	          data,
	          (size_t) SSIZE_MAX + 1,
	          0x00000020UL,
	          0,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_table_information_data(
	          column_set,
	          data,
	          125,
	          0x00000020UL,
	          0,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_table_information_data(
	          column_set,
	          data,
	          256,
	          0x00000020UL,
	          0,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_table_context_initialize, libpff_write_table_context_free
 * and the get functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_initialize(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	size64_t memory_usage                       = 0;
	size64_t staged_size                        = 0;
	uint64_t number_of_rows                     = 0;
	uint64_t row_matrix_size                    = 0;
	int result                                  = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test regular cases
	 */
	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "table_context",
	 table_context );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->state",
	 table_context->state,
	 LIBPFF_WRITE_TABLE_STATE_STAGED );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "table_context->row_size",
	 table_context->row_size,
	 17 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "table_context->rows_per_block",
	 table_context->rows_per_block,
	 480 );

	/* The column set is copied
	 */
	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "table_context->column_set",
	 table_context->column_set );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "table_context->column_set != column_set",
	 (int) ( table_context->column_set != column_set ),
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "table_context->maximum_number_of_heap_pages",
	 table_context->maximum_number_of_heap_pages,
	 (uint32_t) 65024 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "table_context->maximum_number_of_sub_nodes",
	 table_context->maximum_number_of_sub_nodes,
	 (uint32_t) 173336 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_context->maximum_row_matrix_size",
	 table_context->maximum_row_matrix_size,
	 (uint64_t) 0xff000000UL );

	result = libpff_write_table_context_get_number_of_rows(
	          table_context,
	          &number_of_rows,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_rows",
	 number_of_rows,
	 (uint64_t) 0 );

	result = libpff_write_table_context_get_row_matrix_size(
	          table_context,
	          &row_matrix_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "row_matrix_size",
	 row_matrix_size,
	 (uint64_t) 0 );

	/* The size of the row matrix: a block that is followed by another one
	 * has the maximum size
	 */
	table_context->number_of_rows = 480;

	result = libpff_write_table_context_get_row_matrix_size(
	          table_context,
	          &row_matrix_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "row_matrix_size",
	 row_matrix_size,
	 (uint64_t) 480 * 17 );

	table_context->number_of_rows = 481;

	result = libpff_write_table_context_get_row_matrix_size(
	          table_context,
	          &row_matrix_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "row_matrix_size",
	 row_matrix_size,
	 (uint64_t) 8176 + 17 );

	table_context->number_of_rows = 0;

	/* The size of the heap page of the single page layout: the header of
	 * the heap (12), the header of the row index (8), the table information
	 * (22 + 4 x 8), the page map (4 + 3 x 2), with rows: the array of the row
	 * index (8 per row), the row matrix (17 per row), the values, the padding
	 * and 2 more entries of the page map and another one per value
	 */
	result = libpff_write_table_context_get_staged_size(
	          table_context,
	          0,
	          0,
	          0,
	          &staged_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "staged_size",
	 (uint64_t) staged_size,
	 (uint64_t) 84 );

	result = libpff_write_table_context_get_staged_size(
	          table_context,
	          1,
	          0,
	          0,
	          &staged_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "staged_size",
	 (uint64_t) staged_size,
	 (uint64_t) 114 );

	result = libpff_write_table_context_get_staged_size(
	          table_context,
	          2,
	          3,
	          10,
	          &staged_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "staged_size",
	 (uint64_t) staged_size,
	 (uint64_t) 84 + 50 + 10 + 10 );

	/* The single page layout: at most 210 rows of 17 bytes fit a heap allocation
	 */
	result = libpff_write_table_context_has_single_page_layout(
	          table_context,
	          210,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_has_single_page_layout(
	          table_context,
	          211,
	          0,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* 84 + 100 x ( 8 + 17 ) + 4 = 2588 without values
	 */
	result = libpff_write_table_context_has_single_page_layout(
	          table_context,
	          100,
	          1,
	          8176 - 2588 - 2,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_has_single_page_layout(
	          table_context,
	          100,
	          1,
	          8176 - 2588 - 1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* A heap page contains at most 2047 allocations
	 */
	result = libpff_write_table_context_has_single_page_layout(
	          table_context,
	          1,
	          2043,
	          2043,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_has_single_page_layout(
	          table_context,
	          1,
	          2044,
	          2044,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_table_context_get_memory_usage(
	          table_context,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) ( sizeof( libpff_write_table_context_t ) + sizeof( libpff_write_column_set_t ) + ( 4 * sizeof( libpff_write_column_t ) ) + 17 + ( 4 * ( sizeof( int ) + 1 ) ) + sizeof( libpff_write_sub_node_tree_t ) ) );

	/* Test error cases
	 */
	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_number_of_rows(
	          NULL,
	          &number_of_rows,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_number_of_rows(
	          table_context,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_row_matrix_size(
	          NULL,
	          &row_matrix_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_row_matrix_size(
	          table_context,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_staged_size(
	          NULL,
	          0,
	          0,
	          0,
	          &staged_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_staged_size(
	          table_context,
	          0,
	          0,
	          0,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_staged_size(
	          table_context,
	          (uint64_t) 0xffffffffUL + 1,
	          0,
	          0,
	          &staged_size,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_has_single_page_layout(
	          NULL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_memory_usage(
	          NULL,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_get_memory_usage(
	          table_context,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "table_context",
	 table_context );

	result = libpff_write_table_context_initialize(
	          NULL,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_initialize(
	          &table_context,
	          NULL,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          NULL,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          3,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* A column set with a layout that is not valid
	 */
	column_set->columns[ 0 ].offset = 8;

	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_BATCH,
	          &error );

	column_set->columns[ 0 ].offset = 12;

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "table_context",
	 table_context );

	result = libpff_write_table_context_free(
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_table_context_initialize with malloc failing
	 */
	for( result = 0;
	     result < 8;
	     result++ )
	{
		pff_test_malloc_attempts_before_fail = result;

		if( libpff_write_table_context_initialize(
		     &table_context,
		     file.ndb,
		     NULL,
		     column_set,
		     LIBPFF_WRITE_TABLE_MODE_BATCH,
		     &error ) == 1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "table_context",
			 table_context );

			libpff_write_table_context_free(
			 &table_context,
			 NULL );
		}
		else
		{
			pff_test_malloc_attempts_before_fail = -1;

			PFF_TEST_ASSERT_IS_NULL(
			 "table_context",
			 table_context );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the functions of the staged and the streamed state:
 * libpff_write_table_context_sort_row_indexes,
 * libpff_write_table_context_copy_staged_row,
 * libpff_write_table_context_reserve_staged_rows,
 * libpff_write_table_context_convert_to_streamed,
 * libpff_write_table_context_append_streamed_row,
 * libpff_write_table_context_write_sub_node_value and the maximums
 * of libpff_write_table_context_append_row
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_states(
     void )
{
	libpff_write_cell_t cells[ 4 ];
	uint8_t block_data[ 1024 ];
	uint8_t row_data[ 256 ];
	uint32_t row_indexes[ 1000 ];
	uint32_t value_identifiers[ 2 ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *data                               = pff_test_write_table_context_data;
	size_t value_index                          = 0;
	uint64_t data_identifier                    = 0;
	uint64_t number_of_blocks                   = 0;
	uint64_t number_of_rows                     = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t cell_value                         = 0;
	uint32_t number_of_pages                    = 0;
	uint32_t previous_row_identifier            = 0;
	uint32_t row_identifier                     = 0;
	uint32_t row_number                         = 0;
	int number_of_entries                       = 0;
	int result                                  = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x44,
	 8192 );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test a table context in batch mode with 1000 rows in a pseudo random order,
	 * every row has a value that is stored in the heap
	 */
	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_BATCH,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	cells[ 0 ].tag       = 0x001a001fUL;
	cells[ 0 ].data      = data;
	cells[ 0 ].data_size = 6;

	for( row_number = 0;
	     row_number < 1000;
	     row_number++ )
	{
		/* 1000 and 387 are coprime
		 */
		result = libpff_write_table_context_append_row(
		          table_context,
		          0x100 + ( ( row_number * 387 ) % 1000 ),
		          1,
		          cells,
		          1,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->rows_are_sorted",
	 table_context->rows_are_sorted,
	 0 );

	result = libpff_write_table_context_sort_row_indexes(
	          table_context,
	          row_indexes,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( row_number = 0;
	     row_number < 1000;
	     row_number++ )
	{
		PFF_TEST_ASSERT_LESS_THAN_UINT32(
		 "row_indexes[ row_number ]",
		 row_indexes[ row_number ],
		 (uint32_t) 1000 );

		byte_stream_copy_to_uint32_little_endian(
		 &( table_context->staged_rows[ row_indexes[ row_number ] * 17 ] ),
		 row_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "row_identifier",
		 row_identifier,
		 (uint32_t) 0x100 + row_number );
	}
	result = libpff_write_table_context_sort_row_indexes(
	          NULL,
	          row_indexes,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_sort_row_indexes(
	          table_context,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* Test libpff_write_table_context_copy_staged_row: the cell of
	 * the staged value is replaced by the identifier of the value
	 */
	value_identifiers[ 0 ] = 0x00010020UL;
	value_identifiers[ 1 ] = 0x00010040UL;
	value_index            = 1;

	result = libpff_write_table_context_copy_staged_row(
	          table_context,
	          1,
	          row_data,
	          value_identifiers,
	          &value_index,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_index",
	 value_index,
	 (size_t) 2 );

	byte_stream_copy_to_uint32_little_endian(
	 row_data,
	 cell_value );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "row_identifier",
	 cell_value,
	 (uint32_t) 0x100 + 387 );

	byte_stream_copy_to_uint32_little_endian(
	 &( row_data[ 12 ] ),
	 cell_value );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "cell_value",
	 cell_value,
	 (uint32_t) 0x00010040UL );

	byte_stream_copy_to_uint32_little_endian(
	 &( table_context->staged_rows[ 17 + 12 ] ),
	 cell_value );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "cell_value",
	 cell_value,
	 (uint32_t) 6 << 5 );

	result = libpff_write_table_context_copy_staged_row(
	          NULL,
	          1,
	          row_data,
	          value_identifiers,
	          &value_index,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_copy_staged_row(
	          table_context,
	          1000,
	          row_data,
	          value_identifiers,
	          &value_index,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_copy_staged_row(
	          table_context,
	          1,
	          NULL,
	          value_identifiers,
	          &value_index,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_copy_staged_row(
	          table_context,
	          1,
	          row_data,
	          NULL,
	          &value_index,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_copy_staged_row(
	          table_context,
	          1,
	          row_data,
	          value_identifiers,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	value_index = 1000;

	result = libpff_write_table_context_copy_staged_row(
	          table_context,
	          1,
	          row_data,
	          value_identifiers,
	          &value_index,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* Test libpff_write_table_context_reserve_staged_rows
	 */
	result = libpff_write_table_context_reserve_staged_rows(
	          NULL,
	          1,
	          1,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_reserve_staged_rows(
	          table_context,
	          256,
	          1,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_reserve_staged_rows(
	          table_context,
	          1,
	          ( 255 * 3580 ) + 1,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_reserve_staged_rows(
	          table_context,
	          2,
	          7000,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "table_context->staged_rows_capacity",
	 (int) table_context->staged_rows_capacity,
	 1000 );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "table_context->staged_values_data_capacity",
	 (int) table_context->staged_values_data_capacity,
	 6000 + 7000 - 1 );

	/* The functions of the streamed state
	 */
	result = libpff_write_table_context_append_streamed_row(
	          table_context,
	          0x1000,
	          row_data,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_streamed(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* The maximum number of rows and the maximum size of the row matrix
	 */
	number_of_rows = table_context->number_of_rows;

	table_context->number_of_rows = 0xffffffffUL;

	result = libpff_write_table_context_append_row(
	          table_context,
	          0x2000,
	          1,
	          cells,
	          1,
	          &error );

	table_context->number_of_rows = number_of_rows;

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* 480 rows fit a block of the row matrix
	 */
	table_context->number_of_rows = (uint64_t) 480 * ( ( 0xffffffffUL / 8176 ) - 1 );

	result = libpff_write_table_context_append_row(
	          table_context,
	          0x2000,
	          1,
	          cells,
	          1,
	          &error );

	table_context->number_of_rows = number_of_rows;

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* The maximum number of sub nodes: one sub node is kept for the row matrix
	 */
	number_of_entries = table_context->sub_node_tree->number_of_entries;

	table_context->sub_node_tree->number_of_entries = LIBPFF_WRITE_MAXIMUM_SUB_NODES - 1;

	cells[ 0 ].data_size = 3582;

	result = libpff_write_table_context_append_row(
	          table_context,
	          0x2000,
	          1,
	          cells,
	          1,
	          &error );

	table_context->sub_node_tree->number_of_entries = number_of_entries;

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_context->number_of_rows",
	 table_context->number_of_rows,
	 (uint64_t) 1000 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->state",
	 table_context->state,
	 LIBPFF_WRITE_TABLE_STATE_STAGED );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test a table context in streaming mode that is converted without rows:
	 * the table context is written as the single page of a table without rows
	 */
	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_convert_to_streamed(
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_convert_to_streamed(
	          table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->state",
	 table_context->state,
	 LIBPFF_WRITE_TABLE_STATE_STREAMED );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "table_context->table_information_identifier",
	 table_context->table_information_identifier,
	 (uint32_t) 0x00000040UL );

	result = libpff_write_table_context_convert_to_streamed(
	          table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_staged(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_sort_row_indexes(
	          table_context,
	          row_indexes,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_reserve_staged_rows(
	          table_context,
	          1,
	          1,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_append_streamed_row(
	          NULL,
	          0x1000,
	          row_data,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_append_streamed_row(
	          table_context,
	          0x1000,
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_sub_node_value(
	          NULL,
	          data,
	          4000,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_sub_node_value(
	          table_context,
	          NULL,
	          4000,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write_sub_node_value(
	          table_context,
	          data,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* The sub node tree has no entries
	 */
	result = libpff_write_table_context_write_sub_node_value(
	          table_context,
	          data,
	          4000,
	          0,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	result = libpff_write_table_context_write(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 1 );

	result = pff_test_write_table_context_read_block(
	          &file,
	          data_identifier,
	          block_data,
	          84 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* The block equals that of a table context without rows that was staged
	 */
	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_table_context_write(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_read_block(
	          &file,
	          data_identifier,
	          &( block_data[ 512 ] ),
	          84 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "block_data",
	 memory_compare( block_data, &( block_data[ 512 ] ), 84 ),
	 0 );

	/* The header of the row index has no root and
	 * the table information no reference to a row matrix
	 */
	byte_stream_copy_to_uint32_little_endian(
	 &( block_data[ 16 ] ),
	 cell_value );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "row index root",
	 cell_value,
	 (uint32_t) 0 );

	byte_stream_copy_to_uint32_little_endian(
	 &( block_data[ 34 ] ),
	 cell_value );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "row matrix reference",
	 cell_value,
	 (uint32_t) 0 );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test a table context in streaming mode of which the first row
	 * does not fit a page: it is converted without rows
	 */
	number_of_blocks = file.ndb->block_index->number_of_entries;

	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	cells[ 0 ].tag       = 0x001a001fUL;
	cells[ 0 ].data      = data;
	cells[ 0 ].data_size = 3580;

	for( row_number = 0;
	     row_number < 3;
	     row_number++ )
	{
		result = libpff_write_table_context_append_row(
		          table_context,
		          0x20 * ( row_number + 1 ),
		          1,
		          cells,
		          1,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* 2 values of 3580 bytes fit the single page
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_context->state",
		 table_context->state,
		 (uint8_t) ( ( row_number < 2 ) ? LIBPFF_WRITE_TABLE_STATE_STAGED : LIBPFF_WRITE_TABLE_STATE_STREAMED ) );
	}
	PFF_TEST_ASSERT_IS_NULL(
	 "table_context->staged_rows",
	 table_context->staged_rows );

	PFF_TEST_ASSERT_IS_NULL(
	 "table_context->staged_values_data",
	 table_context->staged_values_data );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_context->number_of_streamed_rows",
	 table_context->number_of_streamed_rows,
	 (uint64_t) 3 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "table_context->rows_in_block",
	 table_context->rows_in_block,
	 3 );

	result = libpff_write_heap_get_number_of_pages(
	          table_context->heap,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_pages",
	 number_of_pages,
	 (uint32_t) 3 );

	/* The first page of the values was written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 number_of_blocks + 1 );

	/* The maximum number of heap pages: every value can require a page and
	 * 18 pages are kept for the arrays of the row index
	 */
	table_context->heap->number_of_pages = 65536 - 18;

	result = libpff_write_table_context_append_row(
	          table_context,
	          0x1000,
	          1,
	          cells,
	          1,
	          &error );

	table_context->heap->number_of_pages = number_of_pages;

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_context->state",
	 table_context->state,
	 LIBPFF_WRITE_TABLE_STATE_STREAMED );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_context->number_of_rows",
	 table_context->number_of_rows,
	 (uint64_t) 3 );

	/* The row identifiers must ascend, also in the streamed state
	 */
	result = libpff_write_table_context_append_row(
	          table_context,
	          0x60,
	          1,
	          cells,
	          1,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 number_of_blocks + 1 );

	result = libpff_write_table_context_write_staged(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_table_context_write(
	          table_context,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* 3 pages of the heap and their data array, the block of
	 * the row matrix and the sub nodes block
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 number_of_blocks + 6 );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "sub_nodes_identifier",
	 (int) ( sub_nodes_identifier != 0 ),
	 0 );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "row: %" PRIu32 " previous row identifier: 0x%08" PRIx32 "\n",
	 row_number,
	 previous_row_identifier );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_table_context_append_row function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_append_row(
     void )
{
	libpff_write_cell_t cells[ 40 ];
	uint8_t value_data[ 64 ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_column_t *column               = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *row_data                           = NULL;
	uint64_t data_identifier                    = 0;
	uint64_t number_of_blocks                   = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t cell_value                         = 0;
	int column_index                            = 0;
	int mode                                    = 0;
	int result                                  = 0;
	int test_number                             = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 value_data,
	 0x41,
	 64 );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
	     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
	     mode++ )
	{
		number_of_blocks = file.ndb->block_index->number_of_entries;

		result = libpff_write_table_context_initialize(
		          &table_context,
		          file.ndb,
		          NULL,
		          column_set,
		          (uint8_t) mode,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* Test error cases, none of them changes the table context
		 * The test numbers are:
		 *  0 no table context
		 *  1 a negative number of cells
		 *  2 more cells than columns
		 *  3 no cells
		 *  4 a tag that is not a column
		 *  5 a tag with the entry type of a column and another value type
		 *  6 the row identifier as a cell
		 *  7 the row version as a cell
		 *  8 two cells of the same column
		 *  9 a 32-bit integer of 2 bytes
		 * 10 a boolean of 2 bytes
		 * 11 a 64-bit integer of 4 bytes
		 * 12 a 16-bit integer without data
		 * 13 a GUID without data
		 * 14 a GUID of 15 bytes
		 * 15 an Unicode string of 3 bytes
		 * 16 a multi value 32-bit integer of 6 bytes
		 * 17 value data of 4 bytes without data
		 */
		for( test_number = 0;
		     test_number < 18;
		     test_number++ )
		{
			cells[ 0 ].tag       = 0x00170003UL;
			cells[ 0 ].data      = value_data;
			cells[ 0 ].data_size = 4;
			cells[ 1 ].tag       = 0x0037001fUL;
			cells[ 1 ].data      = value_data;
			cells[ 1 ].data_size = 8;

			switch( test_number )
			{
				case 4:
					cells[ 1 ].tag = 0x12340003UL;
					break;

				case 5:
					cells[ 1 ].tag = 0x0037001eUL;
					break;

				case 6:
					cells[ 1 ].tag       = 0x67f20003UL;
					cells[ 1 ].data_size = 4;
					break;

				case 7:
					cells[ 1 ].tag       = 0x67f30003UL;
					cells[ 1 ].data_size = 4;
					break;

				case 8:
					cells[ 1 ].tag       = 0x00170003UL;
					cells[ 1 ].data_size = 4;
					break;

				case 9:
					cells[ 0 ].data_size = 2;
					break;

				case 10:
					cells[ 1 ].tag       = 0x0057000bUL;
					cells[ 1 ].data_size = 2;
					break;

				case 11:
					cells[ 1 ].tag       = 0x0e330014UL;
					cells[ 1 ].data_size = 4;
					break;

				case 12:
					cells[ 1 ].tag       = 0x70010002UL;
					cells[ 1 ].data      = NULL;
					cells[ 1 ].data_size = 0;
					break;

				case 13:
					cells[ 1 ].tag       = 0x70020048UL;
					cells[ 1 ].data      = NULL;
					cells[ 1 ].data_size = 0;
					break;

				case 14:
					cells[ 1 ].tag       = 0x70020048UL;
					cells[ 1 ].data_size = 15;
					break;

				case 15:
					cells[ 1 ].data_size = 3;
					break;

				case 16:
					cells[ 1 ].tag       = 0x70031003UL;
					cells[ 1 ].data_size = 6;
					break;

				case 17:
					cells[ 1 ].tag       = 0x70050102UL;
					cells[ 1 ].data      = NULL;
					cells[ 1 ].data_size = 4;
					break;
			}
			result = libpff_write_table_context_append_row(
			          ( test_number == 0 ) ? NULL : table_context,
			          0x20,
			          1,
			          ( test_number == 3 ) ? NULL : cells,
			          ( test_number == 1 ) ? -1 : ( ( test_number == 2 ) ? 34 : 2 ),
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "table_context->number_of_rows",
			 table_context->number_of_rows,
			 (uint64_t) 0 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "table_context->state",
			 table_context->state,
			 LIBPFF_WRITE_TABLE_STATE_STAGED );
		}
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "table_context->number_of_staged_values",
		 table_context->number_of_staged_values,
		 (size_t) 0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "table_context->sub_node_tree->number_of_entries",
		 table_context->sub_node_tree->number_of_entries,
		 0 );

		/* Test a row with: a 32-bit integer, a zero-length Unicode string,
		 * a boolean, a GUID, a binary data value and a zero-length ASCII string
		 * without data, a cell that is not provided does not exist
		 */
		cells[ 0 ].tag       = 0x00170003UL;
		cells[ 0 ].data      = value_data;
		cells[ 0 ].data_size = 4;
		cells[ 1 ].tag       = 0x0037001fUL;
		cells[ 1 ].data      = value_data;
		cells[ 1 ].data_size = 0;
		cells[ 2 ].tag       = 0x0057000bUL;
		cells[ 2 ].data      = value_data;
		cells[ 2 ].data_size = 1;
		cells[ 3 ].tag       = 0x70020048UL;
		cells[ 3 ].data      = value_data;
		cells[ 3 ].data_size = 16;
		cells[ 4 ].tag       = 0x70050102UL;
		cells[ 4 ].data      = value_data;
		cells[ 4 ].data_size = 33;
		cells[ 5 ].tag       = 0x7004001eUL;
		cells[ 5 ].data      = NULL;
		cells[ 5 ].data_size = 0;

		result = libpff_write_table_context_append_row(
		          table_context,
		          0x20,
		          0x11223344UL,
		          cells,
		          6,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->number_of_rows",
		 table_context->number_of_rows,
		 (uint64_t) 1 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "table_context->number_of_staged_values",
		 table_context->number_of_staged_values,
		 (size_t) 2 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "table_context->staged_values_data_size",
		 table_context->staged_values_data_size,
		 (size_t) 49 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "table_context->staged_rows",
		 table_context->staged_rows );

		row_data = table_context->staged_rows;

		byte_stream_copy_to_uint32_little_endian(
		 row_data,
		 cell_value );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "row_identifier",
		 cell_value,
		 (uint32_t) 0x20 );

		byte_stream_copy_to_uint32_little_endian(
		 &( row_data[ 4 ] ),
		 cell_value );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "row_version",
		 cell_value,
		 (uint32_t) 0x11223344UL );

		for( column_index = 0;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			column = &( column_set->columns[ column_index ] );

			/* The cell existence bit of a cell that was provided is set,
			 * also that of a zero-length value
			 */
			switch( column->tag )
			{
				case 0x00170003UL:
				case 0x0037001fUL:
				case 0x0057000bUL:
				case 0x67f20003UL:
				case 0x67f30003UL:
				case 0x70020048UL:
				case 0x7004001eUL:
				case 0x70050102UL:
					result = 1;
					break;

				default:
					result = 0;
					break;
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "cell existence bit",
			 (int) ( ( row_data[ column_set->end_offsets[ 2 ] + ( column->bit_index / 8 ) ] & ( 0x80 >> ( column->bit_index % 8 ) ) ) != 0 ),
			 result );

			if( column->size == 4 )
			{
				byte_stream_copy_to_uint32_little_endian(
				 &( row_data[ column->offset ] ),
				 cell_value );
			}
			else
			{
				cell_value = row_data[ column->offset ];
			}
			switch( column->tag )
			{
				case 0x00170003UL:
					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "cell_value",
					 cell_value,
					 (uint32_t) 0x41414141UL );
					break;

				/* A boolean is stored as 0 or 1
				 */
				case 0x0057000bUL:
					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "cell_value",
					 cell_value,
					 (uint32_t) 1 );
					break;

				/* The cell of a staged value contains its size in the upper 27 bits
				 */
				case 0x70020048UL:
					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "cell_value",
					 cell_value,
					 (uint32_t) 16 << 5 );
					break;

				case 0x70050102UL:
					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "cell_value",
					 cell_value,
					 (uint32_t) 33 << 5 );
					break;

				case 0x67f20003UL:
				case 0x67f30003UL:
					break;

				/* The cell of a zero-length value and that of a cell
				 * that does not exist contain 0
				 */
				default:
					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "cell_value",
					 cell_value,
					 (uint32_t) 0 );
					break;
			}
		}
		/* Test the row identifier of the next row
		 */
		cells[ 0 ].tag       = 0x00170003UL;
		cells[ 0 ].data      = value_data;
		cells[ 0 ].data_size = 4;

		if( mode == LIBPFF_WRITE_TABLE_MODE_STREAMING )
		{
			/* In streaming mode the row identifiers must ascend
			 */
			result = libpff_write_table_context_append_row(
			          table_context,
			          0x20,
			          1,
			          cells,
			          1,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
			 result,
			 error );

			result = libpff_write_table_context_append_row(
			          table_context,
			          0x1f,
			          1,
			          cells,
			          1,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "table_context->number_of_rows",
			 table_context->number_of_rows,
			 (uint64_t) 1 );
		}
		else
		{
			/* In batch mode a row identifier that is used twice
			 * is detected when the table context is written
			 */
			result = libpff_write_table_context_append_row(
			          table_context,
			          0x10,
			          1,
			          cells,
			          1,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_table_context_append_row(
			          table_context,
			          0x20,
			          1,
			          NULL,
			          0,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_table_context_write(
			          table_context,
			          &data_identifier,
			          &sub_nodes_identifier,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "table_context->state",
			 table_context->state,
			 LIBPFF_WRITE_TABLE_STATE_STAGED );

			/* Change the row identifier of the last row
			 */
			table_context->staged_rows[ 2 * table_context->row_size ] = 0x30;
		}
		/* Nothing was written
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file.ndb->block_index->number_of_entries",
		 file.ndb->block_index->number_of_entries,
		 number_of_blocks );

		/* Test the libpff_write_table_context_write function
		 */
		result = libpff_write_table_context_write(
		          NULL,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_table_context_write(
		          table_context,
		          NULL,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_context->state",
		 table_context->state,
		 LIBPFF_WRITE_TABLE_STATE_STAGED );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file.ndb->block_index->number_of_entries",
		 file.ndb->block_index->number_of_entries,
		 number_of_blocks );

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* The table context is a single block
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file.ndb->block_index->number_of_entries",
		 file.ndb->block_index->number_of_entries,
		 number_of_blocks + 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 (uint64_t) 0 );

		/* No row can be appended to and nothing can be written of
		 * a table context that was written
		 */
		result = libpff_write_table_context_append_row(
		          table_context,
		          0x40,
		          1,
		          cells,
		          1,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file.ndb->block_index->number_of_entries",
		 file.ndb->block_index->number_of_entries,
		 number_of_blocks + 1 );

		result = libpff_write_table_context_free(
		          &table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "mode: %d test number: %d column: %d\n",
	 mode,
	 test_number,
	 column_index );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_table_context_append_row_with_data_identifiers function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_append_row_with_data_identifiers(
     void )
{
	libpff_write_cell_t cells[ 2 ];
	uint64_t cell_data_identifiers[ 2 ];
	uint8_t value_data[ 64 ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_data_tree_t *data_tree         = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint64_t data_identifier                    = 0;
	uint64_t data_size                          = 0;
	uint64_t number_of_blocks                   = 0;
	uint8_t flags                               = 0;
	int entry_index                             = 0;
	int mode                                    = 0;
	int number_of_entries                       = 0;
	int result                                  = 0;
	ssize_t write_count                         = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 value_data,
	 0x41,
	 64 );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
	     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
	     mode++ )
	{
		/* The data of a value that was written before, such as that of
		 * a sub node of a message
		 */
		result = libpff_write_data_tree_initialize(
		          &data_tree,
		          file.ndb,
		          NULL,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		write_count = libpff_write_data_tree_write_buffer(
		               data_tree,
		               value_data,
		               64,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 64 );

		result = libpff_write_data_tree_finalize(
		          data_tree,
		          &data_identifier,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_data_tree_free(
		          &data_tree,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_table_context_initialize(
		          &table_context,
		          file.ndb,
		          NULL,
		          column_set,
		          (uint8_t) mode,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		number_of_blocks  = file.ndb->block_index->number_of_entries;
		number_of_entries = table_context->sub_node_tree->number_of_entries;

		cells[ 0 ].tag       = 0x70050102UL;
		cells[ 0 ].data      = value_data;
		cells[ 0 ].data_size = 64;

		cells[ 1 ].tag       = 0x70010002UL;
		cells[ 1 ].data      = value_data;
		cells[ 1 ].data_size = 2;

		/* Test error cases, none of them changes the table context:
		 * a data identifier for a value that is stored in the row and
		 * for a value without data
		 */
		cell_data_identifiers[ 0 ] = 0;
		cell_data_identifiers[ 1 ] = data_identifier;

		result = libpff_write_table_context_append_row_with_data_identifiers(
		          table_context,
		          1,
		          1,
		          cells,
		          cell_data_identifiers,
		          2,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		cell_data_identifiers[ 0 ] = data_identifier;
		cell_data_identifiers[ 1 ] = 0;

		cells[ 0 ].data_size = 0;

		result = libpff_write_table_context_append_row_with_data_identifiers(
		          table_context,
		          1,
		          1,
		          cells,
		          cell_data_identifiers,
		          2,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->number_of_rows",
		 (uint64_t) table_context->number_of_rows,
		 (uint64_t) 0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "table_context->sub_node_tree->number_of_entries",
		 table_context->sub_node_tree->number_of_entries,
		 number_of_entries );

		/* Test regular cases: the value of the cell is a sub node that refers
		 * to the data, no block is written for it and the block of the data
		 * is marked as shared
		 */
		cells[ 0 ].data_size = 64;

		result = libpff_write_table_context_append_row_with_data_identifiers(
		          table_context,
		          1,
		          1,
		          cells,
		          cell_data_identifiers,
		          2,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->number_of_rows",
		 (uint64_t) table_context->number_of_rows,
		 (uint64_t) 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_blocks",
		 file.ndb->block_index->number_of_entries,
		 number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "table_context->sub_node_tree->number_of_entries",
		 table_context->sub_node_tree->number_of_entries,
		 number_of_entries + 1 );

		entry_index = table_context->sub_node_tree->number_of_entries - 1;

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 table_context->sub_node_tree->entries[ entry_index ].data_identifier,
		 data_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_size",
		 table_context->sub_node_tree->entries[ entry_index ].data_size,
		 (uint64_t) 64 );

		result = libpff_write_block_index_get_entry(
		          file.ndb->block_index,
		          ( data_identifier >> 2 ) - 1,
		          NULL,
		          NULL,
		          NULL,
		          &flags,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "flags",
		 flags,
		 LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED );

		/* Without data identifiers the function is libpff_write_table_context_append_row
		 */
		result = libpff_write_table_context_append_row_with_data_identifiers(
		          table_context,
		          2,
		          2,
		          cells,
		          NULL,
		          2,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "table_context->sub_node_tree->number_of_entries",
		 table_context->sub_node_tree->number_of_entries,
		 number_of_entries + 1 );

		/* A block cannot have a third reference
		 */
		result = libpff_write_table_context_append_row_with_data_identifiers(
		          table_context,
		          3,
		          3,
		          cells,
		          cell_data_identifiers,
		          2,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_table_context_free(
		          &table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_table_context_can_append_row function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_can_append_row(
     void )
{
	libpff_write_cell_t cells[ 2 ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *data                               = pff_test_write_table_context_data;
	uint64_t data_identifier                    = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t number_of_pages                    = 0;
	uint32_t row_number                         = 0;
	int expected_result                         = 0;
	int mode                                    = 0;
	int result                                  = 0;
	int test_number                             = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x42,
	 4096 );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_table_context_can_append_row(
	          NULL,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	/* The test numbers are:
	 * 0 the number of heap pages: every row has a value of 3000 bytes
	 *   that is stored in the heap, 2 of them fit a page
	 * 1 the number of sub nodes: every row has a value of 4000 bytes
	 *   that is stored in a sub node
	 * 2 the size of the row matrix: a row has a size of 145 bytes,
	 *   56 of them fit a block
	 * The maximums are lowered to 5 pages, 5 sub nodes and 2 blocks
	 */
	for( test_number = 0;
	     test_number < 3;
	     test_number++ )
	{
		for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
		     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
		     mode++ )
		{
			result = libpff_write_table_context_initialize(
			          &table_context,
			          file.ndb,
			          NULL,
			          column_set,
			          (uint8_t) mode,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "table_context->row_size",
			 table_context->row_size,
			 145 );

			switch( test_number )
			{
				case 0:
					table_context->maximum_number_of_heap_pages = 5;
					break;

				case 1:
					table_context->maximum_number_of_sub_nodes = 5;
					break;

				default:
					table_context->maximum_row_matrix_size = 2 * 8176;
					break;
			}
			cells[ 0 ].tag       = 0x70050102UL;
			cells[ 0 ].data      = data;
			cells[ 0 ].data_size = ( test_number == 0 ) ? 3000 : ( ( test_number == 1 ) ? 4000 : 0 );

			for( row_number = 0;
			     row_number < 200;
			     row_number++ )
			{
				switch( test_number )
				{
					case 0:
						if( table_context->heap != NULL )
						{
							result = libpff_write_heap_get_number_of_pages(
							          table_context->heap,
							          &number_of_pages,
							          &error );

							PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
							 result,
							 error );

							expected_result = ( number_of_pages < 5 );
						}
						else
						{
							/* In batch mode the number of pages is estimated: 1 + the size of
							 * the values and the records of the row index / 4088
							 */
							expected_result = ( ( 1 + ( ( row_number * 3008 ) / 4088 ) ) < 5 );
						}
						break;

					case 1:
						expected_result = ( row_number < 5 );
						break;

					default:
						expected_result = ( row_number <= ( 2 * 56 ) );
						break;
				}
				result = libpff_write_table_context_can_append_row(
				          table_context,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 expected_result );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				/* The maximums are soft: a row can still be appended
				 */
				result = libpff_write_table_context_append_row(
				          table_context,
				          0x20 * ( row_number + 1 ),
				          1,
				          cells,
				          1,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );
			}
			/* All tests end with 0
			 */
			PFF_TEST_ASSERT_EQUAL_INT(
			 "expected_result",
			 expected_result,
			 0 );

			if( ( test_number == 0 )
			 && ( mode == LIBPFF_WRITE_TABLE_MODE_STREAMING ) )
			{
				/* 1 page for the table information and 2 values per page
				 */
				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "number_of_pages",
				 number_of_pages,
				 (uint32_t) 101 );
			}
			/* Restoring the maximum allows to append rows again
			 */
			table_context->maximum_number_of_heap_pages = LIBPFF_WRITE_TABLE_HEAP_PAGES_SOFT_MAXIMUM;
			table_context->maximum_number_of_sub_nodes  = LIBPFF_WRITE_TABLE_SUB_NODES_SOFT_MAXIMUM;
			table_context->maximum_row_matrix_size      = LIBPFF_WRITE_TABLE_ROW_MATRIX_SOFT_MAXIMUM;

			result = libpff_write_table_context_can_append_row(
			          table_context,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_table_context_write(
			          table_context,
			          &data_identifier,
			          &sub_nodes_identifier,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_table_context_can_append_row(
			          table_context,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_write_table_context_free(
			          &table_context,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "test number: %d mode: %d row: %" PRIu32 "\n",
	 test_number,
	 mode,
	 row_number );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* The number of columns of the sub node maximum test
 */
#define PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS	240

/* Tests the maximum number of sub nodes of a table context of which a row
 * has more sub nodes than the soft maximum of the number of sub nodes leaves
 * room for: libpff_write_table_context_can_append_row returns 0 before
 * libpff_write_table_context_append_row_with_data_identifiers fails
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_sub_node_maximum(
     void )
{
	static libpff_write_cell_t cells[ PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS ];
	static uint64_t data_identifiers[ PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *data                               = pff_test_write_table_context_data;
	uint32_t row_number                         = 0;
	int column_index                            = 0;
	int result                                  = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x42,
	 4096 );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( column_index = 0;
	     column_index < PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS;
	     column_index++ )
	{
		cells[ column_index ].tag       = ( (uint32_t) ( 0x4000 + column_index ) << 16 ) | 0x0102;
		cells[ column_index ].data      = data;
		cells[ column_index ].data_size = 2048;

		result = libpff_write_column_set_add_column(
		          column_set,
		          cells[ column_index ].tag,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_table_context_initialize(
	          &table_context,
	          file.ndb,
	          NULL,
	          column_set,
	          LIBPFF_WRITE_TABLE_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Every value of a row is the data of a sub node
	 */
	for( row_number = 1;
	     row_number <= (uint32_t) LIBPFF_WRITE_MAXIMUM_SUB_NODES;
	     row_number++ )
	{
		result = libpff_write_table_context_can_append_row(
		          table_context,
		          &error );

		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( result == 0 )
		{
			break;
		}
		for( column_index = 0;
		     column_index < PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS;
		     column_index++ )
		{
			result = libpff_write_ndb_write_block(
			          file.ndb,
			          NULL,
			          data,
			          8,
			          0,
			          &( data_identifiers[ column_index ] ),
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
		result = libpff_write_table_context_append_row_with_data_identifiers(
		          table_context,
		          row_number * 0x20,
		          1,
		          cells,
		          data_identifiers,
		          PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* The table has room for the sub node of the row matrix and
	 * for less than another row
	 */
	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "table_context->sub_node_tree->number_of_entries",
	 table_context->sub_node_tree->number_of_entries,
	 LIBPFF_WRITE_MAXIMUM_SUB_NODES );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "table_context->sub_node_tree->number_of_entries",
	 table_context->sub_node_tree->number_of_entries,
	 LIBPFF_WRITE_MAXIMUM_SUB_NODES - ( 2 * PFF_TEST_WRITE_TABLE_CONTEXT_SUB_NODE_MAXIMUM_NUMBER_OF_COLUMNS ) - 2 );

	result = libpff_write_table_context_free(
	          &table_context,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "row: %" PRIu32 "\n",
	 row_number );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the maximum staged data size of a table context in batch mode
 * libpff_write_table_context_can_append_row returns 0 before
 * libpff_write_table_context_append_row fails, a row that is
 * not appended leaves the table context unchanged
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_staged_maximum(
     void )
{
	libpff_write_cell_t cells[ 255 ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *data                               = pff_test_write_table_context_data;
	size_t staged_values_data_size              = 0;
	uint64_t data_identifier                    = 0;
	uint64_t expected_number_of_rows            = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t row_number                         = 0;
	uint32_t tag                                = 0;
	int column_index                            = 0;
	int number_of_cells                         = 0;
	int number_of_large_cells                   = 0;
	int result                                  = 0;
	int test_number                             = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x42,
	 4096 );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The test numbers are:
	 * 0 the size of the staged values: every row has a value of 3000 bytes,
	 *   the maximum leaves room for 20000 bytes and the largest row
	 * 1 the size of the staged values: every row is the largest row, of which
	 *   every string and binary data value has the size of the largest heap
	 *   allocation, the maximum leaves room for one such row and 20000 bytes
	 * 2 the size of the staged rows: the rows have no values,
	 *   the maximum is 400 rows and 144 bytes
	 */
	for( test_number = 0;
	     test_number < 3;
	     test_number++ )
	{
		result = libpff_write_table_context_initialize(
		          &table_context,
		          file.ndb,
		          NULL,
		          column_set,
		          LIBPFF_WRITE_TABLE_MODE_BATCH,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "table_context->row_size",
		 table_context->row_size,
		 145 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "table_context->maximum_staged_data_size",
		 table_context->maximum_staged_data_size,
		 (size_t) MEMORY_MAXIMUM_ALLOCATION_SIZE );

		/* The columns of which the values are not stored in the row
		 */
		number_of_cells       = 0;
		number_of_large_cells = 0;

		for( column_index = 0;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			tag = column_set->columns[ column_index ].tag;

			if( table_context->column_storage_types[ column_index ] == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
			{
				continue;
			}
			cells[ number_of_cells ].tag  = tag;
			cells[ number_of_cells ].data = data;

			if( ( ( tag & 0x0000ffffUL ) == 0x001e )
			 || ( ( tag & 0x0000ffffUL ) == 0x001f )
			 || ( ( tag & 0x0000ffffUL ) == 0x0102 )
			 || ( ( tag & 0x0000ffffUL ) == 0x1003 ) )
			{
				cells[ number_of_cells ].data_size = 3580;

				number_of_large_cells++;
			}
			else if( ( tag & 0x0000ffffUL ) == 0x0048 )
			{
				cells[ number_of_cells ].data_size = 16;
			}
			else
			{
				cells[ number_of_cells ].data_size = 8;
			}
			number_of_cells++;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "table_context->number_of_heap_columns",
		 table_context->number_of_heap_columns,
		 number_of_cells );

		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_large_cells",
		 number_of_large_cells,
		 6 );

		switch( test_number )
		{
			case 0:
				table_context->maximum_staged_data_size = ( (size_t) number_of_cells * 3580 ) + 20000;

				/* 7 rows: 21000 bytes
				 */
				expected_number_of_rows = 7;

				cells[ 0 ].tag       = 0x70050102UL;
				cells[ 0 ].data_size = 3000;

				number_of_cells = 1;

				break;

			case 1:
				table_context->maximum_staged_data_size = ( (size_t) number_of_cells * 3580 ) + 20000;

				expected_number_of_rows = 1;

				break;

			default:
				table_context->maximum_staged_data_size = ( 400 * 145 ) + 144;

				/* The largest row does not exceed the maximum
				 */
				PFF_TEST_ASSERT_LESS_THAN_INT(
				 "number_of_cells",
				 number_of_cells * 3580,
				 400 * 145 );

				expected_number_of_rows = 400;

				number_of_cells = 0;

				break;
		}
		for( row_number = 0;
		     row_number < 1000;
		     row_number++ )
		{
			result = libpff_write_table_context_can_append_row(
			          table_context,
			          &error );

			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			if( result == 0 )
			{
				break;
			}
			/* The row identifiers descend
			 */
			result = libpff_write_table_context_append_row(
			          table_context,
			          0x20 * ( 1000 - row_number ),
			          1,
			          cells,
			          number_of_cells,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->number_of_rows",
		 table_context->number_of_rows,
		 expected_number_of_rows );

		/* More rows fail without changing the table context
		 */
		for( row_number = 0;
		     row_number < 100;
		     row_number++ )
		{
			staged_values_data_size = table_context->staged_values_data_size;

			result = libpff_write_table_context_append_row(
			          table_context,
			          0x20 * ( 2000 + row_number ),
			          1,
			          cells,
			          number_of_cells,
			          &error );

			if( result != 1 )
			{
				break;
			}
			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			expected_number_of_rows++;
		}
		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_context->state",
		 table_context->state,
		 LIBPFF_WRITE_TABLE_STATE_STAGED );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "table_context->number_of_rows",
		 table_context->number_of_rows,
		 expected_number_of_rows );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "table_context->staged_values_data_size",
		 table_context->staged_values_data_size,
		 staged_values_data_size );

		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "table_context->staged_values_data_size",
		 (uint64_t) table_context->staged_values_data_size,
		 (uint64_t) table_context->maximum_staged_data_size + 1 );

		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "table_context->number_of_rows",
		 table_context->number_of_rows * table_context->row_size,
		 (uint64_t) table_context->maximum_staged_data_size + 1 );

		result = libpff_write_table_context_can_append_row(
		          table_context,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_table_context_check_row_matrix(
		          file.ndb,
		          table_context );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_table_context_free(
		          &table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "test number: %d row: %" PRIu32 "\n",
	 test_number,
	 row_number );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_table_context_append_row and
 * libpff_write_table_context_write functions with a file IO handle
 * that fails to write
 * The table context fails: no more rows can be appended and
 * it cannot be written
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_write_failure(
     void )
{
	libpff_write_cell_t cells[ 2 ];

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	uint8_t *data                               = pff_test_write_table_context_data;
	uint64_t data_identifier                    = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t row_number                         = 0;
	int append_has_failed                       = 0;
	int maximum_number_of_writes                = 0;
	int mode                                    = 0;
	int number_of_writes                        = 0;
	int result                                  = 0;
	int test_number                             = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x44,
	 20000 );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The test numbers are:
	 * 0 800 rows with a value of 3000 bytes in batch mode: the values are
	 *   written by libpff_write_table_context_write
	 * 1 800 rows with a value of 3000 bytes in streaming mode: the values are
	 *   written by libpff_write_table_context_append_row
	 * 2 400 rows with a value of 20000 bytes in batch mode: the values are
	 *   stored in sub nodes that are written by
	 *   libpff_write_table_context_append_row
	 * 3 as 2 in streaming mode
	 * More than twice the 1 MiB that is buffered is written in every test
	 * The maximum number of writes is -1 (no limit), 0 and 1
	 */
	for( test_number = 0;
	     test_number < 4;
	     test_number++ )
	{
		mode = ( ( test_number % 2 ) == 0 ) ? LIBPFF_WRITE_TABLE_MODE_BATCH : LIBPFF_WRITE_TABLE_MODE_STREAMING;

		for( maximum_number_of_writes = -1;
		     maximum_number_of_writes <= 1;
		     maximum_number_of_writes++ )
		{
			result = pff_test_write_ltp_file_open_write(
			          &file,
			          NULL,
			          LIBPFF_ENCRYPTION_TYPE_NONE,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_table_context_initialize(
			          &table_context,
			          file.ndb,
			          NULL,
			          column_set,
			          (uint8_t) mode,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = pff_test_write_sparse_io_set_maximum_number_of_writes(
			          file.file_io_handle,
			          maximum_number_of_writes,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			cells[ 0 ].tag       = 0x70050102UL;
			cells[ 0 ].data      = data;
			cells[ 0 ].data_size = ( test_number < 2 ) ? 3000 : 20000;
			cells[ 1 ].tag       = 0x0037001fUL;
			cells[ 1 ].data      = data;
			cells[ 1 ].data_size = 200;

			append_has_failed = 0;

			for( row_number = 0;
			     row_number < (uint32_t) ( ( test_number < 2 ) ? 800 : 400 );
			     row_number++ )
			{
				result = libpff_write_table_context_append_row(
				          table_context,
				          0x20 * ( row_number + 1 ),
				          1,
				          cells,
				          2,
				          &error );

				if( result != 1 )
				{
					append_has_failed = 1;

					break;
				}
				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			if( append_has_failed == 0 )
			{
				result = libpff_write_table_context_write(
				          table_context,
				          &data_identifier,
				          &sub_nodes_identifier,
				          &error );
			}
			if( maximum_number_of_writes == -1 )
			{
				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "table_context->state",
				 table_context->state,
				 LIBPFF_WRITE_TABLE_STATE_WRITTEN );

				/* Writing was needed
				 */
				result = pff_test_write_sparse_io_get_number_of_writes(
				          file.file_io_handle,
				          &number_of_writes,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_GREATER_THAN_INT(
				 "number_of_writes",
				 number_of_writes,
				 1 );
			}
			else
			{
				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
				 result,
				 error );

				/* In batch mode values that fit the heap are not written
				 * before the table context is
				 */
				PFF_TEST_ASSERT_EQUAL_INT(
				 "append_has_failed",
				 append_has_failed,
				 ( test_number == 0 ) ? 0 : 1 );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "table_context->state",
				 table_context->state,
				 LIBPFF_WRITE_TABLE_STATE_FAILED );

				result = libpff_write_table_context_can_append_row(
				          table_context,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				/* The file IO handle no longer fails, the table context does
				 */
				result = pff_test_write_sparse_io_set_maximum_number_of_writes(
				          file.file_io_handle,
				          -1,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				result = libpff_write_table_context_append_row(
				          table_context,
				          0x20 * 1000,
				          1,
				          cells,
				          2,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
				 result,
				 error );

				result = libpff_write_table_context_write(
				          table_context,
				          &data_identifier,
				          &sub_nodes_identifier,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_FAILURE(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "table_context->state",
				 table_context->state,
				 LIBPFF_WRITE_TABLE_STATE_FAILED );

				result = libpff_write_table_context_can_append_row(
				          table_context,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			result = libpff_write_table_context_free(
			          &table_context,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = pff_test_write_ltp_file_close(
			          &file,
			          &error );

			PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "test number: %d maximum number of writes: %d row: %" PRIu32 "\n",
	 test_number,
	 maximum_number_of_writes,
	 row_number );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Appends the rows of the transaction and memory tests to a table context:
 * 300 rows with values of 0 to 47 bytes, every 50th row has a value
 * of 5000 bytes that is stored in a sub node
 * Returns 1 if successful, 0 if not or -1 if a row could not be appended
 */
int pff_test_write_table_context_append_rows(
     libpff_write_table_context_t *table_context,
     libcerror_error_t **error )
{
	libpff_write_cell_t cells[ 255 ];

	pff_test_write_table_context_node_t node;

	uint8_t *data          = pff_test_write_table_context_data;
	size_t data_offset     = 0;
	size_t data_size       = 0;
	uint32_t row_number    = 0;
	uint32_t tag           = 0;
	int column_index       = 0;
	int number_of_cells    = 0;

	node.identifier      = 0;
	node.column_set_type = PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE;
	node.mode            = table_context->mode;
	node.profile         = PFF_TEST_WRITE_TABLE_CONTEXT_PROFILE_SMALL;
	node.number_of_rows  = 300;
	node.layout          = PFF_TEST_WRITE_TABLE_CONTEXT_LAYOUT_SUB_NODE;
	node.seed            = 77;

	for( row_number = 0;
	     row_number < node.number_of_rows;
	     row_number++ )
	{
		data_offset     = 0;
		number_of_cells = 0;

		for( column_index = 0;
		     column_index < table_context->column_set->number_of_columns;
		     column_index++ )
		{
			tag = table_context->column_set->columns[ column_index ].tag;

			if( ( tag == LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER )
			 || ( tag == LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION ) )
			{
				continue;
			}
			if( ( tag == 0x70050102UL )
			 && ( ( row_number % 50 ) == 0 ) )
			{
				data_size = 5000;

				memory_set(
				 &( data[ data_offset ] ),
				 0x43,
				 data_size );
			}
			else if( pff_test_write_table_context_get_cell(
			          &node,
			          0x20 * ( row_number + 1 ),
			          tag,
			          &( data[ data_offset ] ),
			          &data_size ) == 0 )
			{
				continue;
			}
			cells[ number_of_cells ].tag       = tag;
			cells[ number_of_cells ].data      = ( data_size > 0 ) ? &( data[ data_offset ] ) : NULL;
			cells[ number_of_cells ].data_size = data_size;

			data_offset += data_size;

			number_of_cells++;
		}
		if( libpff_write_table_context_append_row(
		     table_context,
		     0x20 * ( row_number + 1 ),
		     row_number,
		     cells,
		     number_of_cells,
		     error ) != 1 )
		{
			return( -1 );
		}
	}
	return( 1 );
}

/* Tests the libpff_write_table_context_write function with a transaction
 * All the blocks of the table context are part of the transaction
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_write_transaction(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	libpff_write_transaction_t *transaction     = NULL;
	uint64_t data_identifier                    = 0;
	uint64_t number_of_blocks                   = 0;
	uint64_t number_of_live_blocks              = 0;
	uint64_t sub_nodes_identifier               = 0;
	int mode                                    = 0;
	int result                                  = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
	     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
	     mode++ )
	{
		number_of_blocks = file.ndb->block_index->number_of_entries;

		result = libpff_write_transaction_initialize(
		          &transaction,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_table_context_initialize(
		          &table_context,
		          file.ndb,
		          transaction,
		          column_set,
		          (uint8_t) mode,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_table_context_append_rows(
		          table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_table_context_write(
		          table_context,
		          &data_identifier,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* 6 values in sub nodes, 6 blocks of the row matrix and its data array,
		 * the pages of the heap and their data array, the sub nodes block
		 */
		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "file.ndb->block_index->number_of_entries",
		 (int) ( file.ndb->block_index->number_of_entries - number_of_blocks ),
		 6 + 7 + 3 + 1 );

		result = libpff_write_table_context_free(
		          &table_context,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_ndb_rollback(
		          file.ndb,
		          transaction,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_table_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 (uint64_t) 0 );

		result = libpff_write_transaction_free(
		          &transaction,
		          &error );

		PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the libpff_write_table_context_append_row and
 * libpff_write_table_context_write functions with malloc and realloc failing
 * Either the table context is written or the function that failed can be
 * repeated or the state of the table context is failed, in all cases
 * the blocks that were written are part of the transaction
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_table_context_memory_failure(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	libpff_write_transaction_t *transaction     = NULL;
	uint64_t data_identifier                    = 0;
	uint64_t number_of_live_blocks              = 0;
	uint64_t sub_nodes_identifier               = 0;
	int mode                                    = 0;
	int number_of_failures                      = 0;
	int result                                  = 0;
	int test_number                             = 0;
	int test_type                               = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_table_context_create_column_set(
	          &column_set,
	          PFF_TEST_WRITE_TABLE_CONTEXT_COLUMN_SET_WIDE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The test types are: 0 malloc failing while the rows are appended,
	 * 1 realloc failing while the rows are appended, 2 malloc failing and
	 * 3 realloc failing while the table context is written
	 */
	for( test_type = 0;
	     test_type < 4;
	     test_type++ )
	{
		for( mode = LIBPFF_WRITE_TABLE_MODE_BATCH;
		     mode <= LIBPFF_WRITE_TABLE_MODE_STREAMING;
		     mode++ )
		{
			for( test_number = 0;
			     test_number < 64;
			     test_number++ )
			{
				result = pff_test_write_ltp_file_open_write(
				          &file,
				          NULL,
				          LIBPFF_ENCRYPTION_TYPE_NONE,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				result = libpff_write_transaction_initialize(
				          &transaction,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				result = libpff_write_table_context_initialize(
				          &table_context,
				          file.ndb,
				          transaction,
				          column_set,
				          (uint8_t) mode,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				if( test_type == 0 )
				{
					pff_test_malloc_attempts_before_fail = test_number;
				}
				else if( test_type == 1 )
				{
					pff_test_realloc_attempts_before_fail = test_number;
				}
				result = pff_test_write_table_context_append_rows(
				          table_context,
				          &error );

				if( result == 1 )
				{
					if( test_type == 2 )
					{
						pff_test_malloc_attempts_before_fail = test_number;
					}
					else if( test_type == 3 )
					{
						pff_test_realloc_attempts_before_fail = test_number;
					}
					result = libpff_write_table_context_write(
					          table_context,
					          &data_identifier,
					          &sub_nodes_identifier,
					          &error );

					if( ( result != 1 )
					 && ( table_context->state != LIBPFF_WRITE_TABLE_STATE_FAILED ) )
					{
						/* Nothing was changed, the table context can be written
						 */
						PFF_TEST_ASSERT_IS_NOT_NULL(
						 "error",
						 error );

						libcerror_error_free(
						 &error );

						number_of_failures++;

						pff_test_malloc_attempts_before_fail  = -1;
						pff_test_realloc_attempts_before_fail = -1;

						result = libpff_write_table_context_write(
						          table_context,
						          &data_identifier,
						          &sub_nodes_identifier,
						          &error );

						PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
						 result,
						 error );
					}
				}
				pff_test_malloc_attempts_before_fail  = -1;
				pff_test_realloc_attempts_before_fail = -1;

				if( result != 1 )
				{
					PFF_TEST_ASSERT_IS_NOT_NULL(
					 "error",
					 error );

					libcerror_error_free(
					 &error );

					number_of_failures++;
				}
				else
				{
					PFF_TEST_ASSERT_IS_NULL(
					 "error",
					 error );

					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "table_context->state",
					 table_context->state,
					 LIBPFF_WRITE_TABLE_STATE_WRITTEN );
				}
				result = libpff_write_table_context_free(
				          &table_context,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				if( file.ndb->state == LIBPFF_WRITE_STATE_WRITING )
				{
					result = libpff_write_ndb_rollback(
					          file.ndb,
					          transaction,
					          &error );

					PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
					 result,
					 error );

					result = pff_test_write_table_context_get_number_of_live_blocks(
					          file.ndb,
					          &number_of_live_blocks );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					PFF_TEST_ASSERT_EQUAL_UINT64(
					 "number_of_live_blocks",
					 number_of_live_blocks,
					 (uint64_t) 0 );
				}
				result = libpff_write_transaction_free(
				          &transaction,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				result = pff_test_write_ltp_file_close(
				          &file,
				          &error );

				PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );
			}
		}
	}
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 16 );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_TABLE_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail  = -1;
	pff_test_realloc_attempts_before_fail = -1;

	fprintf(
	 stdout,
	 "test type: %d mode: %d test number: %d\n",
	 test_type,
	 mode,
	 test_number );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

/* The main program
 * The test files are kept in the directory passed as first argument,
 * without argument the test files are removed
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc,
     char * const argv[] )
#endif
{
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )
#endif

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

#if !defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( argc > 1 )
	{
		pff_test_write_table_context_output_directory = argv[ 1 ];
	}
#endif
	pff_test_write_table_context_data = (uint8_t *) memory_allocate(
	                                                 PFF_TEST_WRITE_TABLE_CONTEXT_DATA_SIZE );

	pff_test_write_table_context_expected_data = (uint8_t *) memory_allocate(
	                                                          PFF_TEST_WRITE_TABLE_CONTEXT_DATA_SIZE );

	if( ( pff_test_write_table_context_data == NULL )
	 || ( pff_test_write_table_context_expected_data == NULL ) )
	{
		goto on_error;
	}
	PFF_TEST_RUN(
	 "libpff_write_table_context_write_table_information_data",
	 pff_test_write_table_context_write_table_information_data );

	PFF_TEST_RUN(
	 "libpff_write_table_context_initialize",
	 pff_test_write_table_context_initialize );

	PFF_TEST_RUN(
	 "libpff_write_table_context_write_samples",
	 pff_test_write_table_context_write_samples );

	PFF_TEST_RUN(
	 "libpff_write_table_context_append_row",
	 pff_test_write_table_context_append_row );

	PFF_TEST_RUN(
	 "libpff_write_table_context_append_row_with_data_identifiers",
	 pff_test_write_table_context_append_row_with_data_identifiers );

	PFF_TEST_RUN(
	 "libpff_write_table_context_states",
	 pff_test_write_table_context_states );

	PFF_TEST_RUN(
	 "libpff_write_table_context_can_append_row",
	 pff_test_write_table_context_can_append_row );

	PFF_TEST_RUN(
	 "libpff_write_table_context_sub_node_maximum",
	 pff_test_write_table_context_sub_node_maximum );

	PFF_TEST_RUN(
	 "libpff_write_table_context_staged_maximum",
	 pff_test_write_table_context_staged_maximum );

	PFF_TEST_RUN(
	 "libpff_write_table_context_write_failure",
	 pff_test_write_table_context_write_failure );

	PFF_TEST_RUN(
	 "libpff_write_table_context_write_transaction",
	 pff_test_write_table_context_write_transaction );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_table_context_memory_failure",
	 pff_test_write_table_context_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	PFF_TEST_RUN(
	 "libpff_write_table_context_file_none",
	 pff_test_write_table_context_file_none );

	PFF_TEST_RUN(
	 "libpff_write_table_context_file_compressible",
	 pff_test_write_table_context_file_compressible );

	memory_free(
	 pff_test_write_table_context_data );

	memory_free(
	 pff_test_write_table_context_expected_data );

#elif !defined( HAVE_WIDE_SYSTEM_CHARACTER )

	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	if( pff_test_write_table_context_data != NULL )
	{
		memory_free(
		 pff_test_write_table_context_data );
	}
	if( pff_test_write_table_context_expected_data != NULL )
	{
		memory_free(
		 pff_test_write_table_context_expected_data );
	}
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

