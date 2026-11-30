/*
 * Library write data tree functions test program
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

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libfcache.h"
#include "pff_test_libfdata.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_offsets_index.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_data_block.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_data_tree.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_trailer.h"
#include "../libpff/libpff_write_transaction.h"

/* The data array (XBLOCK) of [MS-PST] 3.6
 * Which is stored at offset 0x5a6600 and has the (block) identifier 0x162
 */
uint8_t pff_test_write_data_tree_array_data1[ 448 ] = {
	0x01, 0x01, 0x35, 0x00, 0x49, 0x9c, 0x06, 0x00, 0x5c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x64, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x68, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x6c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x74, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x78, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x7c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x84, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x88, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x8c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x90, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x94, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x98, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x9c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xa0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xa4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xa8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xac, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xb4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xbc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xc4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xcc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xd4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xdc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xe4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xec, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xf4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xfc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x04, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x0c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x14, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x1c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x24, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x28, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x2c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xb0, 0x01, 0x38, 0x67, 0x51, 0xcd, 0xee, 0x3f, 0x62, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/* The descriptor identifier used to read the data
 * Which has a type for which the data is not tested for a table signature
 */
#define PFF_TEST_WRITE_DATA_TREE_DESCRIPTOR_IDENTIFIER	0x0000041fUL

/* The size of the buffer used to write data in stream mode
 */
#define PFF_TEST_WRITE_DATA_TREE_BUFFER_SIZE		100000

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Updates a FNV-1a 64-bit hash with data
 * Returns the updated hash
 */
uint64_t pff_test_write_data_tree_hash_update(
          uint64_t hash,
          const uint8_t *data,
          size_t data_size )
{
	size_t data_offset = 0;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		hash ^= data[ data_offset ];
		hash *= 0x00000100000001b3ULL;
	}
	return( hash );
}

/* Fills a buffer with the test data found at a specific offset of the data (stream)
 */
void pff_test_write_data_tree_fill_data(
      uint8_t *data,
      size_t data_size,
      uint64_t stream_offset )
{
	size_t data_offset = 0;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		data[ data_offset ] = (uint8_t) ( ( stream_offset * 31 ) + ( stream_offset >> 7 ) + ( ( stream_offset >> 13 ) * 5 ) + 1 );

		stream_offset++;
	}
}

/* Determines the size of a specific test block
 * Most blocks have the maximum size
 */
uint16_t pff_test_write_data_tree_get_block_size(
          int block_index )
{
	if( ( block_index % 4 ) == 3 )
	{
		return( (uint16_t) ( 1 + ( ( block_index * 37 ) % 8176 ) ) );
	}
	return( 8176 );
}

/* Creates a file IO handle that stores the data that was written in memory,
 * an IO handle and a NDB
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_open(
     libbfio_handle_t **file_io_handle,
     libpff_io_handle_t **io_handle,
     libpff_write_ndb_t **ndb,
     uint8_t encryption_type )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = pff_test_write_sparse_io_initialize(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "*file_io_handle",
	 *file_io_handle );

	result = libbfio_handle_open(
	          *file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_io_handle_initialize(
	          io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "*io_handle",
	 *io_handle );

	( *io_handle )->file_type       = LIBPFF_FILE_TYPE_64BIT;
	( *io_handle )->encryption_type = encryption_type;

	result = libpff_write_ndb_initialize(
	          ndb,
	          *file_io_handle,
	          encryption_type,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "*ndb",
	 *ndb );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Frees the NDB, the offsets index, the IO handle and the file IO handle
 * Values that are NULL are ignored
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_close(
     libbfio_handle_t **file_io_handle,
     libpff_io_handle_t **io_handle,
     libpff_write_ndb_t **ndb,
     libpff_offsets_index_t **offsets_index )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	if( *offsets_index != NULL )
	{
		result = libpff_offsets_index_free(
		          offsets_index,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( *ndb != NULL )
	{
		result = libpff_write_ndb_free(
		          ndb,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( *io_handle != NULL )
	{
		result = libpff_io_handle_free(
		          io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( *file_io_handle != NULL )
	{
		result = libbfio_handle_close(
		          *file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_handle_free(
		          file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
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

/* Reads the data of a data identifier using the read functions of the library
 * The size of the elements (blocks) is compared with the expected sizes
 * if provided
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_read_data(
     libpff_io_handle_t *io_handle,
     libbfio_handle_t *file_io_handle,
     libpff_offsets_index_t *offsets_index,
     uint64_t data_identifier,
     const uint16_t *expected_element_sizes,
     int number_of_expected_element_sizes,
     int *number_of_elements,
     uint64_t *data_size,
     uint64_t *data_hash )
{
	libcerror_error_t *error                = NULL;
	libfcache_cache_t *descriptor_data_cache = NULL;
	libfdata_list_t *descriptor_data_list   = NULL;
	libpff_data_block_t *data_block         = NULL;
	libpff_table_t *table                   = NULL;
	size64_t list_size                      = 0;
	uint64_t safe_data_hash                 = 0xcbf29ce484222325ULL;
	uint64_t safe_data_size                 = 0;
	int element_index                       = 0;
	int result                              = 0;
	int safe_number_of_elements             = 0;

	result = libpff_table_initialize(
	          &table,
	          PFF_TEST_WRITE_DATA_TREE_DESCRIPTOR_IDENTIFIER,
	          data_identifier,
	          0,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_table_read_descriptor_data_list(
	          table,
	          io_handle,
	          file_io_handle,
	          offsets_index,
	          PFF_TEST_WRITE_DATA_TREE_DESCRIPTOR_IDENTIFIER,
	          data_identifier,
	          0,
	          0,
	          &descriptor_data_list,
	          &descriptor_data_cache,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "descriptor_data_list",
	 descriptor_data_list );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "descriptor_data_cache",
	 descriptor_data_cache );

	result = libfdata_list_get_number_of_elements(
	          descriptor_data_list,
	          &safe_number_of_elements,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libfdata_list_get_size(
	          descriptor_data_list,
	          &list_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( element_index = 0;
	     element_index < safe_number_of_elements;
	     element_index++ )
	{
		result = libfdata_list_get_element_value_by_index(
		          descriptor_data_list,
		          (intptr_t *) file_io_handle,
		          (libfdata_cache_t *) descriptor_data_cache,
		          element_index,
		          (intptr_t **) &data_block,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block",
		 data_block );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block->data",
		 data_block->data );

		if( expected_element_sizes != NULL )
		{
			PFF_TEST_ASSERT_LESS_THAN_INT(
			 "element_index",
			 element_index,
			 number_of_expected_element_sizes );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "data_block->uncompressed_data_size",
			 data_block->uncompressed_data_size,
			 (uint32_t) expected_element_sizes[ element_index ] );
		}
		safe_data_hash = pff_test_write_data_tree_hash_update(
		                  safe_data_hash,
		                  data_block->data,
		                  (size_t) data_block->uncompressed_data_size );

		safe_data_size += data_block->uncompressed_data_size;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "list_size",
	 (uint64_t) list_size,
	 (uint64_t) safe_data_size );

	result = libfcache_cache_free(
	          &descriptor_data_cache,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libfdata_list_free(
	          &descriptor_data_list,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_table_free(
	          &table,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	*number_of_elements = safe_number_of_elements;
	*data_size          = safe_data_size;
	*data_hash          = safe_data_hash;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( descriptor_data_cache != NULL )
	{
		libfcache_cache_free(
		 &descriptor_data_cache,
		 NULL );
	}
	if( descriptor_data_list != NULL )
	{
		libfdata_list_free(
		 &descriptor_data_list,
		 NULL );
	}
	if( table != NULL )
	{
		libpff_table_free(
		 &table,
		 NULL );
	}
	return( 0 );
}

/* Reads a block using the read functions of the library
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_read_block(
     libpff_write_ndb_t *ndb,
     libpff_io_handle_t *io_handle,
     libbfio_handle_t *file_io_handle,
     uint64_t identifier,
     libpff_data_block_t **data_block )
{
	libcerror_error_t *error  = NULL;
	off64_t file_offset       = 0;
	uint64_t entry_identifier = 0;
	uint16_t data_size        = 0;
	uint8_t flags             = 0;
	int result                = 0;

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          ( identifier >> 2 ) - 1,
	          &entry_identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "entry_identifier",
	 entry_identifier,
	 (uint64_t) identifier );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ),
	 0 );

	result = libpff_data_block_initialize(
	          data_block,
	          io_handle,
	          PFF_TEST_WRITE_DATA_TREE_DESCRIPTOR_IDENTIFIER,
	          identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_data_block_read_file_io_handle(
	          *data_block,
	          file_io_handle,
	          file_offset,
	          (size32_t) data_size,
	          LIBPFF_FILE_TYPE_64BIT,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "( *data_block )->uncompressed_data_size",
	 ( *data_block )->uncompressed_data_size,
	 (uint32_t) data_size );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *data_block != NULL )
	{
		libpff_data_block_free(
		 data_block,
		 NULL );
	}
	return( 0 );
}

/* Checks the data arrays of a data identifier that refers to
 * a data array of data arrays (XXBLOCK)
 * The data arrays are read from the file, the leaves are not read:
 * their size is retrieved from the block index
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_check_data_arrays(
     libpff_write_ndb_t *ndb,
     libpff_io_handle_t *io_handle,
     libbfio_handle_t *file_io_handle,
     uint64_t data_identifier,
     uint16_t expected_number_of_data_arrays,
     uint64_t expected_number_of_leaves,
     uint64_t expected_data_size )
{
	libcerror_error_t *error             = NULL;
	libpff_data_block_t *data_block      = NULL;
	libpff_data_block_t *root_data_block = NULL;
	uint64_t array_data_size             = 0;
	uint64_t data_size                   = 0;
	uint64_t identifier                  = 0;
	uint64_t number_of_leaves            = 0;
	uint32_t total_data_size             = 0;
	uint16_t array_index                 = 0;
	uint16_t leaf_data_size              = 0;
	uint16_t leaf_index                  = 0;
	uint16_t number_of_data_arrays       = 0;
	uint16_t number_of_entries           = 0;
	int result                           = 0;

	result = pff_test_write_data_tree_read_block(
	          ndb,
	          io_handle,
	          file_io_handle,
	          data_identifier,
	          &root_data_block );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "root_data_block->data[ 0 ]",
	 root_data_block->data[ 0 ],
	 0x01 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "root_data_block->data[ 1 ]",
	 root_data_block->data[ 1 ],
	 0x02 );

	byte_stream_copy_to_uint16_little_endian(
	 &( root_data_block->data[ 2 ] ),
	 number_of_data_arrays );

	byte_stream_copy_to_uint32_little_endian(
	 &( root_data_block->data[ 4 ] ),
	 total_data_size );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "number_of_data_arrays",
	 number_of_data_arrays,
	 expected_number_of_data_arrays );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "total_data_size",
	 (uint64_t) total_data_size,
	 (uint64_t) expected_data_size );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "root_data_block->uncompressed_data_size",
	 root_data_block->uncompressed_data_size,
	 (uint32_t) ( 8 + ( (uint32_t) number_of_data_arrays * 8 ) ) );

	for( array_index = 0;
	     array_index < number_of_data_arrays;
	     array_index++ )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( root_data_block->data[ 8 + ( (size_t) array_index * 8 ) ] ),
		 identifier );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifier",
		 ( identifier & 0x02 ),
		 (uint64_t) 0x02 );

		result = pff_test_write_data_tree_read_block(
		          ndb,
		          io_handle,
		          file_io_handle,
		          identifier,
		          &data_block );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data_block->data[ 0 ]",
		 data_block->data[ 0 ],
		 0x01 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data_block->data[ 1 ]",
		 data_block->data[ 1 ],
		 0x01 );

		byte_stream_copy_to_uint16_little_endian(
		 &( data_block->data[ 2 ] ),
		 number_of_entries );

		byte_stream_copy_to_uint32_little_endian(
		 &( data_block->data[ 4 ] ),
		 total_data_size );

		/* Only the last data array is not full
		 */
		if( array_index < ( number_of_data_arrays - 1 ) )
		{
			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "number_of_entries",
			 number_of_entries,
			 1021 );
		}
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "data_block->uncompressed_data_size",
		 data_block->uncompressed_data_size,
		 (uint32_t) ( 8 + ( (uint32_t) number_of_entries * 8 ) ) );

		array_data_size = 0;

		for( leaf_index = 0;
		     leaf_index < number_of_entries;
		     leaf_index++ )
		{
			byte_stream_copy_to_uint64_little_endian(
			 &( data_block->data[ 8 + ( (size_t) leaf_index * 8 ) ] ),
			 identifier );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "identifier",
			 ( identifier & 0x02 ),
			 (uint64_t) 0x00 );

			result = libpff_write_block_index_get_data_size_by_identifier(
			          ndb->block_index,
			          identifier,
			          &leaf_data_size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			array_data_size += leaf_data_size;
		}
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "total_data_size",
		 (uint64_t) total_data_size,
		 (uint64_t) array_data_size );

		number_of_leaves += number_of_entries;
		data_size        += array_data_size;

		result = libpff_data_block_free(
		          &data_block,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_leaves",
	 number_of_leaves,
	 (uint64_t) expected_number_of_leaves );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) expected_data_size );

	result = libpff_data_block_free(
	          &root_data_block,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( data_block != NULL )
	{
		libpff_data_block_free(
		 &data_block,
		 NULL );
	}
	if( root_data_block != NULL )
	{
		libpff_data_block_free(
		 &root_data_block,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_data_tree_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_initialize(
     void )
{
	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	int result                            = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests       = 1;
	int number_of_memset_fail_tests       = 1;
	int test_number                       = 0;
#endif

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_NONE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree",
	 data_tree );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_UNSET );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->leaf_data",
	 data_tree->leaf_data );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree",
	 data_tree );

	/* Test error cases
	 */
	result = libpff_write_data_tree_initialize(
	          NULL,
	          ndb,
	          NULL,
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

	data_tree = (libpff_write_data_tree_t *) 0x12345678UL;

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	data_tree = NULL;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          NULL,
	          NULL,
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

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree",
	 data_tree );

#if defined( HAVE_PFF_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libpff_write_data_tree_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_data_tree_initialize(
		          &data_tree,
		          ndb,
		          NULL,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( data_tree != NULL )
			{
				libpff_write_data_tree_free(
				 &data_tree,
				 NULL );
			}
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "data_tree",
			 data_tree );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libpff_write_data_tree_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_data_tree_initialize(
		          &data_tree,
		          ndb,
		          NULL,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( data_tree != NULL )
			{
				libpff_write_data_tree_free(
				 &data_tree,
				 NULL );
			}
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "data_tree",
			 data_tree );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	/* Clean up
	 */
	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_data_tree_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_data_tree_free(
	          NULL,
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

/* Tests the libpff_write_data_tree_write_array_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_array_data(
     void )
{
	uint8_t block_data[ 8192 ];
	uint64_t identifiers[ 1021 ];

	libcerror_error_t *error     = NULL;
	size_t array_data_size       = 0;
	size_t block_size            = 0;
	uint32_t total_data_size     = 0;
	uint16_t identifier_index    = 0;
	uint16_t number_of_entries   = 0;
	int result                   = 0;

	/* Test regular cases: the data array (XBLOCK) of [MS-PST] 3.6 is reproduced from its values
	 */
	byte_stream_copy_to_uint16_little_endian(
	 &( pff_test_write_data_tree_array_data1[ 2 ] ),
	 number_of_entries );

	byte_stream_copy_to_uint32_little_endian(
	 &( pff_test_write_data_tree_array_data1[ 4 ] ),
	 total_data_size );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "number_of_entries",
	 number_of_entries,
	 0x0035 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "total_data_size",
	 total_data_size,
	 (uint32_t) 0x00069c49UL );

	for( identifier_index = 0;
	     identifier_index < number_of_entries;
	     identifier_index++ )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( pff_test_write_data_tree_array_data1[ 8 + ( identifier_index * 8 ) ] ),
		 identifiers[ identifier_index ] );
	}
	memory_set(
	 block_data,
	 0xa5,
	 8192 );

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          1,
	          identifiers,
	          number_of_entries,
	          total_data_size,
	          &array_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "array_data_size",
	 array_data_size,
	 (size_t) 0x1b0 );

	result = memory_compare(
	          block_data,
	          pff_test_write_data_tree_array_data1,
	          0x1b0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Nothing is written after the data array
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 0x1b0 ]",
	 block_data[ 0x1b0 ],
	 0xa5 );

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          (uint16_t) array_data_size,
	          0x005a6600UL,
	          0x00000162UL,
	          &block_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "block_size",
	 block_size,
	 (size_t) 448 );

	result = memory_compare(
	          block_data,
	          pff_test_write_data_tree_array_data1,
	          448 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* A data array of data arrays (XXBLOCK) with the maximum number of entries
	 */
	for( identifier_index = 0;
	     identifier_index < 1021;
	     identifier_index++ )
	{
		identifiers[ identifier_index ] = 0x0000000100000002ULL + ( (uint64_t) identifier_index << 2 );
	}
	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          2,
	          identifiers,
	          1021,
	          0xffffffffUL,
	          &array_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "array_data_size",
	 array_data_size,
	 (size_t) 8176 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 0 ]",
	 block_data[ 0 ],
	 0x01 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 1 ]",
	 block_data[ 1 ],
	 0x02 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 2 ]",
	 block_data[ 2 ],
	 0xfd );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 3 ]",
	 block_data[ 3 ],
	 0x03 );

	byte_stream_copy_to_uint32_little_endian(
	 &( block_data[ 4 ] ),
	 total_data_size );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "total_data_size",
	 total_data_size,
	 (uint32_t) 0xffffffffUL );

	for( identifier_index = 0;
	     identifier_index < 1021;
	     identifier_index++ )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ 8 + ( identifier_index * 8 ) ] ),
		 identifiers[ 0 ] );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifiers[ 0 ]",
		 identifiers[ 0 ],
		 (uint64_t) ( 0x0000000100000002ULL + ( (uint64_t) identifier_index << 2 ) ) );
	}
	/* Test error cases
	 */
	result = libpff_write_data_tree_write_array_data(
	          NULL,
	          8176,
	          1,
	          identifiers,
	          2,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          (size_t) SSIZE_MAX + 1,
	          1,
	          identifiers,
	          2,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          0,
	          identifiers,
	          2,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          3,
	          identifiers,
	          2,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          1,
	          NULL,
	          2,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          1,
	          identifiers,
	          0,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8192,
	          1,
	          identifiers,
	          1022,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          8176,
	          1,
	          identifiers,
	          2,
	          16,
	          NULL,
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

	/* The data size is too small
	 */
	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          23,
	          1,
	          identifiers,
	          2,
	          16,
	          &array_data_size,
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

	result = libpff_write_data_tree_write_array_data(
	          block_data,
	          24,
	          1,
	          identifiers,
	          2,
	          16,
	          &array_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "array_data_size",
	 array_data_size,
	 (size_t) 24 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_data_tree_write_buffer function
 * with a specific encryption type and data size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_buffer_with_data_size(
     uint8_t encryption_type,
     uint64_t data_size )
{
	size_t write_sizes[ 7 ] = {
		1, 7, 8175, 8176, 8177, 20000, PFF_TEST_WRITE_DATA_TREE_BUFFER_SIZE };

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	uint8_t *buffer                       = NULL;
	size_t write_size                     = 0;
	ssize_t write_count                   = 0;
	uint64_t data_identifier              = 0;
	uint64_t expected_data_hash           = 0xcbf29ce484222325ULL;
	uint64_t expected_number_of_blocks    = 0;
	uint64_t expected_number_of_leaves    = 0;
	uint64_t read_data_hash               = 0;
	uint64_t read_data_size               = 0;
	uint64_t stream_offset                = 0;
	uint64_t written_data_size            = 0;
	int number_of_elements                = 0;
	int result                            = 0;
	int write_index                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          encryption_type );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	buffer = (uint8_t *) memory_allocate(
	                      sizeof( uint8_t ) * PFF_TEST_WRITE_DATA_TREE_BUFFER_SIZE );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "buffer",
	 buffer );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Write the data in parts of different sizes
	 */
	if( data_size == 0 )
	{
		write_count = libpff_write_data_tree_write_buffer(
		               data_tree,
		               buffer,
		               0,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	while( stream_offset < data_size )
	{
		write_size = write_sizes[ write_index % 7 ];

		if( (uint64_t) write_size > ( data_size - stream_offset ) )
		{
			write_size = (size_t) ( data_size - stream_offset );
		}
		pff_test_write_data_tree_fill_data(
		 buffer,
		 write_size,
		 stream_offset );

		expected_data_hash = pff_test_write_data_tree_hash_update(
		                      expected_data_hash,
		                      buffer,
		                      write_size );

		write_count = libpff_write_data_tree_write_buffer(
		               data_tree,
		               buffer,
		               write_size,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) write_size );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		stream_offset += write_size;

		write_index++;

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_tree->total_data_size",
		 data_tree->total_data_size,
		 (uint64_t) stream_offset );

		/* Only full blocks are written before finalize
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "ndb->block_index->number_of_entries",
		 ndb->block_index->number_of_entries,
		 (uint64_t) ( ( stream_offset / 8176 ) + ( ( ( stream_offset / 8176 ) + 1020 ) / 1021 ) - ( ( stream_offset >= 8176 ) ? 1 : 0 ) ) );
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_STREAM );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &written_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "written_data_size",
	 written_data_size,
	 (uint64_t) data_size );

	expected_number_of_leaves = ( data_size + 8175 ) / 8176;
	expected_number_of_blocks = expected_number_of_leaves;

	if( expected_number_of_leaves > 1 )
	{
		expected_number_of_blocks += ( expected_number_of_leaves + 1020 ) / 1021;
	}
	if( expected_number_of_leaves > 1021 )
	{
		expected_number_of_blocks += 1;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) expected_number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	if( data_size == 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) 0 );
	}
	else if( expected_number_of_leaves == 1 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) 4 );
	}
	else
	{
		/* The data array (XBLOCK or XXBLOCK) is the last block that was written
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) ( ( expected_number_of_blocks << 2 ) + 2 ) );
	}
	/* Read the data using the read functions
	 */
	if( data_size > 0 )
	{
		result = pff_test_write_offsets_index_create(
		          &offsets_index,
		          io_handle,
		          ndb,
		          file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = pff_test_write_data_tree_read_data(
		          io_handle,
		          file_io_handle,
		          offsets_index,
		          data_identifier,
		          NULL,
		          0,
		          &number_of_elements,
		          &read_data_size,
		          &read_data_hash );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_elements",
		 number_of_elements,
		 (int) expected_number_of_leaves );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "read_data_size",
		 read_data_size,
		 (uint64_t) data_size );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "read_data_hash",
		 read_data_hash,
		 (uint64_t) expected_data_hash );
	}
	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 buffer );

	buffer = NULL;

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( buffer != NULL )
	{
		memory_free(
		 buffer );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_data_tree_write_buffer function
 * with a specific encryption type
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_buffer_with_encryption_type(
     uint8_t encryption_type )
{
	uint64_t data_sizes[ 9 ] = {
		0, 1, 8176, 8177, 3 * 8176, 100000, 1021 * 8176, ( 1021 * 8176 ) + 1, ( 2042 * 8176 ) + 4000 };

	int data_size_index = 0;
	int result          = 0;

	for( data_size_index = 0;
	     data_size_index < 9;
	     data_size_index++ )
	{
		result = pff_test_write_data_tree_write_buffer_with_data_size(
		          encryption_type,
		          data_sizes[ data_size_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

	}
	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_data_tree_write_buffer function without encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_buffer_none(
     void )
{
	return( pff_test_write_data_tree_write_buffer_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE ) );
}

/* Tests the libpff_write_data_tree_write_buffer function with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_buffer_compressible(
     void )
{
	return( pff_test_write_data_tree_write_buffer_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE ) );
}

/* Tests the libpff_write_data_tree_append_block function
 * with a specific number of blocks
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_append_block_with_number_of_blocks(
     uint8_t encryption_type,
     int number_of_blocks )
{
	uint8_t data[ 8176 ];

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	uint16_t *block_sizes                 = NULL;
	uint64_t data_identifier              = 0;
	uint64_t expected_data_hash           = 0xcbf29ce484222325ULL;
	uint64_t expected_number_of_blocks    = 0;
	uint64_t read_data_hash               = 0;
	uint64_t read_data_size               = 0;
	uint64_t stream_offset                = 0;
	uint64_t written_data_size            = 0;
	int block_index                       = 0;
	int number_of_elements                = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          encryption_type );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	block_sizes = (uint16_t *) memory_allocate(
	                            sizeof( uint16_t ) * number_of_blocks );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "block_sizes",
	 block_sizes );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( block_index = 0;
	     block_index < number_of_blocks;
	     block_index++ )
	{
		block_sizes[ block_index ] = pff_test_write_data_tree_get_block_size(
		                              block_index );

		pff_test_write_data_tree_fill_data(
		 data,
		 (size_t) block_sizes[ block_index ],
		 stream_offset );

		expected_data_hash = pff_test_write_data_tree_hash_update(
		                      expected_data_hash,
		                      data,
		                      (size_t) block_sizes[ block_index ] );

		result = libpff_write_data_tree_append_block(
		          data_tree,
		          data,
		          block_sizes[ block_index ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		stream_offset += block_sizes[ block_index ];

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_tree->total_data_size",
		 data_tree->total_data_size,
		 (uint64_t) stream_offset );
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_BLOCK );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->leaf_data",
	 data_tree->leaf_data );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &written_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "written_data_size",
	 written_data_size,
	 (uint64_t) stream_offset );

	expected_number_of_blocks = (uint64_t) number_of_blocks;

	if( number_of_blocks > 1 )
	{
		expected_number_of_blocks += ( (uint64_t) number_of_blocks + 1020 ) / 1021;
	}
	if( number_of_blocks > 1021 )
	{
		expected_number_of_blocks += 1;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) expected_number_of_blocks );

	if( number_of_blocks == 1 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) 4 );
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) ( ( expected_number_of_blocks << 2 ) + 2 ) );
	}
	/* Read the data using the read functions
	 */
	result = pff_test_write_offsets_index_create(
	          &offsets_index,
	          io_handle,
	          ndb,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_read_data(
	          io_handle,
	          file_io_handle,
	          offsets_index,
	          data_identifier,
	          block_sizes,
	          number_of_blocks,
	          &number_of_elements,
	          &read_data_size,
	          &read_data_hash );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_elements",
	 number_of_elements,
	 number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "read_data_size",
	 read_data_size,
	 (uint64_t) stream_offset );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "read_data_hash",
	 read_data_hash,
	 (uint64_t) expected_data_hash );

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 block_sizes );

	block_sizes = NULL;

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( block_sizes != NULL )
	{
		memory_free(
		 block_sizes );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_data_tree_append_block function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_append_block(
     void )
{
	int numbers_of_blocks[ 7 ] = {
		1, 2, 5, 1021, 1022, 2042, 2500 };

	int number_of_blocks_index = 0;
	int result                 = 0;

	for( number_of_blocks_index = 0;
	     number_of_blocks_index < 7;
	     number_of_blocks_index++ )
	{
		result = pff_test_write_data_tree_append_block_with_number_of_blocks(
		          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
		          numbers_of_blocks[ number_of_blocks_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

	}
	result = pff_test_write_data_tree_append_block_with_number_of_blocks(
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          1500 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_data_tree_append_block_identifier function
 * with a specific number of blocks
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_append_block_identifier_with_number_of_blocks(
     uint8_t encryption_type,
     int number_of_blocks )
{
	uint8_t data[ 8176 ];

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	uint16_t *block_sizes                 = NULL;
	uint64_t *identifiers                 = NULL;
	uint64_t data_identifier              = 0;
	uint64_t expected_data_hash           = 0xcbf29ce484222325ULL;
	uint64_t identifier                   = 0;
	uint64_t number_of_other_blocks       = 0;
	uint64_t read_data_hash               = 0;
	uint64_t read_data_size               = 0;
	uint64_t stream_offset                = 0;
	uint64_t written_data_size            = 0;
	int block_index                       = 0;
	int number_of_elements                = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          encryption_type );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	block_sizes = (uint16_t *) memory_allocate(
	                            sizeof( uint16_t ) * number_of_blocks );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "block_sizes",
	 block_sizes );

	identifiers = (uint64_t *) memory_allocate(
	                            sizeof( uint64_t ) * number_of_blocks );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "identifiers",
	 identifiers );

	/* Write the blocks first, with blocks that are not part of the data in between
	 */
	for( block_index = 0;
	     block_index < number_of_blocks;
	     block_index++ )
	{
		block_sizes[ block_index ] = pff_test_write_data_tree_get_block_size(
		                              block_index + 2 );

		pff_test_write_data_tree_fill_data(
		 data,
		 (size_t) block_sizes[ block_index ],
		 stream_offset );

		expected_data_hash = pff_test_write_data_tree_hash_update(
		                      expected_data_hash,
		                      data,
		                      (size_t) block_sizes[ block_index ] );

		result = libpff_write_ndb_write_block(
		          ndb,
		          NULL,
		          data,
		          block_sizes[ block_index ],
		          0,
		          &( identifiers[ block_index ] ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		stream_offset += block_sizes[ block_index ];

		if( ( block_index % 3 ) == 1 )
		{
			memory_set(
			 data,
			 0x5a,
			 100 );

			result = libpff_write_ndb_write_block(
			          ndb,
			          NULL,
			          data,
			          100,
			          (uint8_t) ( block_index % 2 ),
			          &identifier,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			number_of_other_blocks++;
		}
	}
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( block_index = 0;
	     block_index < number_of_blocks;
	     block_index++ )
	{
		result = libpff_write_data_tree_append_block_identifier(
		          data_tree,
		          identifiers[ block_index ],
		          block_sizes[ block_index ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_LIST );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) stream_offset );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->leaf_data",
	 data_tree->leaf_data );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &written_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "written_data_size",
	 written_data_size,
	 (uint64_t) stream_offset );

	if( number_of_blocks == 1 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) ( identifiers[ 0 ] ) );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "ndb->block_index->number_of_entries",
		 ndb->block_index->number_of_entries,
		 (uint64_t) ( 1 + number_of_other_blocks ) );
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) ( ( ndb->block_index->number_of_entries << 2 ) + 2 ) );
	}
	/* Read the data using the read functions
	 */
	result = pff_test_write_offsets_index_create(
	          &offsets_index,
	          io_handle,
	          ndb,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_read_data(
	          io_handle,
	          file_io_handle,
	          offsets_index,
	          data_identifier,
	          block_sizes,
	          number_of_blocks,
	          &number_of_elements,
	          &read_data_size,
	          &read_data_hash );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_elements",
	 number_of_elements,
	 number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "read_data_size",
	 read_data_size,
	 (uint64_t) stream_offset );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "read_data_hash",
	 read_data_hash,
	 (uint64_t) expected_data_hash );

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 identifiers );

	identifiers = NULL;

	memory_free(
	 block_sizes );

	block_sizes = NULL;

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( identifiers != NULL )
	{
		memory_free(
		 identifiers );
	}
	if( block_sizes != NULL )
	{
		memory_free(
		 block_sizes );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_data_tree_append_block_identifier function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_append_block_identifier(
     void )
{
	int numbers_of_blocks[ 5 ] = {
		1, 3, 1021, 1022, 1500 };

	int number_of_blocks_index = 0;
	int result                 = 0;

	for( number_of_blocks_index = 0;
	     number_of_blocks_index < 5;
	     number_of_blocks_index++ )
	{
		result = pff_test_write_data_tree_append_block_identifier_with_number_of_blocks(
		          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
		          numbers_of_blocks[ number_of_blocks_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

	}
	result = pff_test_write_data_tree_append_block_identifier_with_number_of_blocks(
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          40 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the maximum data size of 4 GiB - 1
 * The data consists of 525314 references to the same block of 8176 bytes
 * and 1 reference to a block of 31 bytes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_maximum_data_size(
     void )
{
	uint8_t data[ 8176 ];

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	ssize_t write_count                   = 0;
	uint64_t data_identifier              = 0;
	uint64_t identifier1                  = 0;
	uint64_t identifier2                  = 0;
	uint64_t written_data_size            = 0;
	uint32_t block_index                  = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	pff_test_write_data_tree_fill_data(
	 data,
	 8176,
	 0 );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          8176,
	          0,
	          &identifier1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          31,
	          0,
	          &identifier2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test 4 GiB - 1 in list mode
	 */
	for( block_index = 0;
	     block_index < 525314;
	     block_index++ )
	{
		result = libpff_write_data_tree_append_block_identifier(
		          data_tree,
		          identifier1,
		          8176,
		          &error );

		if( result != 1 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffe0UL );

	/* Test 4 GiB, nothing is written or changed
	 */
	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier1,
	          8176,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffe0UL );

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier2,
	          31,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffffUL );

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier2,
	          31,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffffUL );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_branch_identifiers",
	 data_tree->number_of_branch_identifiers,
	 514 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_leaf_identifiers",
	 data_tree->number_of_leaf_identifiers,
	 521 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 2 + 514 );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &written_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "written_data_size",
	 written_data_size,
	 (uint64_t) 0xffffffffUL );

	/* 2 data blocks, 515 data arrays (XBLOCK) and 1 data array of data arrays (XXBLOCK)
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 518 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) ( ( 518 << 2 ) + 2 ) );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Read the data arrays using the read functions
	 */
	result = libpff_write_io_flush(
	          ndb->io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_check_data_arrays(
	          ndb,
	          io_handle,
	          file_io_handle,
	          data_identifier,
	          515,
	          525315,
	          0xffffffffUL );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test 4 GiB - 1 and 4 GiB in stream mode, for which the total data size
	 * is set to represent data that was written before
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               100,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 100 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data_tree->total_data_size = (uint64_t) 0xffffffffUL - 10;

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               11,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffffUL - 10 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_tree->leaf_data_size",
	 data_tree->leaf_data_size,
	 (size_t) 100 );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               8176,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               10,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 10 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffffUL );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_tree->leaf_data_size",
	 data_tree->leaf_data_size,
	 (size_t) 110 );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               1,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               0,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 518 );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test 4 GiB in block mode
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data_tree->total_data_size = (uint64_t) 0xffffffffUL - 8175;

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          8176,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 518 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_UNSET );

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          8175,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0xffffffffUL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 519 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the maximum number of blocks of 1021 x 1021
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_maximum_number_of_blocks(
     void )
{
	uint8_t data[ 16 ];

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	uint64_t data_identifier              = 0;
	uint64_t identifier                   = 0;
	uint64_t number_of_blocks             = 0;
	uint64_t written_data_size            = 0;
	uint32_t block_index                  = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_NONE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	memory_set(
	 data,
	 0x41,
	 16 );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          3,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test 1021 x 1021 blocks in list mode
	 */
	for( block_index = 0;
	     block_index < ( 1021 * 1021 );
	     block_index++ )
	{
		result = libpff_write_data_tree_append_block_identifier(
		          data_tree,
		          identifier,
		          3,
		          &error );

		if( result != 1 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_branch_identifiers",
	 data_tree->number_of_branch_identifiers,
	 1020 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_leaf_identifiers",
	 data_tree->number_of_leaf_identifiers,
	 1021 );

	number_of_blocks = ndb->block_index->number_of_entries;

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_blocks",
	 number_of_blocks,
	 (uint64_t) 1021 );

	/* Test 1 more block, nothing is written or changed
	 */
	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          3,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 3 * 1021 * 1021 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_branch_identifiers",
	 data_tree->number_of_branch_identifiers,
	 1020 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_leaf_identifiers",
	 data_tree->number_of_leaf_identifiers,
	 1021 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &written_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "written_data_size",
	 written_data_size,
	 (uint64_t) 3 * 1021 * 1021 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 1 + 1021 + 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Read the data arrays using the read functions
	 */
	result = libpff_write_io_flush(
	          ndb->io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_check_data_arrays(
	          ndb,
	          io_handle,
	          file_io_handle,
	          data_identifier,
	          1021,
	          1021 * 1021,
	          3 * 1021 * 1021 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test 1 more block in block mode, nothing is written
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	number_of_blocks = ndb->block_index->number_of_entries;

	data_tree->number_of_leaf_identifiers   = 1021;
	data_tree->number_of_branch_identifiers = 1020;

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          16,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the error cases of the data tree functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_error_cases(
     void )
{
	uint8_t data[ 8192 ];

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	libpff_write_transaction_t *transaction = NULL;
	ssize_t write_count                   = 0;
	uint64_t data_identifier              = 0;
	uint64_t data_size                    = 0;
	uint64_t identifier                   = 0;
	uint64_t internal_identifier          = 0;
	uint64_t number_of_blocks             = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	memory_set(
	 data,
	 0x42,
	 8192 );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          200,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          200,
	          1,
	          &internal_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	number_of_blocks = ndb->block_index->number_of_entries;

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test invalid arguments
	 */
	write_count = libpff_write_data_tree_write_buffer(
	               NULL,
	               data,
	               16,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               NULL,
	               16,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               (size_t) SSIZE_MAX + 1,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_append_block(
	          NULL,
	          data,
	          16,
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

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          NULL,
	          16,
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

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          0,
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

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          8177,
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

	result = libpff_write_data_tree_append_block_identifier(
	          NULL,
	          identifier,
	          200,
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

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          0,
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

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          8177,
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

	/* The data size does not match that of the block
	 */
	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          201,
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

	/* The block is not a data block
	 */
	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          internal_identifier,
	          200,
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

	/* The block does not exist
	 */
	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          0,
	          200,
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

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier + 8,
	          200,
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

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier + 1,
	          200,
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

	result = libpff_write_data_tree_finalize(
	          NULL,
	          &data_identifier,
	          &data_size,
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

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          NULL,
	          &data_size,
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

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          NULL,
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

	result = libpff_write_data_tree_check_append(
	          NULL,
	          LIBPFF_WRITE_DATA_TREE_MODE_STREAM,
	          1,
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

	result = libpff_write_data_tree_check_append(
	          data_tree,
	          LIBPFF_WRITE_DATA_TREE_MODE_UNSET,
	          1,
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

	result = libpff_write_data_tree_check_append(
	          data_tree,
	          4,
	          1,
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

	result = libpff_write_data_tree_flush_leaf_identifiers(
	          NULL,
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

	result = libpff_write_data_tree_flush_leaf_identifiers(
	          data_tree,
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

	result = libpff_write_data_tree_reserve_leaf(
	          NULL,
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

	result = libpff_write_data_tree_write_array(
	          NULL,
	          1,
	          &identifier,
	          1,
	          200,
	          &data_identifier,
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

	result = libpff_write_data_tree_write_array(
	          data_tree,
	          1,
	          &identifier,
	          1,
	          200,
	          NULL,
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

	/* Nothing was changed or written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_UNSET );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Test a data tree without data
	 */
	data_identifier = 1;
	data_size       = 1;

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	/* Test a data tree that was finalized
	 */
	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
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

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               16,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          16,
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

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          200,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test mixing of modes
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               16,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 16 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          16,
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

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          200,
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

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               16,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          200,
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

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          200,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               16,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_append_block(
	          data_tree,
	          data,
	          16,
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

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) ( number_of_blocks + 1 ) );

	/* Test a block that was deleted
	 */
	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_write_block(
	          ndb,
	          transaction,
	          data,
	          300,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_rollback(
	          ndb,
	          transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_append_block_identifier(
	          data_tree,
	          identifier,
	          300,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_UNSET );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_free(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the data tree functions with a transaction
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_transaction(
     void )
{
	uint8_t data[ 8192 ];

	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	libpff_write_transaction_t *transaction = NULL;
	ssize_t write_count                   = 0;
	uint64_t data_identifier              = 0;
	uint64_t data_size                    = 0;
	uint64_t first_entry_index            = 0;
	uint64_t identifier                   = 0;
	uint64_t number_of_entries            = 0;
	off64_t file_offset                   = 0;
	uint16_t block_data_size              = 0;
	uint8_t flags                         = 0;
	int block_index                       = 0;
	int number_of_ranges                  = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	memory_set(
	 data,
	 0x43,
	 8192 );

	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A block that is not part of the transaction
	 */
	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          200,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* 1022 blocks in block mode: 1022 data blocks, 2 data arrays (XBLOCK)
	 * and 1 data array of data arrays (XXBLOCK)
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( block_index = 0;
	     block_index < 1022;
	     block_index++ )
	{
		result = libpff_write_data_tree_append_block(
		          data_tree,
		          data,
		          64,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) 1022 * 64 );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Another block that is not part of the transaction
	 */
	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          200,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* 3 blocks in stream mode: 3 data blocks and 1 data array (XBLOCK)
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               8192,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 8192 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               data,
	               8192,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 8192 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) 16384 );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 1 + 1025 + 1 + 4 );

	result = libpff_write_transaction_get_number_of_ranges(
	          transaction,
	          &number_of_ranges,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_ranges",
	 number_of_ranges,
	 2 );

	result = libpff_write_transaction_get_range(
	          transaction,
	          0,
	          &first_entry_index,
	          &number_of_entries,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "first_entry_index",
	 first_entry_index,
	 (uint64_t) 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_entries",
	 number_of_entries,
	 (uint64_t) 1025 );

	result = libpff_write_transaction_get_range(
	          transaction,
	          1,
	          &first_entry_index,
	          &number_of_entries,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "first_entry_index",
	 first_entry_index,
	 (uint64_t) 1027 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_entries",
	 number_of_entries,
	 (uint64_t) 4 );

	/* The blocks of the data trees are deleted by a rollback,
	 * those at the end of the file are removed from the block index
	 */
	result = libpff_write_ndb_rollback(
	          ndb,
	          transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_deleted_entries",
	 ndb->block_index->number_of_deleted_entries,
	 (uint64_t) 1025 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 1 + 1025 + 1 );

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          0,
	          &identifier,
	          &file_offset,
	          &block_data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 0 );

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          1026,
	          &identifier,
	          &file_offset,
	          &block_data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 0 );

	/* Clean up
	 */
	result = libpff_write_transaction_free(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_data_tree_reserve_memory function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_reserve_memory(
     void )
{
	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_data_tree_reserve_memory(
	          NULL,
	          1,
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

	/* Test without leaves, no memory is needed
	 */
	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->leaf_identifiers",
	 data_tree->leaf_identifiers );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	/* Test with a single leaf, which is stored without a data array (XBLOCK)
	 */
	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->leaf_identifiers",
	 data_tree->leaf_identifiers );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	/* Test with 2 leaves, the data array (XBLOCK) is written when
	 * the data tree is finalized and its memory must be available by then
	 */
	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	memory_free(
	 data_tree->array_data );

	data_tree->array_data = NULL;

	/* Test with a leaf that is added to a data tree of 1 leaf
	 */
	data_tree->number_of_leaf_identifiers = 1;

	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	memory_free(
	 data_tree->array_data );

	data_tree->array_data = NULL;

	/* Test with a leaf that is added to a data tree of which
	 * a data array (XBLOCK) was written
	 */
	data_tree->number_of_leaf_identifiers   = 0;
	data_tree->number_of_branch_identifiers = 1;

	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	memory_free(
	 data_tree->array_data );

	data_tree->array_data = NULL;

	data_tree->number_of_branch_identifiers = 0;

	/* Test with the leaves that fit in a single data array (XBLOCK)
	 */
	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          1021,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	/* Test with leaves that require the data array (XBLOCK) to be written
	 */
	data_tree->number_of_leaf_identifiers = 1020;

	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	/* The data tree itself is not changed
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_leaf_identifiers",
	 data_tree->number_of_leaf_identifiers,
	 1020 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_tree->number_of_branch_identifiers",
	 data_tree->number_of_branch_identifiers,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_tree->total_data_size",
	 data_tree->total_data_size,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_tree->mode",
	 data_tree->mode,
	 LIBPFF_WRITE_DATA_TREE_MODE_UNSET );

	data_tree->number_of_leaf_identifiers = 0;

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test with the largest number of leaves
	 */
	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data_tree->number_of_leaf_identifiers = 1021;

	result = libpff_write_data_tree_reserve_memory(
	          data_tree,
	          (uint64_t) UINT64_MAX,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->leaf_identifiers",
	 data_tree->leaf_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->branch_identifiers",
	 data_tree->branch_identifiers );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_tree->array_data",
	 data_tree->array_data );

	data_tree->number_of_leaf_identifiers = 0;

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_data_tree_write_buffer function with an error
 * after data of the buffer was added to the data tree
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_buffer_partial_failure(
     void )
{
	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	uint8_t *buffer                       = NULL;
	ssize_t write_count                   = 0;
	uint64_t data_identifier              = 0;
	uint64_t data_size                    = 0;
	uint64_t number_of_blocks             = 0;
	int result                            = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	uint64_t prefix_data_size             = 0;
	size_t leaf_data_size                 = 0;
	uint16_t number_of_leaf_identifiers   = 0;
	int number_of_malloc_fail_tests       = 6;
	int number_of_prefix_blocks           = 0;
	int prefix_block_index                = 0;
	int test_case                         = 0;
	int test_number                       = 0;
#endif

	buffer = (uint8_t *) memory_allocate(
	                      sizeof( uint8_t ) * PFF_TEST_WRITE_DATA_TREE_BUFFER_SIZE );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "buffer",
	 buffer );

	pff_test_write_data_tree_fill_data(
	 buffer,
	 PFF_TEST_WRITE_DATA_TREE_BUFFER_SIZE,
	 0 );

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               buffer,
	               8177,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 8177 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	number_of_blocks = ndb->block_index->number_of_entries;

	/* Test with an inconsistency in the data tree that is detected after
	 * the first 8175 bytes of the buffer were added to the leaf data,
	 * the data tree contains data of a write that failed and therefore
	 * the NDB can no longer be used
	 */
	data_tree->number_of_leaf_identifiers = 1022;

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               buffer,
	               8176,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	data_tree->number_of_leaf_identifiers = 1;

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               buffer,
	               8176,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) number_of_blocks );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	libpff_write_ndb_free(
	 &ndb,
	 NULL );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_data_tree_write_buffer with malloc failing
	 * case 0: the buffer completes the first leaf, which requires
	 *         the leaf identifiers
	 * case 1: the buffer completes the leaf after those of a full data
	 *         array (XBLOCK), which requires the branch identifiers and
	 *         the data of the data array
	 * A write that fails either leaves the data tree as it was, so that
	 * the write can be repeated, or changes the state of the NDB into failed
	 */
	for( test_case = 0;
	     test_case < 2;
	     test_case++ )
	{
		number_of_prefix_blocks = ( test_case == 0 ) ? 0 : 1021;

		for( test_number = 0;
		     test_number < number_of_malloc_fail_tests;
		     test_number++ )
		{
			result = pff_test_write_data_tree_open(
			          &file_io_handle,
			          &io_handle,
			          &ndb,
			          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libpff_write_data_tree_initialize(
			          &data_tree,
			          ndb,
			          NULL,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			/* Write 1 byte first so that the data of the buffers that
			 * follow is copied into the leaf data
			 */
			write_count = libpff_write_data_tree_write_buffer(
			               data_tree,
			               buffer,
			               1,
			               &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "write_count",
			 write_count,
			 (ssize_t) 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			for( prefix_block_index = 0;
			     prefix_block_index < number_of_prefix_blocks;
			     prefix_block_index++ )
			{
				write_count = libpff_write_data_tree_write_buffer(
				               data_tree,
				               buffer,
				               8176,
				               &error );

				PFF_TEST_ASSERT_EQUAL_SSIZE(
				 "write_count",
				 write_count,
				 (ssize_t) 8176 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			prefix_data_size           = data_tree->total_data_size;
			leaf_data_size             = data_tree->leaf_data_size;
			number_of_leaf_identifiers = data_tree->number_of_leaf_identifiers;
			number_of_blocks           = ndb->block_index->number_of_entries;

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "prefix_data_size",
			 prefix_data_size,
			 (uint64_t) 1 + ( (uint64_t) number_of_prefix_blocks * 8176 ) );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "number_of_leaf_identifiers",
			 number_of_leaf_identifiers,
			 (uint16_t) number_of_prefix_blocks );

			pff_test_malloc_attempts_before_fail = test_number;

			write_count = libpff_write_data_tree_write_buffer(
			               data_tree,
			               buffer,
			               8176,
			               &error );

			pff_test_malloc_attempts_before_fail = -1;

			if( error != NULL )
			{
				libcerror_error_free(
				 &error );
			}
			if( write_count == -1 )
			{
				if( ndb->state != LIBPFF_WRITE_STATE_FAILED )
				{
					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "ndb->state",
					 ndb->state,
					 LIBPFF_WRITE_STATE_WRITING );

					PFF_TEST_ASSERT_EQUAL_UINT64(
					 "data_tree->total_data_size",
					 data_tree->total_data_size,
					 (uint64_t) prefix_data_size );

					PFF_TEST_ASSERT_EQUAL_SIZE(
					 "data_tree->leaf_data_size",
					 data_tree->leaf_data_size,
					 leaf_data_size );

					PFF_TEST_ASSERT_EQUAL_UINT16(
					 "data_tree->number_of_leaf_identifiers",
					 data_tree->number_of_leaf_identifiers,
					 number_of_leaf_identifiers );

					PFF_TEST_ASSERT_EQUAL_UINT64(
					 "ndb->block_index->number_of_entries",
					 ndb->block_index->number_of_entries,
					 (uint64_t) number_of_blocks );

					/* The write can be repeated
					 */
					write_count = libpff_write_data_tree_write_buffer(
					               data_tree,
					               buffer,
					               8176,
					               &error );

					PFF_TEST_ASSERT_EQUAL_SSIZE(
					 "write_count",
					 write_count,
					 (ssize_t) 8176 );

					PFF_TEST_ASSERT_IS_NULL(
					 "error",
					 error );
				}
			}
			else
			{
				PFF_TEST_ASSERT_EQUAL_SSIZE(
				 "write_count",
				 write_count,
				 (ssize_t) 8176 );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "ndb->state",
				 ndb->state,
				 LIBPFF_WRITE_STATE_WRITING );
			}
			result = libpff_write_data_tree_finalize(
			          data_tree,
			          &data_identifier,
			          &data_size,
			          &error );

			if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
			{
				/* The data of the write that failed cannot become part of a node
				 */
				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 -1 );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );
			}
			else
			{
				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT64(
				 "data_size",
				 data_size,
				 (uint64_t) prefix_data_size + 8176 );
			}
			result = libpff_write_data_tree_free(
			          &data_tree,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			libpff_write_ndb_free(
			 &ndb,
			 NULL );

			result = pff_test_write_data_tree_close(
			          &file_io_handle,
			          &io_handle,
			          &ndb,
			          &offsets_index );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	/* Clean up
	 */
	memory_free(
	 buffer );

	buffer = NULL;

	return( 1 );

on_error:
#if defined( HAVE_PFF_TEST_MEMORY )
	pff_test_malloc_attempts_before_fail = -1;
#endif
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( buffer != NULL )
	{
		memory_free(
		 buffer );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the data tree functions with a file IO handle that fails
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_data_tree_write_failure(
     void )
{
	libbfio_handle_t *file_io_handle      = NULL;
	libcerror_error_t *error              = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_offsets_index_t *offsets_index = NULL;
	libpff_write_data_tree_t *data_tree   = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	uint8_t *buffer                       = NULL;
	ssize_t write_count                   = 0;
	uint64_t data_identifier              = 0;
	uint64_t data_size                    = 0;
	int number_of_writes                  = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = pff_test_write_data_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	buffer = (uint8_t *) memory_allocate(
	                      sizeof( uint8_t ) * 4 * 1024 * 1024 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "buffer",
	 buffer );

	memory_set(
	 buffer,
	 0x44,
	 4 * 1024 * 1024 );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               buffer,
	               20000,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 20000 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The write of the file IO handle fails, the NDB can no longer be used
	 */
	result = pff_test_write_sparse_io_get_number_of_writes(
	          file_io_handle,
	          &number_of_writes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file_io_handle,
	          number_of_writes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               buffer,
	               4 * 1024 * 1024,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               buffer,
	               20000,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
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

	/* Clean up
	 */
	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 buffer );

	buffer = NULL;

	/* The buffered data cannot be written when the NDB is freed
	 */
	libpff_write_ndb_free(
	 &ndb,
	 NULL );

	result = pff_test_write_data_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( buffer != NULL )
	{
		memory_free(
		 buffer );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	pff_test_write_data_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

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
	 "libpff_write_data_tree_initialize",
	 pff_test_write_data_tree_initialize );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_free",
	 pff_test_write_data_tree_free );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_write_array_data",
	 pff_test_write_data_tree_write_array_data );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_write_buffer_none",
	 pff_test_write_data_tree_write_buffer_none );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_write_buffer_compressible",
	 pff_test_write_data_tree_write_buffer_compressible );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_append_block",
	 pff_test_write_data_tree_append_block );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_append_block_identifier",
	 pff_test_write_data_tree_append_block_identifier );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_maximum_data_size",
	 pff_test_write_data_tree_maximum_data_size );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_maximum_number_of_blocks",
	 pff_test_write_data_tree_maximum_number_of_blocks );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_error_cases",
	 pff_test_write_data_tree_error_cases );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_transaction",
	 pff_test_write_data_tree_transaction );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_reserve_memory",
	 pff_test_write_data_tree_reserve_memory );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_write_buffer_partial_failure",
	 pff_test_write_data_tree_write_buffer_partial_failure );

	PFF_TEST_RUN(
	 "libpff_write_data_tree_write_failure",
	 pff_test_write_data_tree_write_failure );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

