/*
 * Library write block index functions test program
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

#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_definitions.h"

/* The number of entries of the round trip test
 */
#define PFF_TEST_WRITE_BLOCK_INDEX_NUMBER_OF_ENTRIES	300000

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Determines the data size of a specific test entry
 * The values include the minimum of 1 and the maximum of 8176
 */
uint16_t pff_test_write_block_index_get_data_size(
          uint64_t entry_index )
{
	if( ( entry_index % 1000 ) == 999 )
	{
		return( 8176 );
	}
	return( (uint16_t) ( ( ( entry_index * 2654435761UL ) % 8176 ) + 1 ) );
}

/* Determines if a specific test entry is internal
 */
uint8_t pff_test_write_block_index_get_is_internal(
         uint64_t entry_index )
{
	return( (uint8_t) ( ( ( entry_index % 7 ) == 3 ) ? 1 : 0 ) );
}

/* Tests the libpff_write_block_index_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libpff_write_block_index_t *block_index = NULL;
	int result                      = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "block_index",
	 block_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_free(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "block_index",
	 block_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_block_index_initialize(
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

	block_index = (libpff_write_block_index_t *) 0x12345678UL;

	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	block_index = NULL;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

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
		/* Test libpff_write_block_index_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_block_index_initialize(
		          &block_index,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( block_index != NULL )
			{
				libpff_write_block_index_free(
				 &block_index,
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
			 "block_index",
			 block_index );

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
		/* Test libpff_write_block_index_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_block_index_initialize(
		          &block_index,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( block_index != NULL )
			{
				libpff_write_block_index_free(
				 &block_index,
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
			 "block_index",
			 block_index );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( block_index != NULL )
	{
		libpff_write_block_index_free(
		 &block_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_block_index_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_block_index_free(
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

/* Tests the libpff_write_block_index_append function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_append(
     void )
{
	libcerror_error_t *error                = NULL;
	libpff_write_block_index_t *block_index = NULL;
	off64_t file_offset                     = 0;
	uint64_t identifier                     = 0;
	uint16_t data_size                      = 0;
	uint8_t flags                           = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "block_index",
	 block_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 * The first block identifier is 4
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x4800,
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

	/* An internal block that directly follows the first block of 100 + 16 bytes
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x4880,
	          8176,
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

	/* The largest file offset
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          (off64_t) ( ( (uint64_t) 1 << 48 ) - 64 ),
	          1,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_entries",
	 block_index->number_of_entries,
	 (uint64_t) 3 );

	result = libpff_write_block_index_get_entry(
	          block_index,
	          2,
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
	 (uint64_t) 12 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_offset",
	 (uint64_t) file_offset,
	 ( (uint64_t) 1 << 48 ) - 64 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 0 );

	/* Test error cases
	 */
	result = libpff_write_block_index_append(
	          NULL,
	          0x8000,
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

	/* Free and recreate the block index, since nothing can follow the largest file offset
	 */
	result = libpff_write_block_index_free(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_append(
	          block_index,
	          0x4800,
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

	/* File offset less than zero
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          -64,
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

	/* File offset not a multiple of 64
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x8020,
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

	/* File offset of 2^48
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          (off64_t) ( (uint64_t) 1 << 48 ),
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

	/* File offset that overlaps with the previous block
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x4840,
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

	/* Data size out of bounds
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x8000,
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

	result = libpff_write_block_index_append(
	          block_index,
	          0x8000,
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

	result = libpff_write_block_index_append(
	          block_index,
	          0x8000,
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

	result = libpff_write_block_index_append(
	          block_index,
	          0x8000,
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

	/* The errors did not change the block index
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_entries",
	 block_index->number_of_entries,
	 (uint64_t) 1 );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_block_index_append with malloc failing
	 * The first entry of a chunk requires memory to be allocated
	 */
	block_index->chunks[ 0 ][ LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES - 1 ] = block_index->chunks[ 0 ][ 0 ];

	block_index->number_of_entries = LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES;

	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_block_index_append(
	          block_index,
	          0x8000,
	          100,
	          0,
	          &identifier,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;
	}
	else
	{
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
		 "block_index->number_of_chunks",
		 block_index->number_of_chunks,
		 1 );
	}
	block_index->number_of_entries = 1;

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libpff_write_block_index_free(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "block_index",
	 block_index );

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
	if( block_index != NULL )
	{
		libpff_write_block_index_free(
		 &block_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the round trip of 300000 entries through the libpff_write_block_index_append,
 * libpff_write_block_index_get_entry and libpff_write_block_index_get_data_size_by_identifier
 * functions and the libpff_write_block_index_mark_deleted function on ranges of these entries
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_round_trip(
     void )
{
	/* The ranges to mark as deleted: first entry index and number of entries
	 * The ranges include the first and last entry, a range that spans
	 * the boundary of the first and second chunk, a range of a single entry,
	 * an empty range and a range that overlaps with a previous one
	 */
	uint64_t deleted_ranges[ 14 ] = {
		0, 1,
		1000, 250,
		131000, 200,
		200000, 1,
		250000, 0,
		1100, 300,
		PFF_TEST_WRITE_BLOCK_INDEX_NUMBER_OF_ENTRIES - 10, 10 };

	libcerror_error_t *error                = NULL;
	libpff_write_block_index_t *block_index = NULL;
	off64_t expected_file_offset            = 0;
	off64_t file_offset                     = 0;
	size64_t memory_usage                   = 0;
	uint64_t entry_index                    = 0;
	uint64_t expected_deleted_size          = 0;
	uint64_t expected_identifier            = 0;
	uint64_t expected_number_of_deleted     = 0;
	uint64_t identifier                     = 0;
	uint16_t data_size                      = 0;
	uint16_t expected_data_size             = 0;
	uint8_t expected_flags                  = 0;
	uint8_t flags                           = 0;
	uint8_t is_deleted                      = 0;
	int range_index                         = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "block_index",
	 block_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Append the entries
	 * Every 5th block is preceded by a gap
	 */
	expected_file_offset = 0x4800;

	for( entry_index = 0;
	     entry_index < PFF_TEST_WRITE_BLOCK_INDEX_NUMBER_OF_ENTRIES;
	     entry_index++ )
	{
		data_size = pff_test_write_block_index_get_data_size(
		             entry_index );

		if( ( entry_index % 5 ) == 4 )
		{
			expected_file_offset += 64 * (off64_t) ( ( entry_index % 11 ) + 1 );
		}
		result = libpff_write_block_index_append(
		          block_index,
		          expected_file_offset,
		          data_size,
		          pff_test_write_block_index_get_is_internal(
		           entry_index ),
		          &identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		expected_identifier = ( ( entry_index + 1 ) << 2 )
		                    | ( (uint64_t) pff_test_write_block_index_get_is_internal(
		                                    entry_index ) << 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifier",
		 identifier,
		 expected_identifier );

		expected_file_offset += (off64_t) ( ( ( (uint64_t) data_size + 16 + 63 ) / 64 ) * 64 );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_entries",
	 block_index->number_of_entries,
	 (uint64_t) PFF_TEST_WRITE_BLOCK_INDEX_NUMBER_OF_ENTRIES );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "block_index->number_of_chunks",
	 block_index->number_of_chunks,
	 3 );

	result = libpff_write_block_index_get_memory_usage(
	          block_index,
	          &memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The memory usage is 8 bytes per entry, rounded up to chunks of 1 MiB
	 */
	if( ( memory_usage < ( 3 * 1048576 ) )
	 || ( memory_usage > ( ( 3 * 1048576 ) + 1024 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d memory_usage: %" PRIu64 " out of bounds\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) memory_usage );

		goto on_error;
	}
	/* Mark the ranges as deleted
	 */
	for( range_index = 0;
	     range_index < 7;
	     range_index++ )
	{
		result = libpff_write_block_index_mark_deleted(
		          block_index,
		          deleted_ranges[ 2 * range_index ],
		          deleted_ranges[ ( 2 * range_index ) + 1 ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Marking a range a second time does not change the block index
	 */
	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          1000,
	          250,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Retrieve the entries
	 */
	expected_file_offset = 0x4800;

	for( entry_index = 0;
	     entry_index < PFF_TEST_WRITE_BLOCK_INDEX_NUMBER_OF_ENTRIES;
	     entry_index++ )
	{
		expected_data_size = pff_test_write_block_index_get_data_size(
		                      entry_index );

		if( ( entry_index % 5 ) == 4 )
		{
			expected_file_offset += 64 * (off64_t) ( ( entry_index % 11 ) + 1 );
		}
		expected_identifier = ( entry_index + 1 ) << 2;
		expected_flags      = 0;

		if( pff_test_write_block_index_get_is_internal(
		     entry_index ) != 0 )
		{
			expected_identifier |= 0x02;
			expected_flags      |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL;
		}
		is_deleted = 0;

		for( range_index = 0;
		     range_index < 7;
		     range_index++ )
		{
			if( ( entry_index >= deleted_ranges[ 2 * range_index ] )
			 && ( entry_index < ( deleted_ranges[ 2 * range_index ] + deleted_ranges[ ( 2 * range_index ) + 1 ] ) ) )
			{
				is_deleted = 1;
			}
		}
		if( is_deleted != 0 )
		{
			expected_flags             |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED;
			expected_number_of_deleted += 1;
			expected_deleted_size      += ( ( (uint64_t) expected_data_size + 16 + 63 ) / 64 ) * 64;
		}
		result = libpff_write_block_index_get_entry(
		          block_index,
		          entry_index,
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

		PFF_TEST_ASSERT_EQUAL_INT64(
		 "file_offset",
		 (int64_t) file_offset,
		 (int64_t) expected_file_offset );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "data_size",
		 data_size,
		 expected_data_size );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "flags",
		 flags,
		 expected_flags );

		/* The data size of a deleted block cannot be retrieved by identifier
		 */
		data_size = 0;

		result = libpff_write_block_index_get_data_size_by_identifier(
		          block_index,
		          expected_identifier,
		          &data_size,
		          &error );

		if( is_deleted != 0 )
		{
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

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "data_size",
			 data_size,
			 expected_data_size );
		}
		expected_file_offset += (off64_t) ( ( ( (uint64_t) expected_data_size + 16 + 63 ) / 64 ) * 64 );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "expected_number_of_deleted",
	 expected_number_of_deleted,
	 (uint64_t) ( 1 + 400 + 200 + 1 + 10 ) );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_deleted_entries",
	 block_index->number_of_deleted_entries,
	 expected_number_of_deleted );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->deleted_size",
	 block_index->deleted_size,
	 expected_deleted_size );

	/* Clean up
	 */
	result = libpff_write_block_index_free(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "block_index",
	 block_index );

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
	if( block_index != NULL )
	{
		libpff_write_block_index_free(
		 &block_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the error cases of the libpff_write_block_index_mark_deleted,
 * libpff_write_block_index_get_entry, libpff_write_block_index_get_data_size_by_identifier
 * and libpff_write_block_index_get_memory_usage functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_error_cases(
     void )
{
	libcerror_error_t *error                = NULL;
	libpff_write_block_index_t *block_index = NULL;
	size64_t memory_usage                   = 0;
	uint64_t identifier                     = 0;
	uint16_t data_size                      = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "block_index",
	 block_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The block index contains the blocks 4 and 10 (internal)
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x4800,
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

	result = libpff_write_block_index_append(
	          block_index,
	          0x4880,
	          200,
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

	/* Test libpff_write_block_index_mark_deleted
	 */
	result = libpff_write_block_index_mark_deleted(
	          NULL,
	          0,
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

	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          3,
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

	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          1,
	          2,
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

	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          1,
	          (uint64_t) UINT64_MAX,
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
	 "block_index->number_of_deleted_entries",
	 block_index->number_of_deleted_entries,
	 (uint64_t) 0 );

	/* Test libpff_write_block_index_get_entry
	 */
	result = libpff_write_block_index_get_entry(
	          NULL,
	          0,
	          &identifier,
	          NULL,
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

	result = libpff_write_block_index_get_entry(
	          block_index,
	          2,
	          &identifier,
	          NULL,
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

	/* The values are optional
	 */
	result = libpff_write_block_index_get_entry(
	          block_index,
	          1,
	          NULL,
	          NULL,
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

	/* Test libpff_write_block_index_get_data_size_by_identifier
	 */
	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          10,
	          &data_size,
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
	 200 );

	result = libpff_write_block_index_get_data_size_by_identifier(
	          NULL,
	          10,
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

	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          10,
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

	/* Identifier 0, an identifier that was not assigned, an identifier with
	 * a mismatching internal flag and an identifier with the reserved bit set
	 */
	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          0,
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

	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          12,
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

	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          8,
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

	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          6,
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

	result = libpff_write_block_index_get_data_size_by_identifier(
	          block_index,
	          5,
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

	/* Test libpff_write_block_index_get_memory_usage
	 */
	result = libpff_write_block_index_get_memory_usage(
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

	result = libpff_write_block_index_get_memory_usage(
	          block_index,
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
	result = libpff_write_block_index_free(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "block_index",
	 block_index );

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
	if( block_index != NULL )
	{
		libpff_write_block_index_free(
		 &block_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_block_index_remove_last_deleted_entries function
 * The entries at the end of the block index that were marked as deleted are
 * removed, the identifier and the file offset of the first of them are used again
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_remove_last_deleted_entries(
     void )
{
	libcerror_error_t *error                = NULL;
	libpff_write_block_index_t *block_index = NULL;
	off64_t file_offset                     = 0;
	uint64_t identifier                     = 0;
	uint64_t number_of_removed_entries      = 0;
	int entry_index                         = 0;
	int result                              = 0;

	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* 10 blocks of 64 bytes at the offsets 0x4800, 0x4840, ...
	 */
	for( entry_index = 0;
	     entry_index < 10;
	     entry_index++ )
	{
		result = libpff_write_block_index_append(
		          block_index,
		          (off64_t) 0x4800 + ( entry_index * 64 ),
		          40,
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

	}
	/* Without deleted entries nothing is removed
	 */
	file_offset = -1;

	result = libpff_write_block_index_remove_last_deleted_entries(
	          block_index,
	          &number_of_removed_entries,
	          &file_offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_removed_entries",
	 (uint64_t) number_of_removed_entries,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "file_offset",
	 (int64_t) file_offset,
	 (int64_t) -1 );

	/* The entries 2 - 3 and 6 - 9 are deleted, the latter are removed
	 */
	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          2,
	          2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          6,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_deleted_entries",
	 (uint64_t) block_index->number_of_deleted_entries,
	 (uint64_t) 6 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->deleted_size",
	 (uint64_t) block_index->deleted_size,
	 (uint64_t) 6 * 64 );

	result = libpff_write_block_index_remove_last_deleted_entries(
	          block_index,
	          &number_of_removed_entries,
	          &file_offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_removed_entries",
	 (uint64_t) number_of_removed_entries,
	 (uint64_t) 4 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "file_offset",
	 (int64_t) file_offset,
	 (int64_t) 0x4800 + ( 6 * 64 ) );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_entries",
	 (uint64_t) block_index->number_of_entries,
	 (uint64_t) 6 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_deleted_entries",
	 (uint64_t) block_index->number_of_deleted_entries,
	 (uint64_t) 2 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->deleted_size",
	 (uint64_t) block_index->deleted_size,
	 (uint64_t) 2 * 64 );

	/* The next block has the identifier and can have the file offset
	 * of the first block that was removed
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          file_offset,
	          8000,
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
	 (uint64_t) identifier,
	 (uint64_t) ( 6 + 1 ) << 2 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_entries",
	 (uint64_t) block_index->number_of_entries,
	 (uint64_t) 7 );

	/* Entries that are followed by an entry that was not deleted are not removed,
	 * all entries are removed if all were deleted
	 */
	result = libpff_write_block_index_remove_last_deleted_entries(
	          block_index,
	          &number_of_removed_entries,
	          &file_offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_removed_entries",
	 (uint64_t) number_of_removed_entries,
	 (uint64_t) 0 );

	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          0,
	          7,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_remove_last_deleted_entries(
	          block_index,
	          &number_of_removed_entries,
	          &file_offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_removed_entries",
	 (uint64_t) number_of_removed_entries,
	 (uint64_t) 7 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "file_offset",
	 (int64_t) file_offset,
	 (int64_t) 0x4800 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_entries",
	 (uint64_t) block_index->number_of_entries,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->number_of_deleted_entries",
	 (uint64_t) block_index->number_of_deleted_entries,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "block_index->deleted_size",
	 (uint64_t) block_index->deleted_size,
	 (uint64_t) 0 );

	/* Test error cases
	 */
	result = libpff_write_block_index_remove_last_deleted_entries(
	          NULL,
	          &number_of_removed_entries,
	          &file_offset,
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

	result = libpff_write_block_index_remove_last_deleted_entries(
	          block_index,
	          NULL,
	          &file_offset,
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

	result = libpff_write_block_index_remove_last_deleted_entries(
	          block_index,
	          &number_of_removed_entries,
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

	result = libpff_write_block_index_free(
	          &block_index,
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
	if( block_index != NULL )
	{
		libpff_write_block_index_free(
		 &block_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_block_index_set_shared function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_block_index_set_shared(
     void )
{
	libcerror_error_t *error                = NULL;
	libpff_write_block_index_t *block_index = NULL;
	off64_t file_offset                     = 0;
	uint64_t entry_identifier               = 0;
	uint64_t identifier                     = 0;
	uint16_t data_size                      = 0;
	uint8_t flags                           = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = libpff_write_block_index_initialize(
	          &block_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The block index contains the blocks 4, 10 (internal) and 12
	 */
	result = libpff_write_block_index_append(
	          block_index,
	          0x4800,
	          100,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_block_index_append(
	          block_index,
	          0x4880,
	          200,
	          1,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_block_index_append(
	          block_index,
	          0x4980,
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

	/* Test regular cases: a block and a data array can be shared,
	 * the other values of the entry are not changed
	 */
	result = libpff_write_block_index_set_shared(
	          block_index,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_set_shared(
	          block_index,
	          10,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_block_index_get_entry(
	          block_index,
	          0,
	          &entry_identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "entry_identifier",
	 entry_identifier,
	 (uint64_t) 4 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "file_offset",
	 (int64_t) file_offset,
	 (int64_t) 0x4800 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 100 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED );

	result = libpff_write_block_index_get_entry(
	          block_index,
	          1,
	          &entry_identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "entry_identifier",
	 entry_identifier,
	 (uint64_t) 10 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 200 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 ( LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL | LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED ) );

	result = libpff_write_block_index_get_entry(
	          block_index,
	          2,
	          &entry_identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 0 );

	/* Test error cases: a block cannot be shared twice, the identifier must
	 * be that of a block in the index that was not deleted
	 */
	result = libpff_write_block_index_set_shared(
	          NULL,
	          12,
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

	for( identifier = 0;
	     identifier < 6;
	     identifier++ )
	{
		static const uint64_t invalid_identifiers[ 6 ] = { 0, 4, 6, 8, 13, 16 };

		result = libpff_write_block_index_set_shared(
		          block_index,
		          invalid_identifiers[ identifier ],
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
	}
	result = libpff_write_block_index_mark_deleted(
	          block_index,
	          2,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_block_index_set_shared(
	          block_index,
	          12,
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
	result = libpff_write_block_index_free(
	          &block_index,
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
	if( block_index != NULL )
	{
		libpff_write_block_index_free(
		 &block_index,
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
	 "libpff_write_block_index_initialize",
	 pff_test_write_block_index_initialize );

	PFF_TEST_RUN(
	 "libpff_write_block_index_free",
	 pff_test_write_block_index_free );

	PFF_TEST_RUN(
	 "libpff_write_block_index_append",
	 pff_test_write_block_index_append );

	PFF_TEST_RUN(
	 "libpff_write_block_index_round_trip",
	 pff_test_write_block_index_round_trip );

	PFF_TEST_RUN(
	 "libpff_write_block_index_error_cases",
	 pff_test_write_block_index_error_cases );

	PFF_TEST_RUN(
	 "libpff_write_block_index_remove_last_deleted_entries",
	 pff_test_write_block_index_remove_last_deleted_entries );

	PFF_TEST_RUN(
	 "libpff_write_block_index_set_shared",
	 pff_test_write_block_index_set_shared );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

