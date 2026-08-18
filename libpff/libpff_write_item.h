/*
 * Write item functions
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

#if !defined( _LIBPFF_WRITE_ITEM_H )
#define _LIBPFF_WRITE_ITEM_H

#include <common.h>
#include <types.h>

#include "libpff_extern.h"
#include "libpff_file.h"
#include "libpff_libcerror.h"
#include "libpff_types.h"
#include "libpff_write_attachment_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_message_builder.h"
#include "libpff_write_property_set.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_internal_write_item libpff_internal_write_item_t;

struct libpff_internal_write_item
{
	/* The internal file
	 * Which is NULL if the write item was detached: after the file was
	 * finalized or closed or after its parent write item was discarded
	 */
	libpff_internal_file_t *internal_file;

	/* The type
	 */
	uint8_t type;

	/* The index of the folder
	 * Which is -1 for the message store
	 */
	int folder_index;

	/* The message (builder)
	 * Which is only set for a message, an associated message and
	 * an embedded message, it is owned by the write item
	 */
	libpff_write_message_builder_t *message;

	/* The attachment (builder)
	 * Which is only set for an attachment, it is owned by the write item
	 */
	libpff_write_attachment_builder_t *attachment;

	/* The property set of a recipient
	 * Which is only set for a recipient that was not committed
	 */
	libpff_write_property_set_t *recipient;

	/* Value to indicate a recipient was committed
	 */
	uint8_t is_committed;

	/* The row identifier of a recipient that was committed
	 */
	uint32_t identifier;

	/* The parent write item
	 * Which is NULL for the message store, for folders and
	 * for messages of a folder
	 */
	libpff_internal_write_item_t *parent_item;

	/* The number of write items of which this write item is the parent
	 */
	int number_of_sub_items;

	/* The previous and the next write item of the file
	 */
	libpff_internal_write_item_t *previous_item;
	libpff_internal_write_item_t *next_item;
};

int libpff_write_item_initialize(
     libpff_write_item_t **write_item,
     libpff_internal_file_t *internal_file,
     uint8_t type,
     int folder_index,
     libcerror_error_t **error );

int libpff_internal_write_item_detach(
     libpff_internal_write_item_t *internal_write_item,
     libcerror_error_t **error );

int libpff_internal_write_item_discard(
     libpff_internal_write_item_t *internal_write_item,
     libcerror_error_t **error );

int libpff_write_item_detach_all(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_internal_write_item_get_write_handle(
     libpff_internal_write_item_t *internal_write_item,
     libpff_write_handle_t **write_handle,
     libcerror_error_t **error );

int libpff_write_item_entry_type_is_stored(
     uint8_t item_type,
     uint32_t entry_type );

int libpff_write_item_copy_utf8_to_utf16_stream(
     const uint8_t *utf8_string,
     size_t utf8_string_length,
     uint8_t **utf16_stream,
     size_t *utf16_stream_size,
     libcerror_error_t **error );

int libpff_write_item_copy_byte_stream_to_utf16_stream(
     const uint8_t *byte_stream,
     size_t byte_stream_size,
     int codepage,
     uint8_t *utf16_stream,
     size_t utf16_stream_size,
     size_t *utf16_stream_index,
     libcerror_error_t **error );

int libpff_write_item_copy_string_value_data_to_utf16(
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     int codepage,
     uint8_t **utf16_value_data,
     size_t *utf16_value_data_size,
     libcerror_error_t **error );

int libpff_write_item_copy_utf16_to_utf16_stream(
     const uint16_t *utf16_string,
     size_t utf16_string_length,
     uint8_t **utf16_stream,
     size_t *utf16_stream_size,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_free(
     libpff_write_item_t **write_item,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_get_type(
     libpff_write_item_t *write_item,
     uint8_t *item_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_get_identifier(
     libpff_write_item_t *write_item,
     uint32_t *identifier,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_get_entry_identifier(
     libpff_write_item_t *write_item,
     uint8_t *entry_identifier,
     size_t entry_identifier_size,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_set_entry_value(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_set_entry_value_utf8_string(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     const uint8_t *utf8_string,
     size_t utf8_string_length,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_set_entry_value_utf16_string(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     const uint16_t *utf16_string,
     size_t utf16_string_length,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_set_entry_multi_value(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t * const *values_data,
     const size_t *values_data_sizes,
     int number_of_values,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_open_entry_value_stream(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     libcerror_error_t **error );

LIBPFF_EXTERN \
ssize_t libpff_write_item_write_entry_value_buffer(
         libpff_write_item_t *write_item,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_close_entry_value_stream(
     libpff_write_item_t *write_item,
     libcerror_error_t **error );

LIBPFF_EXTERN \
int libpff_write_item_commit(
     libpff_write_item_t *write_item,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_ITEM_H ) */

