/*
 * Block and page trailer write functions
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

#if !defined( _LIBPFF_WRITE_TRAILER_H )
#define _LIBPFF_WRITE_TRAILER_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

int libpff_write_trailer_calculate_signature(
     uint64_t file_offset,
     uint64_t identifier,
     uint16_t *signature,
     libcerror_error_t **error );

int libpff_write_trailer_write_block_data(
     uint8_t *block_data,
     size_t block_data_size,
     uint16_t data_size,
     uint64_t file_offset,
     uint64_t identifier,
     size_t *block_size,
     libcerror_error_t **error );

int libpff_write_trailer_write_page_data(
     uint8_t *page_data,
     size_t page_data_size,
     uint8_t page_type,
     uint64_t file_offset,
     uint64_t identifier,
     uint8_t with_signature,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_TRAILER_H ) */

