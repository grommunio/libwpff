/*
 * Sparse file IO handle functions for testing write support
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
#include <memory.h>
#include <types.h>

#if defined( HAVE_STDIO_H ) || defined( WINAPI )
#include <stdio.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_write_sparse_io.h"

/* Retrieves the extent for a specific extent number
 * If create is not 0 a missing extent is created filled with 0-byte values
 * Returns 1 if successful, 0 if no such extent or -1 on error
 */
static int pff_test_write_sparse_io_get_extent(
            pff_test_write_sparse_io_t *sparse_io,
            uint64_t extent_number,
            int create,
            pff_test_write_sparse_io_extent_t **extent,
            libcerror_error_t **error )
{
	pff_test_write_sparse_io_extent_t *safe_extent = NULL;
	static char *function                          = "pff_test_write_sparse_io_get_extent";
	size_t bucket_index                            = 0;

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( extent == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid extent.",
		 function );

		return( -1 );
	}
	bucket_index = (size_t) ( extent_number % PFF_TEST_WRITE_SPARSE_IO_NUMBER_OF_BUCKETS );

	safe_extent = sparse_io->buckets[ bucket_index ];

	while( safe_extent != NULL )
	{
		if( safe_extent->number == extent_number )
		{
			*extent = safe_extent;

			return( 1 );
		}
		safe_extent = safe_extent->next_extent;
	}
	if( create == 0 )
	{
		*extent = NULL;

		return( 0 );
	}
	safe_extent = memory_allocate_structure(
	               pff_test_write_sparse_io_extent_t );

	if( safe_extent == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create extent.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     safe_extent,
	     0,
	     sizeof( pff_test_write_sparse_io_extent_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear extent.",
		 function );

		memory_free(
		 safe_extent );

		return( -1 );
	}
	safe_extent->number      = extent_number;
	safe_extent->next_extent = sparse_io->buckets[ bucket_index ];

	sparse_io->buckets[ bucket_index ] = safe_extent;

	sparse_io->number_of_extents += 1;

	*extent = safe_extent;

	return( 1 );
}

/* Removes all the extents
 * Returns 1 if successful or -1 on error
 */
static int pff_test_write_sparse_io_empty(
            pff_test_write_sparse_io_t *sparse_io,
            libcerror_error_t **error )
{
	pff_test_write_sparse_io_extent_t *extent      = NULL;
	pff_test_write_sparse_io_extent_t *next_extent = NULL;
	static char *function                          = "pff_test_write_sparse_io_empty";
	size_t bucket_index                            = 0;

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	for( bucket_index = 0;
	     bucket_index < PFF_TEST_WRITE_SPARSE_IO_NUMBER_OF_BUCKETS;
	     bucket_index++ )
	{
		extent = sparse_io->buckets[ bucket_index ];

		while( extent != NULL )
		{
			next_extent = extent->next_extent;

			memory_free(
			 extent );

			extent = next_extent;
		}
		sparse_io->buckets[ bucket_index ] = NULL;
	}
	sparse_io->number_of_extents = 0;
	sparse_io->size              = 0;

	return( 1 );
}

/* Creates a file IO handle that stores the data written in memory
 * The data is stored in extents of 4096 bytes, extents that were never written
 * or only with 0-byte values do not use memory and are read as 0-byte values
 * Make sure the value file_io_handle is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_initialize(
     libbfio_handle_t **file_io_handle,
     libcerror_error_t **error )
{
	pff_test_write_sparse_io_t *sparse_io = NULL;
	static char *function                 = "pff_test_write_sparse_io_initialize";

	if( file_io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file IO handle.",
		 function );

		return( -1 );
	}
	if( *file_io_handle != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid file IO handle value already set.",
		 function );

		return( -1 );
	}
	sparse_io = memory_allocate_structure(
	             pff_test_write_sparse_io_t );

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create sparse IO.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     sparse_io,
	     0,
	     sizeof( pff_test_write_sparse_io_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear sparse IO.",
		 function );

		memory_free(
		 sparse_io );

		return( -1 );
	}
	sparse_io->maximum_number_of_writes = -1;

	if( libbfio_handle_initialize(
	     file_io_handle,
	     (intptr_t *) sparse_io,
	     (int (*)(intptr_t **, libcerror_error_t **)) pff_test_write_sparse_io_free,
	     NULL,
	     (int (*)(intptr_t *, int, libcerror_error_t **)) pff_test_write_sparse_io_open,
	     (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_sparse_io_close,
	     (ssize_t (*)(intptr_t *, uint8_t *, size_t, libcerror_error_t **)) pff_test_write_sparse_io_read,
	     (ssize_t (*)(intptr_t *, const uint8_t *, size_t, libcerror_error_t **)) pff_test_write_sparse_io_write,
	     (off64_t (*)(intptr_t *, off64_t, int, libcerror_error_t **)) pff_test_write_sparse_io_seek_offset,
	     (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_sparse_io_exists,
	     (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_sparse_io_is_open,
	     (int (*)(intptr_t *, size64_t *, libcerror_error_t **)) pff_test_write_sparse_io_get_size,
	     LIBBFIO_FLAG_IO_HANDLE_MANAGED,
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
	return( 1 );

on_error:
	if( sparse_io != NULL )
	{
		memory_free(
		 sparse_io );
	}
	return( -1 );
}

/* Frees a sparse IO
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_free(
     pff_test_write_sparse_io_t **sparse_io,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_free";
	int result            = 1;

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( *sparse_io != NULL )
	{
		if( pff_test_write_sparse_io_empty(
		     *sparse_io,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free extents.",
			 function );

			result = -1;
		}
		memory_free(
		 *sparse_io );

		*sparse_io = NULL;
	}
	return( result );
}

/* Opens the sparse IO
 * The data is retained when the sparse IO is closed and opened again,
 * unless the truncate access flag is set
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_open(
     pff_test_write_sparse_io_t *sparse_io,
     int access_flags,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_open";

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( sparse_io->is_open != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid sparse IO - already open.",
		 function );

		return( -1 );
	}
	if( ( access_flags & ( LIBBFIO_ACCESS_FLAG_READ | LIBBFIO_ACCESS_FLAG_WRITE ) ) == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported access flags.",
		 function );

		return( -1 );
	}
	if( ( ( access_flags & LIBBFIO_ACCESS_FLAG_WRITE ) != 0 )
	 && ( ( access_flags & LIBBFIO_ACCESS_FLAG_TRUNCATE ) != 0 ) )
	{
		if( pff_test_write_sparse_io_empty(
		     sparse_io,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free extents.",
			 function );

			return( -1 );
		}
	}
	sparse_io->access_flags   = access_flags;
	sparse_io->current_offset = 0;
	sparse_io->is_open        = 1;

	return( 1 );
}

/* Closes the sparse IO
 * Returns 0 if successful or -1 on error
 */
int pff_test_write_sparse_io_close(
     pff_test_write_sparse_io_t *sparse_io,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_close";

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( sparse_io->is_open == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid sparse IO - not open.",
		 function );

		return( -1 );
	}
	sparse_io->is_open = 0;

	return( 0 );
}

/* Reads a buffer from the sparse IO
 * Returns the number of bytes read if successful, or -1 on error
 */
ssize_t pff_test_write_sparse_io_read(
         pff_test_write_sparse_io_t *sparse_io,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	pff_test_write_sparse_io_extent_t *extent = NULL;
	static char *function                     = "pff_test_write_sparse_io_read";
	size_t buffer_offset                      = 0;
	size_t extent_offset                      = 0;
	size_t read_size                          = 0;
	int result                                = 0;

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( ( sparse_io->is_open == 0 )
	 || ( ( sparse_io->access_flags & LIBBFIO_ACCESS_FLAG_READ ) == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid sparse IO - not open for reading.",
		 function );

		return( -1 );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( (size64_t) sparse_io->current_offset >= sparse_io->size )
	{
		return( 0 );
	}
	if( (size64_t) size > ( sparse_io->size - (size64_t) sparse_io->current_offset ) )
	{
		size = (size_t) ( sparse_io->size - (size64_t) sparse_io->current_offset );
	}
	while( buffer_offset < size )
	{
		extent_offset = (size_t) ( sparse_io->current_offset % PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE );
		read_size     = PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE - extent_offset;

		if( read_size > ( size - buffer_offset ) )
		{
			read_size = size - buffer_offset;
		}
		result = pff_test_write_sparse_io_get_extent(
		          sparse_io,
		          (uint64_t) ( sparse_io->current_offset / PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE ),
		          0,
		          &extent,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve extent.",
			 function );

			return( -1 );
		}
		else if( result != 0 )
		{
			if( memory_copy(
			     &( buffer[ buffer_offset ] ),
			     &( extent->data[ extent_offset ] ),
			     read_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy extent data.",
				 function );

				return( -1 );
			}
		}
		else
		{
			if( memory_set(
			     &( buffer[ buffer_offset ] ),
			     0,
			     read_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_SET_FAILED,
				 "%s: unable to clear buffer.",
				 function );

				return( -1 );
			}
		}
		buffer_offset             += read_size;
		sparse_io->current_offset += (off64_t) read_size;
	}
	return( (ssize_t) buffer_offset );
}

/* Writes a buffer to the sparse IO
 * Returns the number of bytes written if successful, or -1 on error
 */
ssize_t pff_test_write_sparse_io_write(
         pff_test_write_sparse_io_t *sparse_io,
         const uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	pff_test_write_sparse_io_extent_t *extent = NULL;
	static char *function                     = "pff_test_write_sparse_io_write";
	size_t buffer_offset                      = 0;
	size_t data_offset                        = 0;
	size_t extent_offset                      = 0;
	size_t write_size                         = 0;
	int result                                = 0;

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( ( sparse_io->is_open == 0 )
	 || ( ( sparse_io->access_flags & LIBBFIO_ACCESS_FLAG_WRITE ) == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid sparse IO - not open for writing.",
		 function );

		return( -1 );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( sparse_io->maximum_number_of_writes >= 0 )
	 && ( sparse_io->number_of_writes >= sparse_io->maximum_number_of_writes ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write - maximum number of writes: %d reached.",
		 function,
		 sparse_io->maximum_number_of_writes );

		return( -1 );
	}
	sparse_io->number_of_writes += 1;

	if( ( sparse_io->maximum_write_size != 0 )
	 && ( size > sparse_io->maximum_write_size ) )
	{
		size = sparse_io->maximum_write_size;
	}
	while( buffer_offset < size )
	{
		extent_offset = (size_t) ( sparse_io->current_offset % PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE );
		write_size    = PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE - extent_offset;

		if( write_size > ( size - buffer_offset ) )
		{
			write_size = size - buffer_offset;
		}
		result = pff_test_write_sparse_io_get_extent(
		          sparse_io,
		          (uint64_t) ( sparse_io->current_offset / PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE ),
		          0,
		          &extent,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve extent.",
			 function );

			return( -1 );
		}
		else if( result == 0 )
		{
			/* An extent that does not exist is read as 0-byte values,
			 * hence 0-byte values are only stored in an existing extent
			 */
			for( data_offset = 0;
			     data_offset < write_size;
			     data_offset++ )
			{
				if( buffer[ buffer_offset + data_offset ] != 0 )
				{
					break;
				}
			}
			if( data_offset < write_size )
			{
				if( pff_test_write_sparse_io_get_extent(
				     sparse_io,
				     (uint64_t) ( sparse_io->current_offset / PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE ),
				     1,
				     &extent,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
					 "%s: unable to create extent.",
					 function );

					return( -1 );
				}
			}
		}
		if( extent != NULL )
		{
			if( memory_copy(
			     &( extent->data[ extent_offset ] ),
			     &( buffer[ buffer_offset ] ),
			     write_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy data to extent.",
				 function );

				return( -1 );
			}
		}
		buffer_offset             += write_size;
		sparse_io->current_offset += (off64_t) write_size;

		if( (size64_t) sparse_io->current_offset > sparse_io->size )
		{
			sparse_io->size = (size64_t) sparse_io->current_offset;
		}
	}
	return( (ssize_t) buffer_offset );
}

/* Seeks a certain offset within the sparse IO
 * Returns the offset if the seek is successful or -1 on error
 */
off64_t pff_test_write_sparse_io_seek_offset(
         pff_test_write_sparse_io_t *sparse_io,
         off64_t offset,
         int whence,
         libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_seek_offset";

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( sparse_io->is_open == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid sparse IO - not open.",
		 function );

		return( -1 );
	}
	if( ( whence != SEEK_CUR )
	 && ( whence != SEEK_END )
	 && ( whence != SEEK_SET ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported whence.",
		 function );

		return( -1 );
	}
	if( whence == SEEK_CUR )
	{
		offset += sparse_io->current_offset;
	}
	else if( whence == SEEK_END )
	{
		offset += (off64_t) sparse_io->size;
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
	sparse_io->current_offset = offset;

	return( offset );
}

/* Function to determine if the sparse IO exists
 * Returns 1 if exists or -1 on error
 */
int pff_test_write_sparse_io_exists(
     pff_test_write_sparse_io_t *sparse_io,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_exists";

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Check if the sparse IO is open
 * Returns 1 if open, 0 if not or -1 on error
 */
int pff_test_write_sparse_io_is_open(
     pff_test_write_sparse_io_t *sparse_io,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_is_open";

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( sparse_io->is_open == 0 )
	{
		return( 0 );
	}
	return( 1 );
}

/* Retrieves the size of the sparse IO
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_get_size(
     pff_test_write_sparse_io_t *sparse_io,
     size64_t *size,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_sparse_io_get_size";

	if( sparse_io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sparse IO.",
		 function );

		return( -1 );
	}
	if( size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid size.",
		 function );

		return( -1 );
	}
	*size = sparse_io->size;

	return( 1 );
}

/* Retrieves the number of extents that were written
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_get_number_of_extents(
     libbfio_handle_t *file_io_handle,
     uint64_t *number_of_extents,
     libcerror_error_t **error )
{
	pff_test_write_sparse_io_t *sparse_io = NULL;
	static char *function                 = "pff_test_write_sparse_io_get_number_of_extents";

	if( number_of_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of extents.",
		 function );

		return( -1 );
	}
	if( ( libbfio_handle_get_io_handle(
	       file_io_handle,
	       (intptr_t **) &sparse_io,
	       error ) != 1 )
	 || ( sparse_io == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve sparse IO from file IO handle.",
		 function );

		return( -1 );
	}
	*number_of_extents = sparse_io->number_of_extents;

	return( 1 );
}

/* Retrieves the number of write calls
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_get_number_of_writes(
     libbfio_handle_t *file_io_handle,
     int *number_of_writes,
     libcerror_error_t **error )
{
	pff_test_write_sparse_io_t *sparse_io = NULL;
	static char *function                 = "pff_test_write_sparse_io_get_number_of_writes";

	if( number_of_writes == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of writes.",
		 function );

		return( -1 );
	}
	if( ( libbfio_handle_get_io_handle(
	       file_io_handle,
	       (intptr_t **) &sparse_io,
	       error ) != 1 )
	 || ( sparse_io == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve sparse IO from file IO handle.",
		 function );

		return( -1 );
	}
	*number_of_writes = sparse_io->number_of_writes;

	return( 1 );
}

/* Sets the number of write calls after which writing fails
 * The number of write calls is reset, use -1 to never fail
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_set_maximum_number_of_writes(
     libbfio_handle_t *file_io_handle,
     int maximum_number_of_writes,
     libcerror_error_t **error )
{
	pff_test_write_sparse_io_t *sparse_io = NULL;
	static char *function                 = "pff_test_write_sparse_io_set_maximum_number_of_writes";

	if( ( libbfio_handle_get_io_handle(
	       file_io_handle,
	       (intptr_t **) &sparse_io,
	       error ) != 1 )
	 || ( sparse_io == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve sparse IO from file IO handle.",
		 function );

		return( -1 );
	}
	sparse_io->number_of_writes         = 0;
	sparse_io->maximum_number_of_writes = maximum_number_of_writes;

	return( 1 );
}

/* Sets the maximum number of bytes written by a single write call
 * Use 0 to not limit the write size
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_sparse_io_set_maximum_write_size(
     libbfio_handle_t *file_io_handle,
     size_t maximum_write_size,
     libcerror_error_t **error )
{
	pff_test_write_sparse_io_t *sparse_io = NULL;
	static char *function                 = "pff_test_write_sparse_io_set_maximum_write_size";

	if( ( libbfio_handle_get_io_handle(
	       file_io_handle,
	       (intptr_t **) &sparse_io,
	       error ) != 1 )
	 || ( sparse_io == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve sparse IO from file IO handle.",
		 function );

		return( -1 );
	}
	sparse_io->maximum_write_size = maximum_write_size;

	return( 1 );
}

