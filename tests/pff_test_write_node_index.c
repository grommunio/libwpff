/*
 * Library write node index functions test program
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

#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_node_index.h"

/* The number of entries of the merge test
 */
#define PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_MESSAGES	120000
#define PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_ASSOCIATED	60000
#define PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_OTHER	50000

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The state of the pseudo random number generator
 */
uint32_t pff_test_write_node_index_random_state = 0x9e3779b9UL;

/* Retrieves a pseudo random number, using a xorshift generator
 */
uint32_t pff_test_write_node_index_get_random_number(
          void )
{
	pff_test_write_node_index_random_state ^= pff_test_write_node_index_random_state << 13;
	pff_test_write_node_index_random_state ^= pff_test_write_node_index_random_state >> 17;
	pff_test_write_node_index_random_state ^= pff_test_write_node_index_random_state << 5;

	return( pff_test_write_node_index_random_state );
}

/* Compares two node identifiers
 * Used to sort the reference of the merge test
 */
int pff_test_write_node_index_compare_identifiers(
     const void *first_value,
     const void *second_value )
{
	uint32_t first_identifier  = *( (const uint32_t *) first_value );
	uint32_t second_identifier = *( (const uint32_t *) second_value );

	if( first_identifier < second_identifier )
	{
		return( -1 );
	}
	if( first_identifier > second_identifier )
	{
		return( 1 );
	}
	return( 0 );
}

/* Appends a test entry, the values of which are derived from the identifier
 * Returns the result of libpff_write_node_index_append
 */
int pff_test_write_node_index_append_test_entry(
     libpff_write_node_index_t *node_index,
     uint32_t identifier,
     libcerror_error_t **error )
{
	return( libpff_write_node_index_append(
	         node_index,
	         identifier,
	         identifier ^ 0x5a5a5a5aUL,
	         ( (uint64_t) identifier << 14 ) | 0x04,
	         ( (uint64_t) ( identifier ^ 0x00ffff00UL ) << 15 ) | 0x06,
	         error ) );
}

/* Tests the libpff_write_node_index_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_node_index_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libpff_write_node_index_t *node_index = NULL;
	int result                      = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libpff_write_node_index_initialize(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "node_index",
	 node_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_free(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "node_index",
	 node_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_node_index_initialize(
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

	node_index = (libpff_write_node_index_t *) 0x12345678UL;

	result = libpff_write_node_index_initialize(
	          &node_index,
	          &error );

	node_index = NULL;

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
		/* Test libpff_write_node_index_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_node_index_initialize(
		          &node_index,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( node_index != NULL )
			{
				libpff_write_node_index_free(
				 &node_index,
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
			 "node_index",
			 node_index );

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
		/* Test libpff_write_node_index_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_node_index_initialize(
		          &node_index,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( node_index != NULL )
			{
				libpff_write_node_index_free(
				 &node_index,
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
			 "node_index",
			 node_index );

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
	if( node_index != NULL )
	{
		libpff_write_node_index_free(
		 &node_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_node_index_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_node_index_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_node_index_free(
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

/* Tests the libpff_write_node_index_entry_set_values and
 * libpff_write_node_index_entry_get_values functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_node_index_entry_values(
     void )
{
	uint8_t entry_data[ LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ];

	uint8_t expected_entry_data[ LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] = {
		0x24, 0x00, 0x20, 0x00, 0x22, 0x80, 0x00, 0x00, 0xbc, 0x9a, 0x78, 0x56, 0x34, 0x12, 0x16, 0x32,
		0x54, 0x76, 0x98, 0xba };

	libcerror_error_t *error      = NULL;
	uint64_t data_identifier      = 0;
	uint64_t sub_nodes_identifier = 0;
	uint32_t identifier           = 0;
	uint32_t parent_identifier    = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	result = libpff_write_node_index_entry_set_values(
	          entry_data,
	          0x00200024UL,
	          0x00008022UL,
	          ( (uint64_t) 0x1234 << 32 ) | 0x56789abcUL,
	          ( (uint64_t) 0xba98 << 32 ) | 0x76543216UL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          entry_data,
	          expected_entry_data,
	          LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_node_index_entry_get_values(
	          entry_data,
	          &identifier,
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
	 "identifier",
	 identifier,
	 (uint32_t) 0x00200024UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "parent_identifier",
	 parent_identifier,
	 (uint32_t) 0x00008022UL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 ( ( (uint64_t) 0x1234 << 32 ) | 0x56789abcUL ) );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 ( ( (uint64_t) 0xba98 << 32 ) | 0x76543216UL ) );

	/* The values other than the identifier are optional
	 */
	identifier = 0;

	result = libpff_write_node_index_entry_get_values(
	          entry_data,
	          &identifier,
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

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00200024UL );

	/* Test error cases
	 */
	result = libpff_write_node_index_entry_set_values(
	          NULL,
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

	result = libpff_write_node_index_entry_set_values(
	          entry_data,
	          0x00200024UL,
	          0x00008022UL,
	          (uint64_t) 1 << 48,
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

	result = libpff_write_node_index_entry_set_values(
	          entry_data,
	          0x00200024UL,
	          0x00008022UL,
	          4,
	          (uint64_t) 1 << 48,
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

	result = libpff_write_node_index_entry_get_values(
	          NULL,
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

	result = libpff_write_node_index_entry_get_values(
	          entry_data,
	          NULL,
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

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_node_index_append function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_node_index_append(
     void )
{
	libcerror_error_t *error              = NULL;
	libpff_write_node_index_t *node_index = NULL;
	size64_t memory_usage                 = 0;
	uint64_t number_of_entries            = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = libpff_write_node_index_initialize(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "node_index",
	 node_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 * A message, an associated message, a folder and a node without data
	 */
	result = libpff_write_node_index_append(
	          node_index,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0x00100028UL,
	          0x00008022UL,
	          12,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_append(
	          node_index,
	          0x00008022UL,
	          0x00000122UL,
	          16,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_append(
	          node_index,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "node_index->run_number_of_entries[ 0 ]",
	 node_index->run_number_of_entries[ 0 ],
	 (uint64_t) 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "node_index->run_number_of_entries[ 1 ]",
	 node_index->run_number_of_entries[ 1 ],
	 (uint64_t) 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "node_index->other_number_of_entries",
	 node_index->other_number_of_entries,
	 (uint64_t) 2 );

	result = libpff_write_node_index_get_number_of_entries(
	          node_index,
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
	 (uint64_t) 4 );

	result = libpff_write_node_index_get_memory_usage(
	          node_index,
	          &memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* 2 chunks of about 1 MiB and the initial capacity of the other entries
	 */
	if( ( memory_usage < ( 2 * 1048560 ) )
	 || ( memory_usage > ( ( 2 * 1048560 ) + 4096 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d memory_usage: %" PRIu64 " out of bounds\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) memory_usage );

		goto on_error;
	}
	/* Test error cases
	 */
	result = libpff_write_node_index_append(
	          NULL,
	          0x00200044UL,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0x00200044UL,
	          0x00008022UL,
	          (uint64_t) 1 << 48,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0x00200044UL,
	          0x00008022UL,
	          4,
	          (uint64_t) 1 << 48,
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

	/* An identifier of a message or an associated message that is equal to
	 * or less than the last one of its type violates the order of the run
	 */
	result = libpff_write_node_index_append(
	          node_index,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0x00200004UL,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0x00100028UL,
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

	result = libpff_write_node_index_append(
	          node_index,
	          0x00100008UL,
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

	/* The errors did not change the node index and the runs are independent:
	 * the next identifier of an associated message is less than the last one of a message
	 */
	result = libpff_write_node_index_get_number_of_entries(
	          node_index,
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
	 (uint64_t) 4 );

	result = libpff_write_node_index_append(
	          node_index,
	          0x00100048UL,
	          0x00008022UL,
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

	result = libpff_write_node_index_get_number_of_entries(
	          NULL,
	          &number_of_entries,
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

	result = libpff_write_node_index_get_number_of_entries(
	          node_index,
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

	result = libpff_write_node_index_get_memory_usage(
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

	result = libpff_write_node_index_get_memory_usage(
	          node_index,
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
	result = libpff_write_node_index_free(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "node_index",
	 node_index );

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
	if( node_index != NULL )
	{
		libpff_write_node_index_free(
		 &node_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_node_index_sort function and the detection of duplicates
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_node_index_sort(
     void )
{
	uint32_t identifiers[ 9 ] = {
		0x00008082UL, 0x00000122UL, 0x0000060dUL, 0x00000021UL, 0x0000802dUL, 0x00000061UL, 0x00008022UL, 0x00000201UL, 0x0000012dUL };

	uint32_t sorted_identifiers[ 9 ] = {
		0x00000021UL, 0x00000061UL, 0x00000122UL, 0x0000012dUL, 0x00000201UL, 0x0000060dUL, 0x00008022UL, 0x0000802dUL, 0x00008082UL };

	libpff_write_node_index_iterator_t iterator;

	libcerror_error_t *error              = NULL;
	libpff_write_node_index_t *node_index = NULL;
	uint32_t identifier                   = 0;
	int entry_index                       = 0;
	int number_of_entries                 = 0;
	int result                            = 0;

	/* Initialize test
	 */
	result = libpff_write_node_index_initialize(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "node_index",
	 node_index );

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

	/* Test regular cases
	 * Sort an empty node index
	 */
	result = libpff_write_node_index_sort(
	          node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          &iterator,
	          &identifier,
	          NULL,
	          NULL,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Sort node indexes of 1 up to 9 entries
	 */
	for( number_of_entries = 1;
	     number_of_entries <= 9;
	     number_of_entries++ )
	{
		result = pff_test_write_node_index_append_test_entry(
		          node_index,
		          identifiers[ number_of_entries - 1 ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* The entries cannot be retrieved before they were sorted
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "node_index->other_is_sorted",
	 node_index->other_is_sorted,
	 0 );

	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          &iterator,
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

	result = libpff_write_node_index_sort(
	          node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "node_index->other_is_sorted",
	 node_index->other_is_sorted,
	 1 );

	for( entry_index = 0;
	     entry_index < 9;
	     entry_index++ )
	{
		result = libpff_write_node_index_get_next_entry(
		          node_index,
		          &iterator,
		          &identifier,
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

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "identifier",
		 identifier,
		 sorted_identifiers[ entry_index ] );
	}
	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          &iterator,
	          &identifier,
	          NULL,
	          NULL,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* An entry appended in order leaves the other entries sorted
	 */
	result = pff_test_write_node_index_append_test_entry(
	          node_index,
	          0x000080a2UL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "node_index->other_is_sorted",
	 node_index->other_is_sorted,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_node_index_sort(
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

	/* An identifier that is used by more than one entry is detected,
	 * also if it is the last one that was appended
	 */
	result = pff_test_write_node_index_append_test_entry(
	          node_index,
	          0x000080a2UL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_sort(
	          node_index,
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

	result = libpff_write_node_index_free(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_initialize(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( entry_index = 0;
	     entry_index < 9;
	     entry_index++ )
	{
		result = pff_test_write_node_index_append_test_entry(
		          node_index,
		          identifiers[ entry_index ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = pff_test_write_node_index_append_test_entry(
	          node_index,
	          0x0000060dUL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_node_index_sort(
	          node_index,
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
	result = libpff_write_node_index_free(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "node_index",
	 node_index );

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
	if( node_index != NULL )
	{
		libpff_write_node_index_free(
		 &node_index,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_node_index_get_next_entry function
 * The order in which the entries of mixed types are retrieved must be
 * that of a sorted reference
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_node_index_get_next_entry(
     void )
{
	/* The node (identifier) types of the other entries
	 */
	uint8_t node_types[ 8 ] = {
		0x01, 0x02, 0x03, 0x0d, 0x0e, 0x0f, 0x10, 0x1f };

	libpff_write_node_index_iterator_t iterator;

	libcerror_error_t *error              = NULL;
	libpff_write_node_index_t *node_index = NULL;
	uint32_t *reference                   = NULL;
	uint64_t data_identifier              = 0;
	uint64_t number_of_entries            = 0;
	uint64_t sub_nodes_identifier         = 0;
	uint32_t entry_index                  = 0;
	uint32_t identifier                   = 0;
	uint32_t number_of_associated         = 0;
	uint32_t number_of_messages           = 0;
	uint32_t number_of_other              = 0;
	uint32_t number_of_reference_entries  = 0;
	uint32_t parent_identifier            = 0;
	uint32_t random_number                = 0;
	uint32_t total_number_of_entries      = 0;
	int result                            = 0;

	total_number_of_entries = PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_MESSAGES
	                        + PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_ASSOCIATED
	                        + PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_OTHER;

	/* Initialize test
	 */
	reference = (uint32_t *) memory_allocate(
	                          sizeof( uint32_t ) * total_number_of_entries );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "reference",
	 reference );

	result = libpff_write_node_index_initialize(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "node_index",
	 node_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Append the entries in a random interleaving of the types:
	 * the messages and associated messages with ascending indexes that start at the values
	 * used in a file, the other entries with an unique index in a non-sorted order
	 */
	while( number_of_reference_entries < total_number_of_entries )
	{
		random_number = pff_test_write_node_index_get_random_number();

		if( ( ( random_number % 23 ) < 12 )
		 && ( number_of_messages < PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_MESSAGES ) )
		{
			number_of_messages += 1;

			identifier = (uint32_t) ( ( ( 0x00010000UL + ( number_of_messages * 3 ) ) << 5 ) | 0x04 );
		}
		else if( ( ( random_number % 23 ) < 18 )
		      && ( number_of_associated < PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_ASSOCIATED ) )
		{
			number_of_associated += 1;

			identifier = (uint32_t) ( ( ( 0x00008000UL + ( number_of_associated * 5 ) ) << 5 ) | 0x08 );
		}
		else if( number_of_other < PFF_TEST_WRITE_NODE_INDEX_NUMBER_OF_OTHER )
		{
			/* The multiplication by an odd number is a permutation of the 27-bit indexes
			 */
			identifier = (uint32_t) ( ( ( ( number_of_other * 0x0061c8a5UL ) & 0x07ffffffUL ) << 5 )
			           | node_types[ ( random_number >> 8 ) % 8 ] );

			number_of_other += 1;

			if( identifier == 0 )
			{
				identifier = 0x00000021UL;
			}
		}
		else
		{
			continue;
		}
		result = pff_test_write_node_index_append_test_entry(
		          node_index,
		          identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		reference[ number_of_reference_entries++ ] = identifier;
	}
	result = libpff_write_node_index_get_number_of_entries(
	          node_index,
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
	 (uint64_t) total_number_of_entries );

	/* The runs consist of more than 1 chunk
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "node_index->run_number_of_chunks[ 0 ]",
	 node_index->run_number_of_chunks[ 0 ],
	 3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "node_index->run_number_of_chunks[ 1 ]",
	 node_index->run_number_of_chunks[ 1 ],
	 2 );

	qsort(
	 reference,
	 total_number_of_entries,
	 sizeof( uint32_t ),
	 &pff_test_write_node_index_compare_identifiers );

	result = libpff_write_node_index_sort(
	          node_index,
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

	for( entry_index = 0;
	     entry_index < total_number_of_entries;
	     entry_index++ )
	{
		result = libpff_write_node_index_get_next_entry(
		          node_index,
		          &iterator,
		          &identifier,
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
		 "identifier",
		 identifier,
		 reference[ entry_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "parent_identifier",
		 parent_identifier,
		 (uint32_t) ( identifier ^ 0x5a5a5a5aUL ) );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 ( ( (uint64_t) identifier << 14 ) | 0x04 ) );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 ( ( (uint64_t) ( identifier ^ 0x00ffff00UL ) << 15 ) | 0x06 ) );
	}
	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          &iterator,
	          &identifier,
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

	/* Test error cases
	 */
	result = libpff_write_node_index_iterator_initialize(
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

	result = libpff_write_node_index_get_next_entry(
	          NULL,
	          &iterator,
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

	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          NULL,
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

	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          &iterator,
	          NULL,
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

	/* An iterator that is out of bounds
	 */
	iterator.other_entry_index += 1;

	result = libpff_write_node_index_get_next_entry(
	          node_index,
	          &iterator,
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

	/* Clean up
	 */
	result = libpff_write_node_index_free(
	          &node_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "node_index",
	 node_index );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 reference );

	reference = NULL;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( node_index != NULL )
	{
		libpff_write_node_index_free(
		 &node_index,
		 NULL );
	}
	if( reference != NULL )
	{
		memory_free(
		 reference );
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
	 "libpff_write_node_index_initialize",
	 pff_test_write_node_index_initialize );

	PFF_TEST_RUN(
	 "libpff_write_node_index_free",
	 pff_test_write_node_index_free );

	PFF_TEST_RUN(
	 "libpff_write_node_index_entry_values",
	 pff_test_write_node_index_entry_values );

	PFF_TEST_RUN(
	 "libpff_write_node_index_append",
	 pff_test_write_node_index_append );

	PFF_TEST_RUN(
	 "libpff_write_node_index_sort",
	 pff_test_write_node_index_sort );

	PFF_TEST_RUN(
	 "libpff_write_node_index_get_next_entry",
	 pff_test_write_node_index_get_next_entry );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

