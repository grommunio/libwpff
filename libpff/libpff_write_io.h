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

#if !defined( _LIBPFF_WRITE_IO_H )
#define _LIBPFF_WRITE_IO_H

#include <common.h>
#include <types.h>

#include "libpff_libbfio.h"
#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_write_io libpff_write_io_t;

struct libpff_write_io
{
	/* The file IO handle
	 * The handle is not owned by the write IO
	 */
	libbfio_handle_t *file_io_handle;

	/* The append buffer
	 */
	uint8_t *buffer;

	/* The number of bytes used in the append buffer
	 */
	size_t buffer_used;

	/* The file offset of the first byte of the append buffer
	 */
	off64_t buffer_offset;

	/* The (logical) size of the file
	 * Which is the buffer offset plus the number of bytes used in the append buffer
	 */
	off64_t size;

	/* The largest size the file had before it was truncated
	 * The file IO handle can contain data up to this size
	 */
	off64_t maximum_size;
};

int libpff_write_io_initialize(
     libpff_write_io_t **io,
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error );

int libpff_write_io_free(
     libpff_write_io_t **io,
     libcerror_error_t **error );

int libpff_write_io_write_file_io_handle(
     libpff_write_io_t *io,
     off64_t file_offset,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

int libpff_write_io_append(
     libpff_write_io_t *io,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

int libpff_write_io_append_zero_bytes(
     libpff_write_io_t *io,
     size64_t size,
     libcerror_error_t **error );

int libpff_write_io_truncate(
     libpff_write_io_t *io,
     off64_t size,
     libcerror_error_t **error );

int libpff_write_io_write_zero_bytes_at_offset(
     libpff_write_io_t *io,
     off64_t offset,
     size64_t size,
     libcerror_error_t **error );

int libpff_write_io_write_at_offset(
     libpff_write_io_t *io,
     off64_t offset,
     const uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

int libpff_write_io_flush(
     libpff_write_io_t *io,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_IO_H ) */

