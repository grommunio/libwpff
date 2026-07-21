/*
 * Write folder builder functions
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

#if !defined( _LIBPFF_WRITE_FOLDER_BUILDER_H )
#define _LIBPFF_WRITE_FOLDER_BUILDER_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_set.h"
#include "libpff_write_table_context.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The (node) identifiers of the root folder and of the search folder
 * every file contains, also see [MS-PST] 2.4.1 and 2.7.1
 */
#define LIBPFF_WRITE_FOLDER_IDENTIFIER_ROOT			0x00000122UL
#define LIBPFF_WRITE_FOLDER_IDENTIFIER_SEARCH_FOLDER		0x00002223UL

/* The index of the folders every file contains
 */
#define LIBPFF_WRITE_FOLDER_INDEX_ROOT				0
#define LIBPFF_WRITE_FOLDER_INDEX_IPM_SUBTREE			1
#define LIBPFF_WRITE_FOLDER_INDEX_SEARCH_ROOT			2
#define LIBPFF_WRITE_FOLDER_INDEX_DELETED_ITEMS			3

/* The size of the name of the search folder
 */
#define LIBPFF_WRITE_FOLDER_SEARCH_FOLDER_NAME_SIZE		40

/* The maximum size of the display name and of the container class
 * of a folder in bytes
 * Which is that of 1023 UTF-16 characters, the Inbox Repair Tool of Outlook
 * reports the hierarchy table row of a folder with a longer value
 */
#define LIBPFF_WRITE_FOLDER_MAXIMUM_STRING_SIZE			2046

typedef struct libpff_write_folder_builder libpff_write_folder_builder_t;

struct libpff_write_folder_builder
{
	/* The (node) identifier
	 */
	uint32_t identifier;

	/* The index in the folders array
	 */
	int index;

	/* The index of the parent folder
	 * Which is that of the folder itself for the root folder
	 */
	int parent_index;

	/* The index of the first sub folder or -1 if there is none
	 */
	int first_sub_folder_index;

	/* The index of the last sub folder or -1 if there is none
	 */
	int last_sub_folder_index;

	/* The index of the next sub folder of the parent folder
	 * or -1 if there is none
	 */
	int next_sibling_index;

	/* The depth
	 * Which is 0 for the root folder
	 */
	uint16_t depth;

	/* Value to indicate the contents were sealed
	 */
	uint8_t contents_are_sealed;

	/* Value to indicate the folder was written
	 */
	uint8_t is_written;

	/* The property set
	 */
	libpff_write_property_set_t *property_set;

	/* The number of (committed) messages
	 */
	uint32_t number_of_messages;

	/* The number of (committed) messages that were not read
	 */
	uint32_t number_of_unread_messages;

	/* The number of (committed) associated messages
	 */
	uint32_t number_of_associated_messages;

	/* The number of sub folders
	 */
	uint32_t number_of_sub_folders;

	/* The number of messages that were neither committed nor freed
	 */
	uint32_t number_of_open_messages;

	/* The contents table
	 * Which is NULL until the first row and after the contents were sealed
	 */
	libpff_write_table_context_t *contents_table;

	/* The associated contents table
	 * Which is NULL until the first row and after the contents were sealed
	 */
	libpff_write_table_context_t *associated_contents_table;

	/* The amount of memory used by the tables
	 * Which is maintained by the write handle
	 */
	size64_t table_memory_usage;

	/* The data and sub nodes identifiers of the property context,
	 * which are set after the folder was written
	 */
	uint64_t data_identifier;
	uint64_t sub_nodes_identifier;

	/* The data and sub nodes identifiers of the hierarchy table,
	 * which are set after the folder was written
	 */
	uint64_t hierarchy_data_identifier;
	uint64_t hierarchy_sub_nodes_identifier;

	/* The data and sub nodes identifiers of the contents table,
	 * which are set after the contents were sealed
	 */
	uint64_t contents_data_identifier;
	uint64_t contents_sub_nodes_identifier;

	/* The data and sub nodes identifiers of the associated contents table,
	 * which are set after the contents were sealed
	 */
	uint64_t associated_data_identifier;
	uint64_t associated_sub_nodes_identifier;
};

extern const uint8_t libpff_write_folder_builder_search_folder_name[ LIBPFF_WRITE_FOLDER_SEARCH_FOLDER_NAME_SIZE ];

int libpff_write_folder_builder_initialize(
     libpff_write_folder_builder_t **folder,
     uint32_t identifier,
     int index,
     int parent_index,
     uint16_t depth,
     libcerror_error_t **error );

int libpff_write_folder_builder_free(
     libpff_write_folder_builder_t **folder,
     libcerror_error_t **error );

int libpff_write_folder_builder_set_value(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_folder_builder_can_add_message(
     libpff_write_folder_builder_t *folder,
     libcerror_error_t **error );

int libpff_write_folder_builder_get_table_memory_usage(
     libpff_write_folder_builder_t *folder,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_folder_builder_write_empty_table(
     libpff_write_ndb_t *ndb,
     int template_type,
     uint64_t *data_identifier,
     libcerror_error_t **error );

int libpff_write_folder_builder_create_contents_table(
     libpff_write_ndb_t *ndb,
     uint8_t is_associated,
     uint8_t has_extended_columns,
     libpff_write_table_context_t **table_context,
     libcerror_error_t **error );

int libpff_write_folder_builder_prepare_message_row(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     uint8_t is_associated,
     libcerror_error_t **error );

int libpff_write_folder_builder_append_message_row(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     uint8_t is_associated,
     uint32_t identifier,
     libpff_write_property_set_t *property_set,
     uint32_t message_status,
     const uint8_t *conversation_identifier,
     libcerror_error_t **error );

int libpff_write_folder_builder_seal_contents(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_folder_builder_append_hierarchy_row(
     libpff_write_table_context_t *table_context,
     libpff_write_ndb_t *ndb,
     uint32_t identifier,
     const uint8_t *name,
     size_t name_size,
     uint32_t number_of_messages,
     uint32_t number_of_unread_messages,
     uint8_t has_sub_folders,
     const uint8_t *container_class,
     size_t container_class_size,
     uint8_t has_container_class,
     libcerror_error_t **error );

int libpff_write_folder_builder_write_hierarchy_table(
     libpff_write_folder_builder_t *folder,
     libpff_write_folder_builder_t * const *folders,
     int number_of_folders,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_folder_builder_write(
     libpff_write_folder_builder_t *folder,
     libpff_write_folder_builder_t * const *folders,
     int number_of_folders,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_folder_builder_add_nodes(
     libpff_write_folder_builder_t *folder,
     libpff_write_folder_builder_t * const *folders,
     int number_of_folders,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_FOLDER_BUILDER_H ) */

