/*
 * Write message builder functions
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

#if !defined( _LIBPFF_WRITE_MESSAGE_BUILDER_H )
#define _LIBPFF_WRITE_MESSAGE_BUILDER_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_handle.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_table_context.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The number of mirror properties of a message: those of the columns
 * of the contents table with its extended set of columns and of
 * the associated contents table
 */
#define LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES	58

/* The maximum size of the body prefix (0x6619): 255 characters
 * in UTF-16 little-endian, as written by Outlook
 */
#define LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE			510

/* The maximum size of the subject prefix (0x003d): 254 characters
 * in UTF-16 little-endian, the length of the prefix plus one is stored
 * in a character of the subject, also see [MS-PST] 2.5.3.1.1.1
 */
#define LIBPFF_WRITE_MESSAGE_BUILDER_SUBJECT_PREFIX_MAXIMUM_SIZE		508

/* The number of columns of the recipient table template that
 * contain a value of a recipient, also see [MS-PST] 2.4.5.3.1
 */
#define LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES		12

/* The maximum number of columns of a recipient table that are not
 * a column of the recipient table template, the template has
 * the row identifier and the row version column as well
 */
#define LIBPFF_WRITE_MESSAGE_BUILDER_MAXIMUM_NUMBER_OF_RECIPIENT_TAGS		( LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS - LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES - 2 )

/* The message states
 * OPEN:      values and recipients can be added
 * COMMITTED: the message was written and is part of its folder
 * INVALID:   the commit failed, the message can only be freed
 */
enum LIBPFF_WRITE_MESSAGE_STATES
{
	LIBPFF_WRITE_MESSAGE_STATE_OPEN			= 1,
	LIBPFF_WRITE_MESSAGE_STATE_COMMITTED		= 2,
	LIBPFF_WRITE_MESSAGE_STATE_INVALID		= 3
};

/* The attachment (builder) is defined in libpff_write_attachment_builder.h
 */
typedef struct libpff_write_attachment_builder libpff_write_attachment_builder_t;

typedef struct libpff_write_message_builder libpff_write_message_builder_t;

struct libpff_write_message_builder
{
	/* The write handle
	 * Which is not owned by the message builder
	 */
	libpff_write_handle_t *write_handle;

	/* The type
	 * Which is the write item type of a message, an associated message
	 * or an embedded message
	 */
	uint8_t type;

	/* The state
	 */
	uint8_t state;

	/* The index of the folder
	 * Which is -1 for an embedded message
	 */
	int folder_index;

	/* The attachment an embedded message is the data of
	 * Which is not owned by the message builder, it is NULL for
	 * a message of a folder
	 */
	libpff_write_attachment_builder_t *attachment;

	/* The transaction
	 * Which contains the blocks that were written for the message and
	 * for its attachments that were committed, except for those of the values
	 * of the message that are stored as the data of a sub node
	 */
	libpff_write_transaction_t *transaction;

	/* The property set
	 * Which is freed when the message is committed
	 */
	libpff_write_property_set_t *property_set;

	/* The sub node tree
	 */
	libpff_write_sub_node_tree_t *sub_node_tree;

	/* The property sets of the recipients that were committed
	 */
	libpff_write_property_set_t **recipients;

	/* The row identifiers of the recipients that were committed
	 */
	uint32_t *recipient_row_identifiers;

	/* The number of recipients that were committed
	 */
	int number_of_recipients;

	/* The number of recipients that can be stored in the allocated memory
	 */
	int recipients_capacity;

	/* The tags of the values of the recipients that were committed
	 * and that are not a column of the recipient table template,
	 * sorted and without duplicates
	 */
	uint32_t recipient_tags[ LIBPFF_WRITE_MESSAGE_BUILDER_MAXIMUM_NUMBER_OF_RECIPIENT_TAGS ];

	/* The number of tags of the values of the recipients
	 */
	int number_of_recipient_tags;

	/* The attachment table
	 * Which contains a row for every attachment that was committed,
	 * it is NULL until the first attachment is committed
	 */
	libpff_write_table_context_t *attachment_table;

	/* The number of attachments that were committed
	 */
	int number_of_attachments;

	/* The message status (0x0e17)
	 * Which is a value of the row of the contents table
	 */
	uint32_t message_status;

	/* Value to indicate the conversation index is tracked (0x3016)
	 * Which determines the conversation identifier (0x3013) of the row
	 * of the contents table
	 */
	uint8_t conversation_index_tracking;

	/* The subject prefix (0x003d) that was set last with the value type
	 * string Unicode (0x001f)
	 * Which determines the length of the prefix that is stored in
	 * the subject (0x0037) when the message is committed
	 */
	uint8_t subject_prefix[ LIBPFF_WRITE_MESSAGE_BUILDER_SUBJECT_PREFIX_MAXIMUM_SIZE ];

	/* The size of the subject prefix
	 */
	size_t subject_prefix_size;

	/* Value to indicate the subject prefix was set
	 */
	uint8_t subject_prefix_is_set;

	/* The (node) identifier
	 * Which is 0 until the message is committed
	 */
	uint32_t identifier;

	/* The message size (0x0e08)
	 * Which is set when the message is written
	 */
	uint32_t message_size;

	/* The size of the data of the node and of the data of its sub nodes
	 * Which is set when the message is written, the message size
	 * is this size as a 32-bit value
	 */
	uint64_t data_size;

	/* The data and sub nodes identifiers
	 * Which are set when the message is written
	 */
	uint64_t data_identifier;
	uint64_t sub_nodes_identifier;

	/* The number of recipients and attachments that were neither
	 * committed nor freed
	 */
	int number_of_open_sub_items;

	/* The start of the data of the body (0x1000) that was set last
	 * with the value type string Unicode (0x001f)
	 * Which the body prefix (0x6619) is created from when the message
	 * is committed
	 */
	uint8_t body_prefix[ LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE ];

	/* The size of the start of the data of the body
	 */
	size_t body_prefix_size;

	/* The start of the data of the open stream if it is
	 * that of a body (0x1000) with the value type string Unicode (0x001f)
	 */
	uint8_t stream_body_prefix[ LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE ];

	/* The size of the start of the data of the open stream
	 */
	size_t stream_body_prefix_size;
};

extern const libpff_write_mirror_property_t libpff_write_message_builder_extended_mirror_properties[ LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES ];

extern const libpff_write_mirror_property_t libpff_write_message_builder_recipient_properties[ LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES ];

int libpff_write_message_builder_initialize(
     libpff_write_message_builder_t **message,
     libpff_write_handle_t *write_handle,
     uint8_t type,
     int folder_index,
     libcerror_error_t **error );

int libpff_write_message_builder_free(
     libpff_write_message_builder_t **message,
     uint8_t discard,
     libcerror_error_t **error );

int libpff_write_message_builder_set_associated(
     libpff_write_message_builder_t *message,
     uint8_t is_associated,
     libcerror_error_t **error );

int libpff_write_message_builder_set_value(
     libpff_write_message_builder_t *message,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_message_builder_open_stream(
     libpff_write_message_builder_t *message,
     uint16_t entry_type,
     uint16_t value_type,
     libcerror_error_t **error );

ssize_t libpff_write_message_builder_write_stream(
         libpff_write_message_builder_t *message,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error );

int libpff_write_message_builder_close_stream(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_add_recipient(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t **recipient,
     libcerror_error_t **error );

int libpff_write_message_builder_recipient_set_value(
     libpff_write_property_set_t *recipient,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_message_builder_add_recipient_tags(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t *recipient,
     libcerror_error_t **error );

int libpff_write_message_builder_commit_recipient(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t **recipient,
     uint32_t *row_identifier,
     libcerror_error_t **error );

int libpff_write_message_builder_discard_recipient(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t **recipient,
     libcerror_error_t **error );

int libpff_write_message_builder_get_recipient_names(
     libpff_write_message_builder_t *message,
     uint32_t recipient_type,
     uint8_t **names_data,
     size_t *names_data_size,
     libcerror_error_t **error );

int libpff_write_message_builder_set_default_value(
     libpff_write_message_builder_t *message,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_message_builder_set_subject_marker(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_get_conversation_identifier(
     libpff_write_message_builder_t *message,
     uint8_t *identifier,
     size_t identifier_size,
     libcerror_error_t **error );

int libpff_write_message_builder_set_default_values(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_insert_tag(
     uint32_t *tags,
     int *number_of_tags,
     int maximum_number_of_tags,
     uint32_t tag,
     libcerror_error_t **error );

int libpff_write_message_builder_write_recipient_table(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_prepare_attachment_table(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_add_attachment(
     libpff_write_message_builder_t *message,
     uint32_t identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     const libpff_write_cell_t *cells,
     const uint64_t *cell_data_identifiers,
     int number_of_cells,
     uint64_t data_size,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error );

int libpff_write_message_builder_write_attachment_table(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_merge_value_transactions(
     libpff_write_property_set_t *property_set,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error );

int libpff_write_message_builder_write(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_commit_embedded(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_message_builder_commit(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_MESSAGE_BUILDER_H ) */

