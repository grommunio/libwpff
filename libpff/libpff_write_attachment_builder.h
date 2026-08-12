/*
 * Write attachment builder functions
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

#if !defined( _LIBPFF_WRITE_ATTACHMENT_BUILDER_H )
#define _LIBPFF_WRITE_ATTACHMENT_BUILDER_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_handle.h"
#include "libpff_write_message_builder.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The number of mirror properties of an attachment
 * Which are the columns of the attachment table template that
 * contain a value of an attachment, also see [MS-PST] 2.4.6.1.1
 */
#define LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES	4

/* The maximum number of messages that can be embedded in each other
 * Note that [MS-PST] does not define a maximum, an embedded message is
 * a sub node of an attachment that is a sub node of its message, hence
 * every embedded message adds 2 levels of sub node trees, the maximum
 * bounds the recursion needed to read the file
 */
#define LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH		32

/* The attachment states
 * OPEN:      values, data and an embedded message can be added
 * COMMITTED: the attachment was written and is part of its message
 * INVALID:   the commit failed, the attachment can only be freed
 */
enum LIBPFF_WRITE_ATTACHMENT_STATES
{
	LIBPFF_WRITE_ATTACHMENT_STATE_OPEN		= 1,
	LIBPFF_WRITE_ATTACHMENT_STATE_COMMITTED		= 2,
	LIBPFF_WRITE_ATTACHMENT_STATE_INVALID		= 3
};

/* The attachment data types
 * NONE:             the attachment has no data (0x3701)
 * BINARY:           the data is a binary value (0x37010102)
 * OBJECT:           the data is an object (0x3701000d) that is stored
 *                   as the data of a sub node of the attachment
 * EMBEDDED_MESSAGE: the data is an object (0x3701000d) that is a message
 *                   stored as a sub node of the attachment
 */
enum LIBPFF_WRITE_ATTACHMENT_DATA_TYPES
{
	LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE			= 0,
	LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY		= 1,
	LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT		= 2,
	LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE	= 3
};

struct libpff_write_attachment_builder
{
	/* The write handle
	 * Which is not owned by the attachment builder
	 */
	libpff_write_handle_t *write_handle;

	/* The message the attachment is part of
	 * Which is not owned by the attachment builder
	 */
	libpff_write_message_builder_t *message;

	/* The state
	 */
	uint8_t state;

	/* The data type
	 */
	uint8_t data_type;

	/* The transaction
	 * Which contains the blocks that were written for the attachment, except
	 * for those of the values that are stored as the data of a sub node
	 * and of the object data
	 */
	libpff_write_transaction_t *transaction;

	/* The property set
	 * Which is freed when the attachment is committed
	 */
	libpff_write_property_set_t *property_set;

	/* The sub node tree
	 */
	libpff_write_sub_node_tree_t *sub_node_tree;

	/* Value to indicate the stream of the object data is open
	 */
	uint8_t object_stream_is_open;

	/* The data tree of the object data
	 * Which is only set while the stream of the object data is open
	 */
	libpff_write_data_tree_t *object_data_tree;

	/* The transaction of the blocks of the object data
	 */
	libpff_write_transaction_t *object_transaction;

	/* The size of the data that was written to the stream of the object data
	 */
	uint64_t object_stream_size;

	/* The (sub node) identifier, the data identifier and the size of
	 * the object data or of the embedded message
	 * The size of an embedded message is its message size (0x0e08)
	 * The object data size is the size of the data of the sub node and
	 * of the data of its sub nodes
	 */
	uint32_t object_identifier;
	uint64_t object_data_identifier;
	uint64_t object_sub_nodes_identifier;
	uint32_t object_size;
	uint64_t object_data_size;

	/* The (sub node) identifier
	 * Which is 0 until the attachment is committed
	 */
	uint32_t identifier;

	/* The attachment size (0x0e20)
	 * Which is set when the attachment is committed
	 */
	uint32_t attachment_size;

	/* The number of embedded messages that were neither committed nor freed
	 * Which is 0 or 1
	 */
	int number_of_open_sub_items;
};

extern const libpff_write_mirror_property_t libpff_write_attachment_builder_mirror_properties[ LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES ];

int libpff_write_attachment_builder_initialize(
     libpff_write_attachment_builder_t **attachment,
     libpff_write_message_builder_t *message,
     libcerror_error_t **error );

int libpff_write_attachment_builder_free(
     libpff_write_attachment_builder_t **attachment,
     uint8_t discard,
     libcerror_error_t **error );

int libpff_write_attachment_builder_discard_object(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error );

int libpff_write_attachment_builder_set_value(
     libpff_write_attachment_builder_t *attachment,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_attachment_builder_open_stream(
     libpff_write_attachment_builder_t *attachment,
     uint16_t entry_type,
     uint16_t value_type,
     libcerror_error_t **error );

ssize_t libpff_write_attachment_builder_write_stream(
         libpff_write_attachment_builder_t *attachment,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error );

int libpff_write_attachment_builder_close_stream(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error );

int libpff_write_attachment_builder_add_embedded_message(
     libpff_write_attachment_builder_t *attachment,
     libpff_write_message_builder_t **message,
     libcerror_error_t **error );

int libpff_write_attachment_builder_set_default_values(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error );

int libpff_write_attachment_builder_commit(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_ATTACHMENT_BUILDER_H ) */

