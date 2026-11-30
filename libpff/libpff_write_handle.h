/*
 * Write handle functions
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

#if !defined( _LIBPFF_WRITE_HANDLE_H )
#define _LIBPFF_WRITE_HANDLE_H

#include <common.h>
#include <types.h>

#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_name_to_id_map.h"
#include "libpff_write_ndb.h"
#include "libpff_write_store_builder.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The size of the record key
 */
#define LIBPFF_WRITE_HANDLE_RECORD_KEY_SIZE			16

/* The number of folders every file contains: the root folder,
 * the IPM sub tree, the search root and the deleted items folder
 */
#define LIBPFF_WRITE_HANDLE_NUMBER_OF_PREDEFINED_FOLDERS	4

/* The maximum number of folders
 */
#define LIBPFF_WRITE_HANDLE_MAXIMUM_NUMBER_OF_FOLDERS		0x04000000L

/* The write items are part of the layer above the write handle
 */
struct libpff_internal_write_item;

typedef struct libpff_write_handle libpff_write_handle_t;

struct libpff_write_handle
{
	/* The NDB
	 * Which is NULL while the state is configuring
	 */
	libpff_write_ndb_t *ndb;

	/* The file IO handle
	 * Which is not owned by the write handle
	 */
	libbfio_handle_t *file_io_handle;

	/* The value to indicate if abort was signalled
	 * Which is the value of the file, it is not owned by the write handle
	 * and only read: an abort that was signalled is never reset by
	 * a change of the state
	 * Can be NULL if abort cannot be signalled
	 */
	const int *abort;

	/* The state
	 */
	uint8_t state;

	/* The encryption type
	 */
	uint8_t encryption_type;

	/* The (internal) write options
	 */
	uint32_t options;

	/* The record key of the message store
	 */
	uint8_t record_key[ LIBPFF_WRITE_HANDLE_RECORD_KEY_SIZE ];

	/* Value to indicate the record key was set
	 */
	uint8_t record_key_is_set;

	/* The creation time
	 * Which is a FILETIME that was determined when the write handle was created
	 */
	uint64_t creation_time;

	/* The state of the pseudo-random number generator
	 */
	uint64_t random_state[ 2 ];

	/* The name to id map
	 */
	libpff_write_name_to_id_map_t *name_to_id_map;

	/* The (message) store
	 */
	libpff_write_store_builder_t *store;

	/* The folders
	 * The first one is the root folder, a folder with index i
	 * has the (node) identifier index 0x400 + i
	 */
	libpff_write_folder_builder_t **folders;

	/* The number of folders
	 */
	int number_of_folders;

	/* The number of folders that can be stored in the allocated memory
	 */
	int folders_capacity;

	/* The number of folders that were not written
	 * A folder is written when the file is finalized
	 */
	int number_of_unwritten_folders;

	/* The first of the write items that were retrieved and not freed
	 * Which is maintained by the write item functions
	 */
	struct libpff_internal_write_item *first_item;

	/* The number of messages, attachments and recipients
	 * that were neither committed nor freed
	 */
	int number_of_uncommitted_items;

	/* The amount of memory used by the contents tables of
	 * the folders of which the contents were not sealed
	 */
	size64_t table_memory_usage;

	/* The estimated size of the blocks of the values of the message store
	 * and of the folders, that are written when the file is finalized
	 */
	size64_t pending_values_size;
};

int libpff_write_handle_initialize(
     libpff_write_handle_t **write_handle,
     libbfio_handle_t *file_io_handle,
     const int *abort,
     libcerror_error_t **error );

int libpff_write_handle_free(
     libpff_write_handle_t **write_handle,
     libcerror_error_t **error );

int libpff_write_handle_check_abort(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_write_handle_set_encryption_type(
     libpff_write_handle_t *write_handle,
     uint8_t encryption_type,
     libcerror_error_t **error );

int libpff_write_handle_set_record_key(
     libpff_write_handle_t *write_handle,
     const uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error );

int libpff_write_handle_set_options(
     libpff_write_handle_t *write_handle,
     uint32_t options,
     libcerror_error_t **error );

int libpff_write_handle_get_random_value(
     libpff_write_handle_t *write_handle,
     uint64_t *random_value,
     libcerror_error_t **error );

int libpff_write_handle_get_system_random_data(
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

int libpff_write_handle_generate_record_key(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_write_handle_get_record_key(
     libpff_write_handle_t *write_handle,
     uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error );

int libpff_write_handle_start(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_write_handle_require_writing(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_write_handle_update_state(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_write_handle_add_folder(
     libpff_write_handle_t *write_handle,
     int parent_folder_index,
     int *folder_index,
     libcerror_error_t **error );

int libpff_write_handle_get_folder_by_index(
     libpff_write_handle_t *write_handle,
     int folder_index,
     libpff_write_folder_builder_t **folder,
     libcerror_error_t **error );

int libpff_write_handle_get_folder_index_by_identifier(
     libpff_write_handle_t *write_handle,
     uint32_t identifier,
     int *folder_index,
     libcerror_error_t **error );

int libpff_write_handle_get_estimated_value_size(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint8_t is_table_value,
     uint64_t *estimated_size,
     libcerror_error_t **error );

int libpff_write_handle_set_folder_value(
     libpff_write_handle_t *write_handle,
     int folder_index,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_handle_set_store_value(
     libpff_write_handle_t *write_handle,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_handle_update_table_memory_usage(
     libpff_write_handle_t *write_handle,
     libpff_write_folder_builder_t *folder,
     libcerror_error_t **error );

int libpff_write_handle_seal_folder(
     libpff_write_handle_t *write_handle,
     int folder_index,
     libcerror_error_t **error );

int libpff_write_handle_get_memory_usage(
     libpff_write_handle_t *write_handle,
     size64_t *index_memory_usage,
     size64_t *table_memory_usage,
     libcerror_error_t **error );

int libpff_write_handle_get_estimated_final_size(
     libpff_write_handle_t *write_handle,
     size64_t *size,
     libcerror_error_t **error );

int libpff_write_handle_finalize(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

int libpff_write_handle_close(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_HANDLE_H ) */

