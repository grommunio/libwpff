/*
 * Library write transaction functions test program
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

#include "../libpff/libpff_write_transaction.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Checks if a range of a transaction matches the expected values
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_transaction_check_range(
     libpff_write_transaction_t *transaction,
     int range_index,
     uint64_t expected_first_entry_index,
     uint64_t expected_number_of_entries )
{
	libcerror_error_t *error   = NULL;
	uint64_t first_entry_index = 0;
	uint64_t number_of_entries = 0;
	int result                 = 0;

	result = libpff_write_transaction_get_range(
	          transaction,
	          range_index,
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
	 expected_first_entry_index );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_entries",
	 number_of_entries,
	 expected_number_of_entries );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_transaction_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_transaction_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libpff_write_transaction_t *transaction = NULL;
	int result                      = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "transaction",
	 transaction );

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
	 "transaction",
	 transaction );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_transaction_initialize(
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

	transaction = (libpff_write_transaction_t *) 0x12345678UL;

	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	transaction = NULL;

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
		/* Test libpff_write_transaction_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_transaction_initialize(
		          &transaction,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( transaction != NULL )
			{
				libpff_write_transaction_free(
				 &transaction,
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
			 "transaction",
			 transaction );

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
		/* Test libpff_write_transaction_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_transaction_initialize(
		          &transaction,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( transaction != NULL )
			{
				libpff_write_transaction_free(
				 &transaction,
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
			 "transaction",
			 transaction );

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
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_transaction_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_transaction_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_transaction_free(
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

/* Tests the libpff_write_transaction_add_block function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_transaction_add_block(
     void )
{
	libcerror_error_t *error                = NULL;
	libpff_write_transaction_t *transaction = NULL;
	uint64_t entry_index                    = 0;
	int number_of_ranges                    = 0;
	int range_index                         = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "transaction",
	 transaction );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 * Blocks that directly follow each other are a single range,
	 * which also holds for a large number of blocks
	 */
	for( entry_index = 0;
	     entry_index < 600000;
	     entry_index++ )
	{
		result = libpff_write_transaction_add_block(
		          transaction,
		          entry_index,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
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
	 1 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          0,
	          0,
	          600000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A block that does not directly follow the last range starts a new range
	 */
	result = libpff_write_transaction_add_block(
	          transaction,
	          600001,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_add_block(
	          transaction,
	          600002,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Every other block: the number of ranges exceeds the initial capacity multiple times
	 */
	for( entry_index = 0;
	     entry_index < 1000;
	     entry_index++ )
	{
		result = libpff_write_transaction_add_block(
		          transaction,
		          700000 + ( entry_index * 2 ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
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
	 1002 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          0,
	          0,
	          600000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          1,
	          600001,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( range_index = 2;
	     range_index < 1002;
	     range_index++ )
	{
		result = pff_test_write_transaction_check_range(
		          transaction,
		          range_index,
		          700000 + ( (uint64_t) ( range_index - 2 ) * 2 ),
		          1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* Clear the transaction
	 */
	result = libpff_write_transaction_clear(
	          transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction->number_of_ranges",
	 transaction->number_of_ranges,
	 0 );

	result = libpff_write_transaction_add_block(
	          transaction,
	          5,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          0,
	          5,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_transaction_add_block(
	          NULL,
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

	result = libpff_write_transaction_clear(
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

	result = libpff_write_transaction_get_number_of_ranges(
	          NULL,
	          &number_of_ranges,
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

	result = libpff_write_transaction_get_number_of_ranges(
	          transaction,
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

	result = libpff_write_transaction_get_range(
	          NULL,
	          0,
	          &entry_index,
	          &entry_index,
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

	result = libpff_write_transaction_get_range(
	          transaction,
	          -1,
	          &entry_index,
	          &entry_index,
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

	result = libpff_write_transaction_get_range(
	          transaction,
	          1,
	          &entry_index,
	          &entry_index,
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

	result = libpff_write_transaction_get_range(
	          transaction,
	          0,
	          NULL,
	          &entry_index,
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

	result = libpff_write_transaction_get_range(
	          transaction,
	          0,
	          &entry_index,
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

	result = libpff_write_transaction_resize(
	          NULL,
	          8,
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

	result = libpff_write_transaction_resize(
	          transaction,
	          -1,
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

	result = libpff_write_transaction_resize(
	          transaction,
	          INT_MAX,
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

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_transaction_add_block with realloc failing
	 * A block that does not follow the last range of a transaction
	 * without spare capacity requires memory to be allocated
	 */
	transaction->capacity = transaction->number_of_ranges;

	pff_test_realloc_attempts_before_fail = 0;

	result = libpff_write_transaction_add_block(
	          transaction,
	          100,
	          &error );

	if( pff_test_realloc_attempts_before_fail != -1 )
	{
		pff_test_realloc_attempts_before_fail = -1;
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
		 "transaction->number_of_ranges",
		 transaction->number_of_ranges,
		 1 );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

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
	 "transaction",
	 transaction );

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
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_transaction_merge function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_transaction_merge(
     void )
{
	libcerror_error_t *error                = NULL;
	libpff_write_transaction_t *source      = NULL;
	libpff_write_transaction_t *transaction = NULL;
	uint64_t entry_index                    = 0;
	int result                              = 0;

	/* Initialize test
	 */
	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "transaction",
	 transaction );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_initialize(
	          &source,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "source",
	 source );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 * Merge an empty source into an empty transaction
	 */
	result = libpff_write_transaction_merge(
	          transaction,
	          source,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction->number_of_ranges",
	 transaction->number_of_ranges,
	 0 );

	/* Merge a source of the ranges 10 - 12, 20 - 21 and 30 into an empty transaction
	 */
	for( entry_index = 10;
	     entry_index <= 30;
	     entry_index++ )
	{
		if( ( entry_index <= 12 )
		 || ( ( entry_index >= 20 )
		  &&  ( entry_index <= 21 ) )
		 || ( entry_index == 30 ) )
		{
			result = libpff_write_transaction_add_block(
			          source,
			          entry_index,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "source->number_of_ranges",
	 source->number_of_ranges,
	 3 );

	result = libpff_write_transaction_merge(
	          transaction,
	          source,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "source->number_of_ranges",
	 source->number_of_ranges,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction->number_of_ranges",
	 transaction->number_of_ranges,
	 3 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          0,
	          10,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          1,
	          20,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          2,
	          30,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Merge a source of which the first range, 31 - 33, directly follows
	 * the last range of the transaction, the range 40 is added
	 */
	for( entry_index = 31;
	     entry_index <= 33;
	     entry_index++ )
	{
		result = libpff_write_transaction_add_block(
		          source,
		          entry_index,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_transaction_add_block(
	          source,
	          40,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_merge(
	          transaction,
	          source,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "source->number_of_ranges",
	 source->number_of_ranges,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction->number_of_ranges",
	 transaction->number_of_ranges,
	 4 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          2,
	          30,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          3,
	          40,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Merge a source of the single range 41, which directly follows
	 * the last range of the transaction
	 */
	result = libpff_write_transaction_add_block(
	          source,
	          41,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_merge(
	          transaction,
	          source,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "source->number_of_ranges",
	 source->number_of_ranges,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction->number_of_ranges",
	 transaction->number_of_ranges,
	 4 );

	result = pff_test_write_transaction_check_range(
	          transaction,
	          3,
	          40,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The source can be used again after the merge
	 */
	result = libpff_write_transaction_add_block(
	          source,
	          50,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_transaction_check_range(
	          source,
	          0,
	          50,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_transaction_merge(
	          NULL,
	          source,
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

	result = libpff_write_transaction_merge(
	          transaction,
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

	result = libpff_write_transaction_merge(
	          transaction,
	          transaction,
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

	/* The errors did not change the transaction and the source
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "source->number_of_ranges",
	 source->number_of_ranges,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "transaction->number_of_ranges",
	 transaction->number_of_ranges,
	 4 );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_transaction_merge with realloc failing
	 */
	transaction->capacity = transaction->number_of_ranges;

	pff_test_realloc_attempts_before_fail = 0;

	result = libpff_write_transaction_merge(
	          transaction,
	          source,
	          &error );

	if( pff_test_realloc_attempts_before_fail != -1 )
	{
		pff_test_realloc_attempts_before_fail = -1;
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
		 "source->number_of_ranges",
		 source->number_of_ranges,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "transaction->number_of_ranges",
		 transaction->number_of_ranges,
		 4 );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	/* Clean up
	 */
	result = libpff_write_transaction_free(
	          &source,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "source",
	 source );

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
	 "transaction",
	 transaction );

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
	if( source != NULL )
	{
		libpff_write_transaction_free(
		 &source,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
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
	 "libpff_write_transaction_initialize",
	 pff_test_write_transaction_initialize );

	PFF_TEST_RUN(
	 "libpff_write_transaction_free",
	 pff_test_write_transaction_free );

	PFF_TEST_RUN(
	 "libpff_write_transaction_add_block",
	 pff_test_write_transaction_add_block );

	PFF_TEST_RUN(
	 "libpff_write_transaction_merge",
	 pff_test_write_transaction_merge );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

