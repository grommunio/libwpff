/*
 * Write (message) store builder functions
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

#if !defined( _LIBPFF_WRITE_STORE_BUILDER_H )
#define _LIBPFF_WRITE_STORE_BUILDER_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_set.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The (node) identifiers of the nodes every file contains,
 * also see [MS-PST] 2.4.1 and 2.7.1
 */
#define LIBPFF_WRITE_STORE_IDENTIFIER_MESSAGE_STORE		0x00000021UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_NAME_TO_ID_MAP		0x00000061UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_MANAGEMENT_QUEUE	0x000001e1UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_ACTIVITY_LIST	0x00000201UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_DOMAIN_OBJECT	0x00000261UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_HIERARCHY_TEMPLATE	0x0000060dUL
#define LIBPFF_WRITE_STORE_IDENTIFIER_CONTENTS_TEMPLATE		0x0000060eUL
#define LIBPFF_WRITE_STORE_IDENTIFIER_ASSOCIATED_TEMPLATE	0x0000060fUL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_CONTENTS_TEMPLATE	0x00000610UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_RECEIVE_FOLDERS		0x0000062bUL
#define LIBPFF_WRITE_STORE_IDENTIFIER_OUTGOING_QUEUE		0x0000064cUL
#define LIBPFF_WRITE_STORE_IDENTIFIER_ATTACHMENTS_TEMPLATE	0x00000671UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_RECIPIENTS_TEMPLATE	0x00000692UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_TEMPLATE_16	0x000006b6UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_TEMPLATE_17	0x000006d7UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_TEMPLATE_18	0x000006f8UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_ITEM_IDENTIFIER_MAP	0x00000c01UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_UPDATE_QUEUE	0x00000ec1UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_UPDATE_QUEUE	0x00002226UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_CRITERIA		0x00002227UL
#define LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_CONTENTS		0x00002230UL

/* The size of the record key
 */
#define LIBPFF_WRITE_STORE_RECORD_KEY_SIZE			16

/* The size of an entry identifier, also see [MS-PST] 2.4.3.2
 */
#define LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE		24

/* The maximum size of a message class in bytes
 * Which is that of 255 UTF-16 characters
 */
#define LIBPFF_WRITE_STORE_MAXIMUM_MESSAGE_CLASS_SIZE		510

/* The maximum number of receive folders
 */
#define LIBPFF_WRITE_STORE_MAXIMUM_NUMBER_OF_RECEIVE_FOLDERS	65536

typedef struct libpff_write_receive_folder libpff_write_receive_folder_t;

struct libpff_write_receive_folder
{
	/* The message class
	 * Which is an UTF-16 little-endian string without end-of-string
	 * character, NULL for the empty message class
	 */
	uint8_t *message_class;

	/* The size of the message class
	 */
	size_t message_class_size;

	/* The (node) identifier of the folder
	 */
	uint32_t folder_identifier;
};

typedef struct libpff_write_store_builder libpff_write_store_builder_t;

struct libpff_write_store_builder
{
	/* The property set
	 */
	libpff_write_property_set_t *property_set;

	/* The receive folders
	 * Which are stored in the order the message classes were first set,
	 * the first one is that of the empty message class
	 */
	libpff_write_receive_folder_t *receive_folders;

	/* The number of receive folders
	 */
	int number_of_receive_folders;

	/* The number of receive folders that can be stored in the allocated memory
	 */
	int receive_folders_capacity;

	/* The size of the message classes of the receive folders
	 */
	size64_t receive_folders_data_size;

	/* The record key
	 */
	uint8_t record_key[ LIBPFF_WRITE_STORE_RECORD_KEY_SIZE ];
};

int libpff_write_store_builder_copy_entry_identifier(
     const uint8_t *record_key,
     uint32_t identifier,
     uint8_t *entry_identifier,
     size_t entry_identifier_size,
     libcerror_error_t **error );

int libpff_write_store_builder_initialize(
     libpff_write_store_builder_t **store,
     const uint8_t *record_key,
     uint32_t ipm_sub_tree_identifier,
     uint32_t search_root_identifier,
     uint32_t deleted_items_identifier,
     uint32_t options,
     libcerror_error_t **error );

int libpff_write_store_builder_free(
     libpff_write_store_builder_t **store,
     libcerror_error_t **error );

int libpff_write_store_builder_set_value(
     libpff_write_store_builder_t *store,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_store_builder_set_receive_folder(
     libpff_write_store_builder_t *store,
     const uint8_t *message_class,
     size_t message_class_size,
     uint32_t folder_identifier,
     libcerror_error_t **error );

int libpff_write_store_builder_get_valid_folder_mask(
     libpff_write_store_builder_t *store,
     uint32_t *valid_folder_mask,
     libcerror_error_t **error );

int libpff_write_store_builder_write_property_context(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint32_t identifier,
     uint32_t parent_identifier,
     libcerror_error_t **error );

int libpff_write_store_builder_write_templates(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_store_builder_write_internal_nodes(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_store_builder_write_search_nodes(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_store_builder_write_receive_folder_table(
     libpff_write_store_builder_t *store,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

int libpff_write_store_builder_write(
     libpff_write_store_builder_t *store,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_STORE_BUILDER_H ) */

