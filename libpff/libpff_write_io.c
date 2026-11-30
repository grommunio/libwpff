/*
 * Write input/output (IO) functions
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

#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_io.h"

/* Creates a write IO
 * Make sure the value io is referencing, is set to NULL
 * The file IO handle must be open for writing and is not owned by the write IO
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_initialize(
     libpff_write_io_t **io,
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_initialize";

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( *io != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write IO value already set.",
		 function );

		return( -1 );
	}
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
	*io = memory_allocate_structure(
	       libpff_write_io_t );

	if( *io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create write IO.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *io,
	     0,
	     sizeof( libpff_write_io_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear write IO.",
		 function );

		memory_free(
		 *io );

		*io = NULL;

		return( -1 );
	}
	( *io )->buffer = (uint8_t *) memory_allocate(
	                               sizeof( uint8_t ) * LIBPFF_WRITE_IO_BUFFER_SIZE );

	if( ( *io )->buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create buffer.",
		 function );

		goto on_error;
	}
	( *io )->file_io_handle = file_io_handle;

	return( 1 );

on_error:
	if( *io != NULL )
	{
		memory_free(
		 *io );

		*io = NULL;
	}
	return( -1 );
}

/* Frees a write IO
 * Data in the append buffer that was not flushed is discarded
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_free(
     libpff_write_io_t **io,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_free";

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( *io != NULL )
	{
		/* The file_io_handle reference is freed elsewhere
		 */
		if( ( *io )->buffer != NULL )
		{
			memory_free(
			 ( *io )->buffer );
		}
		memory_free(
		 *io );

		*io = NULL;
	}
	return( 1 );
}

/* Writes data at a specific offset to the file IO handle
 * A write of less than the requested size is continued and
 * considered an error if no more data can be written
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_write_file_io_handle(
     libpff_write_io_t *io,
     off64_t file_offset,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_write_file_io_handle";
	size_t data_offset    = 0;
	ssize_t write_count   = 0;

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( file_offset < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_LESS_THAN_ZERO,
		 "%s: invalid file offset value less than zero.",
		 function );

		return( -1 );
	}
	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( ( data_size > (size_t) SSIZE_MAX )
	 || ( (size64_t) data_size > (size64_t) ( INT64_MAX - file_offset ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	while( data_offset < data_size )
	{
		write_count = libbfio_handle_write_buffer_at_offset(
		               io->file_io_handle,
		               &( data[ data_offset ] ),
		               data_size - data_offset,
		               file_offset,
		               error );

		if( write_count < 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write data at offset: %" PRIi64 " (0x%08" PRIx64 ").",
			 function,
			 file_offset,
			 file_offset );

			return( -1 );
		}
		if( ( write_count == 0 )
		 || ( (size_t) write_count > ( data_size - data_offset ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write data at offset: %" PRIi64 " (0x%08" PRIx64 ") - invalid write count.",
			 function,
			 file_offset,
			 file_offset );

			return( -1 );
		}
		data_offset += (size_t) write_count;
		file_offset += (off64_t) write_count;
	}
	return( 1 );
}

/* Appends data to the file
 * The data is stored in the append buffer, which is written when it is full
 * On error the size and the contents of the file up to that size are left unchanged,
 * no part of the data is appended
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_append(
     libpff_write_io_t *io,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_append";
	off64_t initial_size  = 0;
	size_t copy_size      = 0;
	size_t data_offset    = 0;

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( io->buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write IO - missing buffer.",
		 function );

		return( -1 );
	}
	if( io->buffer_used > (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid write IO - buffer used value out of bounds.",
		 function );

		return( -1 );
	}
	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( ( data_size > (size_t) SSIZE_MAX )
	 || ( (size64_t) data_size > (size64_t) ( INT64_MAX - io->size ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	initial_size = io->size;

	while( data_offset < data_size )
	{
		if( io->buffer_used == (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
		{
			if( libpff_write_io_flush(
			     io,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to flush buffer.",
				 function );

				goto on_error;
			}
		}
		copy_size = (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE - io->buffer_used;

		if( copy_size > ( data_size - data_offset ) )
		{
			copy_size = data_size - data_offset;
		}
		if( memory_copy(
		     &( io->buffer[ io->buffer_used ] ),
		     &( data[ data_offset ] ),
		     copy_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy data to buffer.",
			 function );

			goto on_error;
		}
		data_offset     += copy_size;
		io->buffer_used += copy_size;
		io->size        += (off64_t) copy_size;
	}
	return( 1 );

on_error:
	/* Restore the state of before the append, if the buffer was written in between
	 * the data that preceded the append is in the file and the buffer starts empty
	 */
	if( io->buffer_offset > initial_size )
	{
		io->buffer_offset = initial_size;
		io->buffer_used   = 0;
	}
	else
	{
		io->buffer_used = (size_t) ( initial_size - io->buffer_offset );
	}
	io->size = initial_size;

	return( -1 );
}

/* Appends 0-byte values to the file
 * On error the size and the contents of the file up to that size are left unchanged,
 * no part of the 0-byte values is appended
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_append_zero_bytes(
     libpff_write_io_t *io,
     size64_t size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_append_zero_bytes";
	off64_t initial_size  = 0;
	size_t set_size       = 0;

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( io->buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write IO - missing buffer.",
		 function );

		return( -1 );
	}
	if( io->buffer_used > (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid write IO - buffer used value out of bounds.",
		 function );

		return( -1 );
	}
	if( size > (size64_t) ( INT64_MAX - io->size ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid size value exceeds maximum.",
		 function );

		return( -1 );
	}
	initial_size = io->size;

	while( size > 0 )
	{
		if( io->buffer_used == (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
		{
			if( libpff_write_io_flush(
			     io,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to flush buffer.",
				 function );

				goto on_error;
			}
		}
		set_size = (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE - io->buffer_used;

		if( (size64_t) set_size > size )
		{
			set_size = (size_t) size;
		}
		if( memory_set(
		     &( io->buffer[ io->buffer_used ] ),
		     0,
		     set_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear buffer.",
			 function );

			goto on_error;
		}
		size            -= set_size;
		io->buffer_used += set_size;
		io->size        += (off64_t) set_size;
	}
	return( 1 );

on_error:
	/* Restore the state of before the append, if the buffer was written in between
	 * the data that preceded the append is in the file and the buffer starts empty
	 */
	if( io->buffer_offset > initial_size )
	{
		io->buffer_offset = initial_size;
		io->buffer_used   = 0;
	}
	else
	{
		io->buffer_used = (size_t) ( initial_size - io->buffer_offset );
	}
	io->size = initial_size;

	return( -1 );
}

/* The size of the buffer of 0-byte values that is used to
 * overwrite a part of the file
 */
#define LIBPFF_WRITE_IO_ZERO_BUFFER_SIZE	65536

/* Truncates the (logical) file: what is appended next replaces the part
 * of the file after the size
 * The file IO handle is not truncated, the largest size the file had is
 * retained, the file must be appended up to that size again before
 * it is completed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_truncate(
     libpff_write_io_t *io,
     off64_t size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_truncate";

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( io->buffer_used > (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid write IO - buffer used value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( size < 0 )
	 || ( size > io->size ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid size value out of bounds.",
		 function );

		return( -1 );
	}
	if( io->size > io->maximum_size )
	{
		io->maximum_size = io->size;
	}
	/* The part of the file before the buffer offset was written,
	 * the append buffer starts empty if the size is part of it
	 */
	if( io->buffer_offset > size )
	{
		io->buffer_offset = size;
		io->buffer_used   = 0;
	}
	else
	{
		io->buffer_used = (size_t) ( size - io->buffer_offset );
	}
	io->size = size;

	return( 1 );
}

/* Overwrites a part of the file that was already appended with 0-byte values
 * The part that is in the append buffer is changed in the buffer, the remainder
 * is written to the file IO handle
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_write_zero_bytes_at_offset(
     libpff_write_io_t *io,
     off64_t offset,
     size64_t size,
     libcerror_error_t **error )
{
	uint8_t *zero_buffer  = NULL;
	static char *function = "libpff_write_io_write_zero_bytes_at_offset";
	size64_t file_size    = 0;
	size_t buffer_offset  = 0;
	size_t write_size     = 0;

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( io->buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write IO - missing buffer.",
		 function );

		return( -1 );
	}
	if( io->buffer_used > (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid write IO - buffer used value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( offset < 0 )
	 || ( offset > io->size )
	 || ( size > (size64_t) ( io->size - offset ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid offset and size value out of bounds.",
		 function );

		return( -1 );
	}
	/* The part of the range that was written to the file IO handle
	 */
	if( offset < io->buffer_offset )
	{
		file_size = (size64_t) ( io->buffer_offset - offset );

		if( file_size > size )
		{
			file_size = size;
		}
		zero_buffer = (uint8_t *) memory_allocate(
		                           sizeof( uint8_t ) * LIBPFF_WRITE_IO_ZERO_BUFFER_SIZE );

		if( zero_buffer == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create zero buffer.",
			 function );

			goto on_error;
		}
		if( memory_set(
		     zero_buffer,
		     0,
		     LIBPFF_WRITE_IO_ZERO_BUFFER_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear zero buffer.",
			 function );

			goto on_error;
		}
		size -= file_size;

		while( file_size > 0 )
		{
			write_size = LIBPFF_WRITE_IO_ZERO_BUFFER_SIZE;

			if( (size64_t) write_size > file_size )
			{
				write_size = (size_t) file_size;
			}
			if( libpff_write_io_write_file_io_handle(
			     io,
			     offset,
			     zero_buffer,
			     write_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write 0-byte values at offset: %" PRIi64 " (0x%08" PRIx64 ").",
				 function,
				 offset,
				 offset );

				goto on_error;
			}
			offset    += (off64_t) write_size;
			file_size -= write_size;
		}
		memory_free(
		 zero_buffer );

		zero_buffer = NULL;
	}
	/* The part of the range that is in the append buffer
	 */
	if( size > 0 )
	{
		buffer_offset = (size_t) ( offset - io->buffer_offset );

		if( memory_set(
		     &( io->buffer[ buffer_offset ] ),
		     0,
		     (size_t) size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear buffer.",
			 function );

			goto on_error;
		}
	}
	return( 1 );

on_error:
	if( zero_buffer != NULL )
	{
		memory_free(
		 zero_buffer );
	}
	return( -1 );
}

/* Writes data at a specific offset in the part of the file that was already appended
 * The append buffer is flushed first
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_write_at_offset(
     libpff_write_io_t *io,
     off64_t offset,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_write_at_offset";

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( offset < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_LESS_THAN_ZERO,
		 "%s: invalid offset value less than zero.",
		 function );

		return( -1 );
	}
	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( offset > io->size )
	 || ( (size64_t) data_size > (size64_t) ( io->size - offset ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid offset and data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( libpff_write_io_flush(
	     io,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to flush buffer.",
		 function );

		return( -1 );
	}
	if( data_size > 0 )
	{
		if( libpff_write_io_write_file_io_handle(
		     io,
		     offset,
		     data,
		     data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write data at offset: %" PRIi64 " (0x%08" PRIx64 ").",
			 function,
			 offset,
			 offset );

			return( -1 );
		}
	}
	return( 1 );
}

/* Writes the data in the append buffer to the file IO handle
 * On error the append buffer is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_io_flush(
     libpff_write_io_t *io,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_io_flush";

	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( io->buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write IO - missing buffer.",
		 function );

		return( -1 );
	}
	if( io->buffer_used > (size_t) LIBPFF_WRITE_IO_BUFFER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid write IO - buffer used value out of bounds.",
		 function );

		return( -1 );
	}
	if( io->buffer_used > 0 )
	{
		if( libpff_write_io_write_file_io_handle(
		     io,
		     io->buffer_offset,
		     io->buffer,
		     io->buffer_used,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write buffer at offset: %" PRIi64 " (0x%08" PRIx64 ").",
			 function,
			 io->buffer_offset,
			 io->buffer_offset );

			return( -1 );
		}
		io->buffer_offset += (off64_t) io->buffer_used;
		io->buffer_used    = 0;
	}
	return( 1 );
}

