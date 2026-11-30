/*
 * Write folder functions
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

#if !defined( _LIBPFF_WRITE_FOLDER_H )
#define _LIBPFF_WRITE_FOLDER_H

#include <common.h>
#include <types.h>

#include "libpff_extern.h"
#include "libpff_libcerror.h"
#include "libpff_types.h"

#if defined( __cplusplus )
extern "C" {
#endif

LIBPFF_EXTERN \
int libpff_write_folder_add_sub_folder(
     libpff_write_item_t *folder,
     libpff_write_item_t **sub_folder,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_folder_can_add_message(
     libpff_write_item_t *folder,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_folder_add_message(
     libpff_write_item_t *folder,
     libpff_write_item_t **message,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_folder_seal_contents(
     libpff_write_item_t *folder,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_FOLDER_H ) */

