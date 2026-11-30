/*
 * Library write file header functions test program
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
#include "pff_test_unused.h"

#include "../libpff/libpff_checksum.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_file_header.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_file_header.h"

/* The sample file header of [MS-PST] 3.2
 */
uint8_t pff_test_write_file_header_data1[ 564 ] = {
	0x21, 0x42, 0x44, 0x4e, 0x0e, 0xa9, 0x9a, 0x37, 0x53, 0x4d, 0x17, 0x00, 0x13, 0x00, 0x01, 0x01,
	0x5c, 0x07, 0x00, 0x00, 0xd0, 0x7b, 0x99, 0x0b, 0x04, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
	0x54, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x45, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
	0x00, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x02, 0x00, 0x01, 0x00,
	0x04, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x80, 0x00, 0x00,
	0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
	0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x04, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
	0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
	0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
	0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00,
	0x00, 0x04, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x0f, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x9f, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x44, 0x9b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0xf2, 0x12, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4b, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x52, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00, 0x53, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x0a, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
	0x80, 0x01, 0x00, 0x00, 0x34, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd6, 0x83, 0xd2, 0x1f,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00 };

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Tests the libpff_write_file_header_write_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_header_write_data(
     void )
{
	uint8_t data[ 1024 ];

	libpff_write_file_header_t file_header;

	libcerror_error_t *error     = NULL;
	void *memset_result          = NULL;
	size_t data_offset           = 0;
	uint32_t calculated_checksum = 0;
	uint32_t stored_checksum     = 0;
	int counter_index            = 0;
	int result                   = 0;

	/* Initialize test
	 */
	memset_result = memory_set(
	                 &file_header,
	                 0,
	                 sizeof( libpff_write_file_header_t ) );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	file_header.next_page_identifier              = 0x254;
	file_header.unique_value                      = 0x45;
	file_header.file_size                         = 0x9f2400;
	file_header.last_allocation_table_offset      = 0x9b4400;
	file_header.free_data_size                    = 0x12f240;
	file_header.descriptors_index_root_identifier = 0x24b;
	file_header.descriptors_index_root_offset     = 0x905200;
	file_header.offsets_index_root_identifier     = 0x253;
	file_header.offsets_index_root_offset         = 0x900a00;
	file_header.encryption_type                   = LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE;
	file_header.next_block_identifier             = 0x1434;

	for( counter_index = 0;
	     counter_index < 32;
	     counter_index++ )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( pff_test_write_file_header_data1[ 44 + ( counter_index * 4 ) ] ),
		 file_header.node_identifier_counters[ counter_index ] );
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "file_header.node_identifier_counters[ 2 ]",
	 file_header.node_identifier_counters[ 2 ],
	 (uint32_t) 0x404 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "file_header.node_identifier_counters[ 4 ]",
	 file_header.node_identifier_counters[ 4 ],
	 (uint32_t) 0x10002 );

	memset_result = memory_set(
	                 data,
	                 0xa5,
	                 1024 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	/* Test regular cases
	 */
	result = libpff_write_file_header_write_data(
	          &file_header,
	          data,
	          1024,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Only 564 bytes are written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 564 ]",
	 data[ 564 ],
	 0xa5 );

	/* The sample differs in both checksums and in dwReserved1, dwReserved2
	 * and bidUnused, which are 0 in a newly created file
	 */
	for( data_offset = 0;
	     data_offset < 564;
	     data_offset++ )
	{
		if( ( ( data_offset >= 4 )
		  &&  ( data_offset < 8 ) )
		 || ( ( data_offset >= 524 )
		  &&  ( data_offset < 528 ) ) )
		{
			continue;
		}
		if( ( data_offset >= 16 )
		 && ( data_offset < 32 ) )
		{
			if( data[ data_offset ] != 0 )
			{
				break;
			}
		}
		else if( data[ data_offset ] != pff_test_write_file_header_data1[ data_offset ] )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_offset",
	 data_offset,
	 (size_t) 564 );

	/* The checksums that were written match the data that was written
	 */
	result = libpff_checksum_calculate_weak_crc32(
	          &calculated_checksum,
	          &( data[ 8 ] ),
	          471,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	byte_stream_copy_to_uint32_little_endian(
	 &( data[ 4 ] ),
	 stored_checksum );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "stored_checksum",
	 stored_checksum,
	 calculated_checksum );

	result = libpff_checksum_calculate_weak_crc32(
	          &calculated_checksum,
	          &( data[ 8 ] ),
	          516,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	byte_stream_copy_to_uint32_little_endian(
	 &( data[ 524 ] ),
	 stored_checksum );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "stored_checksum",
	 stored_checksum,
	 calculated_checksum );

	/* With the reserved values of the sample the checksums of the sample are reproduced
	 */
	memory_copy(
	 &( data[ 16 ] ),
	 &( pff_test_write_file_header_data1[ 16 ] ),
	 16 );

	result = libpff_checksum_calculate_weak_crc32(
	          &calculated_checksum,
	          &( data[ 8 ] ),
	          471,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "calculated_checksum",
	 calculated_checksum,
	 (uint32_t) 0x379aa90eUL );

	result = libpff_checksum_calculate_weak_crc32(
	          &calculated_checksum,
	          &( data[ 8 ] ),
	          516,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "calculated_checksum",
	 calculated_checksum,
	 (uint32_t) 0x1fd283d6UL );

	/* Test with the minimum data size
	 */
	result = libpff_write_file_header_write_data(
	          &file_header,
	          data,
	          564,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 564 ]",
	 data[ 564 ],
	 0xa5 );

	/* Test error cases
	 */
	result = libpff_write_file_header_write_data(
	          NULL,
	          data,
	          1024,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_file_header_write_data(
	          &file_header,
	          NULL,
	          1024,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_file_header_write_data(
	          &file_header,
	          data,
	          (size_t) SSIZE_MAX + 1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_file_header_write_data(
	          &file_header,
	          data,
	          563,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Unsupported encryption type
	 */
	file_header.encryption_type = 3;

	result = libpff_write_file_header_write_data(
	          &file_header,
	          data,
	          1024,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests that a file header written by the libpff_write_file_header_write_data function
 * is read by the libpff_file_header_read_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_header_write_data_read(
     void )
{
	uint8_t data[ 564 ];

	libpff_write_file_header_t write_file_header;

	uint8_t encryption_types[ 3 ]     = {
		LIBPFF_ENCRYPTION_TYPE_NONE,
		LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
		LIBPFF_ENCRYPTION_TYPE_HIGH };

	libcerror_error_t *error          = NULL;
	libpff_file_header_t *file_header = NULL;
	void *memset_result               = NULL;
	size_t data_offset                = 0;
	uint64_t value_64bit              = 0;
	uint32_t value_32bit              = 0;
	uint16_t value_16bit              = 0;
	int counter_index                 = 0;
	int encryption_type_index         = 0;
	int result                        = 0;

	for( encryption_type_index = 0;
	     encryption_type_index < 3;
	     encryption_type_index++ )
	{
		/* Initialize test
		 */
		memset_result = memory_set(
		                 &write_file_header,
		                 0,
		                 sizeof( libpff_write_file_header_t ) );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "memset_result",
		 memset_result );

		/* Use values that do not fit in 32-bit where the value is 64-bit of size
		 */
		write_file_header.next_page_identifier              = ( (uint64_t) 0x00000011UL << 32 ) | 0x22334455UL;
		write_file_header.unique_value                      = 0x89abcdefUL;
		write_file_header.file_size                         = ( (uint64_t) 0x0000000cUL << 32 ) | 0x8003e400UL;
		write_file_header.last_allocation_table_offset      = ( (uint64_t) 0x0000000cUL << 32 ) | 0x80000400UL;
		write_file_header.free_data_size                    = ( (uint64_t) 0x00000003UL << 32 ) | 0x00012340UL;
		write_file_header.descriptors_index_root_identifier = ( (uint64_t) 0x00000011UL << 32 ) | 0x22334453UL;
		write_file_header.descriptors_index_root_offset     = ( (uint64_t) 0x0000000cUL << 32 ) | 0x7ffff000UL;
		write_file_header.offsets_index_root_identifier     = ( (uint64_t) 0x00000011UL << 32 ) | 0x22334454UL;
		write_file_header.offsets_index_root_offset         = ( (uint64_t) 0x0000000cUL << 32 ) | 0x7ffff200UL;
		write_file_header.encryption_type                   = encryption_types[ encryption_type_index ];
		write_file_header.next_block_identifier             = ( (uint64_t) 0x00000077UL << 32 ) | 0x00000ff4UL;

		for( counter_index = 0;
		     counter_index < 32;
		     counter_index++ )
		{
			write_file_header.node_identifier_counters[ counter_index ] = (uint32_t) ( 0x07000000UL + ( (uint32_t) counter_index * 0x10203UL ) );
		}
		memset_result = memory_set(
		                 data,
		                 0xa5,
		                 564 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "memset_result",
		 memset_result );

		result = libpff_write_file_header_write_data(
		          &write_file_header,
		          data,
		          564,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Read the file header
		 */
		result = libpff_file_header_initialize(
		          &file_header,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "file_header",
		 file_header );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_header_read_data(
		          file_header,
		          data,
		          564,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "file_header->file_content_type",
		 file_header->file_content_type,
		 LIBPFF_FILE_CONTENT_TYPE_PST );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "file_header->file_type",
		 file_header->file_type,
		 LIBPFF_FILE_TYPE_64BIT );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_header->file_size",
		 (uint64_t) file_header->file_size,
		 write_file_header.file_size );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "file_header->encryption_type",
		 file_header->encryption_type,
		 encryption_types[ encryption_type_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_header->descriptors_index_root_node_offset",
		 (uint64_t) file_header->descriptors_index_root_node_offset,
		 write_file_header.descriptors_index_root_offset );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_header->descriptors_index_root_node_back_pointer",
		 file_header->descriptors_index_root_node_back_pointer,
		 write_file_header.descriptors_index_root_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_header->offsets_index_root_node_offset",
		 (uint64_t) file_header->offsets_index_root_node_offset,
		 write_file_header.offsets_index_root_offset );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_header->offsets_index_root_node_back_pointer",
		 file_header->offsets_index_root_node_back_pointer,
		 write_file_header.offsets_index_root_identifier );

		result = libpff_file_header_free(
		          &file_header,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Check the values the reader does not provide, also see [MS-PST] 2.2.2.6
		 * wVer, wVerClient, bPlatformCreate and bPlatformAccess
		 */
		byte_stream_copy_to_uint16_little_endian(
		 &( data[ 10 ] ),
		 value_16bit );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "value_16bit",
		 value_16bit,
		 23 );

		byte_stream_copy_to_uint16_little_endian(
		 &( data[ 12 ] ),
		 value_16bit );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "value_16bit",
		 value_16bit,
		 19 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data[ 14 ]",
		 data[ 14 ],
		 0x01 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data[ 15 ]",
		 data[ 15 ],
		 0x01 );

		/* bidNextP, dwUnique and rgnid
		 */
		byte_stream_copy_to_uint64_little_endian(
		 &( data[ 32 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 write_file_header.next_page_identifier );

		byte_stream_copy_to_uint32_little_endian(
		 &( data[ 40 ] ),
		 value_32bit );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "value_32bit",
		 value_32bit,
		 write_file_header.unique_value );

		for( counter_index = 0;
		     counter_index < 32;
		     counter_index++ )
		{
			byte_stream_copy_to_uint32_little_endian(
			 &( data[ 44 + ( counter_index * 4 ) ] ),
			 value_32bit );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "value_32bit",
			 value_32bit,
			 write_file_header.node_identifier_counters[ counter_index ] );
		}
		/* ibAMapLast, cbAMapFree, cbPMapFree and fAMapValid
		 */
		byte_stream_copy_to_uint64_little_endian(
		 &( data[ 192 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 write_file_header.last_allocation_table_offset );

		byte_stream_copy_to_uint64_little_endian(
		 &( data[ 200 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 write_file_header.free_data_size );

		byte_stream_copy_to_uint64_little_endian(
		 &( data[ 208 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 (uint64_t) 0 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data[ 248 ]",
		 data[ 248 ],
		 0x02 );

		/* bSentinel and bidNextB
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data[ 512 ]",
		 data[ 512 ],
		 0x80 );

		byte_stream_copy_to_uint64_little_endian(
		 &( data[ 516 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 write_file_header.next_block_identifier );

		/* dwReserved1, dwReserved2, bidUnused, qwUnused, dwReserved of the root,
		 * bReserved, wReserved and dwAlign, rgbReserved, rgbReserved2, bReserved
		 * and rgbReserved3 are 0, rgbFM and rgbFP are 0xff
		 */
		for( data_offset = 16;
		     data_offset < 564;
		     data_offset++ )
		{
			if( ( data_offset < 32 )
			 || ( ( data_offset >= 172 )
			  &&  ( data_offset < 184 ) )
			 || ( ( data_offset >= 249 )
			  &&  ( data_offset < 256 ) )
			 || ( ( data_offset >= 514 )
			  &&  ( data_offset < 516 ) )
			 || ( data_offset >= 528 ) )
			{
				if( data[ data_offset ] != 0 )
				{
					break;
				}
			}
			else if( ( data_offset >= 256 )
			      && ( data_offset < 512 ) )
			{
				if( data[ data_offset ] != 0xff )
				{
					break;
				}
			}
		}
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "data_offset",
		 data_offset,
		 (size_t) 564 );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_header != NULL )
	{
		libpff_file_header_free(
		 &file_header,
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
	 "libpff_write_file_header_write_data",
	 pff_test_write_file_header_write_data );

	PFF_TEST_RUN(
	 "libpff_write_file_header_write_data_read",
	 pff_test_write_file_header_write_data_read );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

