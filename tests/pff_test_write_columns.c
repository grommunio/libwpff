/*
 * Library write columns functions test program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"

#include "../libpff/libpff_write_columns.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_property_set.h"

#define PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The table information (TCINFO) of the contents table 0x802e of a message
 * store created by Outlook: the contents table template with 31 more columns
 * The message store is Empty.pst of outlook-pst-rs
 * (https://github.com/microsoft/outlook-pst-rs, MIT license, Copyright (c)
 * Microsoft Corporation)
 */
uint8_t pff_test_write_columns_data1[ 494 ] = {
	0x7c, 0x3b, 0xf0, 0x00, 0xf0, 0x00, 0xf8, 0x00, 0x00, 0x01, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x15, 0x00, 0xe0, 0x00, 0x08, 0x38, 0x03, 0x00,
	0x17, 0x00, 0x14, 0x00, 0x04, 0x05, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00, 0x04, 0x03, 0x40, 0x00,
	0x30, 0x00, 0xd8, 0x00, 0x08, 0x37, 0x03, 0x00, 0x36, 0x00, 0x3c, 0x00, 0x04, 0x0f, 0x1f, 0x00,
	0x37, 0x00, 0x1c, 0x00, 0x04, 0x07, 0x40, 0x00, 0x39, 0x00, 0x28, 0x00, 0x08, 0x09, 0x1f, 0x00,
	0x42, 0x00, 0x18, 0x00, 0x04, 0x06, 0x0b, 0x00, 0x57, 0x00, 0xf0, 0x00, 0x01, 0x0d, 0x0b, 0x00,
	0x58, 0x00, 0xf1, 0x00, 0x01, 0x0e, 0x1f, 0x00, 0x70, 0x00, 0x44, 0x00, 0x04, 0x11, 0x02, 0x01,
	0x71, 0x00, 0x48, 0x00, 0x04, 0x12, 0x1f, 0x00, 0x03, 0x0e, 0x38, 0x00, 0x04, 0x0c, 0x1f, 0x00,
	0x04, 0x0e, 0x34, 0x00, 0x04, 0x0b, 0x40, 0x00, 0x06, 0x0e, 0x20, 0x00, 0x08, 0x08, 0x03, 0x00,
	0x07, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x03, 0x00, 0x08, 0x0e, 0x30, 0x00, 0x04, 0x0a, 0x03, 0x00,
	0x17, 0x0e, 0x08, 0x00, 0x04, 0x02, 0x03, 0x00, 0x2b, 0x0e, 0xbc, 0x00, 0x04, 0x2f, 0x02, 0x01,
	0x30, 0x0e, 0x5c, 0x00, 0x04, 0x16, 0x14, 0x00, 0x33, 0x0e, 0x60, 0x00, 0x08, 0x17, 0x02, 0x01,
	0x34, 0x0e, 0x68, 0x00, 0x04, 0x18, 0x03, 0x00, 0x38, 0x0e, 0x74, 0x00, 0x04, 0x1b, 0x02, 0x01,
	0x3c, 0x0e, 0x70, 0x00, 0x04, 0x1a, 0x02, 0x01, 0x3d, 0x0e, 0x6c, 0x00, 0x04, 0x19, 0x03, 0x00,
	0xa2, 0x0e, 0xc4, 0x00, 0x04, 0x31, 0x1f, 0x00, 0x35, 0x10, 0x9c, 0x00, 0x04, 0x29, 0x03, 0x00,
	0x80, 0x10, 0x78, 0x00, 0x04, 0x1c, 0x03, 0x00, 0x90, 0x10, 0x8c, 0x00, 0x04, 0x21, 0x03, 0x00,
	0x95, 0x10, 0x88, 0x00, 0x04, 0x20, 0x03, 0x00, 0x97, 0x10, 0x40, 0x00, 0x04, 0x10, 0x40, 0x00,
	0x08, 0x30, 0x54, 0x00, 0x08, 0x15, 0x02, 0x01, 0x0b, 0x30, 0x98, 0x00, 0x04, 0x28, 0x02, 0x01,
	0x13, 0x30, 0x4c, 0x00, 0x04, 0x13, 0x03, 0x00, 0x02, 0x36, 0x84, 0x00, 0x04, 0x1f, 0x03, 0x00,
	0xc6, 0x65, 0x50, 0x00, 0x04, 0x14, 0x1f, 0x00, 0x19, 0x66, 0xec, 0x00, 0x04, 0x3a, 0x03, 0x00,
	0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x03, 0x00,
	0x01, 0x6e, 0xc0, 0x00, 0x04, 0x30, 0x03, 0x00, 0x10, 0x80, 0x7c, 0x00, 0x04, 0x1d, 0x03, 0x00,
	0x11, 0x80, 0x80, 0x00, 0x04, 0x1e, 0x0b, 0x00, 0x12, 0x80, 0xf2, 0x00, 0x01, 0x22, 0x1f, 0x10,
	0x13, 0x80, 0x90, 0x00, 0x04, 0x23, 0x03, 0x00, 0x14, 0x80, 0x94, 0x00, 0x04, 0x24, 0x0b, 0x00,
	0x15, 0x80, 0xf3, 0x00, 0x01, 0x25, 0x0b, 0x00, 0x16, 0x80, 0xf4, 0x00, 0x01, 0x26, 0x0b, 0x00,
	0x17, 0x80, 0xf5, 0x00, 0x01, 0x27, 0x02, 0x01, 0x18, 0x80, 0xa0, 0x00, 0x04, 0x2a, 0x40, 0x00,
	0x19, 0x80, 0xa4, 0x00, 0x08, 0x2b, 0x40, 0x00, 0x1a, 0x80, 0xac, 0x00, 0x08, 0x2c, 0x40, 0x00,
	0x1b, 0x80, 0xb4, 0x00, 0x08, 0x2d, 0x0b, 0x00, 0x1c, 0x80, 0xf6, 0x00, 0x01, 0x2e, 0x1f, 0x00,
	0x1d, 0x80, 0xc8, 0x00, 0x04, 0x32, 0x0b, 0x00, 0x1e, 0x80, 0xf7, 0x00, 0x01, 0x33, 0x03, 0x00,
	0x1f, 0x80, 0xcc, 0x00, 0x04, 0x34, 0x03, 0x00, 0x20, 0x80, 0xd0, 0x00, 0x04, 0x35, 0x03, 0x00,
	0x21, 0x80, 0xd4, 0x00, 0x04, 0x36, 0x03, 0x00, 0x22, 0x80, 0xe8, 0x00, 0x04, 0x39 };

/* The table templates: the template type, the number of columns
 * and the end offsets (rgib)
 */
int pff_test_write_columns_templates[ 11 ][ 6 ] = {
	{ LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,           13,  52,  52,  53,  55 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,            28, 120, 120, 122, 126 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS, 15,  56,  56,  57,  59 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_SEARCH_CONTENTS,     19,  72,  72,  75,  78 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_ATTACHMENTS,          6,  24,  24,  24,  25 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,          14,  48,  48,  50,  52 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,      4,  16,  16,  16,  17 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_OUTGOING_QUEUE,       5,  24,  24,  24,  25 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_16,     5,  24,  24,  24,  25 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_17,     9,  40,  40,  40,  42 },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_18,     4,  24,  24,  24,  25 } };

/* The row identifier and the row version column
 */
libpff_write_column_t pff_test_write_columns_templates_columns[ 2 ] = {
	{ 0x67f20003UL, 0, 4, 0 },
	{ 0x67f30003UL, 4, 4, 1 } };

uint16_t pff_test_write_columns_templates_end_offsets[ 4 ] = { 8, 8, 8, 9 };

/* A layout of 6 columns that uses every cell size: row size 27
 */
libpff_write_column_t pff_test_write_columns_columns1[ 6 ] = {
	{ 0x67f30003UL,  4, 4, 1 },
	{ 0x3001001fUL,  8, 4, 2 },
	{ 0x67f20003UL,  0, 4, 0 },
	{ 0x30070040UL, 12, 8, 3 },
	{ 0x10000002UL, 20, 2, 5 },
	{ 0x1001000bUL, 22, 1, 4 } };

uint16_t pff_test_write_columns_end_offsets1[ 4 ] = { 20, 22, 23, 24 };

/* Tests the libpff_write_column_set_validate function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_column_set_validate(
     void )
{
	libpff_write_column_t columns[ 6 ];
	uint16_t end_offsets[ 4 ];

	libcerror_error_t *error = NULL;
	int result               = 0;
	int test_number          = 0;

	/* Test regular cases
	 */
	result = libpff_write_column_set_validate(
	          pff_test_write_columns_columns1,
	          6,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	/* The row identifier and the row version column only
	 */
	end_offsets[ 0 ] = 8;
	end_offsets[ 1 ] = 8;
	end_offsets[ 2 ] = 8;
	end_offsets[ 3 ] = 9;

	columns[ 0 ] = pff_test_write_columns_columns1[ 0 ];
	columns[ 1 ] = pff_test_write_columns_columns1[ 2 ];

	result = libpff_write_column_set_validate(
	          columns,
	          2,
	          end_offsets,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	/* A row with unused space of which the groups are aligned
	 */
	end_offsets[ 0 ] = 5000;
	end_offsets[ 1 ] = 5000;
	end_offsets[ 2 ] = 5000;
	end_offsets[ 3 ] = 5001;

	columns[ 0 ] = pff_test_write_columns_columns1[ 0 ];
	columns[ 1 ] = pff_test_write_columns_columns1[ 2 ];
	columns[ 2 ] = pff_test_write_columns_columns1[ 1 ];

	result = libpff_write_column_set_validate(
	          columns,
	          3,
	          end_offsets,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases
	 */
	end_offsets[ 0 ] = 4999;
	end_offsets[ 1 ] = 4999;
	end_offsets[ 2 ] = 4999;
	end_offsets[ 3 ] = 5000;

	result = libpff_write_column_set_validate(
	          columns,
	          3,
	          end_offsets,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	end_offsets[ 0 ] = 8175;
	end_offsets[ 1 ] = 8175;
	end_offsets[ 2 ] = 8175;
	end_offsets[ 3 ] = 8176;

	result = libpff_write_column_set_validate(
	          columns,
	          3,
	          end_offsets,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_validate(
	          NULL,
	          6,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_validate(
	          pff_test_write_columns_columns1,
	          1,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_validate(
	          pff_test_write_columns_columns1,
	          256,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_validate(
	          pff_test_write_columns_columns1,
	          6,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	/* The test numbers are:
	 *  0 the end offset of the 4-byte cells exceeds that of the 2-byte cells
	 *  1 the end offset of the 2-byte cells exceeds that of the 1-byte cells
	 *  2 the end offset of the bitmap does not match the number of columns
	 *  3 the row size exceeds the maximum
	 *  4 an entry type of 0
	 *  5 an entry type of 0xffff
	 *  6 an unsupported value type
	 *  7 a cell size that does not match the value type
	 *  8 a 4-byte cell behind the end offset of the 4-byte cells
	 *  9 a 2-byte cell before the end offset of the 4-byte cells
	 * 10 a 1-byte cell behind the end offset of the 1-byte cells
	 * 11 a bit index that equals the number of columns
	 * 12 a bit index that is used twice
	 * 13 an entry type that is used twice
	 * 14 cells that overlap
	 * 15 the row identifier column is missing
	 * 16 the row version column has another bit index
	 * 17 the row identifier column has another offset
	 * 18 the end offset of the 4-byte cells is not a multiple of 4
	 * 19 the size of the group of the 2-byte cells is not a multiple of 2
	 * 20 a 4-byte cell that is not 4-byte aligned
	 * 21 a 2-byte cell that is not 2-byte aligned
	 */
	for( test_number = 0;
	     test_number < 22;
	     test_number++ )
	{
		memory_copy(
		 columns,
		 pff_test_write_columns_columns1,
		 sizeof( libpff_write_column_t ) * 6 );

		memory_copy(
		 end_offsets,
		 pff_test_write_columns_end_offsets1,
		 sizeof( uint16_t ) * 4 );

		switch( test_number )
		{
			case 0:
				end_offsets[ 0 ] = 23;
				break;

			case 1:
				end_offsets[ 1 ] = 24;
				break;

			case 2:
				end_offsets[ 3 ] = 25;
				break;

			case 3:
				end_offsets[ 2 ] = 8176;
				end_offsets[ 3 ] = 8177;
				break;

			case 4:
				columns[ 1 ].tag = 0x0000001fUL;
				break;

			case 5:
				columns[ 1 ].tag = 0xffff001fUL;
				break;

			case 6:
				columns[ 1 ].tag = 0x30010001UL;
				break;

			case 7:
				columns[ 3 ].size = 4;
				break;

			case 8:
				columns[ 1 ].offset = 20;
				break;

			case 9:
				columns[ 4 ].offset = 18;
				break;

			case 10:
				columns[ 5 ].offset = 23;
				break;

			case 11:
				columns[ 5 ].bit_index = 6;
				break;

			case 12:
				columns[ 5 ].bit_index = 5;
				break;

			case 13:
				columns[ 5 ].tag = 0x3001000bUL;
				break;

			case 14:
				columns[ 3 ].offset = 8;
				break;

			case 15:
				columns[ 2 ].tag = 0x67f10003UL;
				break;

			case 16:
				columns[ 0 ].bit_index = 4;
				columns[ 5 ].bit_index = 1;
				break;

			case 17:
				columns[ 2 ].offset = 8;
				columns[ 1 ].offset = 0;
				break;

			case 18:
				end_offsets[ 0 ]    = 21;
				end_offsets[ 1 ]    = 23;
				end_offsets[ 2 ]    = 24;
				end_offsets[ 3 ]    = 25;
				columns[ 4 ].offset = 21;
				columns[ 5 ].offset = 23;
				break;

			case 19:
				end_offsets[ 1 ]    = 23;
				end_offsets[ 2 ]    = 24;
				end_offsets[ 3 ]    = 25;
				columns[ 5 ].offset = 23;
				break;

			case 20:
				end_offsets[ 0 ]    = 28;
				end_offsets[ 1 ]    = 30;
				end_offsets[ 2 ]    = 31;
				end_offsets[ 3 ]    = 32;
				columns[ 1 ].offset = 22;
				columns[ 4 ].offset = 28;
				columns[ 5 ].offset = 30;
				break;

			case 21:
				end_offsets[ 1 ]    = 24;
				end_offsets[ 2 ]    = 25;
				end_offsets[ 3 ]    = 26;
				columns[ 4 ].offset = 21;
				columns[ 5 ].offset = 24;
				break;
		}
		result = libpff_write_column_set_validate(
		          columns,
		          6,
		          end_offsets,
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
		 result,
		 error );
	}
	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "test number: %d\n",
	 test_number );

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_column_set_initialize, libpff_write_column_set_free,
 * libpff_write_column_set_clone and the get functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_column_set_initialize(
     void )
{
	libcerror_error_t *error                    = NULL;
	libpff_write_column_set_t *clone_column_set = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	size64_t memory_usage                       = 0;
	uint16_t row_size                           = 0;
	int column_index                            = 0;
	int number_of_columns                       = 0;
	int result                                  = 0;

	/* Test regular cases
	 */
	result = libpff_write_column_set_initialize(
	          &column_set,
	          pff_test_write_columns_columns1,
	          6,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "column_set",
	 column_set );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->number_of_columns",
	 column_set->number_of_columns,
	 6 );

	/* The columns are sorted by tag
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "column_set->columns[ 0 ].tag",
	 column_set->columns[ 0 ].tag,
	 (uint32_t) 0x10000002UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "column_set->columns[ 1 ].tag",
	 column_set->columns[ 1 ].tag,
	 (uint32_t) 0x1001000bUL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "column_set->columns[ 2 ].tag",
	 column_set->columns[ 2 ].tag,
	 (uint32_t) 0x3001001fUL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "column_set->columns[ 3 ].tag",
	 column_set->columns[ 3 ].tag,
	 (uint32_t) 0x30070040UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "column_set->columns[ 4 ].tag",
	 column_set->columns[ 4 ].tag,
	 (uint32_t) 0x67f20003UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "column_set->columns[ 5 ].tag",
	 column_set->columns[ 5 ].tag,
	 (uint32_t) 0x67f30003UL );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "column_set->columns[ 3 ].offset",
	 column_set->columns[ 3 ].offset,
	 12 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "column_set->columns[ 3 ].size",
	 column_set->columns[ 3 ].size,
	 8 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "column_set->columns[ 3 ].bit_index",
	 column_set->columns[ 3 ].bit_index,
	 3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->end_offsets",
	 memory_compare( column_set->end_offsets, pff_test_write_columns_end_offsets1, sizeof( uint16_t ) * 4 ),
	 0 );

	result = libpff_write_column_set_get_number_of_columns(
	          column_set,
	          &number_of_columns,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_columns",
	 number_of_columns,
	 6 );

	result = libpff_write_column_set_get_row_size(
	          column_set,
	          &row_size,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "row_size",
	 row_size,
	 24 );

	result = libpff_write_column_set_get_memory_usage(
	          column_set,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) ( sizeof( libpff_write_column_set_t ) + ( 6 * sizeof( libpff_write_column_t ) ) ) );

	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0x30070040UL,
	          &column_index,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_index",
	 column_index,
	 3 );

	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0x10000002UL,
	          &column_index,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_index",
	 column_index,
	 0 );

	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0x67f30003UL,
	          &column_index,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_index",
	 column_index,
	 5 );

	/* The value type is part of the tag
	 */
	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0x30070003UL,
	          &column_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0x00010003UL,
	          &column_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0xfffe0003UL,
	          &column_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_column_set_clone(
	          &clone_column_set,
	          column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "clone_column_set",
	 clone_column_set );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "clone_column_set->number_of_columns",
	 clone_column_set->number_of_columns,
	 6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "clone_column_set->columns",
	 memory_compare( clone_column_set->columns, column_set->columns, sizeof( libpff_write_column_t ) * 6 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "clone_column_set->end_offsets",
	 memory_compare( clone_column_set->end_offsets, column_set->end_offsets, sizeof( uint16_t ) * 4 ),
	 0 );

	/* Test error cases
	 */
	result = libpff_write_column_set_initialize(
	          NULL,
	          pff_test_write_columns_columns1,
	          6,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_initialize(
	          &column_set,
	          pff_test_write_columns_columns1,
	          6,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_clone(
	          &clone_column_set,
	          column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &clone_column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "clone_column_set",
	 clone_column_set );

	result = libpff_write_column_set_initialize(
	          &clone_column_set,
	          NULL,
	          6,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_initialize(
	          &clone_column_set,
	          pff_test_write_columns_columns1,
	          5,
	          pff_test_write_columns_end_offsets1,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_initialize(
	          &clone_column_set,
	          pff_test_write_columns_columns1,
	          6,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "clone_column_set",
	 clone_column_set );

	result = libpff_write_column_set_clone(
	          NULL,
	          column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_clone(
	          &clone_column_set,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_number_of_columns(
	          NULL,
	          &number_of_columns,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_number_of_columns(
	          column_set,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_row_size(
	          NULL,
	          &row_size,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_row_size(
	          column_set,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_memory_usage(
	          NULL,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_memory_usage(
	          column_set,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_column_index_by_tag(
	          NULL,
	          0x30070040UL,
	          &column_index,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_get_column_index_by_tag(
	          column_set,
	          0x30070040UL,
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          NULL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_column_set_initialize with malloc failing
	 */
	for( number_of_columns = 0;
	     number_of_columns < 2;
	     number_of_columns++ )
	{
		pff_test_malloc_attempts_before_fail = number_of_columns;

		result = libpff_write_column_set_initialize(
		          &clone_column_set,
		          pff_test_write_columns_columns1,
		          6,
		          pff_test_write_columns_end_offsets1,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( clone_column_set != NULL )
			{
				libpff_write_column_set_free(
				 &clone_column_set,
				 NULL );
			}
		}
		else
		{
			PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
			 result,
			 error );

			PFF_TEST_ASSERT_IS_NULL(
			 "clone_column_set",
			 clone_column_set );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "column_set",
	 column_set );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( clone_column_set != NULL )
	{
		libpff_write_column_set_free(
		 &clone_column_set,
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

/* Tests the libpff_write_column_set_initialize_from_template function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_column_set_initialize_from_template(
     void )
{
	libcerror_error_t *error                              = NULL;
	libpff_write_column_set_t *associated_column_set      = NULL;
	libpff_write_column_set_t *column_set                 = NULL;
	const libpff_write_mirror_property_t *mirror_property = NULL;
	uint32_t tag                                          = 0;
	int column_index                                      = 0;
	int property_index                                    = 0;
	int result                                            = 0;
	int template_index                                    = 0;

	/* Test regular cases
	 */
	for( template_index = 0;
	     template_index < 11;
	     template_index++ )
	{
		result = libpff_write_column_set_initialize_from_template(
		          &column_set,
		          pff_test_write_columns_templates[ template_index ][ 0 ],
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "column_set",
		 column_set );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->number_of_columns",
		 column_set->number_of_columns,
		 pff_test_write_columns_templates[ template_index ][ 1 ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->end_offsets[ 0 ]",
		 (int) column_set->end_offsets[ 0 ],
		 pff_test_write_columns_templates[ template_index ][ 2 ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->end_offsets[ 1 ]",
		 (int) column_set->end_offsets[ 1 ],
		 pff_test_write_columns_templates[ template_index ][ 3 ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->end_offsets[ 2 ]",
		 (int) column_set->end_offsets[ 2 ],
		 pff_test_write_columns_templates[ template_index ][ 4 ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->end_offsets[ 3 ]",
		 (int) column_set->end_offsets[ 3 ],
		 pff_test_write_columns_templates[ template_index ][ 5 ] );

		for( column_index = 1;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			PFF_TEST_ASSERT_LESS_THAN_UINT32(
			 "column_set->columns[ column_index - 1 ].tag",
			 column_set->columns[ column_index - 1 ].tag,
			 column_set->columns[ column_index ].tag );
		}
		result = libpff_write_column_set_free(
		          &column_set,
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Every mirror property of a message is a column of the contents or
	 * the associated contents table with the value type of the column
	 */
	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_initialize_from_template(
	          &associated_column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	for( property_index = 0;
	     property_index < LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES;
	     property_index++ )
	{
		mirror_property = &( libpff_write_property_set_message_mirror_properties[ property_index ] );

		tag = ( (uint32_t) mirror_property->entry_type << 16 ) | mirror_property->value_type;

		result = libpff_write_column_set_get_column_index_by_tag(
		          column_set,
		          tag,
		          &column_index,
		          &error );

		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		if( result == 0 )
		{
			result = libpff_write_column_set_get_column_index_by_tag(
			          associated_column_set,
			          tag,
			          &column_index,
			          &error );
		}
		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Every column of the two tables that is not maintained by the tables
	 * themselves or reserved for replication is a mirror property
	 */
	for( template_index = 0;
	     template_index < 2;
	     template_index++ )
	{
		for( column_index = 0;
		     column_index < ( ( template_index == 0 ) ? column_set->number_of_columns : associated_column_set->number_of_columns );
		     column_index++ )
		{
			if( template_index == 0 )
			{
				tag = column_set->columns[ column_index ].tag;
			}
			else
			{
				tag = associated_column_set->columns[ column_index ].tag;
			}
			switch( tag >> 16 )
			{
				case 0x0e17:
				case 0x0e30:
				case 0x0e33:
				case 0x0e34:
				case 0x0e38:
				case 0x0e3c:
				case 0x0e3d:
				case 0x3013:
				case 0x65c6:
				case 0x67f2:
				case 0x67f3:
					continue;
			}
			for( property_index = 0;
			     property_index < LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES;
			     property_index++ )
			{
				mirror_property = &( libpff_write_property_set_message_mirror_properties[ property_index ] );

				if( tag == ( ( (uint32_t) mirror_property->entry_type << 16 ) | mirror_property->value_type ) )
				{
					break;
				}
			}
			PFF_TEST_ASSERT_LESS_THAN_INT(
			 "property_index",
			 property_index,
			 LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES );
		}
	}
	result = libpff_write_column_set_free(
	          &associated_column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases
	 */
	result = libpff_write_column_set_initialize_from_template(
	          NULL,
	          LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          0,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          12,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "column_set",
	 column_set );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "template: %d column: %d property: %d tag: 0x%08" PRIx32 "\n",
	 template_index,
	 column_index,
	 property_index,
	 tag );

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( associated_column_set != NULL )
	{
		libpff_write_column_set_free(
		 &associated_column_set,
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

/* Tests the libpff_write_column_set_add_column function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_column_set_add_column(
     void )
{
	/* The value types of the columns that are added: every cell size
	 */
	uint16_t test_value_types[ 8 ] = { 0x0003, 0x000b, 0x0040, 0x0002, 0x001f, 0x0014, 0x000b, 0x0048 };

	libcerror_error_t *error              = NULL;
	libpff_write_column_set_t *column_set = NULL;
	const uint8_t *column_data            = NULL;
	uint32_t tag                          = 0;
	uint16_t offset                       = 0;
	int column_index                      = 0;
	int result                            = 0;
	int tag_index                         = 0;

	/* Test adding the extended set of contents table columns
	 * to the contents table template
	 */
	result = libpff_write_column_set_initialize_from_template(
	          &column_set,
	          LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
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

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->number_of_columns",
		 column_set->number_of_columns,
		 28 + tag_index + 1 );

		result = libpff_write_column_set_validate(
		          column_set->columns,
		          column_set->number_of_columns,
		          column_set->end_offsets,
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->number_of_columns",
	 column_set->number_of_columns,
	 (int) pff_test_write_columns_data1[ 1 ] );

	for( column_index = 0;
	     column_index < 4;
	     column_index++ )
	{
		byte_stream_copy_to_uint16_little_endian(
		 &( pff_test_write_columns_data1[ 2 + ( column_index * 2 ) ] ),
		 offset );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "column_set->end_offsets[ column_index ]",
		 column_set->end_offsets[ column_index ],
		 offset );
	}
	for( column_index = 0;
	     column_index < column_set->number_of_columns;
	     column_index++ )
	{
		column_data = &( pff_test_write_columns_data1[ 22 + ( column_index * 8 ) ] );

		byte_stream_copy_to_uint32_little_endian(
		 column_data,
		 tag );

		byte_stream_copy_to_uint16_little_endian(
		 &( column_data[ 4 ] ),
		 offset );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "column_set->columns[ column_index ].tag",
		 column_set->columns[ column_index ].tag,
		 tag );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "column_set->columns[ column_index ].offset",
		 column_set->columns[ column_index ].offset,
		 offset );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "column_set->columns[ column_index ].size",
		 column_set->columns[ column_index ].size,
		 column_data[ 6 ] );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "column_set->columns[ column_index ].bit_index",
		 column_set->columns[ column_index ].bit_index,
		 column_data[ 7 ] );
	}
	/* Test adding columns that already exist
	 */
	for( tag_index = 0;
	     tag_index < LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS;
	     tag_index++ )
	{
		result = libpff_write_column_set_add_column(
		          column_set,
		          libpff_write_columns_extended_contents_tags[ tag_index ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_column_set_add_column(
	          column_set,
	          0x67f20003UL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->number_of_columns",
	 column_set->number_of_columns,
	 59 );

	/* Test error cases
	 */
	result = libpff_write_column_set_add_column(
	          NULL,
	          0x10000003UL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	/* An entry type that is used with another value type
	 */
	result = libpff_write_column_set_add_column(
	          column_set,
	          0x0037001eUL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_add_column(
	          column_set,
	          0x00370102UL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	/* An unsupported value type and unsupported entry types
	 */
	result = libpff_write_column_set_add_column(
	          column_set,
	          0x10000001UL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_add_column(
	          column_set,
	          0x00000003UL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_column_set_add_column(
	          column_set,
	          0xffff0003UL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->number_of_columns",
	 column_set->number_of_columns,
	 59 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->columns",
	 memory_compare( column_set->columns, &( pff_test_write_columns_data1[ 22 ] ), 59 * 8 ),
	 0 );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_column_set_add_column with realloc failing
	 */
	pff_test_realloc_attempts_before_fail = 0;

	result = libpff_write_column_set_add_column(
	          column_set,
	          0x10000003UL,
	          &error );

	if( pff_test_realloc_attempts_before_fail != -1 )
	{
		pff_test_realloc_attempts_before_fail = -1;
	}
	else
	{
		PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->number_of_columns",
		 column_set->number_of_columns,
		 59 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "column_set->end_offsets[ 3 ]",
		 column_set->end_offsets[ 3 ],
		 256 );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test the maximum number of columns: 253 columns of every cell size
	 * are added to the row identifier and the row version column
	 */
	result = libpff_write_column_set_initialize(
	          &column_set,
	          &( pff_test_write_columns_templates_columns[ 0 ] ),
	          2,
	          pff_test_write_columns_templates_end_offsets,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	for( tag_index = 2;
	     tag_index < 255;
	     tag_index++ )
	{
		tag = ( (uint32_t) ( 0x1000 + tag_index ) << 16 ) | test_value_types[ tag_index % 8 ];

		result = libpff_write_column_set_add_column(
		          column_set,
		          tag,
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_column_set_get_column_index_by_tag(
		          column_set,
		          tag,
		          &column_index,
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "column_set->columns[ column_index ].bit_index",
		 (int) column_set->columns[ column_index ].bit_index,
		 tag_index );

		result = libpff_write_column_set_validate(
		          column_set->columns,
		          column_set->number_of_columns,
		          column_set->end_offsets,
		          &error );

		PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->number_of_columns",
	 column_set->number_of_columns,
	 255 );

	/* The 253 columns consist of 94 x 4 bytes, 64 x 8 bytes, 32 x 2 bytes
	 * and 63 x 1 byte
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "column_set->end_offsets[ 0 ]",
	 column_set->end_offsets[ 0 ],
	 8 + ( 94 * 4 ) + ( 64 * 8 ) );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "column_set->end_offsets[ 1 ]",
	 column_set->end_offsets[ 1 ],
	 8 + ( 94 * 4 ) + ( 64 * 8 ) + ( 32 * 2 ) );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "column_set->end_offsets[ 2 ]",
	 column_set->end_offsets[ 2 ],
	 8 + ( 94 * 4 ) + ( 64 * 8 ) + ( 32 * 2 ) + 63 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "column_set->end_offsets[ 3 ]",
	 column_set->end_offsets[ 3 ],
	 8 + ( 94 * 4 ) + ( 64 * 8 ) + ( 32 * 2 ) + 63 + 32 );

	/* The 256th column
	 */
	result = libpff_write_column_set_add_column(
	          column_set,
	          0x20000003UL,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "column_set->number_of_columns",
	 column_set->number_of_columns,
	 255 );

	/* A column that exists can still be found
	 */
	result = libpff_write_column_set_add_column(
	          column_set,
	          0x10120040UL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_column_set_free(
	          &column_set,
	          &error );

	PFF_TEST_WRITE_COLUMNS_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "tag: %d column: %d\n",
	 tag_index,
	 column_index );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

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

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#endif
{
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

	PFF_TEST_RUN(
	 "libpff_write_column_set_validate",
	 pff_test_write_column_set_validate );

	PFF_TEST_RUN(
	 "libpff_write_column_set_initialize",
	 pff_test_write_column_set_initialize );

	PFF_TEST_RUN(
	 "libpff_write_column_set_initialize_from_template",
	 pff_test_write_column_set_initialize_from_template );

	PFF_TEST_RUN(
	 "libpff_write_column_set_add_column",
	 pff_test_write_column_set_add_column );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

