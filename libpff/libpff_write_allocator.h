/*
 * The write allocator functions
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

#if !defined( _LIBPFF_WRITE_ALLOCATOR_H )
#define _LIBPFF_WRITE_ALLOCATOR_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The maximum file size
 * The offsets index kept while writing stores file offsets below 2^48
 */
#define LIBPFF_WRITE_ALLOCATOR_MAXIMUM_FILE_SIZE \
	( (uint64_t) 1 << 48 )

typedef struct libpff_write_allocator libpff_write_allocator_t;

struct libpff_write_allocator
{
	/* The cursor
	 * Which is the offset of the first unallocated byte
	 */
	off64_t cursor;
};

int libpff_write_allocator_initialize(
     libpff_write_allocator_t **allocator,
     libcerror_error_t **error );

int libpff_write_allocator_free(
     libpff_write_allocator_t **allocator,
     libcerror_error_t **error );

int libpff_write_allocator_get_section_prefix_size(
     uint32_t section_index,
     uint32_t *prefix_size,
     libcerror_error_t **error );

int libpff_write_allocator_allocate(
     libpff_write_allocator_t *allocator,
     uint32_t size,
     uint32_t alignment,
     off64_t *offset,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_ALLOCATOR_H ) */

