/*
 * Library write heap (heap-on-node) functions test program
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
#include "pff_test_libcerror.h"
#include "pff_test_libfcache.h"
#include "pff_test_libfdata.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_ltp.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_data_block.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_record_entry.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_bth.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_heap.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_transaction.h"

/* The number of heaps of the test file
 */
#define PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES		18

#define PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_HEAP_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

#define PFF_TEST_WRITE_HEAP_ASSERT_EQUAL_POINTER( name, value, expected_value ) \
	if( (void *) value != (void *) expected_value ) \
	{ \
		fprintf( stdout, "%s:%d %s (%p) != %p\n", __FILE__, __LINE__, name, (void *) value, (void *) expected_value ); \
		goto on_error; \
	}

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_heap_allocation pff_test_write_heap_allocation_t;

struct pff_test_write_heap_allocation
{
	/* The heap identifier
	 */
	uint32_t identifier;

	/* The seed of the data
	 */
	uint32_t seed;

	/* The data size
	 */
	uint16_t data_size;
};

typedef struct pff_test_write_heap_node pff_test_write_heap_node_t;

struct pff_test_write_heap_node
{
	/* The (node) identifier
	 */
	uint32_t identifier;

	/* The seed of the values
	 */
	uint32_t seed;

	/* The number of pages
	 */
	uint32_t number_of_pages;

	/* Value to indicate the first page was sealed after the property context
	 */
	uint8_t first_page_is_sealed;

	/* The allocations
	 */
	pff_test_write_heap_allocation_t *allocations;

	/* The number of allocations
	 */
	int number_of_allocations;
};

typedef struct pff_test_write_heap_discard_io pff_test_write_heap_discard_io_t;

struct pff_test_write_heap_discard_io
{
	/* The current offset
	 */
	off64_t current_offset;

	/* The size
	 */
	size64_t size;

	/* Value to indicate the IO handle is open
	 */
	uint8_t is_open;
};

/* The directory to keep the test files in or NULL if the test files should be removed
 */
const char *pff_test_write_heap_output_directory = NULL;

/* Frees a discard IO handle
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_heap_discard_io_free(
     pff_test_write_heap_discard_io_t **discard_io,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	if( ( discard_io != NULL )
	 && ( *discard_io != NULL ) )
	{
		memory_free(
		 *discard_io );

		*discard_io = NULL;
	}
	return( 1 );
}

/* Opens a discard IO handle
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_heap_discard_io_open(
     pff_test_write_heap_discard_io_t *discard_io,
     int access_flags PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( access_flags )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	discard_io->is_open        = 1;
	discard_io->current_offset = 0;

	return( 1 );
}

/* Closes a discard IO handle
 * Returns 0 if successful or -1 on error
 */
int pff_test_write_heap_discard_io_close(
     pff_test_write_heap_discard_io_t *discard_io,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	discard_io->is_open = 0;

	return( 0 );
}

/* Reads from a discard IO handle, which is not supported
 * Returns -1
 */
ssize_t pff_test_write_heap_discard_io_read(
         pff_test_write_heap_discard_io_t *discard_io PFF_TEST_ATTRIBUTE_UNUSED,
         uint8_t *buffer PFF_TEST_ATTRIBUTE_UNUSED,
         size_t size PFF_TEST_ATTRIBUTE_UNUSED,
         libcerror_error_t **error )
{
	static char *function = "pff_test_write_heap_discard_io_read";

	PFF_TEST_UNREFERENCED_PARAMETER( discard_io )
	PFF_TEST_UNREFERENCED_PARAMETER( buffer )
	PFF_TEST_UNREFERENCED_PARAMETER( size )

	libcerror_error_set(
	 error,
	 LIBCERROR_ERROR_DOMAIN_IO,
	 LIBCERROR_IO_ERROR_READ_FAILED,
	 "%s: unsupported.",
	 function );

	return( -1 );
}

/* Writes to a discard IO handle, the data is not stored
 * Returns the number of bytes written
 */
ssize_t pff_test_write_heap_discard_io_write(
         pff_test_write_heap_discard_io_t *discard_io,
         const uint8_t *buffer PFF_TEST_ATTRIBUTE_UNUSED,
         size_t size,
         libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( buffer )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	discard_io->current_offset += size;

	if( (size64_t) discard_io->current_offset > discard_io->size )
	{
		discard_io->size = (size64_t) discard_io->current_offset;
	}
	return( (ssize_t) size );
}

/* Seeks an offset in a discard IO handle
 * Returns the offset if successful or -1 on error
 */
off64_t pff_test_write_heap_discard_io_seek_offset(
         pff_test_write_heap_discard_io_t *discard_io,
         off64_t offset,
         int whence,
         libcerror_error_t **error )
{
	static char *function = "pff_test_write_heap_discard_io_seek_offset";

	if( whence == SEEK_CUR )
	{
		offset += discard_io->current_offset;
	}
	else if( whence == SEEK_END )
	{
		offset += (off64_t) discard_io->size;
	}
	if( offset < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid offset value out of bounds.",
		 function );

		return( -1 );
	}
	discard_io->current_offset = offset;

	return( offset );
}

/* Determines if the discard IO handle exists
 * Returns 1
 */
int pff_test_write_heap_discard_io_exists(
     pff_test_write_heap_discard_io_t *discard_io PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( discard_io )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	return( 1 );
}

/* Determines if the discard IO handle is open
 * Returns 1 if open or 0 if not
 */
int pff_test_write_heap_discard_io_is_open(
     pff_test_write_heap_discard_io_t *discard_io,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	return( (int) discard_io->is_open );
}

/* Retrieves the size of a discard IO handle
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_heap_discard_io_get_size(
     pff_test_write_heap_discard_io_t *discard_io,
     size64_t *size,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	*size = discard_io->size;

	return( 1 );
}

/* Creates a file IO handle that discards the data that is written
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_heap_discard_io_initialize(
     libbfio_handle_t **file_io_handle,
     libcerror_error_t **error )
{
	pff_test_write_heap_discard_io_t *discard_io = NULL;
	static char *function                        = "pff_test_write_heap_discard_io_initialize";

	discard_io = memory_allocate_structure(
	              pff_test_write_heap_discard_io_t );

	if( discard_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create discard IO handle.",
		 function );

		return( -1 );
	}
	discard_io->current_offset = 0;
	discard_io->size           = 0;
	discard_io->is_open        = 0;

	if( libbfio_handle_initialize(
	     file_io_handle,
	     (intptr_t *) discard_io,
	     (int (*)(intptr_t **, libcerror_error_t **)) pff_test_write_heap_discard_io_free,
	     NULL,
	     (int (*)(intptr_t *, int, libcerror_error_t **)) pff_test_write_heap_discard_io_open,
	     (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_heap_discard_io_close,
	     (ssize_t (*)(intptr_t *, uint8_t *, size_t, libcerror_error_t **)) pff_test_write_heap_discard_io_read,
	     (ssize_t (*)(intptr_t *, const uint8_t *, size_t, libcerror_error_t **)) pff_test_write_heap_discard_io_write,
	     (off64_t (*)(intptr_t *, off64_t, int, libcerror_error_t **)) pff_test_write_heap_discard_io_seek_offset,
	     (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_heap_discard_io_exists,
	     (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_heap_discard_io_is_open,
	     (int (*)(intptr_t *, size64_t *, libcerror_error_t **)) pff_test_write_heap_discard_io_get_size,
	     LIBBFIO_FLAG_IO_HANDLE_MANAGED,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create file IO handle.",
		 function );

		memory_free(
		 discard_io );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the next pseudo random value
 * Returns the value
 */
uint32_t pff_test_write_heap_get_random_value(
          uint32_t *state )
{
	*state = ( *state * 1664525UL ) + 1013904223UL;

	return( *state >> 8 );
}

/* Fills data with values determined by a seed
 */
void pff_test_write_heap_fill_data(
      uint8_t *data,
      size_t data_size,
      uint32_t seed )
{
	size_t data_offset = 0;
	uint32_t state     = seed;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		data[ data_offset ] = (uint8_t) pff_test_write_heap_get_random_value(
		                                 &state );
	}
}

/* Determines the fill level of a page from the size of its block
 * Returns the fill level
 */
uint8_t pff_test_write_heap_get_expected_fill_level(
         size_t block_size )
{
	size_t fill_level_sizes[ 15 ] = {
		3584, 2560, 2048, 1792, 1536, 1280, 1024, 768, 512, 256, 128, 64, 32, 16, 8 };

	size_t free_size   = 0;
	uint8_t fill_level = 0;

	free_size = 8176 - block_size;

	for( fill_level = 0;
	     fill_level < 15;
	     fill_level++ )
	{
		if( free_size >= fill_level_sizes[ fill_level ] )
		{
			break;
		}
	}
	return( fill_level );
}

/* Tests the libpff_write_heap_get_page_header_size function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_get_page_header_size(
     void )
{
	uint32_t page_indexes[ 13 ] = {
		0, 1, 7, 8, 9, 135, 136, 137, 263, 264, 265, 65416, 65535 };

	uint16_t page_header_sizes[ 13 ] = {
		12, 2, 2, 66, 2, 2, 66, 2, 2, 66, 2, 66, 2 };

	libcerror_error_t *error  = NULL;
	uint16_t page_header_size = 0;
	int result                = 0;
	int test_index            = 0;

	/* Test regular cases
	 */
	for( test_index = 0;
	     test_index < 13;
	     test_index++ )
	{
		result = libpff_write_heap_get_page_header_size(
		          page_indexes[ test_index ],
		          &page_header_size,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "page_header_size",
		 page_header_size,
		 page_header_sizes[ test_index ] );
	}
	/* Test error cases
	 */
	result = libpff_write_heap_get_page_header_size(
	          65536,
	          &page_header_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_page_header_size(
	          0,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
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

/* Tests the libpff_write_heap_get_fill_level function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_get_fill_level(
     void )
{
	uint16_t free_sizes[ 37 ] = {
		8176, 3584, 3583, 2560, 2559, 2048, 2047, 1792, 1791, 1536, 1535, 1280, 1279,
		1024, 1023, 768, 767, 512, 511, 256, 255, 128, 127, 64, 63, 32, 31, 16, 15, 8, 7, 0,
		366, 7656, 298, 1716, 8158 };

	uint8_t fill_levels[ 37 ] = {
		0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6,
		6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13, 14, 14, 15, 15,
		9, 0, 9, 4, 0 };

	libcerror_error_t *error = NULL;
	uint16_t block_size      = 0;
	uint8_t fill_level       = 0;
	int result               = 0;
	int test_index           = 0;

	/* Test regular cases
	 */
	for( test_index = 0;
	     test_index < 37;
	     test_index++ )
	{
		fill_level = 0xff;

		result = libpff_write_heap_get_fill_level(
		          8176 - free_sizes[ test_index ],
		          &fill_level,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "fill_level",
		 fill_level,
		 fill_levels[ test_index ] );
	}
	for( block_size = 0;
	     block_size <= 8176;
	     block_size++ )
	{
		result = libpff_write_heap_get_fill_level(
		          block_size,
		          &fill_level,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "fill_level",
		 fill_level,
		 pff_test_write_heap_get_expected_fill_level(
		  block_size ) );
	}
	/* Test error cases
	 */
	result = libpff_write_heap_get_fill_level(
	          8177,
	          &fill_level,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_fill_level(
	          0,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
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

/* Tests the libpff_write_heap_initialize and libpff_write_heap_free functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_initialize(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error  = NULL;
	libpff_write_heap_t *heap = NULL;
	size64_t memory_usage     = 0;
	uint32_t number_of_pages  = 0;
	uint8_t mode              = 0;
	int result                = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests = 3;
	int test_number                 = 0;
#endif

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test regular cases
	 */
	for( mode = LIBPFF_WRITE_HEAP_MODE_MEMORY;
	     mode <= LIBPFF_WRITE_HEAP_MODE_STREAMING;
	     mode++ )
	{
		result = libpff_write_heap_initialize(
		          &heap,
		          file.ndb,
		          NULL,
		          0xbc,
		          mode,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "heap",
		 heap );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "heap->first_page",
		 heap->first_page );

		PFF_TEST_WRITE_HEAP_ASSERT_EQUAL_POINTER(
		 "heap->current_page",
		 heap->current_page,
		 heap->first_page );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "heap->first_page->data_size",
		 heap->first_page->data_size,
		 12 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->first_page->data[ 2 ]",
		 heap->first_page->data[ 2 ],
		 0xec );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->first_page->data[ 3 ]",
		 heap->first_page->data[ 3 ],
		 0xbc );

		result = libpff_write_heap_get_number_of_pages(
		          heap,
		          &number_of_pages,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "number_of_pages",
		 number_of_pages,
		 1 );

		result = libpff_write_heap_get_memory_usage(
		          heap,
		          &memory_usage,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		if( ( memory_usage < 8176 )
		 || ( memory_usage > 10240 ) )
		{
			fprintf(
			 stdout,
			 "%s:%d memory_usage (%" PRIu64 ") out of bounds\n",
			 __FILE__,
			 __LINE__,
			 (uint64_t) memory_usage );

			goto on_error;
		}
		result = libpff_write_heap_get_number_of_pages(
		          NULL,
		          &number_of_pages,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_get_number_of_pages(
		          heap,
		          NULL,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_get_memory_usage(
		          NULL,
		          &memory_usage,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_get_memory_usage(
		          heap,
		          NULL,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_free(
		          &heap,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "heap",
		 heap );
	}
	/* Test error cases
	 */
	result = libpff_write_heap_initialize(
	          NULL,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	heap = (libpff_write_heap_t *) 0x12345678;

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	heap = NULL;

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          NULL,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xec,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          0,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          3,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "heap",
	 heap );

	result = libpff_write_heap_free(
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	for( mode = LIBPFF_WRITE_HEAP_MODE_MEMORY;
	     mode <= LIBPFF_WRITE_HEAP_MODE_STREAMING;
	     mode++ )
	{
		for( test_number = 0;
		     test_number < number_of_malloc_fail_tests;
		     test_number++ )
		{
			/* Test libpff_write_heap_initialize with malloc failing
			 */
			pff_test_malloc_attempts_before_fail = test_number;

			result = libpff_write_heap_initialize(
			          &heap,
			          file.ndb,
			          NULL,
			          0xbc,
			          mode,
			          &error );

			if( pff_test_malloc_attempts_before_fail != -1 )
			{
				pff_test_malloc_attempts_before_fail = -1;

				if( heap != NULL )
				{
					libpff_write_heap_free(
					 &heap,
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
				 "heap",
				 heap );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );
			}
		}
		/* Test libpff_write_heap_initialize with realloc failing
		 */
		pff_test_realloc_attempts_before_fail = 0;

		result = libpff_write_heap_initialize(
		          &heap,
		          file.ndb,
		          NULL,
		          0xbc,
		          mode,
		          &error );

		if( pff_test_realloc_attempts_before_fail != -1 )
		{
			pff_test_realloc_attempts_before_fail = -1;

			if( heap != NULL )
			{
				libpff_write_heap_free(
				 &heap,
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
			 "heap",
			 heap );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Allocates values of specific sizes and compares the heap identifiers
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_allocate_values(
     libpff_write_heap_t *heap,
     const uint16_t *data_sizes,
     const uint32_t *heap_identifiers,
     int number_of_values )
{
	uint8_t data[ 3580 ];

	libcerror_error_t *error = NULL;
	uint32_t heap_identifier = 0;
	int result               = 0;
	int value_index          = 0;

	for( value_index = 0;
	     value_index < number_of_values;
	     value_index++ )
	{
		pff_test_write_heap_fill_data(
		 data,
		 (size_t) data_sizes[ value_index ],
		 (uint32_t) value_index );

		result = libpff_write_heap_allocate(
		          heap,
		          data,
		          (size_t) data_sizes[ value_index ],
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap_identifier",
		 heap_identifier,
		 heap_identifiers[ value_index ] );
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
	return( 0 );
}

/* Tests the libpff_write_heap_allocate function with a specific mode
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_allocate_with_mode(
     uint8_t mode )
{
	pff_test_write_ltp_file_t file;

	uint8_t data[ 3581 ];

	uint16_t even_data_sizes[ 4 ]      = { 3580, 3580, 992, 1 };
	uint32_t even_heap_identifiers[ 4 ] = { 0x00000020, 0x00000040, 0x00000060, 0x00010020 };
	uint16_t odd_data_sizes[ 4 ]       = { 3580, 3580, 991, 1 };
	uint16_t exceed_data_sizes[ 3 ]    = { 3580, 3580, 993 };
	uint32_t exceed_heap_identifiers[ 3 ] = { 0x00000020, 0x00000040, 0x00010020 };

	libcerror_error_t *error  = NULL;
	libpff_write_heap_t *heap = NULL;
	uint8_t *allocation_data  = NULL;
	size_t allocation_size    = 0;
	size_t data_offset        = 0;
	uint64_t data_identifier  = 0;
	uint32_t allocation_index = 0;
	uint32_t heap_identifier  = 0;
	uint32_t number_of_pages  = 0;
	int result                = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	pff_test_write_heap_fill_data(
	 data,
	 3581,
	 1 );

	/* Test the limits of the data size
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          data,
	          0,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          data,
	          3581,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          NULL,
	          data,
	          1,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          data,
	          1,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->data_size",
	 heap->first_page->data_size,
	 12 );

	/* A page of 12 + 3580 + 3580 + 992 + 4 + ( 2 x 4 ) = 8176 bytes
	 */
	result = pff_test_write_heap_allocate_values(
	          heap,
	          even_data_sizes,
	          even_heap_identifiers,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 1 );

	result = pff_test_write_heap_allocate_values(
	          heap,
	          &( even_data_sizes[ 3 ] ),
	          &( even_heap_identifiers[ 3 ] ),
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 2 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->first_page_is_sealed",
	 heap->first_page_is_sealed,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->block_size",
	 heap->first_page->block_size,
	 8176 );

	/* The page map of the first page: offset 8164, 3 allocations, 0 freed
	 * and the offsets 12, 3592, 7172 and 8164, the fill level is 15
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "page map",
	 memory_compare(
	  &( heap->first_page->data[ 8164 ] ),
	  "\x03\x00\x00\x00\x0c\x00\x08\x0e\x04\x1c\xe4\x1f",
	  12 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "page header",
	 memory_compare(
	  heap->first_page->data,
	  "\xe4\x1f\xec\x7c\x00\x00\x00\x00\x0f\x00\x00\x00",
	  12 ),
	 0 );

	/* A value consisting of 0-byte values
	 */
	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          100,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00010040 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          heap_identifier,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 100 );

	for( data_offset = 0;
	     data_offset < 100;
	     data_offset++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "allocation_data[ data_offset ]",
		 allocation_data[ data_offset ],
		 0 );
	}
	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The data identifier is that of a data array
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier & 2",
	 ( data_identifier & 2 ),
	 (uint64_t) 2 );

	/* Nothing can be allocated after the heap was written
	 */
	result = libpff_write_heap_allocate(
	          heap,
	          data,
	          1,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000020,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_set_user_root(
	          heap,
	          0x00000020,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_seal_first_page(
	          heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* A page of 12 + 3580 + 3580 + 991 + 1 + 4 + ( 2 x 4 ) = 8176 bytes
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_heap_allocate_values(
	          heap,
	          odd_data_sizes,
	          even_heap_identifiers,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->block_size",
	 heap->first_page->block_size,
	 8176 );

	/* The page map of the first page: padding, 3 allocations, 0 freed
	 * and the offsets 12, 3592, 7172 and 8163
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "page map",
	 memory_compare(
	  &( heap->first_page->data[ 8163 ] ),
	  "\x00\x03\x00\x00\x00\x0c\x00\x08\x0e\x04\x1c\xe3\x1f",
	  13 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "page header",
	 memory_compare(
	  heap->first_page->data,
	  "\xe4\x1f\xec\x7c\x00\x00\x00\x00\x0f\x00\x00\x00",
	  12 ),
	 0 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* A value that would make the page 12 + 3580 + 3580 + 993 + 1 + 4 + ( 2 x 4 ) = 8178 bytes
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_heap_allocate_values(
	          heap,
	          exceed_data_sizes,
	          exceed_heap_identifiers,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->block_size",
	 heap->first_page->block_size,
	 7182 );

	/* The fill level of 8176 - 7182 = 994 bytes is 7
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->first_page->data[ 8 ]",
	 heap->first_page->data[ 8 ],
	 0x07 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* A page contains at most 2047 allocations
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( allocation_index = 1;
	     allocation_index <= 4096;
	     allocation_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          data,
		          1,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap_identifier",
		 heap_identifier,
		 ( ( ( ( allocation_index - 1 ) / 2047 ) << 16 ) | ( ( ( ( allocation_index - 1 ) % 2047 ) + 1 ) << 5 ) ) );
	}
	result = libpff_write_heap_get_number_of_pages(
	          heap,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_pages",
	 number_of_pages,
	 3 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 2047 );

	/* 12 + 2047 + 1 + 4 + ( 2 x 2048 )
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->block_size",
	 heap->first_page->block_size,
	 6160 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->current_page->number_of_allocations",
	 heap->current_page->number_of_allocations,
	 2 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_heap_allocate function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_allocate(
     void )
{
	if( pff_test_write_heap_allocate_with_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_heap_allocate_with_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
}

/* Tests the libpff_write_heap_get_allocation, libpff_write_heap_set_user_root
 * and libpff_write_heap_seal_first_page functions with a specific mode
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_get_allocation_with_mode(
     uint8_t mode )
{
	pff_test_write_ltp_file_t file;

	uint8_t data[ 3580 ];

	libcerror_error_t *error  = NULL;
	libpff_write_heap_t *heap = NULL;
	uint8_t *allocation_data  = NULL;
	size_t allocation_size    = 0;
	uint32_t heap_identifier  = 0;
	int allocation_index      = 0;
	int result                = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	pff_test_write_heap_fill_data(
	 data,
	 3580,
	 2 );

	result = libpff_write_heap_allocate(
	          heap,
	          data,
	          8,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          &( data[ 8 ] ),
	          21,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test libpff_write_heap_get_allocation
	 */
	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000040,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_WRITE_HEAP_ASSERT_EQUAL_POINTER(
	 "allocation_data",
	 allocation_data,
	 &( heap->first_page->data[ 20 ] ) );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 21 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "allocation_data",
	 memory_compare(
	  allocation_data,
	  &( data[ 8 ] ),
	  21 ),
	 0 );

	result = libpff_write_heap_get_allocation(
	          NULL,
	          0x00000040,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000040,
	          NULL,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000040,
	          &allocation_data,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	/* A heap identifier with a type, without allocation number,
	 * of an allocation and of a page that do not exist
	 */
	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000041,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000000,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000060,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00010020,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	/* Test libpff_write_heap_set_user_root
	 */
	result = libpff_write_heap_set_user_root(
	          heap,
	          0x00000040,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->user_root",
	 heap->user_root,
	 0x00000040 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "page header",
	 memory_compare(
	  heap->first_page->data,
	  "\x00\x00\xec\xbc\x40\x00\x00\x00\x00\x00\x00\x00",
	  12 ),
	 0 );

	result = libpff_write_heap_set_user_root(
	          NULL,
	          0x00000040,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_set_user_root(
	          heap,
	          0x00000000,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_set_user_root(
	          heap,
	          0x0000005f,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_set_user_root(
	          heap,
	          0x00010020,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->user_root",
	 heap->user_root,
	 0x00000040 );

	/* Test libpff_write_heap_seal_first_page
	 */
	result = libpff_write_heap_seal_first_page(
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_seal_first_page(
	          heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->first_page_is_sealed",
	 heap->first_page_is_sealed,
	 1 );

	/* 12 + 8 + 21 + 1 + 4 + ( 2 x 3 )
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->block_size",
	 heap->first_page->block_size,
	 52 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "page header",
	 memory_compare(
	  heap->first_page->data,
	  "\x2a\x00\xec\xbc\x40\x00\x00\x00\x00\x00\x00\x00",
	  12 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "page map",
	 memory_compare(
	  &( heap->first_page->data[ 41 ] ),
	  "\x00\x02\x00\x00\x00\x0c\x00\x14\x00\x29\x00",
	  11 ),
	 0 );

	result = libpff_write_heap_seal_first_page(
	          heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 1 );

	/* The data of an allocation in a sealed page can be changed,
	 * the next allocation is added to the second page
	 */
	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000020,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 8 );

	allocation_data[ 7 ] = 0xa5;

	result = libpff_write_heap_allocate(
	          heap,
	          data,
	          3000,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00010020 );

	/* In streaming mode only the first page, the current fill map page and
	 * the current page are kept in memory
	 */
	for( allocation_index = 0;
	     allocation_index < 30;
	     allocation_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          data,
		          3000,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00100020 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000020,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "allocation_data[ 7 ]",
	 allocation_data[ 7 ],
	 0xa5 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00100020,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 3000 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00080040,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 3000 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00050020,
	          &allocation_data,
	          &allocation_size,
	          &error );

	if( mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	else
	{
		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "heap->page_identifiers[ 5 ]",
		 (int) heap->page_identifiers[ 5 ],
		 0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "heap->page_identifiers[ 8 ]",
		 (int) heap->page_identifiers[ 8 ],
		 0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "heap->page_identifiers[ 0 ]",
		 (int) heap->page_identifiers[ 0 ],
		 0 );
	}
	/* The fill levels of the pages 1 to 7: 2 + ( 2 x 3000 ) + 4 + ( 2 x 3 ) = 6012,
	 * 8176 - 6012 = 2164 is level 2
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "page header",
	 memory_compare(
	  heap->first_page->data,
	  "\x2a\x00\xec\xbc\x40\x00\x00\x00\x20\x22\x22\x22",
	  12 ),
	 0 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_heap_get_allocation, libpff_write_heap_set_user_root
 * and libpff_write_heap_seal_first_page functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_get_allocation(
     void )
{
	if( pff_test_write_heap_get_allocation_with_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_heap_get_allocation_with_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
}

/* Tests the fill levels of two heaps of 2 pages with a specific mode:
 * 09 00 00 00 for blocks with 366 and 7656 remaining bytes and
 * 49 00 00 00 for blocks with 298 and 1716 remaining bytes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_fill_levels_with_mode(
     uint8_t mode )
{
	pff_test_write_ltp_file_t file;

	uint16_t data_sizes[ 2 ][ 5 ] = {
		{ 3580, 3580, 626, 510, 0 },
		{ 3580, 3580, 694, 3580, 2868 } };

	uint32_t heap_identifiers[ 5 ] = {
		0x00000020, 0x00000040, 0x00000060, 0x00010020, 0x00010040 };

	uint16_t block_sizes[ 2 ][ 2 ] = {
		{ 8176 - 366, 8176 - 7656 },
		{ 8176 - 298, 8176 - 1716 } };

	uint8_t fill_levels[ 2 ] = {
		0x09, 0x49 };

	libcerror_error_t *error  = NULL;
	libpff_write_heap_t *heap = NULL;
	int result                = 0;
	int test_index            = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( test_index = 0;
	     test_index < 2;
	     test_index++ )
	{
		result = libpff_write_heap_initialize(
		          &heap,
		          file.ndb,
		          NULL,
		          0xbc,
		          mode,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_heap_allocate_values(
		          heap,
		          data_sizes[ test_index ],
		          heap_identifiers,
		          ( test_index == 0 ) ? 4 : 5 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* Seal the last page without writing the heap,
		 * the first page is kept in memory in both modes
		 */
		result = libpff_write_heap_seal_page(
		          heap,
		          1,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "heap->first_page->block_size",
		 heap->first_page->block_size,
		 block_sizes[ test_index ][ 0 ] );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "heap->current_page->block_size",
		 heap->current_page->block_size,
		 block_sizes[ test_index ][ 1 ] );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->first_page->data[ 8 ]",
		 heap->first_page->data[ 8 ],
		 fill_levels[ test_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "fill levels",
		 memory_compare(
		  &( heap->first_page->data[ 9 ] ),
		  "\x00\x00\x00",
		  3 ),
		 0 );

		result = libpff_write_heap_free(
		          &heap,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the fill levels of two heaps of 2 pages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_fill_levels(
     void )
{
	if( pff_test_write_heap_fill_levels_with_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_heap_fill_levels_with_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
}

/* Writes a heap with a property context of values of pseudo random sizes
 * as the data of a node
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_write_node(
     libpff_write_ndb_t *ndb,
     pff_test_write_heap_node_t *node,
     uint8_t mode,
     uint32_t number_of_pages,
     uint8_t seal_first_page,
     uint32_t seed )
{
	uint8_t data[ 3580 ];
	uint8_t key[ 2 ];
	uint8_t value[ 6 ];

	libcerror_error_t *error                      = NULL;
	libpff_write_bth_t *bth                       = NULL;
	libpff_write_heap_t *heap                     = NULL;
	pff_test_write_heap_allocation_t *allocations = NULL;
	uint8_t *allocation_data                      = NULL;
	void *reallocation                            = NULL;
	size_t allocation_size                        = 0;
	size_t data_size                              = 0;
	uint64_t data_identifier                      = 0;
	uint32_t heap_identifier                      = 0;
	uint32_t random_state                         = 0;
	uint32_t safe_number_of_pages                 = 0;
	int allocations_capacity                      = 0;
	int number_of_allocations                     = 0;
	int number_of_trailing_values                 = 0;
	int result                                    = 0;

	random_state = seed;

	result = libpff_write_heap_initialize(
	          &heap,
	          ndb,
	          NULL,
	          0xbc,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The property context, the header of its b-tree-on-heap is the user root
	 */
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_get_header_identifier(
	          bth,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00000020 );

	result = libpff_write_heap_set_user_root(
	          heap,
	          heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	if( seal_first_page != 0 )
	{
		result = libpff_write_heap_seal_first_page(
		          heap,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Values of pseudo random sizes until the heap has the number of pages,
	 * followed by 4 small values, every value is the value of a property
	 * 0x1000 ... of type binary data
	 */
	while( number_of_trailing_values < 4 )
	{
		result = libpff_write_heap_get_number_of_pages(
		          heap,
		          &safe_number_of_pages,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		if( safe_number_of_pages >= number_of_pages )
		{
			data_size = 1 + ( pff_test_write_heap_get_random_value(
			                   &random_state ) % 60 );

			number_of_trailing_values++;
		}
		else if( ( pff_test_write_heap_get_random_value(
		            &random_state ) % 8 ) == 0 )
		{
			data_size = 1 + ( pff_test_write_heap_get_random_value(
			                   &random_state ) % 40 );
		}
		else
		{
			data_size = 1 + ( pff_test_write_heap_get_random_value(
			                   &random_state ) % 3580 );
		}
		if( number_of_allocations >= allocations_capacity )
		{
			allocations_capacity += 1024;

			reallocation = memory_reallocate(
			                allocations,
			                sizeof( pff_test_write_heap_allocation_t ) * allocations_capacity );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "reallocation",
			 reallocation );

			allocations = (pff_test_write_heap_allocation_t *) reallocation;
		}
		allocations[ number_of_allocations ].seed      = seed ^ ( (uint32_t) number_of_allocations * 2654435761UL );
		allocations[ number_of_allocations ].data_size = (uint16_t) data_size;

		pff_test_write_heap_fill_data(
		 data,
		 data_size,
		 allocations[ number_of_allocations ].seed );

		result = libpff_write_heap_allocate(
		          heap,
		          data,
		          data_size,
		          &( allocations[ number_of_allocations ].identifier ),
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		/* The value that was added last is in the current page
		 */
		result = libpff_write_heap_get_allocation(
		          heap,
		          allocations[ number_of_allocations ].identifier,
		          &allocation_data,
		          &allocation_size,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "allocation_size",
		 allocation_size,
		 data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "allocation_data",
		 memory_compare(
		  allocation_data,
		  data,
		  data_size ),
		 0 );

		byte_stream_copy_from_uint16_little_endian(
		 key,
		 (uint16_t) ( 0x1000 + number_of_allocations ) );

		value[ 0 ] = 0x02;
		value[ 1 ] = 0x01;

		byte_stream_copy_from_uint32_little_endian(
		 &( value[ 2 ] ),
		 allocations[ number_of_allocations ].identifier );

		result = libpff_write_bth_append_record(
		          bth,
		          key,
		          value,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		number_of_allocations++;
	}
	/* The last page has room for the arrays that are allocated
	 * when the b-tree-on-heap is finalized
	 */
	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_get_number_of_pages(
	          heap,
	          &safe_number_of_pages,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "safe_number_of_pages",
	 safe_number_of_pages,
	 number_of_pages );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* A heap of 1 page is stored in a data block otherwise in a data array
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier & 2",
	 ( data_identifier & 2 ),
	 (uint64_t) ( ( number_of_pages == 1 ) ? 0 : 2 ) );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          0x02,
	          &( node->identifier ),
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          node->identifier,
	          0,
	          data_identifier,
	          0,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	node->seed                  = seed;
	node->number_of_pages       = number_of_pages;
	node->first_page_is_sealed  = seal_first_page;
	node->allocations           = allocations;
	node->number_of_allocations = number_of_allocations;

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( allocations != NULL )
	{
		memory_free(
		 allocations );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	return( 0 );
}

/* Reads the heap of a node using the read functions of the library
 * and compares the property context, the values and the pages
 * The number of pages with padding before the page map is added to
 * the number of padded pages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_check_node(
     pff_test_write_ltp_file_t *file,
     pff_test_write_heap_node_t *node,
     int *number_of_padded_pages )
{
	uint8_t data[ 3580 ];
	uint8_t first_page_header[ 12 ];
	uint8_t fill_map_page_header[ 66 ];

	libcerror_error_t *error                         = NULL;
	libpff_data_block_t *data_block                  = NULL;
	libpff_internal_record_entry_t *record_entry     = NULL;
	libpff_table_t *table                            = NULL;
	pff_test_write_heap_allocation_t *allocation     = NULL;
	uint8_t *expected_fill_levels                    = NULL;
	uint8_t *value_data                              = NULL;
	size_t block_size                                = 0;
	size_t data_offset                               = 0;
	size_t page_map_end_offset                       = 0;
	size_t page_map_offset                           = 0;
	size_t value_data_size                           = 0;
	uint32_t page_index                              = 0;
	uint32_t value_32bit                             = 0;
	uint16_t end_offset                              = 0;
	uint16_t expected_page_header_size               = 0;
	uint16_t number_of_values                        = 0;
	uint16_t start_offset                            = 0;
	uint16_t value_16bit                             = 0;
	uint16_t value_index                             = 0;
	uint8_t fill_level                               = 0;
	int entry_index                                  = 0;
	int number_of_elements                           = 0;
	int number_of_entries                            = 0;
	int number_of_record_sets                        = 0;
	int result                                       = 0;

	result = pff_test_write_ltp_file_read_table(
	          file,
	          node->identifier,
	          &table,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* Check the property context
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table->header->type",
	 table->header->type,
	 0xbc );

	result = libpff_table_get_number_of_record_sets(
	          table,
	          &number_of_record_sets,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_record_sets",
	 number_of_record_sets,
	 1 );

	result = libpff_table_get_number_of_entries(
	          table,
	          &number_of_entries,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 node->number_of_allocations );

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		allocation = &( node->allocations[ entry_index ] );

		result = libpff_table_get_record_entry_by_index(
		          table,
		          0,
		          entry_index,
		          (libpff_record_entry_t **) &record_entry,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "record_entry->identifier.entry_type",
		 record_entry->identifier.entry_type,
		 (uint32_t) ( 0x1000 + entry_index ) );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "record_entry->identifier.value_type",
		 record_entry->identifier.value_type,
		 (uint32_t) 0x0102 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "record_entry->value_data_size",
		 record_entry->value_data_size,
		 (size_t) allocation->data_size );

		pff_test_write_heap_fill_data(
		 data,
		 (size_t) allocation->data_size,
		 allocation->seed );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "record_entry->value_data",
		 memory_compare(
		  record_entry->value_data,
		  data,
		  (size_t) allocation->data_size ),
		 0 );

		/* Read the value by its heap identifier
		 */
		result = libpff_table_get_value_data_by_reference(
		          table,
		          file->io_handle,
		          file->file_io_handle,
		          allocation->identifier,
		          &value_data,
		          &value_data_size,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "value_data_size",
		 value_data_size,
		 (size_t) allocation->data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "value_data",
		 memory_compare(
		  value_data,
		  data,
		  (size_t) allocation->data_size ),
		 0 );
	}
	/* Check the pages
	 */
	result = libfdata_list_get_number_of_elements(
	          table->descriptor_data_list,
	          &number_of_elements,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_elements",
	 number_of_elements,
	 (int) node->number_of_pages );

	expected_fill_levels = (uint8_t *) memory_allocate(
	                                    sizeof( uint8_t ) * node->number_of_pages );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "expected_fill_levels",
	 expected_fill_levels );

	/* Read the pages in reverse order so that the header that contains
	 * the fill level of a page is read after the page
	 */
	page_index = node->number_of_pages;

	while( page_index > 0 )
	{
		page_index--;

		result = libfdata_list_get_element_value_by_index(
		          table->descriptor_data_list,
		          (intptr_t *) file->file_io_handle,
		          (libfdata_cache_t *) table->descriptor_data_cache,
		          (int) page_index,
		          (intptr_t **) &data_block,
		          0,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block",
		 data_block );

		block_size = (size_t) data_block->uncompressed_data_size;

		if( page_index == 0 )
		{
			expected_page_header_size = 12;
		}
		else if( ( page_index >= 8 )
		      && ( ( ( page_index - 8 ) % 128 ) == 0 ) )
		{
			expected_page_header_size = 66;
		}
		else
		{
			expected_page_header_size = 2;
		}
		if( ( block_size < (size_t) ( expected_page_header_size + 6 ) )
		 || ( block_size > 8176 ) )
		{
			fprintf(
			 stdout,
			 "%s:%d block size of page: %" PRIu32 " out of bounds\n",
			 __FILE__,
			 __LINE__,
			 page_index );

			goto on_error;
		}
		byte_stream_copy_to_uint16_little_endian(
		 data_block->data,
		 value_16bit );

		page_map_offset = (size_t) value_16bit;

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "page_map_offset % 2",
		 page_map_offset % 2,
		 (size_t) 0 );

		if( ( page_map_offset < (size_t) expected_page_header_size )
		 || ( page_map_offset > ( block_size - 6 ) ) )
		{
			fprintf(
			 stdout,
			 "%s:%d page map offset of page: %" PRIu32 " out of bounds\n",
			 __FILE__,
			 __LINE__,
			 page_index );

			goto on_error;
		}
		byte_stream_copy_to_uint16_little_endian(
		 &( data_block->data[ page_map_offset ] ),
		 number_of_values );

		byte_stream_copy_to_uint16_little_endian(
		 &( data_block->data[ page_map_offset + 2 ] ),
		 value_16bit );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "number of freed values",
		 value_16bit,
		 0 );

		if( ( number_of_values == 0 )
		 || ( number_of_values > 2047 ) )
		{
			fprintf(
			 stdout,
			 "%s:%d number of values of page: %" PRIu32 " out of bounds\n",
			 __FILE__,
			 __LINE__,
			 page_index );

			goto on_error;
		}
		page_map_end_offset = page_map_offset + 4 + ( 2 * ( (size_t) number_of_values + 1 ) );

		/* The block of the last page ends with the page map, the block of
		 * every other page is filled with 0-byte values up to the maximum
		 * data size of a block, as written by Outlook
		 */
		if( page_index == ( node->number_of_pages - 1 ) )
		{
			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "block_size",
			 block_size,
			 page_map_end_offset );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "block_size",
			 block_size,
			 (size_t) 8176 );

			if( page_map_end_offset > block_size )
			{
				fprintf(
				 stdout,
				 "%s:%d page map of page: %" PRIu32 " out of bounds\n",
				 __FILE__,
				 __LINE__,
				 page_index );

				goto on_error;
			}
			for( data_offset = page_map_end_offset;
			     data_offset < block_size;
			     data_offset++ )
			{
				if( data_block->data[ data_offset ] != 0 )
				{
					fprintf(
					 stdout,
					 "%s:%d fill byte: %" PRIzd " of page: %" PRIu32 " is not 0\n",
					 __FILE__,
					 __LINE__,
					 data_offset,
					 page_index );

					goto on_error;
				}
			}
		}

		/* The values directly follow the header and each other
		 */
		start_offset = expected_page_header_size;

		for( value_index = 0;
		     value_index <= number_of_values;
		     value_index++ )
		{
			byte_stream_copy_to_uint16_little_endian(
			 &( data_block->data[ page_map_offset + 4 + ( 2 * (size_t) value_index ) ] ),
			 end_offset );

			if( value_index == 0 )
			{
				PFF_TEST_ASSERT_EQUAL_UINT16(
				 "offset of first value",
				 end_offset,
				 expected_page_header_size );
			}
			else if( ( end_offset <= start_offset )
			      || ( ( end_offset - start_offset ) > 3580 ) )
			{
				fprintf(
				 stdout,
				 "%s:%d offset of value: %" PRIu16 " of page: %" PRIu32 " out of bounds\n",
				 __FILE__,
				 __LINE__,
				 value_index,
				 page_index );

				goto on_error;
			}
			start_offset = end_offset;
		}
		/* The page map directly follows the last value or a single padding byte
		 */
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "page_map_offset",
		 page_map_offset,
		 ( ( (size_t) end_offset + 1 ) & ~( (size_t) 1 ) ) );

		if( ( end_offset % 2 ) != 0 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "padding",
			 data_block->data[ end_offset ],
			 0 );

			*number_of_padded_pages += 1;
		}
		/* The fill level is that of the space behind the page map
		 */
		expected_fill_levels[ page_index ] = pff_test_write_heap_get_expected_fill_level(
		                                      page_map_end_offset );

		/* Check the fill levels in the header of a fill map page or of the first page
		 */
		if( expected_page_header_size == 66 )
		{
			memory_copy(
			 fill_map_page_header,
			 data_block->data,
			 66 );

			for( value_index = 0;
			     value_index < 128;
			     value_index++ )
			{
				fill_level = fill_map_page_header[ 2 + ( value_index / 2 ) ];

				if( ( value_index % 2 ) != 0 )
				{
					fill_level >>= 4;
				}
				fill_level &= 0x0f;

				if( ( page_index + value_index ) >= node->number_of_pages )
				{
					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "fill level of page that does not exist",
					 fill_level,
					 0 );
				}
				else if( fill_level != expected_fill_levels[ page_index + value_index ] )
				{
					fprintf(
					 stdout,
					 "%s:%d fill level of page: %" PRIu32 " (%" PRIu8 ") != %" PRIu8 "\n",
					 __FILE__,
					 __LINE__,
					 page_index + value_index,
					 fill_level,
					 expected_fill_levels[ page_index + value_index ] );

					goto on_error;
				}
			}
		}
		else if( expected_page_header_size == 12 )
		{
			memory_copy(
			 first_page_header,
			 data_block->data,
			 12 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "signature",
			 first_page_header[ 2 ],
			 0xec );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "client signature",
			 first_page_header[ 3 ],
			 0xbc );

			byte_stream_copy_to_uint32_little_endian(
			 &( first_page_header[ 4 ] ),
			 value_32bit );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "user root",
			 value_32bit,
			 0x00000020 );

			for( value_index = 0;
			     value_index < 8;
			     value_index++ )
			{
				fill_level = first_page_header[ 8 + ( value_index / 2 ) ];

				if( ( value_index % 2 ) != 0 )
				{
					fill_level >>= 4;
				}
				fill_level &= 0x0f;

				if( (uint32_t) value_index >= node->number_of_pages )
				{
					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "fill level of page that does not exist",
					 fill_level,
					 0 );
				}
				else if( fill_level != expected_fill_levels[ value_index ] )
				{
					fprintf(
					 stdout,
					 "%s:%d fill level of page: %" PRIu16 " (%" PRIu8 ") != %" PRIu8 "\n",
					 __FILE__,
					 __LINE__,
					 value_index,
					 fill_level,
					 expected_fill_levels[ value_index ] );

					goto on_error;
				}
			}
			/* A sealed first page contains the header of the b-tree-on-heap
			 * of the property context and the page map
			 */
			if( node->first_page_is_sealed != 0 )
			{
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "page_map_end_offset",
				 page_map_end_offset,
				 (size_t) ( 12 + 8 + 4 + ( 2 * 2 ) ) );
			}
		}
	}
	memory_free(
	 expected_fill_levels );

	expected_fill_levels = NULL;

	result = libpff_table_free(
	          &table,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( expected_fill_levels != NULL )
	{
		memory_free(
		 expected_fill_levels );
	}
	if( table != NULL )
	{
		libpff_table_free(
		 &table,
		 NULL );
	}
	return( 0 );
}

/* Tests writing a file of heaps of 1, 2, 8, 9, 136, 137, 300 and 1030 pages in
 * memory mode and in streaming mode with a specific encryption type and
 * reading the heaps using the read functions of the library
 * The pages of a heap of 1030 pages are stored in a data array of data arrays
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_file_with_encryption_type(
     uint8_t encryption_type,
     const char *encryption_type_name )
{
	char filename[ 1024 ];

	pff_test_write_ltp_file_t file;
	pff_test_write_heap_node_t nodes[ PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES ];

	uint32_t numbers_of_pages[ 9 ] = {
		1, 2, 8, 9, 136, 137, 300, 20, 1030 };

	libcerror_error_t *error   = NULL;
	int node_index             = 0;
	int number_of_padded_pages = 0;
	int print_count            = 0;
	int result                 = 0;

	memory_set(
	 nodes,
	 0,
	 sizeof( pff_test_write_heap_node_t ) * PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES );

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	print_count = narrow_string_snprintf(
	               filename,
	               sizeof( filename ),
	               "%s%spff_test_write_heap.%s.pst",
	               ( pff_test_write_heap_output_directory != NULL ) ? pff_test_write_heap_output_directory : "",
	               ( pff_test_write_heap_output_directory != NULL ) ? "/" : "",
	               encryption_type_name );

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

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The heaps of 20 pages have a sealed first page
	 */
	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES;
	     node_index++ )
	{
		result = pff_test_write_heap_write_node(
		          file.ndb,
		          &( nodes[ node_index ] ),
		          ( ( node_index % 2 ) == 0 ) ? LIBPFF_WRITE_HEAP_MODE_MEMORY : LIBPFF_WRITE_HEAP_MODE_STREAMING,
		          numbers_of_pages[ node_index / 2 ],
		          ( ( node_index / 2 ) == 7 ) ? 1 : 0,
		          (uint32_t) ( 1000 + ( node_index / 2 ) ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = pff_test_write_ltp_file_open_read(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES;
	     node_index++ )
	{
		result = pff_test_write_heap_check_node(
		          &file,
		          &( nodes[ node_index ] ),
		          &number_of_padded_pages );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* About half of the pages have padding before the page map
	 */
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_padded_pages",
	 number_of_padded_pages,
	 400 );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_run_validator(
	          filename,
	          "ltp",
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_heap_output_directory == NULL )
	{
		remove(
		 filename );
	}
	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES;
	     node_index++ )
	{
		if( nodes[ node_index ].allocations != NULL )
		{
			memory_free(
			 nodes[ node_index ].allocations );
		}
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

	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_HEAP_NUMBER_OF_NODES;
	     node_index++ )
	{
		if( nodes[ node_index ].allocations != NULL )
		{
			memory_free(
			 nodes[ node_index ].allocations );
		}
	}
	return( 0 );
}

/* Tests writing a file of heaps without encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_file_none(
     void )
{
	return( pff_test_write_heap_file_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE,
	         "none" ) );
}

/* Tests writing a file of heaps with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_file_compressible(
     void )
{
	return( pff_test_write_heap_file_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	         "compressible" ) );
}

/* Tests the memory usage of a heap in streaming mode and the maximum number of pages
 * The memory usage must remain below 40 KiB and 8 bytes per page
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_streaming_memory_usage(
     void )
{
	uint8_t data[ 8 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_heap_t *heap        = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	size64_t maximum_memory_usage    = 0;
	size64_t memory_usage            = 0;
	uint64_t data_identifier         = 0;
	uint64_t number_of_entries       = 0;
	uint32_t heap_identifier         = 0;
	uint32_t number_of_pages         = 0;
	uint32_t page_index              = 0;
	uint32_t random_state            = 7;
	uint32_t value_index             = 0;
	uint32_t values_per_page         = 0;
	uint16_t page_header_size        = 0;
	int result                       = 0;

	result = pff_test_write_heap_discard_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          0,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          ndb,
	          NULL,
	          0x7c,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	memory_set(
	 data,
	 0xa5,
	 8 );

	/* Fill the maximum number of pages
	 * Most pages are filled with 3 values after which no other value fits
	 * The first page, the fill map pages, the pages that follow these and some
	 * other pages are filled with the maximum number of values, which need
	 * the largest amount of memory, the last page contains 2 values
	 */
	for( page_index = 0;
	     page_index < 65536;
	     page_index++ )
	{
		result = libpff_write_heap_get_page_header_size(
		          page_index,
		          &page_header_size,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		if( page_index == 65535 )
		{
			values_per_page = 2;
		}
		else if( ( page_index < 2 )
		      || ( ( ( page_index % 128 ) >= 8 ) && ( ( page_index % 128 ) <= 9 ) )
		      || ( ( pff_test_write_heap_get_random_value(
		              &random_state ) % 64 ) == 0 ) )
		{
			values_per_page = 2047;
		}
		else
		{
			values_per_page = 3;
		}
		for( value_index = 0;
		     value_index < values_per_page;
		     value_index++ )
		{
			if( values_per_page == 2047 )
			{
				result = libpff_write_heap_allocate(
				          heap,
				          data,
				          1 + ( value_index % 2 ),
				          &heap_identifier,
				          &error );
			}
			else
			{
				/* A page of 8174 bytes in which no other value fits
				 */
				result = libpff_write_heap_allocate(
				          heap,
				          NULL,
				          ( value_index < 2 ) ? 3580 : (size_t) ( 1002 - page_header_size ),
				          &heap_identifier,
				          &error );
			}
			PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "heap_identifier",
			 heap_identifier,
			 ( ( page_index << 16 ) | ( ( value_index + 1 ) << 5 ) ) );

			if( ( value_index == 0 )
			 || ( value_index == 2046 ) )
			{
				result = libpff_write_heap_get_memory_usage(
				          heap,
				          &memory_usage,
				          &error );

				PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
				 result,
				 error );

				if( memory_usage > ( (size64_t) ( 40 * 1024 ) + ( 8 * ( (size64_t) page_index + 1 ) ) ) )
				{
					fprintf(
					 stdout,
					 "%s:%d memory_usage (%" PRIu64 ") of %" PRIu32 " pages exceeds maximum\n",
					 __FILE__,
					 __LINE__,
					 (uint64_t) memory_usage,
					 page_index + 1 );

					goto on_error;
				}
				if( memory_usage > maximum_memory_usage )
				{
					maximum_memory_usage = memory_usage;
				}
			}
		}
		if( page_index == 59999 )
		{
			/* 60000 pages need less than 40 KiB + 480000 bytes
			 */
			if( maximum_memory_usage > ( (size64_t) ( 40 * 1024 ) + 480000 ) )
			{
				fprintf(
				 stdout,
				 "%s:%d maximum_memory_usage (%" PRIu64 ") exceeds maximum\n",
				 __FILE__,
				 __LINE__,
				 (uint64_t) maximum_memory_usage );

				goto on_error;
			}
		}
	}
	result = libpff_write_heap_get_number_of_pages(
	          heap,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_pages",
	 number_of_pages,
	 65536 );

	/* 3 pages were kept in memory with the maximum number of values
	 */
	if( maximum_memory_usage < (size64_t) ( 3 * ( 8176 + 4096 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d maximum_memory_usage (%" PRIu64 ") less than expected\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) maximum_memory_usage );

		goto on_error;
	}
	/* A value that needs page 65536 cannot be allocated,
	 * this does not change the heap or the NDB
	 */
	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 65536 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->current_page->is_sealed",
	 heap->current_page->is_sealed,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          10,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0xffff0060 );

	/* The pages 65416 to 65534 were written, the pages 0, 65416 and 65535 are in memory
	 */
	number_of_entries = ndb->block_index->number_of_entries;

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_entries",
	 number_of_entries,
	 (uint64_t) 65533 );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* 65536 pages are stored in 65 data arrays and a data array of data arrays
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) ( 65536 + 65 + 1 ) );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier & 2",
	 ( data_identifier & 2 ),
	 (uint64_t) 2 );

	result = libpff_write_heap_get_memory_usage(
	          heap,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The pages are no longer in memory
	 */
	if( memory_usage > ( (size64_t) 1024 + ( 8 * (size64_t) ( 65536 + 128 ) ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d memory_usage (%" PRIu64 ") exceeds maximum\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) memory_usage );

		goto on_error;
	}
	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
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

/* Tests the memory usage of a heap in memory mode
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_memory_usage(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error  = NULL;
	libpff_write_heap_t *heap = NULL;
	size64_t memory_usage     = 0;
	uint64_t data_identifier  = 0;
	uint32_t heap_identifier  = 0;
	int result                = 0;
	int value_index           = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( value_index = 0;
	     value_index < 200;
	     value_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          NULL,
		          3580,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 100 );

	result = libpff_write_heap_get_memory_usage(
	          heap,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	if( ( memory_usage < (size64_t) ( 100 * 8176 ) )
	 || ( memory_usage > (size64_t) ( 100 * 8400 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d memory_usage (%" PRIu64 ") out of bounds\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) memory_usage );

		goto on_error;
	}
	/* In memory mode no block is written before the heap is written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	result = libpff_write_heap_write(
	          NULL,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_write(
	          heap,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The blocks of the pages are written in the order of the pages,
	 * followed by the data array
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 101 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 (uint64_t) ( ( 101 * 4 ) | 2 ) );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests a heap with a transaction and a heap with a write that fails with a specific mode
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_transaction_with_mode(
     uint8_t mode )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                = NULL;
	libpff_write_heap_t *heap               = NULL;
	libpff_write_transaction_t *transaction = NULL;
	uint64_t data_identifier                = 0;
	uint32_t heap_identifier                = 0;
	int result                              = 0;
	int value_index                         = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The blocks of a heap with a transaction are removed by a rollback
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          transaction,
	          0xbc,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( value_index = 0;
	     value_index < 600;
	     value_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          NULL,
		          3580,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 301 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_deleted_entries",
	 file.ndb->block_index->number_of_deleted_entries,
	 (uint64_t) 0 );

	result = libpff_write_ndb_rollback(
	          file.ndb,
	          transaction,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The blocks are at the end of the file: they are removed from the block index
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_deleted_entries",
	 file.ndb->block_index->number_of_deleted_entries,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	/* A write that fails changes the state of the NDB into failed
	 * The 300 pages of the heap exceed the buffer of the write IO
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          transaction,
	          0xbc,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file.file_io_handle,
	          0,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = 1;

	for( value_index = 0;
	     value_index < 600;
	     value_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          NULL,
		          3580,
		          &heap_identifier,
		          &error );

		if( result != 1 )
		{
			break;
		}
	}
	if( mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_heap_write(
		          heap,
		          &data_identifier,
		          &error );
	}
	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "file.ndb->state",
	 file.ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	/* Values that fit in the current page can still be allocated
	 */
	if( mode == LIBPFF_WRITE_HEAP_MODE_STREAMING )
	{
		for( value_index = 0;
		     value_index < 4;
		     value_index++ )
		{
			result = libpff_write_heap_allocate(
			          heap,
			          NULL,
			          3580,
			          &heap_identifier,
			          &error );

			if( result != 1 )
			{
				break;
			}
		}
		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );
	}
	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_transaction_free(
	          &transaction,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests a heap with a transaction and a heap with a write that fails
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_transaction(
     void )
{
	if( pff_test_write_heap_transaction_with_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_heap_transaction_with_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
}

/* Tests the libpff_write_heap_get_data_size function
 * The data size is that of the node: every page but the last one is
 * a block of 8176 bytes, the last page ends with its page map
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_get_data_size_with_mode(
     uint8_t mode )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error  = NULL;
	libpff_write_heap_t *heap = NULL;
	uint64_t data_identifier  = 0;
	uint64_t data_size        = 0;
	uint32_t heap_identifier  = 0;
	uint16_t block_data_size  = 0;
	int result                = 0;
	int test_index            = 0;
	int value_index           = 0;

	/* The number of values and their size, the expected data size:
	 * a page of 12 + 100 bytes and a page map of 4 + 2 x 2 bytes,
	 * a page of 12 + 101 bytes, 1 byte of padding and the page map,
	 * 2 pages of 2 values, a page of 2 + 3580 bytes and the page map
	 */
	static const uint64_t tests[ 3 ][ 3 ] = {
		{ 1, 100, 120 },
		{ 1, 101, 122 },
		{ 5, 3580, ( 2 * 8176 ) + 3590 } };

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		result = libpff_write_heap_initialize(
		          &heap,
		          file.ndb,
		          NULL,
		          0xbc,
		          mode,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		for( value_index = 0;
		     value_index < (int) tests[ test_index ][ 0 ];
		     value_index++ )
		{
			result = libpff_write_heap_allocate(
			          heap,
			          NULL,
			          (size_t) tests[ test_index ][ 1 ],
			          &heap_identifier,
			          &error );

			PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
			 result,
			 error );
		}
		/* Before the heap is written the data size is only known in memory mode
		 */
		data_size = 0;

		result = libpff_write_heap_get_data_size(
		          heap,
		          &data_size,
		          &error );

		if( mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
		{
			PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "data_size",
			 data_size,
			 tests[ test_index ][ 2 ] );
		}
		else
		{
			PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
			 result,
			 error );
		}
		result = libpff_write_heap_get_data_size(
		          NULL,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_get_data_size(
		          heap,
		          NULL,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_write(
		          heap,
		          &data_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		data_size = 0;

		result = libpff_write_heap_get_data_size(
		          heap,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_size",
		 data_size,
		 tests[ test_index ][ 2 ] );

		/* The data size of a heap of a single page is that of its block
		 */
		if( tests[ test_index ][ 0 ] == 1 )
		{
			result = libpff_write_block_index_get_data_size_by_identifier(
			          file.ndb->block_index,
			          data_identifier,
			          &block_data_size,
			          &error );

			PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "block_data_size",
			 (uint64_t) block_data_size,
			 tests[ test_index ][ 2 ] );
		}
		result = libpff_write_heap_free(
		          &heap,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_heap_get_data_size function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_get_data_size(
     void )
{
	if( pff_test_write_heap_get_data_size_with_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_heap_get_data_size_with_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
}

/* Creates a heap in memory mode for the rollback tests and writes it
 * The heap consists of 4 values, optionally the sealing of the first page,
 * and a number of values, 1000 values are stored in more than 137 pages
 * If the number of values to remove is not -1 the heap is marked after
 * the first 4 values, that number of values is allocated and removed again
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_rollback_create_heap(
     libpff_write_heap_t **heap,
     libpff_write_ndb_t *ndb,
     uint8_t seal_first_page,
     int number_of_values_to_remove,
     int number_of_values )
{
	uint8_t data[ 3580 ];

	libpff_write_heap_mark_t mark;

	uint16_t data_sizes[ 5 ]            = { 3580, 1, 1000, 7, 2222 };

	libcerror_error_t *error            = NULL;
	libpff_write_heap_page_t *page      = NULL;
	size_t data_size                    = 0;
	uint64_t data_identifier            = 0;
	uint32_t expected_heap_identifier   = 0;
	uint32_t heap_identifier            = 0;
	uint32_t number_of_pages            = 0;
	uint32_t user_root                  = 0;
	uint16_t page_data_size             = 0;
	uint16_t page_number_of_allocations = 0;
	int result                          = 0;
	int value_index                     = 0;

	result = libpff_write_heap_initialize(
	          heap,
	          ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	for( value_index = 0;
	     value_index < 4;
	     value_index++ )
	{
		data_size = (size_t) 8 + ( 100 * value_index );

		pff_test_write_heap_fill_data(
		 data,
		 data_size,
		 (uint32_t) value_index );

		result = libpff_write_heap_allocate(
		          *heap,
		          data,
		          data_size,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		if( value_index == 0 )
		{
			user_root = heap_identifier;
		}
	}
	result = libpff_write_heap_set_user_root(
	          *heap,
	          user_root,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	if( seal_first_page != 0 )
	{
		result = libpff_write_heap_seal_first_page(
		          *heap,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	if( number_of_values_to_remove != -1 )
	{
		page                       = ( *heap )->current_page;
		number_of_pages            = ( *heap )->number_of_pages;
		page_data_size             = page->data_size;
		page_number_of_allocations = page->number_of_allocations;

		result = libpff_write_heap_get_mark(
		          *heap,
		          &mark,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "mark.number_of_pages",
		 mark.number_of_pages,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "mark.data_size",
		 mark.data_size,
		 page_data_size );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "mark.number_of_allocations",
		 mark.number_of_allocations,
		 4 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "mark.is_sealed",
		 mark.is_sealed,
		 seal_first_page );

		for( value_index = 0;
		     value_index < number_of_values_to_remove;
		     value_index++ )
		{
			data_size = (size_t) data_sizes[ value_index % 5 ];

			pff_test_write_heap_fill_data(
			 data,
			 data_size,
			 (uint32_t) ( 0x8000 + value_index ) );

			result = libpff_write_heap_allocate(
			          *heap,
			          data,
			          data_size,
			          &heap_identifier,
			          &error );

			PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
			 result,
			 error );
		}
		if( number_of_values_to_remove >= 1000 )
		{
			/* The values are stored in more than 137 pages,
			 * which includes two pages with a fill map (HNBITMAPHDR)
			 */
			if( ( *heap )->number_of_pages <= 137 )
			{
				fprintf(
				 stdout,
				 "%s:%d number of pages: %" PRIu32 " is too small\n",
				 __FILE__,
				 __LINE__,
				 ( *heap )->number_of_pages );

				goto on_error;
			}
		}
		result = libpff_write_heap_rollback(
		          *heap,
		          &mark,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap->number_of_pages",
		 ( *heap )->number_of_pages,
		 number_of_pages );

		PFF_TEST_WRITE_HEAP_ASSERT_EQUAL_POINTER(
		 "heap->current_page",
		 ( *heap )->current_page,
		 page );

		PFF_TEST_WRITE_HEAP_ASSERT_EQUAL_POINTER(
		 "heap->first_page",
		 ( *heap )->first_page,
		 page );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "page->data_size",
		 page->data_size,
		 page_data_size );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "page->number_of_allocations",
		 page->number_of_allocations,
		 page_number_of_allocations );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "page->is_sealed",
		 page->is_sealed,
		 seal_first_page );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->first_page_is_sealed",
		 ( *heap )->first_page_is_sealed,
		 seal_first_page );

		/* The mark remains valid, removing nothing has no effect
		 */
		result = libpff_write_heap_rollback(
		          *heap,
		          &mark,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap->number_of_pages",
		 ( *heap )->number_of_pages,
		 number_of_pages );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "page->number_of_allocations",
		 page->number_of_allocations,
		 page_number_of_allocations );
	}
	for( value_index = 0;
	     value_index < number_of_values;
	     value_index++ )
	{
		data_size = (size_t) data_sizes[ ( value_index + 2 ) % 5 ];

		pff_test_write_heap_fill_data(
		 data,
		 data_size,
		 (uint32_t) ( 0x100 + value_index ) );

		result = libpff_write_heap_allocate(
		          *heap,
		          data,
		          data_size,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );

		if( value_index == 0 )
		{
			/* The heap identifier of the first value after the removed ones
			 */
			if( seal_first_page != 0 )
			{
				expected_heap_identifier = 0x00010020UL;
			}
			else
			{
				expected_heap_identifier = 0x000000a0UL;
			}
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "heap_identifier",
			 heap_identifier,
			 expected_heap_identifier );
		}
	}
	if( ( number_of_values >= 1000 )
	 && ( ( *heap )->number_of_pages <= 137 ) )
	{
		fprintf(
		 stdout,
		 "%s:%d number of pages: %" PRIu32 " is too small\n",
		 __FILE__,
		 __LINE__,
		 ( *heap )->number_of_pages );

		goto on_error;
	}
	result = libpff_write_heap_write(
	          *heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( *heap != NULL )
	{
		libpff_write_heap_free(
		 heap,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_heap_get_mark and libpff_write_heap_rollback functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_rollback(
     void )
{
	pff_test_write_ltp_file_t file;

	libpff_write_heap_mark_t mark;

	int numbers_of_values[ 3 ]           = { 0, 1, 1000 };
	int numbers_of_values_to_remove[ 5 ] = { 0, 1, 3, 30, 1000 };

	libcerror_error_t *error             = NULL;
	libpff_write_heap_t *heap            = NULL;
	libpff_write_heap_t *reference_heap  = NULL;
	uint64_t data_identifier             = 0;
	uint32_t heap_identifier             = 0;
	uint32_t page_index                  = 0;
	uint8_t seal_first_page              = 0;
	int result                           = 0;
	int remove_index                     = 0;
	int test_index                       = 0;
	int values_index                     = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* The pages of a heap of which values were removed are
	 * the same as those of a heap that never contained these values
	 */
	for( test_index = 0;
	     test_index < 6;
	     test_index++ )
	{
		seal_first_page = (uint8_t) ( test_index % 2 );
		values_index    = test_index / 2;

		result = pff_test_write_heap_rollback_create_heap(
		          &reference_heap,
		          file.ndb,
		          seal_first_page,
		          -1,
		          numbers_of_values[ values_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		for( remove_index = 0;
		     remove_index < 5;
		     remove_index++ )
		{
			result = pff_test_write_heap_rollback_create_heap(
			          &heap,
			          file.ndb,
			          seal_first_page,
			          numbers_of_values_to_remove[ remove_index ],
			          numbers_of_values[ values_index ] );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "heap->number_of_pages",
			 heap->number_of_pages,
			 reference_heap->number_of_pages );

			for( page_index = 0;
			     page_index < heap->number_of_pages;
			     page_index++ )
			{
				PFF_TEST_ASSERT_EQUAL_UINT16(
				 "heap->pages[ page_index ]->block_size",
				 heap->pages[ page_index ]->block_size,
				 reference_heap->pages[ page_index ]->block_size );

				result = memory_compare(
				          heap->pages[ page_index ]->data,
				          reference_heap->pages[ page_index ]->data,
				          LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

				if( result != 0 )
				{
					fprintf(
					 stdout,
					 "%s:%d mismatch in page: %" PRIu32 " (first page sealed: %" PRIu8 ", values removed: %d, values: %d)\n",
					 __FILE__,
					 __LINE__,
					 page_index,
					 seal_first_page,
					 numbers_of_values_to_remove[ remove_index ],
					 numbers_of_values[ values_index ] );

					goto on_error;
				}
			}
			result = libpff_write_heap_free(
			          &heap,
			          &error );

			PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
			 result,
			 error );
		}
		/* A heap that was written cannot be marked or changed
		 */
		mark.number_of_pages       = reference_heap->number_of_pages;
		mark.data_size             = reference_heap->current_page->data_size;
		mark.number_of_allocations = reference_heap->current_page->number_of_allocations;
		mark.is_sealed             = 1;

		result = libpff_write_heap_rollback(
		          reference_heap,
		          &mark,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_get_mark(
		          reference_heap,
		          &mark,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_heap_free(
		          &reference_heap,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Test error cases
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          100,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_get_mark(
	          NULL,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_mark(
	          heap,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_get_mark(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 (uint32_t) 0x00010020UL );

	result = libpff_write_heap_rollback(
	          NULL,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_rollback(
	          heap,
	          NULL,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	/* A mark that does not match the heap
	 */
	mark.number_of_pages = 0;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	mark.number_of_pages = 3;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	mark.number_of_pages       = 1;
	mark.number_of_allocations = 4;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	mark.number_of_allocations = 1;
	mark.data_size            += 1;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	/* A mark of a sealed page while the page contains another allocation
	 */
	mark.data_size -= 1;
	mark.is_sealed  = 1;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	/* The heap was not changed by the calls that failed
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 2 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 3 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->current_page->number_of_allocations",
	 heap->current_page->number_of_allocations,
	 1 );

	mark.is_sealed = 0;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 1 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* A heap in streaming mode cannot be marked: its pages are written when they are full
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_get_mark(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	mark.number_of_pages       = 1;
	mark.data_size             = heap->current_page->data_size;
	mark.number_of_allocations = 0;
	mark.is_sealed             = 0;

	result = libpff_write_heap_rollback(
	          heap,
	          &mark,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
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
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	if( reference_heap != NULL )
	{
		libpff_write_heap_free(
		 &reference_heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the libpff_write_heap_allocate and libpff_write_heap_write functions
 * with memory allocation failing with a specific mode
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_memory_failure_with_mode(
     uint8_t mode )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error   = NULL;
	libpff_write_heap_t *heap  = NULL;
	uint64_t data_identifier   = 0;
	uint64_t number_of_entries = 0;
	uint32_t heap_identifier   = 0;
	int result                 = 0;
	int test_number            = 0;
	int value_index            = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          mode,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	/* Fill 20 pages
	 */
	for( value_index = 0;
	     value_index < 40;
	     value_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          NULL,
		          3580,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Write a block so that the block index has allocated its memory
	 */
	result = libpff_write_ndb_write_block(
	          file.ndb,
	          NULL,
	          (uint8_t *) "block",
	          5,
	          0,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	number_of_entries = file.ndb->block_index->number_of_entries;

	/* A value that needs another page: the page and its allocation offsets are allocated
	 * The allocation is repeated until no memory allocation fails
	 */
	for( test_number = 0;
	     test_number < 8;
	     test_number++ )
	{
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_heap_allocate(
		          heap,
		          NULL,
		          3580,
		          &heap_identifier,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			break;
		}
		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		/* The heap and the NDB are not changed
		 */
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap->number_of_pages",
		 heap->number_of_pages,
		 20 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->current_page->is_sealed",
		 heap->current_page->is_sealed,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "heap->current_page->number_of_allocations",
		 heap->current_page->number_of_allocations,
		 2 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file.ndb->block_index->number_of_entries",
		 file.ndb->block_index->number_of_entries,
		 number_of_entries );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "file.ndb->state",
		 file.ndb->state,
		 LIBPFF_WRITE_STATE_WRITING );
	}
	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "test_number",
	 test_number,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00140020 );

	number_of_entries = file.ndb->block_index->number_of_entries;

	/* Writing the heap allocates a data tree and its leaf identifiers
	 * Writing is repeated until no memory allocation fails
	 */
	for( test_number = 0;
	     test_number < 8;
	     test_number++ )
	{
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_heap_write(
		          heap,
		          &data_identifier,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			break;
		}
		PFF_TEST_WRITE_HEAP_ASSERT_FAILURE(
		 result,
		 error );

		/* The heap and the NDB are not changed
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->is_written",
		 heap->is_written,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "heap->current_page->is_sealed",
		 heap->current_page->is_sealed,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "file.ndb->block_index->number_of_entries",
		 file.ndb->block_index->number_of_entries,
		 number_of_entries );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "file.ndb->state",
		 file.ndb->state,
		 LIBPFF_WRITE_STATE_WRITING );
	}
	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "test_number",
	 test_number,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->is_written",
	 heap->is_written,
	 1 );

	/* A block, 21 pages and a data array
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file.ndb->block_index->number_of_entries",
	 file.ndb->block_index->number_of_entries,
	 (uint64_t) 23 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_HEAP_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_heap_allocate and libpff_write_heap_write functions
 * with memory allocation failing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_heap_memory_failure(
     void )
{
	if( pff_test_write_heap_memory_failure_with_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_heap_memory_failure_with_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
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
		pff_test_write_heap_output_directory = argv[ 1 ];
	}
#endif
	PFF_TEST_RUN(
	 "libpff_write_heap_get_page_header_size",
	 pff_test_write_heap_get_page_header_size );

	PFF_TEST_RUN(
	 "libpff_write_heap_get_fill_level",
	 pff_test_write_heap_get_fill_level );

	PFF_TEST_RUN(
	 "libpff_write_heap_initialize",
	 pff_test_write_heap_initialize );

	PFF_TEST_RUN(
	 "libpff_write_heap_allocate",
	 pff_test_write_heap_allocate );

	PFF_TEST_RUN(
	 "libpff_write_heap_get_allocation",
	 pff_test_write_heap_get_allocation );

	PFF_TEST_RUN(
	 "libpff_write_heap_fill_levels",
	 pff_test_write_heap_fill_levels );

	PFF_TEST_RUN(
	 "libpff_write_heap_get_data_size",
	 pff_test_write_heap_get_data_size );

	PFF_TEST_RUN(
	 "libpff_write_heap_memory_usage",
	 pff_test_write_heap_memory_usage );

	PFF_TEST_RUN(
	 "libpff_write_heap_streaming_memory_usage",
	 pff_test_write_heap_streaming_memory_usage );

	PFF_TEST_RUN(
	 "libpff_write_heap_transaction",
	 pff_test_write_heap_transaction );

	PFF_TEST_RUN(
	 "libpff_write_heap_rollback",
	 pff_test_write_heap_rollback );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_heap_memory_failure",
	 pff_test_write_heap_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	PFF_TEST_RUN(
	 "libpff_write_heap_file_none",
	 pff_test_write_heap_file_none );

	PFF_TEST_RUN(
	 "libpff_write_heap_file_compressible",
	 pff_test_write_heap_file_compressible );

#elif !defined( HAVE_WIDE_SYSTEM_CHARACTER )

	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

