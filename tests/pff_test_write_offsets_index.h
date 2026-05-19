/*
 * Functions to create an offsets index (BBT) of the blocks written by the write NDB layer for testing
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

#if !defined( _PFF_TEST_WRITE_OFFSETS_INDEX_H )
#define _PFF_TEST_WRITE_OFFSETS_INDEX_H

#include <common.h>
#include <types.h>

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"

#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_write_ndb.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The distance between the end of the data written by the NDB and
 * the pages of the offsets index
 */
#define PFF_TEST_WRITE_OFFSETS_INDEX_DISTANCE		0x100000000ULL

int pff_test_write_offsets_index_create(
     libpff_offsets_index_t **offsets_index,
     libpff_io_handle_t *io_handle,
     libpff_write_ndb_t *ndb,
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _PFF_TEST_WRITE_OFFSETS_INDEX_H ) */

