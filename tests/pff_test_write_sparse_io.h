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

#if !defined( _PFF_TEST_WRITE_SPARSE_IO_H )
#define _PFF_TEST_WRITE_SPARSE_IO_H

#include <common.h>
#include <types.h>

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The size of an extent
 */
#define PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE		4096

/* The number of buckets of the extents hash table
 */
#define PFF_TEST_WRITE_SPARSE_IO_NUMBER_OF_BUCKETS	1021

typedef struct pff_test_write_sparse_io_extent pff_test_write_sparse_io_extent_t;

struct pff_test_write_sparse_io_extent
{
	/* The extent number
	 * Which is the offset of the extent divided by the extent size
	 */
	uint64_t number;

	/* The next extent in the same bucket
	 */
	pff_test_write_sparse_io_extent_t *next_extent;

	/* The extent data
	 */
	uint8_t data[ PFF_TEST_WRITE_SPARSE_IO_EXTENT_SIZE ];
};

typedef struct pff_test_write_sparse_io pff_test_write_sparse_io_t;

struct pff_test_write_sparse_io
{
	/* The extents hash table
	 */
	pff_test_write_sparse_io_extent_t *buckets[ PFF_TEST_WRITE_SPARSE_IO_NUMBER_OF_BUCKETS ];

	/* The number of extents
	 */
	uint64_t number_of_extents;

	/* The current offset
	 */
	off64_t current_offset;

	/* The size
	 * Which is the end offset of the data that was written
	 */
	size64_t size;

	/* The access flags
	 */
	int access_flags;

	/* Value to indicate the IO handle is open
	 */
	uint8_t is_open;

	/* The number of write calls
	 */
	int number_of_writes;

	/* The number of write calls after which writing fails
	 * or -1 if writing should not fail
	 */
	int maximum_number_of_writes;

	/* The maximum number of bytes written by a single write call
	 * or 0 if not limited
	 */
	size_t maximum_write_size;
};

int pff_test_write_sparse_io_initialize(
     libbfio_handle_t **file_io_handle,
     libcerror_error_t **error );

int pff_test_write_sparse_io_free(
     pff_test_write_sparse_io_t **sparse_io,
     libcerror_error_t **error );

int pff_test_write_sparse_io_open(
     pff_test_write_sparse_io_t *sparse_io,
     int access_flags,
     libcerror_error_t **error );

int pff_test_write_sparse_io_close(
     pff_test_write_sparse_io_t *sparse_io,
     libcerror_error_t **error );

ssize_t pff_test_write_sparse_io_read(
         pff_test_write_sparse_io_t *sparse_io,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error );

ssize_t pff_test_write_sparse_io_write(
         pff_test_write_sparse_io_t *sparse_io,
         const uint8_t *buffer,
         size_t size,
         libcerror_error_t **error );

off64_t pff_test_write_sparse_io_seek_offset(
         pff_test_write_sparse_io_t *sparse_io,
         off64_t offset,
         int whence,
         libcerror_error_t **error );

int pff_test_write_sparse_io_exists(
     pff_test_write_sparse_io_t *sparse_io,
     libcerror_error_t **error );

int pff_test_write_sparse_io_is_open(
     pff_test_write_sparse_io_t *sparse_io,
     libcerror_error_t **error );

int pff_test_write_sparse_io_get_size(
     pff_test_write_sparse_io_t *sparse_io,
     size64_t *size,
     libcerror_error_t **error );

int pff_test_write_sparse_io_get_number_of_extents(
     libbfio_handle_t *file_io_handle,
     uint64_t *number_of_extents,
     libcerror_error_t **error );

int pff_test_write_sparse_io_get_number_of_writes(
     libbfio_handle_t *file_io_handle,
     int *number_of_writes,
     libcerror_error_t **error );

int pff_test_write_sparse_io_set_maximum_number_of_writes(
     libbfio_handle_t *file_io_handle,
     int maximum_number_of_writes,
     libcerror_error_t **error );

int pff_test_write_sparse_io_set_maximum_write_size(
     libbfio_handle_t *file_io_handle,
     size_t maximum_write_size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _PFF_TEST_WRITE_SPARSE_IO_H ) */

