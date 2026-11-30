/*
 * Library write allocator functions test program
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

#include "../libpff/libpff_write_allocator.h"
#include "../libpff/libpff_write_definitions.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The state of the pseudo random number generator
 */
uint32_t pff_test_write_allocator_random_state = 0x2545f491UL;

/* Retrieves a pseudo random number, using a xorshift generator
 */
uint32_t pff_test_write_allocator_get_random_number(
          void )
{
	pff_test_write_allocator_random_state ^= pff_test_write_allocator_random_state << 13;
	pff_test_write_allocator_random_state ^= pff_test_write_allocator_random_state >> 17;
	pff_test_write_allocator_random_state ^= pff_test_write_allocator_random_state << 5;

	return( pff_test_write_allocator_random_state );
}

/* Retrieves the offset of a section
 */
uint64_t pff_test_write_allocator_reference_section_offset(
          uint64_t section_index )
{
	return( (uint64_t) 0x4400 + ( section_index * 0x3e000 ) );
}

/* Retrieves the size of the prefix of a section
 * This function is a reference implementation that adds up the pages:
 * an AMap in every section, a PMap in every 8th section, a FMap in section 128 and
 * every 496th section after that, a FPMap and a reserved page in section 8192 and
 * every 31744th section after that
 */
uint64_t pff_test_write_allocator_reference_prefix_size(
          uint64_t section_index )
{
	uint64_t prefix_size = 512;

	if( ( section_index % 8 ) == 0 )
	{
		prefix_size += 512;
	}
	if( ( section_index >= 128 )
	 && ( ( ( section_index - 128 ) % 496 ) == 0 ) )
	{
		prefix_size += 512;
	}
	if( ( section_index >= 8192 )
	 && ( ( ( section_index - 8192 ) % 31744 ) == 0 ) )
	{
		prefix_size += 1024;
	}
	return( prefix_size );
}

/* Tests the libpff_write_allocator_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocator_initialize(
     void )
{
	libcerror_error_t *error            = NULL;
	libpff_write_allocator_t *allocator = NULL;
	int result                          = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests     = 1;
	int number_of_memset_fail_tests     = 1;
	int test_number                     = 0;
#endif

	/* Test regular cases
	 */
	result = libpff_write_allocator_initialize(
	          &allocator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "allocator",
	 allocator );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "allocator->cursor",
	 (int64_t) allocator->cursor,
	 (int64_t) 0x4400 );

	result = libpff_write_allocator_free(
	          &allocator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "allocator",
	 allocator );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_allocator_initialize(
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

	allocator = (libpff_write_allocator_t *) 0x12345678UL;

	result = libpff_write_allocator_initialize(
	          &allocator,
	          &error );

	allocator = NULL;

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
		/* Test libpff_write_allocator_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_allocator_initialize(
		          &allocator,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( allocator != NULL )
			{
				libpff_write_allocator_free(
				 &allocator,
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
			 "allocator",
			 allocator );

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
		/* Test libpff_write_allocator_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_allocator_initialize(
		          &allocator,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( allocator != NULL )
			{
				libpff_write_allocator_free(
				 &allocator,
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
			 "allocator",
			 allocator );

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
	if( allocator != NULL )
	{
		libpff_write_allocator_free(
		 &allocator,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_allocator_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocator_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_allocator_free(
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

/* Tests the libpff_write_allocator_get_section_prefix_size function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocator_get_section_prefix_size(
     void )
{
	uint32_t section_indexes[ 16 ] = {
		0, 1, 8, 128, 624, 8192, 39936, 7, 16, 120, 136, 1120, 8184, 8200, 8688, 71680 };

	uint32_t prefix_sizes[ 16 ] = {
		0x400, 0x200, 0x400, 0x600, 0x600, 0x800, 0x800, 0x200, 0x400, 0x400, 0x400, 0x600, 0x400, 0x400, 0x400, 0x800 };

	libcerror_error_t *error = NULL;
	uint32_t prefix_size     = 0;
	uint32_t section_index   = 0;
	int result               = 0;
	int test_index           = 0;

	/* Test regular cases
	 */
	for( test_index = 0;
	     test_index < 16;
	     test_index++ )
	{
		result = libpff_write_allocator_get_section_prefix_size(
		          section_indexes[ test_index ],
		          &prefix_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "prefix_size",
		 prefix_size,
		 prefix_sizes[ test_index ] );
	}
	/* Compare with the reference implementation
	 */
	for( section_index = 0;
	     section_index < 100000;
	     section_index++ )
	{
		result = libpff_write_allocator_get_section_prefix_size(
		          section_index,
		          &prefix_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "prefix_size",
		 (uint64_t) prefix_size,
		 pff_test_write_allocator_reference_prefix_size(
		  section_index ) );
	}
	/* Test error cases
	 */
	result = libpff_write_allocator_get_section_prefix_size(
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

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_allocator_allocate function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocator_allocate(
     void )
{
	libcerror_error_t *error            = NULL;
	libpff_write_allocator_t *allocator = NULL;
	off64_t offset                      = 0;
	int result                          = 0;

	/* Initialize test
	 */
	result = libpff_write_allocator_initialize(
	          &allocator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "allocator",
	 allocator );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 * The first block follows the AMap and PMap of the first section
	 */
	result = libpff_write_allocator_allocate(
	          allocator,
	          192,
	          64,
	          &offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 (int64_t) offset,
	 (int64_t) 0x4800 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "allocator->cursor",
	 (int64_t) allocator->cursor,
	 (int64_t) 0x48c0 );

	/* A page is aligned to 512 bytes
	 */
	result = libpff_write_allocator_allocate(
	          allocator,
	          512,
	          512,
	          &offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 (int64_t) offset,
	 (int64_t) 0x4a00 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "allocator->cursor",
	 (int64_t) allocator->cursor,
	 (int64_t) 0x4c00 );

	result = libpff_write_allocator_allocate(
	          allocator,
	          64,
	          64,
	          &offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 (int64_t) offset,
	 (int64_t) 0x4c00 );

	/* A block that does not fit in the remainder of the section
	 * is allocated after the AMap of the next section
	 */
	allocator->cursor = (off64_t) ( 0x4400 + 0x3e000 - 8192 + 64 );

	result = libpff_write_allocator_allocate(
	          allocator,
	          8192,
	          64,
	          &offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 (int64_t) offset,
	 (int64_t) ( 0x4400 + 0x3e000 + 0x200 ) );

	/* A block that exactly fits in the remainder of the section
	 */
	allocator->cursor = (off64_t) ( 0x4400 + 0x3e000 - 8192 );

	result = libpff_write_allocator_allocate(
	          allocator,
	          8192,
	          64,
	          &offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 (int64_t) offset,
	 (int64_t) ( 0x4400 + 0x3e000 - 8192 ) );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "allocator->cursor",
	 (int64_t) allocator->cursor,
	 (int64_t) ( 0x4400 + 0x3e000 ) );

	/* Test error cases
	 */
	result = libpff_write_allocator_allocate(
	          NULL,
	          64,
	          64,
	          &offset,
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

	result = libpff_write_allocator_allocate(
	          allocator,
	          0,
	          64,
	          &offset,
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

	result = libpff_write_allocator_allocate(
	          allocator,
	          100,
	          64,
	          &offset,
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

	result = libpff_write_allocator_allocate(
	          allocator,
	          8192 + 64,
	          64,
	          &offset,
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

	result = libpff_write_allocator_allocate(
	          allocator,
	          1024,
	          512,
	          &offset,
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

	result = libpff_write_allocator_allocate(
	          allocator,
	          128,
	          128,
	          &offset,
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

	result = libpff_write_allocator_allocate(
	          allocator,
	          64,
	          64,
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

	/* The errors did not change the allocator
	 */
	PFF_TEST_ASSERT_EQUAL_INT64(
	 "allocator->cursor",
	 (int64_t) allocator->cursor,
	 (int64_t) ( 0x4400 + 0x3e000 ) );

	/* Test with a cursor that is out of bounds
	 */
	allocator->cursor = 0x4000;

	result = libpff_write_allocator_allocate(
	          allocator,
	          64,
	          64,
	          &offset,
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

	/* Test the maximum file size of 2^48
	 */
	allocator->cursor = (off64_t) ( ( (uint64_t) 1 << 48 ) - 128 );

	result = libpff_write_allocator_allocate(
	          allocator,
	          64,
	          64,
	          &offset,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "offset",
	 (int64_t) offset,
	 (int64_t) ( ( (uint64_t) 1 << 48 ) - 128 ) );

	result = libpff_write_allocator_allocate(
	          allocator,
	          128,
	          64,
	          &offset,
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

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "allocator->cursor",
	 (int64_t) allocator->cursor,
	 (int64_t) ( ( (uint64_t) 1 << 48 ) - 64 ) );

	/* Clean up
	 */
	result = libpff_write_allocator_free(
	          &allocator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "allocator",
	 allocator );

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
	if( allocator != NULL )
	{
		libpff_write_allocator_free(
		 &allocator,
		 NULL );
	}
	return( 0 );
}

/* Tests the properties of the libpff_write_allocator_allocate function
 * using 10^6 allocations of a random size in sections 0 up to past 40000:
 * no allocation crosses a section boundary or overlaps with a section prefix,
 * the alignment holds, the allocations do not overlap and no space is skipped
 * unless it is a section prefix or too small
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocator_allocate_properties(
     void )
{
	/* The section index the allocator is moved to at the start of a phase
	 * and the number of allocations of the phase
	 */
	uint64_t phase_section_indexes[ 4 ]      = { 0, 8180, 39925, 71670 };
	uint32_t phase_number_of_allocations[ 4 ] = { 400000, 250000, 250000, 100000 };

	libcerror_error_t *error            = NULL;
	libpff_write_allocator_t *allocator = NULL;
	off64_t offset                      = 0;
	uint64_t expected_offset            = 0;
	uint64_t last_section_index         = 0;
	uint64_t previous_cursor            = 0;
	uint64_t section_index              = 0;
	uint64_t section_offset             = 0;
	uint64_t section_prefix_size        = 0;
	uint32_t alignment                  = 0;
	uint32_t allocation_index           = 0;
	uint32_t number_of_allocations      = 0;
	uint32_t number_of_prefix_tests     = 0;
	uint32_t random_number              = 0;
	uint32_t size                       = 0;
	int phase_index                     = 0;
	int result                          = 0;

	/* Initialize test
	 */
	result = libpff_write_allocator_initialize(
	          &allocator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "allocator",
	 allocator );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( phase_index = 0;
	     phase_index < 4;
	     phase_index++ )
	{
		allocator->cursor = (off64_t) pff_test_write_allocator_reference_section_offset(
		                               phase_section_indexes[ phase_index ] );

		for( allocation_index = 0;
		     allocation_index < phase_number_of_allocations[ phase_index ];
		     allocation_index++ )
		{
			random_number = pff_test_write_allocator_get_random_number();

			if( ( random_number & 0x0f ) == 0 )
			{
				size      = 512;
				alignment = 512;
			}
			else
			{
				size      = ( ( ( random_number >> 4 ) % 128 ) + 1 ) * 64;
				alignment = 64;
			}
			previous_cursor = (uint64_t) allocator->cursor;

			result = libpff_write_allocator_allocate(
			          allocator,
			          size,
			          alignment,
			          &offset,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			/* The allocation does not overlap with the previous one and the alignment holds
			 */
			if( (uint64_t) offset < previous_cursor )
			{
				fprintf(
				 stdout,
				 "%s:%d allocation: %" PRIu32 " of phase: %d overlaps with previous allocation\n",
				 __FILE__,
				 __LINE__,
				 allocation_index,
				 phase_index );

				goto on_error;
			}
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "offset % alignment",
			 (uint64_t) offset % alignment,
			 (uint64_t) 0 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "allocator->cursor",
			 (uint64_t) allocator->cursor,
			 (uint64_t) offset + size );

			/* The allocation does not overlap with the prefix of its section
			 * and does not cross the boundary to the next section
			 */
			section_index       = ( (uint64_t) offset - 0x4400 ) / 0x3e000;
			section_offset      = pff_test_write_allocator_reference_section_offset(
			                       section_index );
			section_prefix_size = pff_test_write_allocator_reference_prefix_size(
			                       section_index );

			if( ( (uint64_t) offset < ( section_offset + section_prefix_size ) )
			 || ( ( (uint64_t) offset + size ) > ( section_offset + 0x3e000 ) ) )
			{
				fprintf(
				 stdout,
				 "%s:%d allocation: %" PRIu32 " of phase: %d at offset: 0x%08" PRIx64 " of size: %" PRIu32 " out of bounds of section: %" PRIu64 "\n",
				 __FILE__,
				 __LINE__,
				 allocation_index,
				 phase_index,
				 (uint64_t) offset,
				 size,
				 section_index );

				goto on_error;
			}
			/* No space is skipped unless it is a section prefix or too small:
			 * the offset is the cursor rounded up to the alignment, or, if that is
			 * inside a prefix or the allocation does not fit, the first offset
			 * after the prefix of the section or of the next section
			 */
			expected_offset  = previous_cursor + alignment - 1;
			expected_offset -= expected_offset % alignment;

			section_index       = ( expected_offset - 0x4400 ) / 0x3e000;
			section_offset      = pff_test_write_allocator_reference_section_offset(
			                       section_index );
			section_prefix_size = pff_test_write_allocator_reference_prefix_size(
			                       section_index );

			if( expected_offset < ( section_offset + section_prefix_size ) )
			{
				expected_offset = section_offset + section_prefix_size;
			}
			if( ( expected_offset + size ) > ( section_offset + 0x3e000 ) )
			{
				section_index  += 1;
				expected_offset = pff_test_write_allocator_reference_section_offset(
				                   section_index )
				                + pff_test_write_allocator_reference_prefix_size(
				                   section_index );
			}
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "offset",
			 (uint64_t) offset,
			 expected_offset );

			/* Count the allocations that directly follow one of the larger prefixes
			 */
			section_index       = ( (uint64_t) offset - 0x4400 ) / 0x3e000;
			section_offset      = pff_test_write_allocator_reference_section_offset(
			                       section_index );
			section_prefix_size = pff_test_write_allocator_reference_prefix_size(
			                       section_index );

			if( ( (uint64_t) offset == ( section_offset + section_prefix_size ) )
			 && ( section_prefix_size >= 0x600 ) )
			{
				number_of_prefix_tests += 1;
			}
			last_section_index     = section_index;
			number_of_allocations += 1;
		}
		/* The phase must have passed the sections that contain a FPMap
		 */
		if( ( ( phase_index == 1 )
		  &&  ( last_section_index <= 8192 ) )
		 || ( ( phase_index == 2 )
		  &&  ( last_section_index <= 40000 ) )
		 || ( ( phase_index == 3 )
		  &&  ( last_section_index <= 71680 ) ) )
		{
			fprintf(
			 stdout,
			 "%s:%d phase: %d ended in section: %" PRIu64 "\n",
			 __FILE__,
			 __LINE__,
			 phase_index,
			 last_section_index );

			goto on_error;
		}
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_allocations",
	 number_of_allocations,
	 (uint32_t) 1000000 );

	/* Phase 0 passes the FMap sections 128, 624, 1120, ..., the other phases pass
	 * a FPMap section and FMap sections
	 */
	if( number_of_prefix_tests < 20 )
	{
		fprintf(
		 stdout,
		 "%s:%d number of prefix tests: %" PRIu32 " too small\n",
		 __FILE__,
		 __LINE__,
		 number_of_prefix_tests );

		goto on_error;
	}
	/* Clean up
	 */
	result = libpff_write_allocator_free(
	          &allocator,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "allocator",
	 allocator );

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
	if( allocator != NULL )
	{
		libpff_write_allocator_free(
		 &allocator,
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
	 "libpff_write_allocator_initialize",
	 pff_test_write_allocator_initialize );

	PFF_TEST_RUN(
	 "libpff_write_allocator_free",
	 pff_test_write_allocator_free );

	PFF_TEST_RUN(
	 "libpff_write_allocator_get_section_prefix_size",
	 pff_test_write_allocator_get_section_prefix_size );

	PFF_TEST_RUN(
	 "libpff_write_allocator_allocate",
	 pff_test_write_allocator_allocate );

	PFF_TEST_RUN(
	 "libpff_write_allocator_allocate_properties",
	 pff_test_write_allocator_allocate_properties );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

