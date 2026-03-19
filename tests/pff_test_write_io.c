/*
 * Library write IO functions test program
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

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_io.h"

/* The size of the data written by pff_test_write_io_write_data
 */
#define PFF_TEST_WRITE_IO_DATA_SIZE	( ( 5 * 524288 ) + 7777 )

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Fills a buffer with test data that depends on the offset
 */
void pff_test_write_io_fill_data(
      uint8_t *data,
      size_t data_size,
      uint8_t seed )
{
	size_t data_offset = 0;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		data[ data_offset ] = (uint8_t) ( ( data_offset * 7 ) ^ ( data_offset >> 8 ) ^ ( data_offset >> 17 ) ^ seed );
	}
}

/* Creates a file IO handle of a memory range that is open for reading and writing
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_io_open_memory_range(
     libbfio_handle_t **file_io_handle,
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_io_open_memory_range";

	if( libbfio_memory_range_initialize(
	     file_io_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create file IO handle.",
		 function );

		goto on_error;
	}
	if( libbfio_memory_range_set(
	     *file_io_handle,
	     data,
	     data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set memory range of file IO handle.",
		 function );

		goto on_error;
	}
	if( libbfio_handle_open(
	     *file_io_handle,
	     LIBBFIO_OPEN_READ_WRITE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file IO handle.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
	return( -1 );
}

/* Tests the libpff_write_io_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_initialize(
     void )
{
	uint8_t file_data[ 64 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_io_t *io            = NULL;
	int result                       = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests  = 2;
	int number_of_memset_fail_tests  = 1;
	int test_number                  = 0;
#endif

	/* Initialize test
	 */
	result = pff_test_write_io_open_memory_range(
	          &file_io_handle,
	          file_data,
	          64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 file_io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io->buffer",
	 io->buffer );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) 0 );

	result = libpff_write_io_free(
	          &io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_io_initialize(
	          NULL,
	          file_io_handle,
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

	io = (libpff_write_io_t *) 0x12345678;

	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	io = NULL;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_io_initialize(
	          &io,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io",
	 io );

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
		/* Test libpff_write_io_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_io_initialize(
		          &io,
		          file_io_handle,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( io != NULL )
			{
				libpff_write_io_free(
				 &io,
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
			 "io",
			 io );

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
		/* Test libpff_write_io_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_io_initialize(
		          &io,
		          file_io_handle,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( io != NULL )
			{
				libpff_write_io_free(
				 &io,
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
			 "io",
			 io );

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
	result = libbfio_handle_free(
	          &file_io_handle,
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
	if( io != NULL )
	{
		libpff_write_io_free(
		 &io,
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

/* Tests the libpff_write_io_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_io_free(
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

/* Tests appending, writing at an offset and flushing on a file IO handle
 * and compares the data read from the file IO handle with the data expected
 * The file IO handle must be open for reading and writing and able to store
 * PFF_TEST_WRITE_IO_DATA_SIZE bytes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_write_data(
     libbfio_handle_t *file_io_handle )
{
	size_t append_sizes[ 12 ] = {
		1, 2, 63, 64, 500, 8176, 8192, 65536, 3, 1048576 + 17, 4096, 100000 };

	libcerror_error_t *error  = NULL;
	libpff_write_io_t *io     = NULL;
	uint8_t *expected_data    = NULL;
	uint8_t *read_data        = NULL;
	size_t append_size        = 0;
	size_t data_offset        = 0;
	ssize_t read_count        = 0;
	int append_size_index     = 0;
	int result                = 0;

	/* Initialize test
	 */
	expected_data = (uint8_t *) memory_allocate(
	                             sizeof( uint8_t ) * PFF_TEST_WRITE_IO_DATA_SIZE );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "expected_data",
	 expected_data );

	read_data = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * PFF_TEST_WRITE_IO_DATA_SIZE );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "read_data",
	 read_data );

	pff_test_write_io_fill_data(
	 expected_data,
	 PFF_TEST_WRITE_IO_DATA_SIZE,
	 0x00 );

	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test libpff_write_io_append with different sizes
	 */
	for( append_size_index = 0;
	     append_size_index < 12;
	     append_size_index++ )
	{
		append_size = append_sizes[ append_size_index ];

		result = libpff_write_io_append(
		          io,
		          &( expected_data[ data_offset ] ),
		          append_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		data_offset += append_size;

		PFF_TEST_ASSERT_EQUAL_INT64(
		 "io->size",
		 (int64_t) io->size,
		 (int64_t) data_offset );

		PFF_TEST_ASSERT_EQUAL_INT64(
		 "io->buffer_offset + io->buffer_used",
		 (int64_t) io->buffer_offset + (int64_t) io->buffer_used,
		 (int64_t) data_offset );

		PFF_TEST_ASSERT_EQUAL_INT64(
		 "io->buffer_offset % LIBPFF_WRITE_IO_BUFFER_SIZE",
		 (int64_t) io->buffer_offset % LIBPFF_WRITE_IO_BUFFER_SIZE,
		 (int64_t) 0 );
	}
	/* Test libpff_write_io_append with an empty buffer
	 */
	result = libpff_write_io_append(
	          io,
	          expected_data,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) data_offset );

	/* Test libpff_write_io_append_zero_bytes across the end of the buffer
	 */
	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "data_offset",
	 (int) data_offset,
	 2 * 1048576 );

	append_size = ( 2 * 1048576 ) - data_offset + 300000;

	memory_set(
	 &( expected_data[ data_offset ] ),
	 0,
	 append_size );

	result = libpff_write_io_append_zero_bytes(
	          io,
	          (size64_t) append_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data_offset += append_size;

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) data_offset );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 2 * 1048576 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 300000 );

	result = libpff_write_io_append_zero_bytes(
	          io,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_append(
	          io,
	          &( expected_data[ data_offset ] ),
	          100,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data_offset += 100;

	/* Test libpff_write_io_write_at_offset at the start of the file
	 */
	pff_test_write_io_fill_data(
	 expected_data,
	 564,
	 0x55 );

	result = libpff_write_io_write_at_offset(
	          io,
	          0,
	          expected_data,
	          564,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The buffer is flushed before data is written at an offset
	 */
	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) data_offset );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) data_offset );

	/* Test libpff_write_io_write_at_offset across the first buffer size
	 */
	pff_test_write_io_fill_data(
	 &( expected_data[ 1048576 - 256 ] ),
	 512,
	 0xaa );

	result = libpff_write_io_write_at_offset(
	          io,
	          1048576 - 256,
	          &( expected_data[ 1048576 - 256 ] ),
	          512,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test libpff_write_io_write_at_offset of data that is in the buffer
	 */
	result = libpff_write_io_append(
	          io,
	          &( expected_data[ data_offset ] ),
	          1000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data_offset += 1000;

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 1000 );

	pff_test_write_io_fill_data(
	 &( expected_data[ data_offset - 50 ] ),
	 50,
	 0x33 );

	result = libpff_write_io_write_at_offset(
	          io,
	          (off64_t) ( data_offset - 50 ),
	          &( expected_data[ data_offset - 50 ] ),
	          50,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	/* Test libpff_write_io_write_at_offset without data at the end of the file
	 */
	result = libpff_write_io_write_at_offset(
	          io,
	          (off64_t) data_offset,
	          expected_data,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test libpff_write_io_write_at_offset error cases
	 */
	result = libpff_write_io_write_at_offset(
	          NULL,
	          0,
	          expected_data,
	          64,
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

	result = libpff_write_io_write_at_offset(
	          io,
	          -1,
	          expected_data,
	          64,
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

	result = libpff_write_io_write_at_offset(
	          io,
	          0,
	          NULL,
	          64,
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

	result = libpff_write_io_write_at_offset(
	          io,
	          0,
	          expected_data,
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

	/* The data must not extend beyond the end of the file
	 */
	result = libpff_write_io_write_at_offset(
	          io,
	          (off64_t) ( data_offset - 63 ),
	          expected_data,
	          64,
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

	result = libpff_write_io_write_at_offset(
	          io,
	          (off64_t) ( data_offset + 1 ),
	          expected_data,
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

	/* Test libpff_write_io_append after libpff_write_io_write_at_offset
	 */
	append_size = PFF_TEST_WRITE_IO_DATA_SIZE - data_offset;

	result = libpff_write_io_append(
	          io,
	          &( expected_data[ data_offset ] ),
	          append_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) PFF_TEST_WRITE_IO_DATA_SIZE );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 append_size );

	/* Test libpff_write_io_append error cases
	 */
	result = libpff_write_io_append(
	          NULL,
	          expected_data,
	          64,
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

	result = libpff_write_io_append(
	          io,
	          NULL,
	          64,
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

	result = libpff_write_io_append(
	          io,
	          expected_data,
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

	/* Test libpff_write_io_append_zero_bytes error cases
	 */
	result = libpff_write_io_append_zero_bytes(
	          NULL,
	          64,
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

	result = libpff_write_io_append_zero_bytes(
	          io,
	          (size64_t) INT64_MAX,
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
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) PFF_TEST_WRITE_IO_DATA_SIZE );

	/* Test libpff_write_io_flush
	 */
	result = libpff_write_io_flush(
	          io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) PFF_TEST_WRITE_IO_DATA_SIZE );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) PFF_TEST_WRITE_IO_DATA_SIZE );

	result = libpff_write_io_flush(
	          io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_flush(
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

	/* Compare the data that was written
	 */
	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              read_data,
	              PFF_TEST_WRITE_IO_DATA_SIZE,
	              0,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) PFF_TEST_WRITE_IO_DATA_SIZE );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( data_offset = 0;
	     data_offset < PFF_TEST_WRITE_IO_DATA_SIZE;
	     data_offset++ )
	{
		if( read_data[ data_offset ] != expected_data[ data_offset ] )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_offset",
	 data_offset,
	 (size_t) PFF_TEST_WRITE_IO_DATA_SIZE );

	/* Clean up
	 */
	result = libpff_write_io_free(
	          &io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 read_data );

	read_data = NULL;

	memory_free(
	 expected_data );

	expected_data = NULL;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( io != NULL )
	{
		libpff_write_io_free(
		 &io,
		 NULL );
	}
	if( read_data != NULL )
	{
		memory_free(
		 read_data );
	}
	if( expected_data != NULL )
	{
		memory_free(
		 expected_data );
	}
	return( 0 );
}

/* Tests the write IO functions on a memory range
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_memory_range(
     void )
{
	uint8_t small_file_data[ 1000 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_io_t *io            = NULL;
	uint8_t *data                    = NULL;
	uint8_t *file_data               = NULL;
	size_t data_offset               = 0;
	int result                       = 0;

	/* Initialize test
	 */
	file_data = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * ( PFF_TEST_WRITE_IO_DATA_SIZE + 64 ) );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_data",
	 file_data );

	memory_set(
	 file_data,
	 0xee,
	 PFF_TEST_WRITE_IO_DATA_SIZE + 64 );

	result = pff_test_write_io_open_memory_range(
	          &file_io_handle,
	          file_data,
	          PFF_TEST_WRITE_IO_DATA_SIZE + 64,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 file_io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = pff_test_write_io_write_data(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Nothing is written after the end of the data
	 */
	for( data_offset = PFF_TEST_WRITE_IO_DATA_SIZE;
	     data_offset < ( PFF_TEST_WRITE_IO_DATA_SIZE + 64 );
	     data_offset++ )
	{
		if( file_data[ data_offset ] != 0xee )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_offset",
	 data_offset,
	 (size_t) ( PFF_TEST_WRITE_IO_DATA_SIZE + 64 ) );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 * A memory range that is too small, the flush fails and
	 * the data remains in the buffer
	 */
	result = pff_test_write_io_open_memory_range(
	          &file_io_handle,
	          small_file_data,
	          1000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 file_io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	data = file_data;

	pff_test_write_io_fill_data(
	 data,
	 1500,
	 0x11 );

	result = libpff_write_io_append(
	          io,
	          data,
	          1500,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_flush(
	          io,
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

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 1500 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) 1500 );

	/* Writing at an offset flushes first and therefore fails as well
	 */
	result = libpff_write_io_write_at_offset(
	          io,
	          0,
	          data,
	          64,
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
	result = libpff_write_io_free(
	          &io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 file_data );

	file_data = NULL;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( io != NULL )
	{
		libpff_write_io_free(
		 &io,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( file_data != NULL )
	{
		memory_free(
		 file_data );
	}
	return( 0 );
}

/* Tests the write IO functions on the sparse backend
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_sparse(
     void )
{
	uint8_t data[ 8192 ];
	uint8_t read_data[ 8192 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_io_t *io            = NULL;
	off64_t large_offset             = 0;
	size64_t file_size               = 0;
	ssize_t read_count               = 0;
	uint64_t number_of_extents       = 0;
	int number_of_writes             = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = pff_test_write_sparse_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 file_io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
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
	result = pff_test_write_io_write_data(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases with write calls that write at most 1000 bytes
	 */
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

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sparse_io_set_maximum_write_size(
	          file_io_handle,
	          1000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_io_write_data(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_sparse_io_set_maximum_write_size(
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

	/* Test that appended data is buffered and that a failed flush can be repeated
	 */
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

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sparse_io_get_number_of_extents(
	          file_io_handle,
	          &number_of_extents,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_extents",
	 number_of_extents,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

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

	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_io_fill_data(
	 data,
	 8192,
	 0x77 );

	/* The append does not write and therefore succeeds
	 */
	result = libpff_write_io_append(
	          io,
	          data,
	          8192,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_flush(
	          io,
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

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 8192 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) 8192 );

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

	result = libpff_write_io_flush(
	          io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A flush without data in the buffer does not write
	 */
	result = libpff_write_io_flush(
	          io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sparse_io_get_number_of_writes(
	          file_io_handle,
	          &number_of_writes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_writes",
	 number_of_writes,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test with offsets that exceed 32-bit
	 */
	result = libpff_write_io_append_zero_bytes(
	          io,
	          ( (size64_t) 1 << 32 ) + 0x4400,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	large_offset = ( (off64_t) 1 << 32 ) + 0x4400 + 8192;

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) large_offset );

	result = libpff_write_io_append(
	          io,
	          data,
	          8192,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_write_at_offset(
	          io,
	          large_offset - 512,
	          &( data[ 1024 ] ),
	          512,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) large_offset + 8192 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) large_offset + 8192 );

	result = pff_test_write_sparse_io_get_size(
	          NULL,
	          &file_size,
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

	/* Only the extents that contain data are stored
	 */
	result = pff_test_write_sparse_io_get_number_of_extents(
	          file_io_handle,
	          &number_of_extents,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_extents",
	 number_of_extents,
	 (uint64_t) 5 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              read_data,
	              8192,
	              0,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 8192 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          read_data,
	          data,
	          8192 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              read_data,
	              8192,
	              large_offset,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 8192 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          read_data,
	          data,
	          8192 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Read the data written at an offset and the 0-byte values before it
	 */
	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              read_data,
	              1024,
	              large_offset - 1024,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 1024 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          &( read_data[ 512 ] ),
	          &( data[ 1024 ] ),
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "read_data[ 0 ]",
	 read_data[ 0 ],
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "read_data[ 511 ]",
	 read_data[ 511 ],
	 0 );

	/* Clean up
	 */
	result = libpff_write_io_free(
	          &io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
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
	if( io != NULL )
	{
		libpff_write_io_free(
		 &io,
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

/* Tests the libpff_write_io_truncate and libpff_write_io_write_zero_bytes_at_offset
 * functions: what is appended after the file was truncated replaces the data
 * after the size, in the append buffer and in the file IO handle, the largest
 * size the file had is retained
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_truncate(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_io_t *io            = NULL;
	uint8_t *data                    = NULL;
	uint8_t *read_data               = NULL;
	size_t data_offset               = 0;
	size_t data_size                 = ( 3 * LIBPFF_WRITE_IO_BUFFER_SIZE ) / 2;
	ssize_t read_count               = 0;
	int result                       = 0;

	data = (uint8_t *) memory_allocate(
	                    data_size );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data",
	 data );

	read_data = (uint8_t *) memory_allocate(
	                         data_size );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "read_data",
	 read_data );

	pff_test_write_io_fill_data(
	 data,
	 data_size,
	 0x5a );

	result = pff_test_write_sparse_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The first 1 MiB is written to the file IO handle, the remainder is in the append buffer
	 */
	result = libpff_write_io_append(
	          io,
	          data,
	          data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) data_size );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) LIBPFF_WRITE_IO_BUFFER_SIZE );

	/* Overwrite a range that is part of both
	 */
	result = libpff_write_io_write_zero_bytes_at_offset(
	          io,
	          LIBPFF_WRITE_IO_BUFFER_SIZE - 1000,
	          3000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Truncate within the append buffer
	 */
	result = libpff_write_io_truncate(
	          io,
	          LIBPFF_WRITE_IO_BUFFER_SIZE + 5000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) LIBPFF_WRITE_IO_BUFFER_SIZE + 5000 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->maximum_size",
	 (int64_t) io->maximum_size,
	 (int64_t) data_size );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) LIBPFF_WRITE_IO_BUFFER_SIZE );

	/* Truncate within the part that was written
	 */
	result = libpff_write_io_truncate(
	          io,
	          4096,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) 4096 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->maximum_size",
	 (int64_t) io->maximum_size,
	 (int64_t) data_size );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 4096 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	/* Test error cases
	 */
	result = libpff_write_io_truncate(
	          NULL,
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

	result = libpff_write_io_truncate(
	          io,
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

	result = libpff_write_io_truncate(
	          io,
	          4097,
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

	result = libpff_write_io_write_zero_bytes_at_offset(
	          NULL,
	          0,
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

	result = libpff_write_io_write_zero_bytes_at_offset(
	          io,
	          -1,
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

	result = libpff_write_io_write_zero_bytes_at_offset(
	          io,
	          4090,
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

	result = libpff_write_io_write_zero_bytes_at_offset(
	          io,
	          4097,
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

	/* What is appended replaces the data after the size
	 */
	result = libpff_write_io_append(
	          io,
	          &( data[ 100 ] ),
	          1000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_write_zero_bytes_at_offset(
	          io,
	          4196,
	          100,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_flush(
	          io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) 5096 );

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              read_data,
	              data_size,
	              0,
	              &error );

	/* The part of the data that was in the append buffer when the file
	 * was truncated was not written to the file IO handle
	 */
	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) LIBPFF_WRITE_IO_BUFFER_SIZE );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The file IO handle contains: the first 4096 bytes, the 1000 bytes that were
	 * appended last, of which 100 were overwritten, and what was written before
	 * the file was truncated, of which 1000 bytes were overwritten
	 */
	result = memory_compare(
	          read_data,
	          data,
	          4096 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = memory_compare(
	          &( read_data[ 4096 ] ),
	          &( data[ 100 ] ),
	          100 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	for( data_offset = 4196;
	     data_offset < 4296;
	     data_offset++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "read_data[ data_offset ]",
		 read_data[ data_offset ],
		 0 );
	}
	result = memory_compare(
	          &( read_data[ 4296 ] ),
	          &( data[ 300 ] ),
	          800 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = memory_compare(
	          &( read_data[ 5096 ] ),
	          &( data[ 5096 ] ),
	          LIBPFF_WRITE_IO_BUFFER_SIZE - 1000 - 5096 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	for( data_offset = LIBPFF_WRITE_IO_BUFFER_SIZE - 1000;
	     data_offset < LIBPFF_WRITE_IO_BUFFER_SIZE;
	     data_offset++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "read_data[ data_offset ]",
		 read_data[ data_offset ],
		 0 );
	}
	/* Clean up
	 */
	result = libpff_write_io_free(
	          &io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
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

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 read_data );

	memory_free(
	 data );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( io != NULL )
	{
		libpff_write_io_free(
		 &io,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( read_data != NULL )
	{
		memory_free(
		 read_data );
	}
	if( data != NULL )
	{
		memory_free(
		 data );
	}
	return( 0 );
}

/* Tests the write IO append functions on a backend that fails to write
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_io_append_failure(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_io_t *io            = NULL;
	uint8_t *data                    = NULL;
	uint8_t *read_data               = NULL;
	size_t data_size                 = ( 2 * LIBPFF_WRITE_IO_BUFFER_SIZE ) + 100;
	ssize_t read_count               = 0;
	int result                       = 0;

	/* Initialize test
	 */
	data = (uint8_t *) memory_allocate(
	                    sizeof( uint8_t ) * data_size );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data",
	 data );

	read_data = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * data_size );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "read_data",
	 read_data );

	pff_test_write_io_fill_data(
	 data,
	 data_size,
	 0x3c );

	result = pff_test_write_sparse_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_initialize(
	          &io,
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test an append that exceeds the maximum file size
	 */
	io->size = (off64_t) INT64_MAX - 7;

	result = libpff_write_io_append(
	          io,
	          data,
	          7,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) INT64_MAX );

	io->buffer_used = 0;
	io->size        = (off64_t) INT64_MAX - 7;

	result = libpff_write_io_append(
	          io,
	          data,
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

	result = libpff_write_io_append_zero_bytes(
	          io,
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

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) INT64_MAX - 7 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	io->size = 0;

	/* Test an append where the first write of the buffer fails
	 * The append buffer and the size remain as they were before the append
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

	result = libpff_write_io_append(
	          io,
	          data,
	          ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ),
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_append(
	          io,
	          &( data[ ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) ] ),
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

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	result = libpff_write_io_append_zero_bytes(
	          io,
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

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	/* Test an append where the second write of the buffer fails
	 * The data that preceded the append was written and the append buffer is empty
	 */
	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file_io_handle,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_append(
	          io,
	          &( data[ ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) ] ),
	          LIBPFF_WRITE_IO_BUFFER_SIZE + 200,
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
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file_io_handle,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_io_append_zero_bytes(
	          io,
	          ( (size64_t) 2 * LIBPFF_WRITE_IO_BUFFER_SIZE ) + 1,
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
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 0 );

	/* Test that the append can be repeated without duplicating data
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

	result = libpff_write_io_append(
	          io,
	          &( data[ ( LIBPFF_WRITE_IO_BUFFER_SIZE - 100 ) ] ),
	          LIBPFF_WRITE_IO_BUFFER_SIZE + 200,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->size",
	 (int64_t) io->size,
	 (int64_t) data_size );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "io->buffer_offset",
	 (int64_t) io->buffer_offset,
	 (int64_t) ( 2 * LIBPFF_WRITE_IO_BUFFER_SIZE ) - 100 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "io->buffer_used",
	 io->buffer_used,
	 (size_t) 200 );

	result = libpff_write_io_flush(
	          io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              read_data,
	              data_size,
	              0,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) data_size );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          read_data,
	          data,
	          data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Clean up
	 */
	result = libpff_write_io_free(
	          &io,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io",
	 io );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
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

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 read_data );

	read_data = NULL;

	memory_free(
	 data );

	data = NULL;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( io != NULL )
	{
		libpff_write_io_free(
		 &io,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( read_data != NULL )
	{
		memory_free(
		 read_data );
	}
	if( data != NULL )
	{
		memory_free(
		 data );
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
	 "libpff_write_io_initialize",
	 pff_test_write_io_initialize );

	PFF_TEST_RUN(
	 "libpff_write_io_free",
	 pff_test_write_io_free );

	PFF_TEST_RUN(
	 "libpff_write_io_memory_range",
	 pff_test_write_io_memory_range );

	PFF_TEST_RUN(
	 "libpff_write_io_sparse",
	 pff_test_write_io_sparse );

	PFF_TEST_RUN(
	 "libpff_write_io_truncate",
	 pff_test_write_io_truncate );

	PFF_TEST_RUN(
	 "libpff_write_io_append_failure",
	 pff_test_write_io_append_failure );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

