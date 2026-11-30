/*
 * Library write node database (NDB) layer functions test program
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
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_data_block.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_node_index.h"
#include "../libpff/libpff_write_transaction.h"

/* The number of blocks written by the write block test
 */
#define PFF_TEST_WRITE_NDB_NUMBER_OF_BLOCKS	200

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Creates and opens a file IO handle that stores the data that was written in memory
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_open_file_io_handle(
     libbfio_handle_t **file_io_handle )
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

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 *file_io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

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

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Closes and frees a file IO handle
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_close_file_io_handle(
     libbfio_handle_t **file_io_handle )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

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
	 "file_io_handle",
	 *file_io_handle );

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
	return( 0 );
}

/* Determines the data size of a specific test block
 * The first blocks have sizes around the boundaries of the 64 byte alignment,
 * the other blocks are large so that the blocks span multiple sections
 */
uint16_t pff_test_write_ndb_get_data_size(
          int block_index )
{
	uint16_t data_sizes[ 16 ] = {
		1, 2, 47, 48, 49, 63, 64, 100, 112, 113, 1000, 4096, 8111, 8112, 8113, 8175 };

	if( block_index < 16 )
	{
		return( data_sizes[ block_index ] );
	}
	if( ( block_index % 9 ) == 0 )
	{
		return( (uint16_t) ( 5000 + ( ( block_index * 13 ) % 3000 ) ) );
	}
	return( 8176 );
}

/* Fills a buffer with the data of a specific test block
 */
void pff_test_write_ndb_fill_data(
      uint8_t *data,
      size_t data_size,
      int block_index )
{
	size_t data_offset = 0;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		data[ data_offset ] = (uint8_t) ( ( data_offset * 7 ) + ( data_offset >> 8 ) + ( (size_t) block_index * 31 ) + 1 );
	}
}

/* Tests the libpff_write_ndb_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_initialize(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	int node_type                    = 0;
	int result                       = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests  = 7;
	int number_of_memset_fail_tests  = 6;
	int test_number                  = 0;
#endif

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The space of the file header and the density list was appended
	 * and the first section is empty
	 */
	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb->io",
	 ndb->io );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->io->size",
	 (int64_t) ndb->io->size,
	 (int64_t) 0x4400 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb->allocator",
	 ndb->allocator );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->allocator->cursor",
	 (int64_t) ndb->allocator->cursor,
	 (int64_t) 0x4400 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb->block_index",
	 ndb->block_index );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb->node_index",
	 ndb->node_index );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb->block_buffer",
	 ndb->block_buffer );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->encryption_type",
	 ndb->encryption_type,
	 LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->options",
	 ndb->options,
	 (uint32_t) LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->next_page_identifier",
	 ndb->next_page_identifier,
	 (uint64_t) 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->next_unique_value",
	 ndb->next_unique_value,
	 (uint32_t) 1 );

	/* The start values of the node identifier counters, also see [MS-PST] 2.2.2.6
	 */
	for( node_type = 0;
	     node_type < 32;
	     node_type++ )
	{
		if( node_type == 0x03 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "ndb->node_identifier_counters[ node_type ]",
			 ndb->node_identifier_counters[ node_type ],
			 (uint32_t) 0x00004000UL );
		}
		else if( node_type == 0x04 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "ndb->node_identifier_counters[ node_type ]",
			 ndb->node_identifier_counters[ node_type ],
			 (uint32_t) 0x00010000UL );
		}
		else if( node_type == 0x08 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "ndb->node_identifier_counters[ node_type ]",
			 ndb->node_identifier_counters[ node_type ],
			 (uint32_t) 0x00008000UL );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "ndb->node_identifier_counters[ node_type ]",
			 ndb->node_identifier_counters[ node_type ],
			 (uint32_t) 0x00000400UL );
		}
	}
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_ndb_initialize(
	          NULL,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY,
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

	ndb = (libpff_write_ndb_t *) 0x12345678UL;

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY,
	          &error );

	ndb = NULL;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          3,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_PFF_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libpff_write_ndb_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_ndb_initialize(
		          &ndb,
		          file_io_handle,
		          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
		          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( ndb != NULL )
			{
				libpff_write_ndb_free(
				 &ndb,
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
			 "ndb",
			 ndb );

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
		/* Test libpff_write_ndb_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_ndb_initialize(
		          &ndb,
		          file_io_handle,
		          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
		          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( ndb != NULL )
			{
				libpff_write_ndb_free(
				 &ndb,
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
			 "ndb",
			 ndb );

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
	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_ndb_free(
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

/* Tests the libpff_write_ndb_write_block function with a specific encryption type
 * The blocks that were written are read by the libpff_data_block functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_write_block_with_encryption_type(
     uint8_t encryption_type )
{
	uint8_t data[ 8192 ];
	uint8_t page_data[ 512 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_data_block_t *data_block  = NULL;
	libpff_io_handle_t *io_handle    = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	off64_t file_offset              = 0;
	off64_t previous_end_offset      = 0;
	size64_t file_size               = 0;
	size_t data_offset               = 0;
	ssize_t read_count               = 0;
	uint64_t expected_identifier     = 0;
	uint64_t identifier              = 0;
	uint64_t section_index           = 0;
	uint64_t section_offset          = 0;
	uint16_t data_size               = 0;
	uint16_t expected_data_size      = 0;
	uint8_t flags                    = 0;
	uint8_t is_internal              = 0;
	int block_index                  = 0;
	int number_of_encrypted_blocks   = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_io_handle_initialize(
	          &io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io_handle",
	 io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	io_handle->encryption_type = encryption_type;

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          encryption_type,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	for( block_index = 0;
	     block_index < PFF_TEST_WRITE_NDB_NUMBER_OF_BLOCKS;
	     block_index++ )
	{
		data_size   = pff_test_write_ndb_get_data_size(
		               block_index );
		is_internal = (uint8_t) ( ( ( block_index % 5 ) == 2 ) ? 1 : 0 );

		pff_test_write_ndb_fill_data(
		 data,
		 (size_t) data_size,
		 block_index );

		result = libpff_write_ndb_write_block(
		          ndb,
		          NULL,
		          data,
		          data_size,
		          is_internal,
		          &identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* The first block identifier is 4, bit 1 is set for an internal block
		 */
		expected_identifier = ( ( (uint64_t) block_index + 1 ) << 2 ) | ( (uint64_t) is_internal << 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifier",
		 identifier,
		 expected_identifier );

		/* The end of the file equals the cursor of the allocator
		 */
		PFF_TEST_ASSERT_EQUAL_INT64(
		 "ndb->io->size",
		 (int64_t) ndb->io->size,
		 (int64_t) ndb->allocator->cursor );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) PFF_TEST_WRITE_NDB_NUMBER_OF_BLOCKS );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Read the blocks from the file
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

	result = libbfio_handle_get_size(
	          file_io_handle,
	          &file_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "file_size",
	 (int64_t) file_size,
	 (int64_t) ndb->io->size );

	previous_end_offset = 0x4400;

	for( block_index = 0;
	     block_index < PFF_TEST_WRITE_NDB_NUMBER_OF_BLOCKS;
	     block_index++ )
	{
		expected_data_size = pff_test_write_ndb_get_data_size(
		                      block_index );
		is_internal        = (uint8_t) ( ( ( block_index % 5 ) == 2 ) ? 1 : 0 );

		pff_test_write_ndb_fill_data(
		 data,
		 (size_t) expected_data_size,
		 block_index );

		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          (uint64_t) block_index,
		          &identifier,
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

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "data_size",
		 data_size,
		 expected_data_size );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "flags",
		 flags,
		 is_internal );

		/* The block is aligned, does not overlap with the previous block or
		 * with the AMap (and PMap) at the start of its section and does not cross
		 * the boundary to the next section
		 */
		section_index  = ( (uint64_t) file_offset - 0x4400 ) / 0x3e000;
		section_offset = 0x4400 + ( section_index * 0x3e000 );

		if( ( ( file_offset % 64 ) != 0 )
		 || ( file_offset < previous_end_offset )
		 || ( (uint64_t) file_offset < ( section_offset + ( ( section_index == 0 ) ? 0x400 : 0x200 ) ) )
		 || ( ( (uint64_t) file_offset + ( ( ( (uint64_t) data_size + 16 + 63 ) / 64 ) * 64 ) ) > ( section_offset + 0x3e000 ) ) )
		{
			fprintf(
			 stdout,
			 "%s:%d block: %d at offset: 0x%08" PRIx64 " out of bounds\n",
			 __FILE__,
			 __LINE__,
			 block_index,
			 (uint64_t) file_offset );

			goto on_error;
		}
		previous_end_offset = file_offset + (off64_t) ( ( ( (uint64_t) data_size + 16 + 63 ) / 64 ) * 64 );

		result = libpff_data_block_initialize(
		          &data_block,
		          io_handle,
		          0,
		          identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block",
		 data_block );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_data_block_read_file_io_handle(
		          data_block,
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
		 "data_block->data_size",
		 data_block->data_size,
		 (uint32_t) expected_data_size );

		/* The reader must have validated the size, the checksum and
		 * the back pointer of the block without finding a mismatch
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data_block->flags",
		 data_block->flags,
		 LIBPFF_DATA_BLOCK_FLAG_VALIDATED );

		/* The data of an internal block is stored as-is, that of other blocks
		 * is encrypted unless the encryption type is none
		 */
		result = memory_compare(
		          data_block->data,
		          data,
		          (size_t) expected_data_size );

		if( ( is_internal != 0 )
		 || ( encryption_type == LIBPFF_ENCRYPTION_TYPE_NONE ) )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else if( result != 0 )
		{
			number_of_encrypted_blocks += 1;
		}
		result = libpff_data_block_decrypt_data(
		          data_block,
		          LIBPFF_READ_FLAG_IGNORE_FORCE_DECRYPTION,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = memory_compare(
		          data_block->data,
		          data,
		          (size_t) expected_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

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
	/* The blocks span multiple sections
	 */
	if( section_index < 3 )
	{
		fprintf(
		 stdout,
		 "%s:%d last block in section: %" PRIu64 "\n",
		 __FILE__,
		 __LINE__,
		 section_index );

		goto on_error;
	}
	if( encryption_type != LIBPFF_ENCRYPTION_TYPE_NONE )
	{
		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_encrypted_blocks",
		 number_of_encrypted_blocks,
		 PFF_TEST_WRITE_NDB_NUMBER_OF_BLOCKS - ( PFF_TEST_WRITE_NDB_NUMBER_OF_BLOCKS / 5 ) );
	}
	/* The space of the file header, the density list and
	 * the AMap of the sections consists of 0-byte values
	 */
	for( file_offset = 0;
	     file_offset < 0x4400;
	     file_offset += 512 )
	{
		read_count = libbfio_handle_read_buffer_at_offset(
		              file_io_handle,
		              page_data,
		              512,
		              file_offset,
		              &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 512 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		for( data_offset = 0;
		     data_offset < 512;
		     data_offset++ )
		{
			if( page_data[ data_offset ] != 0 )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "data_offset",
		 data_offset,
		 (size_t) 512 );
	}
	for( section_index = 0;
	     section_index < 3;
	     section_index++ )
	{
		read_count = libbfio_handle_read_buffer_at_offset(
		              file_io_handle,
		              page_data,
		              512,
		              (off64_t) ( 0x4400 + ( section_index * 0x3e000 ) ),
		              &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 512 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		for( data_offset = 0;
		     data_offset < 512;
		     data_offset++ )
		{
			if( page_data[ data_offset ] != 0 )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "data_offset",
		 data_offset,
		 (size_t) 512 );
	}
	/* Clean up
	 */
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_io_handle_free(
	          &io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io_handle",
	 io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( data_block != NULL )
	{
		libpff_data_block_free(
		 &data_block,
		 NULL );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( io_handle != NULL )
	{
		libpff_io_handle_free(
		 &io_handle,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_write_block function without encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_write_block_none(
     void )
{
	return( pff_test_write_ndb_write_block_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE ) );
}

/* Tests the libpff_write_ndb_write_block function with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_write_block_compressible(
     void )
{
	return( pff_test_write_ndb_write_block_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE ) );
}

/* Tests the libpff_write_ndb_write_block function with high encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_write_block_high(
     void )
{
	return( pff_test_write_ndb_write_block_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_HIGH ) );
}

/* Tests the libpff_write_ndb_write_block function at file offsets beyond 4 GiB
 * The blocks are written around the boundaries of the sections 19999 to 20001
 * and at the maximum file size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_write_block_large_offset(
     void )
{
	uint8_t data[ 8192 ];
	uint8_t trailer_data[ 16 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_data_block_t *data_block  = NULL;
	libpff_io_handle_t *io_handle    = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	off64_t file_offset              = 0;
	size64_t file_size               = 0;
	ssize_t read_count               = 0;
	uint64_t block_size              = 0;
	uint64_t expected_identifier     = 0;
	uint64_t expected_offset         = 0;
	uint64_t identifier              = 0;
	uint64_t section_index           = 0;
	uint64_t section_offset          = 0;
	uint64_t stored_identifier       = 0;
	uint32_t signature_value         = 0;
	uint16_t data_size               = 0;
	uint16_t expected_data_size      = 0;
	uint16_t stored_data_size        = 0;
	uint16_t stored_signature        = 0;
	uint8_t flags                    = 0;
	uint8_t is_internal              = 0;
	int block_index                  = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_io_handle_initialize(
	          &io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io_handle",
	 io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	io_handle->encryption_type = LIBPFF_ENCRYPTION_TYPE_HIGH;

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_HIGH,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Move the end of the file to 64 bytes before the end of section 19999,
	 * which is at an offset of approximately 4.7 GiB. The end of the file is
	 * moved as well so that the space in between does not have to be written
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

	expected_offset = (uint64_t) 0x4400 + ( (uint64_t) 20000 * 0x3e000 ) - 64;

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "expected_offset",
	 expected_offset,
	 (uint64_t) 0x12ebc43c0ULL );

	ndb->allocator->cursor = (off64_t) expected_offset;
	ndb->io->buffer_offset = (off64_t) expected_offset;
	ndb->io->size          = (off64_t) expected_offset;

	/* Test regular cases
	 */
	for( block_index = 0;
	     block_index < 64;
	     block_index++ )
	{
		data_size   = pff_test_write_ndb_get_data_size(
		               block_index );
		is_internal = (uint8_t) ( ( ( block_index % 5 ) == 2 ) ? 1 : 0 );
		block_size  = ( ( (uint64_t) data_size + 16 + 63 ) / 64 ) * 64;

		pff_test_write_ndb_fill_data(
		 data,
		 (size_t) data_size,
		 block_index );

		result = libpff_write_ndb_write_block(
		          ndb,
		          NULL,
		          data,
		          data_size,
		          is_internal,
		          &identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		expected_identifier = ( ( (uint64_t) block_index + 1 ) << 2 ) | ( (uint64_t) is_internal << 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifier",
		 identifier,
		 expected_identifier );

		/* Determine the offset of the block independent of the allocator:
		 * a block that does not fit in the remainder of the section is stored in
		 * the next section and a block is stored after the allocation tables at
		 * the start of its section. A section with an index that
		 * is a multiple of 8 starts with an AMap and a PMap, the sections 19999 and
		 * 20001 start with an AMap only
		 */
		section_index  = ( expected_offset - 0x4400 ) / 0x3e000;
		section_offset = 0x4400 + ( section_index * 0x3e000 );

		if( ( expected_offset + block_size ) > ( section_offset + 0x3e000 ) )
		{
			section_index  += 1;
			section_offset += 0x3e000;
		}
		if( expected_offset < ( section_offset + ( ( ( section_index % 8 ) == 0 ) ? 0x400 : 0x200 ) ) )
		{
			expected_offset = section_offset + ( ( ( section_index % 8 ) == 0 ) ? 0x400 : 0x200 );
		}
		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          (uint64_t) block_index,
		          &identifier,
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
		 "identifier",
		 identifier,
		 expected_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file_offset",
		 (uint64_t) file_offset,
		 expected_offset );

		expected_offset += block_size;

		/* The end of the file equals the cursor of the allocator
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "ndb->allocator->cursor",
		 (uint64_t) ndb->allocator->cursor,
		 expected_offset );

		PFF_TEST_ASSERT_EQUAL_INT64(
		 "ndb->io->size",
		 (int64_t) ndb->io->size,
		 (int64_t) ndb->allocator->cursor );
	}
	/* The first block was stored in the last 64 bytes of section 19999,
	 * the last block in section 20001
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "section_index",
	 section_index,
	 (uint64_t) 20001 );

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          0,
	          NULL,
	          &file_offset,
	          NULL,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_offset",
	 (uint64_t) file_offset,
	 (uint64_t) 0x12ebc43c0ULL );

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          1,
	          NULL,
	          &file_offset,
	          NULL,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_offset",
	 (uint64_t) file_offset,
	 (uint64_t) 0x12ebc4800ULL );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Read the blocks from the file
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

	result = libbfio_handle_get_size(
	          file_io_handle,
	          &file_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_size",
	 (uint64_t) file_size,
	 expected_offset );

	for( block_index = 0;
	     block_index < 64;
	     block_index++ )
	{
		expected_data_size = pff_test_write_ndb_get_data_size(
		                      block_index );
		block_size         = ( ( (uint64_t) expected_data_size + 16 + 63 ) / 64 ) * 64;

		pff_test_write_ndb_fill_data(
		 data,
		 (size_t) expected_data_size,
		 block_index );

		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          (uint64_t) block_index,
		          &identifier,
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

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "data_size",
		 data_size,
		 expected_data_size );

		/* The block trailer contains the data size, the signature and the identifier,
		 * the signature is calculated from the lower 32 bits of the file offset and
		 * the identifier [MS-PST] section 5.5
		 */
		read_count = libbfio_handle_read_buffer_at_offset(
		              file_io_handle,
		              trailer_data,
		              16,
		              file_offset + (off64_t) ( block_size - 16 ),
		              &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 16 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		byte_stream_copy_to_uint16_little_endian(
		 &( trailer_data[ 0 ] ),
		 stored_data_size );

		byte_stream_copy_to_uint16_little_endian(
		 &( trailer_data[ 2 ] ),
		 stored_signature );

		byte_stream_copy_to_uint64_little_endian(
		 &( trailer_data[ 8 ] ),
		 stored_identifier );

		signature_value = (uint32_t) ( ( (uint64_t) file_offset ^ identifier ) & 0xffffffffUL );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "stored_data_size",
		 stored_data_size,
		 expected_data_size );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "stored_signature",
		 stored_signature,
		 (uint16_t) ( ( signature_value >> 16 ) ^ ( signature_value & 0xffff ) ) );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "stored_identifier",
		 stored_identifier,
		 identifier );

		/* The reader validates the size, the checksum and the back pointer of the block
		 */
		result = libpff_data_block_initialize(
		          &data_block,
		          io_handle,
		          0,
		          identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block",
		 data_block );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_data_block_read_file_io_handle(
		          data_block,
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
		 "data_block->data_size",
		 data_block->data_size,
		 (uint32_t) expected_data_size );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data_block->flags",
		 data_block->flags,
		 LIBPFF_DATA_BLOCK_FLAG_VALIDATED );

		result = libpff_data_block_decrypt_data(
		          data_block,
		          LIBPFF_READ_FLAG_IGNORE_FORCE_DECRYPTION,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = memory_compare(
		          data_block->data,
		          data,
		          (size_t) expected_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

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
	/* Test error cases
	 * A block that would exceed the maximum file size of 2^48 bytes
	 * is neither written nor added to the block index
	 */
	expected_offset = ( (uint64_t) 1 << 48 ) - 64;

	ndb->allocator->cursor = (off64_t) expected_offset;
	ndb->io->buffer_offset = (off64_t) expected_offset;
	ndb->io->size          = (off64_t) expected_offset;

	identifier = 0;

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          100,
	          0,
	          &identifier,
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
	 "identifier",
	 identifier,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 64 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->allocator->cursor",
	 (uint64_t) ndb->allocator->cursor,
	 expected_offset );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->io->size",
	 (uint64_t) ndb->io->size,
	 expected_offset );

	/* Clean up
	 */
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "ndb",
	 ndb );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_io_handle_free(
	          &io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io_handle",
	 io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( data_block != NULL )
	{
		libpff_data_block_free(
		 &data_block,
		 NULL );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( io_handle != NULL )
	{
		libpff_io_handle_free(
		 &io_handle,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the error cases of the libpff_write_ndb_write_block function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_write_block_error_cases(
     void )
{
	uint8_t data[ 8192 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	uint64_t identifier              = 0;
	int block_index                  = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_ndb_fill_data(
	 data,
	 8192,
	 0 );

	/* Test error cases
	 */
	result = libpff_write_ndb_write_block(
	          NULL,
	          NULL,
	          data,
	          100,
	          0,
	          &identifier,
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

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          NULL,
	          100,
	          0,
	          &identifier,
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

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          0,
	          0,
	          &identifier,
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

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          8177,
	          0,
	          &identifier,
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

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          100,
	          2,
	          &identifier,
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

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          100,
	          0,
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

	/* An invalid argument does not change the state and nothing was written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->io->size",
	 (int64_t) ndb->io->size,
	 (int64_t) 0x4400 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->allocator->cursor",
	 (int64_t) ndb->allocator->cursor,
	 (int64_t) 0x4400 );

	/* A block cannot be written in another state than writing
	 */
	ndb->state = LIBPFF_WRITE_STATE_FINALIZED;

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          100,
	          0,
	          &identifier,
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
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FINALIZED );

	ndb->state = LIBPFF_WRITE_STATE_WRITING;

	/* Test with a file IO handle that fails to write
	 * The write fails when the append buffer of 1 MiB is full, which changes the state into failed
	 */
	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file_io_handle,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( block_index = 0;
	     block_index < 200;
	     block_index++ )
	{
		result = libpff_write_ndb_write_block(
		          ndb,
		          NULL,
		          data,
		          8176,
		          0,
		          &identifier,
		          &error );

		if( result != 1 )
		{
			break;
		}
		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* The append buffer of 1 MiB holds the 0x4400 bytes that precede the first section,
	 * the space of the AMap and PMap and at the end of the sections and, with that,
	 * less than 126 blocks of 8192 bytes
	 */
	if( ( block_index < 100 )
	 || ( block_index > 125 ) )
	{
		fprintf(
		 stdout,
		 "%s:%d block_index: %d out of bounds\n",
		 __FILE__,
		 __LINE__,
		 block_index );

		goto on_error;
	}

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	/* In the failed state every function that changes the NDB fails,
	 * also if the file IO handle no longer fails to write
	 */
	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file_io_handle,
	          -1,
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
	          100,
	          0,
	          &identifier,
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
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	/* Clean up
	 */
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_rollback function
 * The rollback of one of two interleaved writers must mark exactly its blocks as deleted
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_rollback(
     void )
{
	uint8_t data[ 8192 ];

	libbfio_handle_t *file_io_handle           = NULL;
	libcerror_error_t *error                   = NULL;
	libpff_write_ndb_t *ndb                    = NULL;
	libpff_write_transaction_t *transaction1   = NULL;
	libpff_write_transaction_t *transaction2   = NULL;
	libpff_write_transaction_t *writer         = NULL;
	uint64_t expected_deleted_size             = 0;
	uint64_t expected_number_of_deleted        = 0;
	uint64_t identifier                        = 0;
	uint16_t data_size                         = 0;
	uint8_t expected_flags                     = 0;
	uint8_t flags                              = 0;
	int block_index                            = 0;
	int result                                 = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_initialize(
	          &transaction1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_initialize(
	          &transaction2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Write 300 blocks: block n is written by the first writer if n modulo 7 is 0, 1 or 4,
	 * by the second writer if it is 2, 3 or 6 and without transaction if it is 5
	 */
	for( block_index = 0;
	     block_index < 300;
	     block_index++ )
	{
		switch( block_index % 7 )
		{
			case 0:
			case 1:
			case 4:
				writer = transaction1;
				break;

			case 2:
			case 3:
			case 6:
				writer = transaction2;
				break;

			default:
				writer = NULL;
				break;
		}
		data_size = pff_test_write_ndb_get_data_size(
		             block_index );

		pff_test_write_ndb_fill_data(
		 data,
		 (size_t) data_size,
		 block_index );

		result = libpff_write_ndb_write_block(
		          ndb,
		          writer,
		          data,
		          data_size,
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
	}
	/* The blocks 0 - 1, 4, 7 - 8, 11, ... 294 - 295, 298 of the first writer are 86 ranges,
	 * the blocks 2 - 3, 6, 9 - 10, 13, ... 296 - 297 of the second writer 85 ranges
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction1->number_of_ranges",
	 transaction1->number_of_ranges,
	 86 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction2->number_of_ranges",
	 transaction2->number_of_ranges,
	 85 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_deleted_entries",
	 ndb->block_index->number_of_deleted_entries,
	 (uint64_t) 0 );

	/* Test regular cases
	 */
	result = libpff_write_ndb_rollback(
	          ndb,
	          transaction1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction1->number_of_ranges",
	 transaction1->number_of_ranges,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction2->number_of_ranges",
	 transaction2->number_of_ranges,
	 85 );

	for( block_index = 0;
	     block_index < 300;
	     block_index++ )
	{
		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          (uint64_t) block_index,
		          NULL,
		          NULL,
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

		expected_flags = 0;

		if( ( block_index % 2 ) != 0 )
		{
			expected_flags |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL;
		}
		if( ( ( block_index % 7 ) == 0 )
		 || ( ( block_index % 7 ) == 1 )
		 || ( ( block_index % 7 ) == 4 ) )
		{
			expected_flags             |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED;
			expected_number_of_deleted += 1;
			expected_deleted_size      += ( ( (uint64_t) data_size + 16 + 63 ) / 64 ) * 64;
		}
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "flags",
		 flags,
		 expected_flags );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "expected_number_of_deleted",
	 expected_number_of_deleted,
	 (uint64_t) 129 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_deleted_entries",
	 ndb->block_index->number_of_deleted_entries,
	 expected_number_of_deleted );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->deleted_size",
	 ndb->block_index->deleted_size,
	 expected_deleted_size );

	/* The rollback of an empty transaction does not change the block index
	 */
	result = libpff_write_ndb_rollback(
	          ndb,
	          transaction1,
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
	 expected_number_of_deleted );

	/* The transaction can be used again after the rollback and the block identifiers continue
	 */
	result = libpff_write_ndb_write_block(
	          ndb,
	          transaction1,
	          data,
	          100,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) ( 301 << 2 ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction1->number_of_ranges",
	 transaction1->number_of_ranges,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_ndb_rollback(
	          NULL,
	          transaction2,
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

	result = libpff_write_ndb_rollback(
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

	/* A transaction that contains a block that does not exist is refused, without
	 * marking the blocks of its other ranges or changing the state
	 */
	result = libpff_write_transaction_add_block(
	          transaction2,
	          1000,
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
	          transaction2,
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
	 "ndb->block_index->number_of_deleted_entries",
	 ndb->block_index->number_of_deleted_entries,
	 expected_number_of_deleted );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction2->number_of_ranges",
	 transaction2->number_of_ranges,
	 86 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* A rollback is refused in the failed state
	 */
	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	result = libpff_write_ndb_rollback(
	          ndb,
	          transaction1,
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

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction1->number_of_ranges",
	 transaction1->number_of_ranges,
	 1 );

	ndb->state = LIBPFF_WRITE_STATE_WRITING;

	/* Clean up
	 */
	result = libpff_write_transaction_free(
	          &transaction2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_free(
	          &transaction1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( transaction2 != NULL )
	{
		libpff_write_transaction_free(
		 &transaction2,
		 NULL );
	}
	if( transaction1 != NULL )
	{
		libpff_write_transaction_free(
		 &transaction1,
		 NULL );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_add_node function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_add_node(
     void )
{
	uint8_t data[ 128 ];

	libpff_write_node_index_iterator_t iterator;

	libbfio_handle_t *file_io_handle        = NULL;
	libcerror_error_t *error                = NULL;
	libpff_write_ndb_t *ndb                 = NULL;
	libpff_write_transaction_t *transaction = NULL;
	uint64_t data_identifier                = 0;
	uint64_t identifier                     = 0;
	uint64_t number_of_entries              = 0;
	uint64_t sub_nodes_identifier           = 0;
	uint32_t node_identifier                = 0;
	uint32_t parent_identifier              = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_ndb_fill_data(
	 data,
	 128,
	 0 );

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

	/* Write the data block 4, the internal block 10 and the data block 12, which is rolled back
	 */
	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          100,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) 4 );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          24,
	          1,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) 10 );

	result = libpff_write_ndb_write_block(
	          ndb,
	          transaction,
	          data,
	          100,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) 12 );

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

	/* Test regular cases
	 * A node with data, a node with data and sub nodes, a node of which the data is
	 * a data array, a node without data and a message
	 */
	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000061UL,
	          0,
	          4,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00008022UL,
	          0x00000122UL,
	          4,
	          10,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000021UL,
	          0,
	          10,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000201UL,
	          0,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00200024UL,
	          0x00008022UL,
	          4,
	          10,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_get_number_of_entries(
	          ndb->node_index,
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
	 "number_of_entries",
	 number_of_entries,
	 (uint64_t) 5 );

	/* Test error cases
	 */
	result = libpff_write_ndb_add_node(
	          NULL,
	          0x00000122UL,
	          0,
	          4,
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

	/* Node identifier 0
	 */
	result = libpff_write_ndb_add_node(
	          ndb,
	          0,
	          0,
	          4,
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

	/* A data identifier of a block that was not written, of a block that was
	 * rolled back and with a mismatching internal flag
	 */
	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          16,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          12,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          6,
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

	/* A sub nodes identifier of a block that is not internal, of a block that
	 * was not written and with a mismatching internal flag
	 */
	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          4,
	          4,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          4,
	          18,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          4,
	          6,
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

	/* A message with an identifier that is not greater than the last one
	 */
	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00200024UL,
	          0x00008022UL,
	          4,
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

	/* The errors did not change the node index or the state
	 */
	result = libpff_write_node_index_get_number_of_entries(
	          ndb->node_index,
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
	 "number_of_entries",
	 number_of_entries,
	 (uint64_t) 5 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* A node is refused in the failed state
	 */
	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          4,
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

	ndb->state = LIBPFF_WRITE_STATE_WRITING;

	/* The nodes are retrieved from the node index in the order of their identifiers
	 */
	result = libpff_write_node_index_sort(
	          ndb->node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_iterator_initialize(
	          &iterator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_get_next_entry(
	          ndb->node_index,
	          &iterator,
	          &node_identifier,
	          &parent_identifier,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "node_identifier",
	 node_identifier,
	 (uint32_t) 0x00000021UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "parent_identifier",
	 parent_identifier,
	 (uint32_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) 10 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 0 );

	result = libpff_write_node_index_get_next_entry(
	          ndb->node_index,
	          &iterator,
	          &node_identifier,
	          &parent_identifier,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "node_identifier",
	 node_identifier,
	 (uint32_t) 0x00000061UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "parent_identifier",
	 parent_identifier,
	 (uint32_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) 4 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 0 );

	result = libpff_write_node_index_get_next_entry(
	          ndb->node_index,
	          &iterator,
	          &node_identifier,
	          &parent_identifier,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "node_identifier",
	 node_identifier,
	 (uint32_t) 0x00000201UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "parent_identifier",
	 parent_identifier,
	 (uint32_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 0 );

	result = libpff_write_node_index_get_next_entry(
	          ndb->node_index,
	          &iterator,
	          &node_identifier,
	          &parent_identifier,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "node_identifier",
	 node_identifier,
	 (uint32_t) 0x00008022UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "parent_identifier",
	 parent_identifier,
	 (uint32_t) 0x00000122UL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) 4 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 10 );

	result = libpff_write_node_index_get_next_entry(
	          ndb->node_index,
	          &iterator,
	          &node_identifier,
	          &parent_identifier,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "node_identifier",
	 node_identifier,
	 (uint32_t) 0x00200024UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "parent_identifier",
	 parent_identifier,
	 (uint32_t) 0x00008022UL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) 4 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) 10 );

	result = libpff_write_node_index_get_next_entry(
	          ndb->node_index,
	          &iterator,
	          &node_identifier,
	          &parent_identifier,
	          &data_identifier,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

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

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_allocate_node_identifier and
 * libpff_write_ndb_allocate_folder_identifier functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_allocate_identifiers(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	uint32_t identifier              = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 * The first identifiers are those of a file written by Outlook: 0x8022 for
	 * a folder and 0x200024 for a message, also see [MS-PST] 2.2.2.6
	 */
	result = libpff_write_ndb_allocate_folder_identifier(
	          ndb,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00008022UL );

	result = libpff_write_ndb_allocate_folder_identifier(
	          ndb,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00008042UL );

	/* The counters of the tables of a folder follow that of the folder
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x02 ]",
	 ndb->node_identifier_counters[ 0x02 ],
	 (uint32_t) 0x00000402UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x0d ]",
	 ndb->node_identifier_counters[ 0x0d ],
	 (uint32_t) 0x00000402UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x0e ]",
	 ndb->node_identifier_counters[ 0x0e ],
	 (uint32_t) 0x00000402UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x0f ]",
	 ndb->node_identifier_counters[ 0x0f ],
	 (uint32_t) 0x00000402UL );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00200024UL );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00200044UL );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00100028UL );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_ATTACHMENT,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00008025UL );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x0000803fUL );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_SEARCH_FOLDER,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00080023UL );

	/* The counters of the other types were not changed
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x01 ]",
	 ndb->node_identifier_counters[ 0x01 ],
	 (uint32_t) 0x00000400UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x02 ]",
	 ndb->node_identifier_counters[ 0x02 ],
	 (uint32_t) 0x00000402UL );

	/* A folder identifier uses the largest of the 4 counters if they differ
	 */
	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_SUB_MESSAGES,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x0000806eUL );

	result = libpff_write_ndb_allocate_folder_identifier(
	          ndb,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00008082UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x02 ]",
	 ndb->node_identifier_counters[ 0x02 ],
	 (uint32_t) 0x00000404UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x0d ]",
	 ndb->node_identifier_counters[ 0x0d ],
	 (uint32_t) 0x00000404UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x0e ]",
	 ndb->node_identifier_counters[ 0x0e ],
	 (uint32_t) 0x00000404UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x0f ]",
	 ndb->node_identifier_counters[ 0x0f ],
	 (uint32_t) 0x00000404UL );

	/* The largest index of a node identifier is 0x07ffffff
	 */
	ndb->node_identifier_counters[ 0x04 ] = 0x07fffffeUL;

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0xffffffe4UL );

	/* Test error cases
	 */
	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
	          &identifier,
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

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x04 ]",
	 ndb->node_identifier_counters[ 0x04 ],
	 (uint32_t) 0x07ffffffUL );

	ndb->node_identifier_counters[ 0x0f ] = 0x07ffffffUL;

	result = libpff_write_ndb_allocate_folder_identifier(
	          ndb,
	          &identifier,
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

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x02 ]",
	 ndb->node_identifier_counters[ 0x02 ],
	 (uint32_t) 0x00000404UL );

	ndb->node_identifier_counters[ 0x0f ] = 0x00000404UL;

	result = libpff_write_ndb_allocate_node_identifier(
	          NULL,
	          LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER,
	          &identifier,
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

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          0x20,
	          &identifier,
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

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER,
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

	result = libpff_write_ndb_allocate_folder_identifier(
	          NULL,
	          &identifier,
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

	result = libpff_write_ndb_allocate_folder_identifier(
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

	/* The limit and argument errors did not change the state
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* An identifier is refused in the failed state
	 */
	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER,
	          &identifier,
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

	result = libpff_write_ndb_allocate_folder_identifier(
	          ndb,
	          &identifier,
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

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->node_identifier_counters[ 0x02 ]",
	 ndb->node_identifier_counters[ 0x02 ],
	 (uint32_t) 0x00000404UL );

	ndb->state = LIBPFF_WRITE_STATE_WRITING;

	/* Clean up
	 */
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_get_unique_value function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_get_unique_value(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	uint32_t unique_value            = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "unique_value",
	 unique_value,
	 (uint32_t) 1 );

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "unique_value",
	 unique_value,
	 (uint32_t) 2 );

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "unique_value",
	 unique_value,
	 (uint32_t) 3 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->next_unique_value",
	 ndb->next_unique_value,
	 (uint32_t) 4 );

	/* Test error cases
	 */
	result = libpff_write_ndb_get_unique_value(
	          NULL,
	          &unique_value,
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

	result = libpff_write_ndb_get_unique_value(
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

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->next_unique_value",
	 ndb->next_unique_value,
	 (uint32_t) 4 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* The next unique value is stored in the file header, hence the last
	 * unique value is 0xfffffffe, after which the state is failed
	 */
	ndb->next_unique_value = 0xfffffffeUL;

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "unique_value",
	 unique_value,
	 (uint32_t) 0xfffffffeUL );

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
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

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "ndb->next_unique_value",
	 ndb->next_unique_value,
	 (uint32_t) 0xffffffffUL );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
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
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_get_memory_usage function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_get_memory_usage(
     void )
{
	uint8_t data[ 128 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	size64_t initial_memory_usage    = 0;
	size64_t memory_usage            = 0;
	uint64_t identifier              = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_ndb_open_file_io_handle(
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_ndb_fill_data(
	 data,
	 128,
	 0 );

	/* Test regular cases
	 * The memory usage without blocks and nodes is that of the append buffer of 1 MiB,
	 * the block buffer of 8192 bytes and the structures
	 */
	result = libpff_write_ndb_get_memory_usage(
	          ndb,
	          &initial_memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( ( initial_memory_usage < ( 1048576 + 8192 ) )
	 || ( initial_memory_usage > ( 1048576 + 8192 + 1024 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d initial_memory_usage: %" PRIu64 " out of bounds\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) initial_memory_usage );

		goto on_error;
	}
	/* The first block adds a block index chunk of 1 MiB,
	 * the first message a node index chunk of 52428 entries of 20 bytes
	 */
	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          data,
	          100,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00200024UL,
	          0x00008022UL,
	          identifier,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_ndb_get_memory_usage(
	          ndb,
	          &memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) initial_memory_usage + 1048576 + sizeof( uint64_t * ) + 1048560 + sizeof( uint8_t * ) );

	/* Test error cases
	 */
	result = libpff_write_ndb_get_memory_usage(
	          NULL,
	          &memory_usage,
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

	result = libpff_write_ndb_get_memory_usage(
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

	/* Clean up
	 */
	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_ndb_close_file_io_handle(
	          &file_io_handle );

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
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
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
	 "libpff_write_ndb_initialize",
	 pff_test_write_ndb_initialize );

	PFF_TEST_RUN(
	 "libpff_write_ndb_free",
	 pff_test_write_ndb_free );

	PFF_TEST_RUN(
	 "libpff_write_ndb_write_block_none",
	 pff_test_write_ndb_write_block_none );

	PFF_TEST_RUN(
	 "libpff_write_ndb_write_block_compressible",
	 pff_test_write_ndb_write_block_compressible );

	PFF_TEST_RUN(
	 "libpff_write_ndb_write_block_high",
	 pff_test_write_ndb_write_block_high );

	PFF_TEST_RUN(
	 "libpff_write_ndb_write_block_large_offset",
	 pff_test_write_ndb_write_block_large_offset );

	PFF_TEST_RUN(
	 "libpff_write_ndb_write_block_error_cases",
	 pff_test_write_ndb_write_block_error_cases );

	PFF_TEST_RUN(
	 "libpff_write_ndb_rollback",
	 pff_test_write_ndb_rollback );

	PFF_TEST_RUN(
	 "libpff_write_ndb_add_node",
	 pff_test_write_ndb_add_node );

	PFF_TEST_RUN(
	 "libpff_write_ndb_allocate_identifiers",
	 pff_test_write_ndb_allocate_identifiers );

	PFF_TEST_RUN(
	 "libpff_write_ndb_get_unique_value",
	 pff_test_write_ndb_get_unique_value );

	PFF_TEST_RUN(
	 "libpff_write_ndb_get_memory_usage",
	 pff_test_write_ndb_get_memory_usage );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

