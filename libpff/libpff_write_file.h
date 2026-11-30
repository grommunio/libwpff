/*
 * File write functions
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

#if !defined( _LIBPFF_WRITE_FILE_H )
#define _LIBPFF_WRITE_FILE_H

#include <common.h>
#include <types.h>

#include "libpff_extern.h"
#include "libpff_file.h"
#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_types.h"
#include "libpff_write_handle.h"

#if defined( __cplusplus )
extern "C" {
#endif

int libpff_internal_file_open_write(
     libpff_internal_file_t *internal_file,
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error );

int libpff_internal_file_close_write(
     libpff_internal_file_t *internal_file,
     libcerror_error_t **error );

int libpff_internal_file_set_write_options(
     libpff_file_t *file,
     uint32_t write_options,
     libcerror_error_t **error );

int libpff_internal_file_get_write_handle(
     libpff_file_t *file,
     libpff_write_handle_t **write_handle,
     libcerror_error_t **error );

int libpff_internal_file_add_named_property(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     uint32_t number,
     const uint8_t *utf16_stream,
     size_t utf16_stream_size,
     uint32_t *entry_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_set_encryption_type(
     libpff_file_t *file,
     uint8_t encryption_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_set_record_key(
     libpff_file_t *file,
     const uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_get_record_key(
     libpff_file_t *file,
     uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_get_write_message_store(
     libpff_file_t *file,
     libpff_write_item_t **message_store,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_get_write_folder(
     libpff_file_t *file,
     int folder_type,
     libpff_write_item_t **folder,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_get_write_folder_by_identifier(
     libpff_file_t *file,
     uint32_t identifier,
     libpff_write_item_t **folder,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_add_named_property_by_number(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     uint32_t number,
     uint32_t *entry_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_add_named_property_by_utf8_name(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     const uint8_t *utf8_string,
     size_t utf8_string_length,
     uint32_t *entry_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_add_named_property_by_utf16_name(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     const uint16_t *utf16_string,
     size_t utf16_string_length,
     uint32_t *entry_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_set_receive_folder(
     libpff_file_t *file,
     const uint8_t *utf8_message_class,
     size_t utf8_message_class_length,
     libpff_write_item_t *folder,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_get_write_size(
     libpff_file_t *file,
     size64_t *size,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_get_write_memory_usage(
     libpff_file_t *file,
     size64_t *index_memory_usage,
     size64_t *table_memory_usage,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_file_write_finalize(
     libpff_file_t *file,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_FILE_H ) */

