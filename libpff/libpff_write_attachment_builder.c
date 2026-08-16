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

#include <common.h>
#include <byte_stream.h>
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_mapi.h"
#include "libpff_write_attachment_builder.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_handle.h"
#include "libpff_write_message_builder.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_context.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_table_context.h"
#include "libpff_write_transaction.h"
#include "libpff_write_value.h"

/* The entry types of the values of an attachment, also see [MS-PST] 2.4.6.1.1
 * and 2.4.6.2
 */
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_SIZE		0x0e20
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_NUMBER		0x0e21
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_RECORD_KEY			0x0ff9
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA				0x3701
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_FILENAME			0x3704
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_METHOD			0x3705
#define LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_RENDERING_POSITION		0x370b

/* The attachment methods the library sets
 */
#define LIBPFF_WRITE_ATTACHMENT_METHOD_NONE				0
#define LIBPFF_WRITE_ATTACHMENT_METHOD_BY_VALUE				1
#define LIBPFF_WRITE_ATTACHMENT_METHOD_EMBEDDED_MESSAGE			5
#define LIBPFF_WRITE_ATTACHMENT_METHOD_OLE				6

/* The rendering position of an attachment that is not rendered
 * inside the body of its message
 */
#define LIBPFF_WRITE_ATTACHMENT_RENDERING_POSITION_NONE			0xffffffffUL

/* The values of an attachment that are columns of the attachment table
 * template, sorted by entry type, also see [MS-PST] 2.4.6.1.1
 * A value of an attachment with one of these entry types must have the value
 * type of the column
 */
const libpff_write_mirror_property_t libpff_write_attachment_builder_mirror_properties[ LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES ] = {
	{ 0x0e20, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x3704, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x3705, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x370b, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED } };

/* Creates an attachment builder
 * Make sure the value attachment is referencing, is set to NULL
 * The attachment is added to the recipients and attachments of the message
 * and to the items of the write handle that are neither committed nor freed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_initialize(
     libpff_write_attachment_builder_t **attachment,
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_attachment_builder_initialize";

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( *attachment != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment value already set.",
		 function );

		return( -1 );
	}
	if( message == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid message.",
		 function );

		return( -1 );
	}
	if( ( message->write_handle == NULL )
	 || ( message->write_handle->state != LIBPFF_WRITE_STATE_WRITING )
	 || ( message->write_handle->ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - write handle missing or not writing.",
		 function );

		return( -1 );
	}
	if( message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid message - unsupported state.",
		 function );

		return( -1 );
	}
	*attachment = memory_allocate_structure(
	               libpff_write_attachment_builder_t );

	if( *attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create attachment.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *attachment,
	     0,
	     sizeof( libpff_write_attachment_builder_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear attachment.",
		 function );

		memory_free(
		 *attachment );

		*attachment = NULL;

		return( -1 );
	}
	( *attachment )->write_handle = message->write_handle;
	( *attachment )->message      = message;
	( *attachment )->state        = LIBPFF_WRITE_ATTACHMENT_STATE_OPEN;
	( *attachment )->data_type    = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE;

	if( libpff_write_transaction_initialize(
	     &( ( *attachment )->transaction ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create transaction.",
		 function );

		goto on_error;
	}
	if( libpff_write_transaction_initialize(
	     &( ( *attachment )->object_transaction ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create object transaction.",
		 function );

		goto on_error;
	}
	/* The values that are columns of the attachment table must have
	 * the value type of the column, so that the row of the attachment
	 * can be created from its values
	 */
	if( libpff_write_property_set_initialize(
	     &( ( *attachment )->property_set ),
	     LIBPFF_WRITE_SPILL_IMMEDIATELY,
	     libpff_write_attachment_builder_mirror_properties,
	     LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create property set.",
		 function );

		goto on_error;
	}
	if( libpff_write_sub_node_tree_initialize(
	     &( ( *attachment )->sub_node_tree ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create sub node tree.",
		 function );

		goto on_error;
	}
	message->number_of_open_sub_items++;

	message->write_handle->number_of_uncommitted_items++;

	return( 1 );

on_error:
	if( *attachment != NULL )
	{
		if( ( *attachment )->sub_node_tree != NULL )
		{
			libpff_write_sub_node_tree_free(
			 &( ( *attachment )->sub_node_tree ),
			 NULL );
		}
		if( ( *attachment )->property_set != NULL )
		{
			libpff_write_property_set_free(
			 &( ( *attachment )->property_set ),
			 NULL,
			 0,
			 NULL );
		}
		if( ( *attachment )->object_transaction != NULL )
		{
			libpff_write_transaction_free(
			 &( ( *attachment )->object_transaction ),
			 NULL );
		}
		if( ( *attachment )->transaction != NULL )
		{
			libpff_write_transaction_free(
			 &( ( *attachment )->transaction ),
			 NULL );
		}
		memory_free(
		 *attachment );

		*attachment = NULL;
	}
	return( -1 );
}

/* Frees an attachment builder
 * If discard is not 0 and the attachment was not committed, the blocks that
 * were written for the attachment, including those of an embedded message
 * that was committed, are marked as deleted and the attachment is removed
 * from the recipients and attachments of the message and from the items
 * of the write handle that are neither committed nor freed
 * Discard must be 0 if the write handle or the message no longer exists
 * The resources are freed even if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_free(
     libpff_write_attachment_builder_t **attachment,
     uint8_t discard,
     libcerror_error_t **error )
{
	libpff_write_ndb_t *ndb = NULL;
	static char *function   = "libpff_write_attachment_builder_free";
	int result              = 1;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( *attachment != NULL )
	{
		if( ( discard != 0 )
		 && ( ( *attachment )->state != LIBPFF_WRITE_ATTACHMENT_STATE_COMMITTED )
		 && ( ( *attachment )->write_handle != NULL ) )
		{
			ndb = ( *attachment )->write_handle->ndb;

			if( ( ndb != NULL )
			 && ( ( *attachment )->transaction != NULL ) )
			{
				if( libpff_write_property_set_rollback_transaction(
				     ndb,
				     ( *attachment )->transaction,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
					 "%s: unable to roll back transaction.",
					 function );

					result = -1;
				}
			}
			if( ( ndb != NULL )
			 && ( ( *attachment )->object_transaction != NULL ) )
			{
				if( libpff_write_property_set_rollback_transaction(
				     ndb,
				     ( *attachment )->object_transaction,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
					 "%s: unable to roll back object transaction.",
					 function );

					result = -1;
				}
			}
			if( ( ( *attachment )->message != NULL )
			 && ( ( *attachment )->message->number_of_open_sub_items > 0 ) )
			{
				( *attachment )->message->number_of_open_sub_items--;
			}
			if( ( *attachment )->write_handle->number_of_uncommitted_items > 0 )
			{
				( *attachment )->write_handle->number_of_uncommitted_items--;
			}
		}
		if( ( *attachment )->object_data_tree != NULL )
		{
			if( libpff_write_data_tree_free(
			     &( ( *attachment )->object_data_tree ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free object data tree.",
				 function );

				result = -1;
			}
		}
		if( ( *attachment )->property_set != NULL )
		{
			/* The values that are stored as the data of a sub node
			 * have their own transactions
			 */
			if( libpff_write_property_set_free(
			     &( ( *attachment )->property_set ),
			     ndb,
			     (uint8_t) ( ndb != NULL ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free property set.",
				 function );

				result = -1;
			}
		}
		if( ( *attachment )->sub_node_tree != NULL )
		{
			if( libpff_write_sub_node_tree_free(
			     &( ( *attachment )->sub_node_tree ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free sub node tree.",
				 function );

				result = -1;
			}
		}
		if( ( *attachment )->object_transaction != NULL )
		{
			if( libpff_write_transaction_free(
			     &( ( *attachment )->object_transaction ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free object transaction.",
				 function );

				result = -1;
			}
		}
		if( ( *attachment )->transaction != NULL )
		{
			if( libpff_write_transaction_free(
			     &( ( *attachment )->transaction ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free transaction.",
				 function );

				result = -1;
			}
		}
		memory_free(
		 *attachment );

		*attachment = NULL;
	}
	return( result );
}

/* Discards the object data: aborts the stream of the object data if it is
 * open and marks the blocks that were written for the object data as deleted
 * Afterwards the attachment has no data
 * The function has no effect if the data of the attachment is not object data
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_discard_object(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_attachment_builder_discard_object";
	int result            = 1;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->object_stream_is_open == 0 )
	 && ( attachment->data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT ) )
	{
		return( 1 );
	}
	if( attachment->object_data_tree != NULL )
	{
		if( libpff_write_data_tree_free(
		     &( attachment->object_data_tree ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free object data tree.",
			 function );

			result = -1;
		}
	}
	if( ( attachment->object_transaction != NULL )
	 && ( attachment->write_handle != NULL )
	 && ( attachment->write_handle->ndb != NULL ) )
	{
		if( libpff_write_property_set_rollback_transaction(
		     attachment->write_handle->ndb,
		     attachment->object_transaction,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to roll back object transaction.",
			 function );

			result = -1;
		}
	}
	attachment->object_stream_is_open       = 0;
	attachment->object_stream_size          = 0;
	attachment->object_identifier           = 0;
	attachment->object_data_identifier      = 0;
	attachment->object_sub_nodes_identifier = 0;
	attachment->object_size                 = 0;
	attachment->object_data_size            = 0;

	if( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT )
	{
		attachment->data_type = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE;
	}
	return( result );
}

/* Determines if the attachment can get data (0x3701) of a specific type
 * An attachment has binary data, which can be replaced, object data
 * or an embedded message, also see [MS-PST] 2.4.6.2
 * Returns 1 if successful or -1 on error
 */
static int libpff_write_attachment_builder_check_data_type(
            libpff_write_attachment_builder_t *attachment,
            uint8_t data_type,
            libcerror_error_t **error )
{
	static char *function = "libpff_write_attachment_builder_check_data_type";

	if( attachment->number_of_open_sub_items != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - has an embedded message that is neither committed nor freed.",
		 function );

		return( -1 );
	}
	if( ( attachment->object_stream_is_open != 0 )
	 || ( ( attachment->property_set != NULL )
	  &&  ( attachment->property_set->stream_is_open != 0 )
	  &&  ( attachment->property_set->stream_entry_type == LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - a stream of the data is open.",
		 function );

		return( -1 );
	}
	if( ( attachment->data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE )
	 && ( ( attachment->data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY )
	  ||  ( data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - data was already set.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Sets a value
 * A value of the same entry type is replaced
 * The attachment size (0x0e20) is maintained by the library, the attachment
 * number (0x0e21) and the record key (0x0ff9) are computed by a message
 * store provider, these are not stored, also see [MS-PST] 2.4.6.2
 * The data (0x3701) must be binary data, object data can only be set
 * by a stream, it cannot be set if the attachment has object data or
 * an embedded message
 * A value that is a column of the attachment table must have the value type
 * of the column
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_attachment_builder_set_value(
     libpff_write_attachment_builder_t *attachment,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_attachment_builder_set_value";

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->write_handle == NULL )
	 || ( attachment->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - missing write handle or property set.",
		 function );

		return( -1 );
	}
	if( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid attachment - unsupported state.",
		 function );

		return( -1 );
	}
	switch( entry_type )
	{
		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_SIZE:
		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_NUMBER:
		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_RECORD_KEY:
			return( 0 );

		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA:
			if( value_type != LIBPFF_VALUE_TYPE_BINARY_DATA )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: unsupported value type: 0x%04" PRIx16 " for entry type: 0x%04" PRIx16 ".",
				 function,
				 value_type,
				 entry_type );

				return( -1 );
			}
			if( libpff_write_attachment_builder_check_data_type(
			     attachment,
			     LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
				 "%s: unable to set data.",
				 function );

				return( -1 );
			}
			break;

		default:
			break;
	}
	if( libpff_write_property_set_set_value(
	     attachment->property_set,
	     attachment->write_handle->ndb,
	     entry_type,
	     value_type,
	     value_data,
	     value_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set value: 0x%04" PRIx16 " 0x%04" PRIx16 ".",
		 function,
		 entry_type,
		 value_type );

		libpff_write_handle_update_state(
		 attachment->write_handle,
		 NULL );

		return( -1 );
	}
	if( entry_type == LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA )
	{
		attachment->data_type = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY;
	}
	return( 1 );
}

/* Opens a stream to set a value in parts
 * The values that are not stored by libpff_write_attachment_builder_set_value
 * are not stored by a stream either, in which case no stream is opened
 * The stream of the data (0x3701) with the value type object (0x000d) stores
 * object data, which is written as the data of a sub node of the attachment,
 * also see [MS-PST] 2.4.6.2.2
 * An attachment can have a single open stream
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * no stream was opened or -1 on error
 */
int libpff_write_attachment_builder_open_stream(
     libpff_write_attachment_builder_t *attachment,
     uint16_t entry_type,
     uint16_t value_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_attachment_builder_open_stream";
	uint8_t data_type     = 0;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->write_handle == NULL )
	 || ( attachment->write_handle->ndb == NULL )
	 || ( attachment->property_set == NULL )
	 || ( attachment->object_transaction == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - missing write handle, property set or object transaction.",
		 function );

		return( -1 );
	}
	if( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid attachment - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( attachment->object_stream_is_open != 0 )
	 || ( attachment->property_set->stream_is_open != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - an entry value stream is already open.",
		 function );

		return( -1 );
	}
	switch( entry_type )
	{
		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_SIZE:
		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_NUMBER:
		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_RECORD_KEY:
			return( 0 );

		case LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA:
			if( value_type == LIBPFF_VALUE_TYPE_BINARY_DATA )
			{
				data_type = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY;
			}
			else if( value_type == LIBPFF_VALUE_TYPE_OBJECT )
			{
				data_type = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT;
			}
			else
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: unsupported value type: 0x%04" PRIx16 " for entry type: 0x%04" PRIx16 ".",
				 function,
				 value_type,
				 entry_type );

				return( -1 );
			}
			if( libpff_write_attachment_builder_check_data_type(
			     attachment,
			     data_type,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
				 "%s: unable to open stream of data.",
				 function );

				return( -1 );
			}
			break;

		default:
			break;
	}
	if( data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT )
	{
		if( libpff_write_data_tree_initialize(
		     &( attachment->object_data_tree ),
		     attachment->write_handle->ndb,
		     attachment->object_transaction,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create object data tree.",
			 function );

			return( -1 );
		}
		attachment->object_stream_size    = 0;
		attachment->object_stream_is_open = 1;

		return( 1 );
	}
	if( libpff_write_property_set_open_stream(
	     attachment->property_set,
	     attachment->write_handle->ndb,
	     entry_type,
	     value_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to open stream of value: 0x%04" PRIx16 " 0x%04" PRIx16 ".",
		 function,
		 entry_type,
		 value_type );

		return( -1 );
	}
	return( 1 );
}

/* Writes data to the open stream
 * The stream is aborted, hence the blocks that were written are marked as
 * deleted, if the data cannot be written or if it exceeds a maximum
 * Returns the number of bytes written or -1 on error
 */
ssize_t libpff_write_attachment_builder_write_stream(
         libpff_write_attachment_builder_t *attachment,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error )
{
	static char *function = "libpff_write_attachment_builder_write_stream";
	ssize_t write_count   = 0;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	 || ( attachment->property_set == NULL )
	 || ( ( attachment->object_stream_is_open == 0 )
	  &&  ( attachment->property_set->stream_is_open == 0 ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - no open entry value stream.",
		 function );

		return( -1 );
	}
	if( ( buffer == NULL )
	 && ( buffer_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( buffer_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid buffer size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( attachment->object_stream_is_open != 0 )
	{
		if( buffer_size == 0 )
		{
			return( 0 );
		}
		write_count = libpff_write_data_tree_write_buffer(
		               attachment->object_data_tree,
		               buffer,
		               buffer_size,
		               error );

		if( write_count != (ssize_t) buffer_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write buffer to object data tree.",
			 function );

			libpff_write_attachment_builder_discard_object(
			 attachment,
			 NULL );

			libpff_write_handle_update_state(
			 attachment->write_handle,
			 NULL );

			return( -1 );
		}
		attachment->object_stream_size += buffer_size;

		return( write_count );
	}
	write_count = libpff_write_property_set_write_stream(
	               attachment->property_set,
	               buffer,
	               buffer_size,
	               error );

	if( write_count != (ssize_t) buffer_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write buffer to stream.",
		 function );

		libpff_write_handle_update_state(
		 attachment->write_handle,
		 NULL );

		return( -1 );
	}
	return( write_count );
}

/* Closes the open stream and sets the value
 * Object data without size is not supported
 * The stream is aborted, hence the blocks that were written are marked as
 * deleted, if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_close_stream(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_attachment_builder_close_stream";
	uint64_t data_identifier     = 0;
	uint64_t data_size           = 0;
	uint32_t sub_node_identifier = 0;
	uint16_t stream_entry_type   = 0;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	 || ( attachment->write_handle == NULL )
	 || ( attachment->write_handle->ndb == NULL )
	 || ( attachment->property_set == NULL )
	 || ( ( attachment->object_stream_is_open == 0 )
	  &&  ( attachment->property_set->stream_is_open == 0 ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - no open entry value stream.",
		 function );

		return( -1 );
	}
	if( attachment->object_stream_is_open == 0 )
	{
		stream_entry_type = attachment->property_set->stream_entry_type;

		if( libpff_write_property_set_close_stream(
		     attachment->property_set,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to close stream.",
			 function );

			libpff_write_handle_update_state(
			 attachment->write_handle,
			 NULL );

			return( -1 );
		}
		if( stream_entry_type == LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA )
		{
			attachment->data_type = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY;
		}
		return( 1 );
	}
	if( attachment->object_stream_size == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported object data - missing data.",
		 function );

		goto on_error;
	}
	/* The node (identifier) type of the sub node of object data is 0x09,
	 * as demanded by the Inbox Repair Tool, which reports any other type but
	 * that of a message as "sub-object (tag=3701000D) with invalid NIDType",
	 * [MS-PST] 2.2.2.1 does not describe this type
	 */
	if( libpff_write_ndb_allocate_node_identifier(
	     attachment->write_handle->ndb,
	     LIBPFF_NODE_IDENTIFIER_TYPE_OBJECT_DATA,
	     &sub_node_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to allocate sub node identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_finalize(
	     attachment->object_data_tree,
	     &data_identifier,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finalize object data tree.",
		 function );

		goto on_error;
	}
	if( data_size > (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid object data size value exceeds maximum.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_free(
	     &( attachment->object_data_tree ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free object data tree.",
		 function );

		goto on_error;
	}
	attachment->object_stream_is_open       = 0;
	attachment->object_stream_size          = 0;
	attachment->data_type                   = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT;
	attachment->object_identifier           = sub_node_identifier;
	attachment->object_data_identifier      = data_identifier;
	attachment->object_sub_nodes_identifier = 0;
	attachment->object_size                 = (uint32_t) data_size;
	attachment->object_data_size            = data_size;

	return( 1 );

on_error:
	libpff_write_attachment_builder_discard_object(
	 attachment,
	 NULL );

	libpff_write_handle_update_state(
	 attachment->write_handle,
	 NULL );

	return( -1 );
}

/* Adds the embedded message of the attachment, also see [MS-PST] 2.4.6.2.2
 * Make sure the value message is referencing, is set to NULL
 * An attachment has either data or one embedded message
 * The message becomes the data of the attachment when it is committed,
 * if it is freed without having been committed the attachment has no data
 * The number of messages that are embedded in each other is limited to
 * LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_add_embedded_message(
     libpff_write_attachment_builder_t *attachment,
     libpff_write_message_builder_t **message,
     libcerror_error_t **error )
{
	libpff_write_message_builder_t *parent_message = NULL;
	static char *function                          = "libpff_write_attachment_builder_add_embedded_message";
	int embedding_depth                            = 1;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( attachment->write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - missing write handle.",
		 function );

		return( -1 );
	}
	if( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid attachment - unsupported state.",
		 function );

		return( -1 );
	}
	if( libpff_write_attachment_builder_check_data_type(
	     attachment,
	     LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: unable to add embedded message.",
		 function );

		return( -1 );
	}
	/* Determine the number of messages the embedded message would be embedded in
	 */
	parent_message = attachment->message;

	while( ( parent_message != NULL )
	    && ( parent_message->attachment != NULL ) )
	{
		embedding_depth++;

		parent_message = parent_message->attachment->message;
	}
	if( embedding_depth > LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: unable to add embedded message - embedding depth exceeds maximum: %d.",
		 function,
		 LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH );

		return( -1 );
	}
	if( libpff_write_message_builder_initialize(
	     message,
	     attachment->write_handle,
	     LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE,
	     -1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create embedded message.",
		 function );

		return( -1 );
	}
	( *message )->attachment = attachment;

	attachment->number_of_open_sub_items++;

	return( 1 );
}

/* Sets a 32-bit integer value
 * Returns 1 if successful or -1 on error
 */
static int libpff_write_attachment_builder_set_integer_32bit(
            libpff_write_attachment_builder_t *attachment,
            uint16_t entry_type,
            uint32_t value_32bit,
            libcerror_error_t **error )
{
	uint8_t value_data[ 4 ];

	static char *function = "libpff_write_attachment_builder_set_integer_32bit";

	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 value_32bit );

	if( libpff_write_property_set_set_value(
	     attachment->property_set,
	     attachment->write_handle->ndb,
	     entry_type,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	return( 1 );
}

/* Sets the values the library maintains and those every attachment must
 * have, also see [MS-PST] 2.4.6.1.1 and 2.4.6.2
 * The attachment size (0x0e20) is added without a value
 * The attachment method (0x3705) of an attachment with an embedded message
 * is 5, an attachment without attachment method, or with the attachment
 * method 5 and without embedded message, gets: 6 if it has object
 * data, 1 if it has binary data or 0 otherwise
 * An attachment without rendering position (0x370b) gets 0xffffffff
 * The data (0x3701) of an attachment with object data or with an embedded
 * message is an object that consists of the (sub node) identifier and the size
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_set_default_values(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_attachment_builder_set_default_values";
	const uint8_t *method_data = NULL;
	size_t method_data_size    = 0;
	uint32_t attachment_method = 0;
	uint16_t value_type        = 0;
	int property_index         = 0;
	int result                 = 0;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->write_handle == NULL )
	 || ( attachment->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - missing write handle or property set.",
		 function );

		return( -1 );
	}
	/* The attachment size is determined after all other values were set
	 */
	if( libpff_write_attachment_builder_set_integer_32bit(
	     attachment,
	     LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_SIZE,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set attachment size.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_property_index(
	          attachment->property_set,
	          LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_METHOD,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of attachment method.",
		 function );

		return( -1 );
	}
	else if( ( result != 0 )
	      && ( attachment->data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE ) )
	{
		/* The attachment method embedded message announces an object
		 * the attachment does not have
		 */
		method_data = NULL;

		if( libpff_write_property_set_get_value(
		     attachment->property_set,
		     LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_METHOD,
		     &value_type,
		     &method_data,
		     &method_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve attachment method.",
			 function );

			return( -1 );
		}
		if( ( value_type == LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED )
		 && ( method_data != NULL )
		 && ( method_data_size == 4 ) )
		{
			byte_stream_copy_to_uint32_little_endian(
			 method_data,
			 attachment_method );

			if( attachment_method == LIBPFF_WRITE_ATTACHMENT_METHOD_EMBEDDED_MESSAGE )
			{
				result = 0;
			}
		}
	}
	if( ( result == 0 )
	 || ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE ) )
	{
		switch( attachment->data_type )
		{
			case LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE:
				attachment_method = LIBPFF_WRITE_ATTACHMENT_METHOD_EMBEDDED_MESSAGE;
				break;

			case LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT:
				attachment_method = LIBPFF_WRITE_ATTACHMENT_METHOD_OLE;
				break;

			case LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY:
				attachment_method = LIBPFF_WRITE_ATTACHMENT_METHOD_BY_VALUE;
				break;

			default:
				attachment_method = LIBPFF_WRITE_ATTACHMENT_METHOD_NONE;
				break;
		}
		if( libpff_write_attachment_builder_set_integer_32bit(
		     attachment,
		     LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_METHOD,
		     attachment_method,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set attachment method.",
			 function );

			return( -1 );
		}
	}
	result = libpff_write_property_set_get_property_index(
	          attachment->property_set,
	          LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_RENDERING_POSITION,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of rendering position.",
		 function );

		return( -1 );
	}
	else if( result == 0 )
	{
		if( libpff_write_attachment_builder_set_integer_32bit(
		     attachment,
		     LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_RENDERING_POSITION,
		     (uint32_t) LIBPFF_WRITE_ATTACHMENT_RENDERING_POSITION_NONE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set rendering position.",
			 function );

			return( -1 );
		}
	}
	if( ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT )
	 || ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE ) )
	{
		if( libpff_write_property_set_set_object(
		     attachment->property_set,
		     attachment->write_handle->ndb,
		     LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_DATA,
		     attachment->object_identifier,
		     attachment->object_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set data object.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Commits an attachment: writes its property context and its sub node tree
 * and makes it a sub node and a row of the attachment table of its message,
 * also see [MS-PST] 2.4.6
 * The (sub node) identifier of the attachment is allocated here
 * The attachment size is the sum of the value data sizes of the attachment,
 * that of the attachment size included, in which the size of the object data
 * or of the embedded message takes the place of the value data size of
 * the object value, as written by Outlook, of a sum of 4 GiB and more
 * the lower 32 bits are stored
 * The blocks that were written for the attachment become part of
 * the transaction of the message
 * Fails without changing the attachment if it has a stream or an embedded
 * message that is neither committed nor freed
 * Any other error changes the state of the attachment into invalid
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_builder_commit(
     libpff_write_attachment_builder_t *attachment,
     libcerror_error_t **error )
{
	libpff_write_cell_t cells[ LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES ];
	uint64_t cell_data_identifiers[ LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES ];

	libpff_write_handle_t *write_handle = NULL;
	const uint8_t *cell_data            = NULL;
	static char *function               = "libpff_write_attachment_builder_commit";
	size_t cell_data_size               = 0;
	uint64_t attachment_size            = 0;
	uint64_t cell_data_identifier       = 0;
	uint64_t data_identifier            = 0;
	uint64_t data_size                  = 0;
	uint64_t sub_nodes_data_size        = 0;
	uint64_t sub_nodes_identifier       = 0;
	uint32_t identifier                 = 0;
	uint16_t value_type                 = 0;
	int mirror_index                    = 0;
	int number_of_cells                 = 0;
	int result                          = 0;

	if( attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid attachment.",
		 function );

		return( -1 );
	}
	write_handle = attachment->write_handle;

	if( ( write_handle == NULL )
	 || ( write_handle->ndb == NULL )
	 || ( write_handle->state != LIBPFF_WRITE_STATE_WRITING ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - write handle missing or not writing.",
		 function );

		return( -1 );
	}
	if( ( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	 || ( attachment->property_set == NULL )
	 || ( attachment->sub_node_tree == NULL )
	 || ( attachment->transaction == NULL )
	 || ( attachment->object_transaction == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid attachment - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( attachment->message == NULL )
	 || ( attachment->message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid attachment - message missing or in an unsupported state.",
		 function );

		return( -1 );
	}
	if( ( attachment->object_stream_is_open != 0 )
	 || ( attachment->property_set->stream_is_open != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - an entry value stream is open.",
		 function );

		return( -1 );
	}
	if( attachment->number_of_open_sub_items != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - has an embedded message that is neither committed nor freed.",
		 function );

		return( -1 );
	}
	/* The table is created before anything is written, so that
	 * a failure to do so leaves the attachment unchanged
	 */
	if( libpff_write_message_builder_prepare_attachment_table(
	     attachment->message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to prepare attachment table of message.",
		 function );

		return( -1 );
	}
	if( libpff_write_attachment_builder_set_default_values(
	     attachment,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set default values.",
		 function );

		goto on_error;
	}
	/* The value data size of the attachment size itself is part of
	 * the attachment size, the size of the object replaces the value data
	 * size of the object value, as written by Outlook
	 */
	attachment_size = attachment->property_set->total_value_data_size;

	if( ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT )
	 || ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE ) )
	{
		if( attachment_size >= LIBPFF_WRITE_VALUE_OBJECT_DATA_SIZE )
		{
			attachment_size -= LIBPFF_WRITE_VALUE_OBJECT_DATA_SIZE;
		}
		attachment_size += attachment->object_size;
	}
	/* The Inbox Repair Tool of Outlook determines the attachment size as
	 * a 32-bit value and reports an attachment with another value
	 * ("missing or invalid PR_ATTACH_SIZE")
	 */
	attachment->attachment_size = (uint32_t) ( attachment_size & 0xffffffffUL );

	if( libpff_write_attachment_builder_set_integer_32bit(
	     attachment,
	     LIBPFF_WRITE_ATTACHMENT_ENTRY_TYPE_ATTACHMENT_SIZE,
	     attachment->attachment_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set attachment size.",
		 function );

		goto on_error;
	}
	/* The object data and the embedded message are sub nodes of the attachment
	 */
	if( ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_OBJECT )
	 || ( attachment->data_type == LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE ) )
	{
		if( libpff_write_sub_node_tree_append(
		     attachment->sub_node_tree,
		     attachment->object_identifier,
		     attachment->object_data_identifier,
		     attachment->object_sub_nodes_identifier,
		     attachment->object_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append data object: 0x%08" PRIx32 " to sub node tree.",
			 function,
			 attachment->object_identifier );

			goto on_error;
		}
	}
	if( libpff_write_property_context_write(
	     attachment->property_set,
	     write_handle->ndb,
	     attachment->transaction,
	     attachment->sub_node_tree,
	     0,
	     &data_identifier,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write property context.",
		 function );

		goto on_error;
	}
	if( libpff_write_sub_node_tree_get_data_size(
	     attachment->sub_node_tree,
	     &sub_nodes_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of sub nodes.",
		 function );

		goto on_error;
	}
	if( sub_nodes_data_size > ( (uint64_t) UINT64_MAX - data_size ) )
	{
		data_size = (uint64_t) UINT64_MAX;
	}
	else
	{
		data_size += sub_nodes_data_size;
	}
	if( libpff_write_sub_node_tree_write(
	     attachment->sub_node_tree,
	     write_handle->ndb,
	     attachment->transaction,
	     &sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write sub node tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_allocate_node_identifier(
	     write_handle->ndb,
	     LIBPFF_NODE_IDENTIFIER_TYPE_ATTACHMENT,
	     &identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to allocate node identifier.",
		 function );

		goto on_error;
	}
	/* All the blocks of the attachment become those of the message,
	 * until then they remain those of the attachment, hence are marked
	 * as deleted if the attachment is freed
	 */
	if( libpff_write_message_builder_merge_value_transactions(
	     attachment->property_set,
	     attachment->transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to merge transactions of values.",
		 function );

		goto on_error;
	}
	if( libpff_write_transaction_merge(
	     attachment->transaction,
	     attachment->object_transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to merge object transaction.",
		 function );

		goto on_error;
	}
	/* The cells of the row of the attachment table are the values
	 * of the attachment
	 */
	for( mirror_index = 0;
	     mirror_index < LIBPFF_WRITE_ATTACHMENT_BUILDER_NUMBER_OF_MIRROR_PROPERTIES;
	     mirror_index++ )
	{
		result = libpff_write_property_set_get_value(
		          attachment->property_set,
		          libpff_write_attachment_builder_mirror_properties[ mirror_index ].entry_type,
		          &value_type,
		          &cell_data,
		          &cell_data_size,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve value: 0x%04" PRIx16 ".",
			 function,
			 libpff_write_attachment_builder_mirror_properties[ mirror_index ].entry_type );

			goto on_error;
		}
		else if( result == 0 )
		{
			continue;
		}
		/* The row refers to the data of a value that is stored as the data
		 * of a sub node of the attachment, as written by Outlook
		 */
		cell_data_identifier = 0;

		if( libpff_write_property_set_get_value_data_identifier(
		     attachment->property_set,
		     libpff_write_attachment_builder_mirror_properties[ mirror_index ].entry_type,
		     &cell_data_identifier,
		     error ) == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve data identifier of value: 0x%04" PRIx16 ".",
			 function,
			 libpff_write_attachment_builder_mirror_properties[ mirror_index ].entry_type );

			goto on_error;
		}
		cells[ number_of_cells ].tag       = ( (uint32_t) libpff_write_attachment_builder_mirror_properties[ mirror_index ].entry_type << 16 ) | value_type;
		cells[ number_of_cells ].data      = cell_data;
		cells[ number_of_cells ].data_size = cell_data_size;

		cell_data_identifiers[ number_of_cells ] = cell_data_identifier;

		number_of_cells++;
	}
	if( libpff_write_message_builder_add_attachment(
	     attachment->message,
	     identifier,
	     data_identifier,
	     sub_nodes_identifier,
	     cells,
	     cell_data_identifiers,
	     number_of_cells,
	     data_size,
	     attachment->transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add attachment: 0x%08" PRIx32 " to message.",
		 function,
		 identifier );

		goto on_error;
	}
	if( attachment->message->number_of_open_sub_items > 0 )
	{
		attachment->message->number_of_open_sub_items--;
	}
	if( write_handle->number_of_uncommitted_items > 0 )
	{
		write_handle->number_of_uncommitted_items--;
	}
	attachment->identifier = identifier;
	attachment->state      = LIBPFF_WRITE_ATTACHMENT_STATE_COMMITTED;

	/* The attachment is part of its message: its resources are no longer
	 * needed, a failure to free them has no effect on the file
	 */
	libpff_write_property_set_free(
	 &( attachment->property_set ),
	 NULL,
	 0,
	 NULL );

	libpff_write_sub_node_tree_free(
	 &( attachment->sub_node_tree ),
	 NULL );

	libpff_write_transaction_free(
	 &( attachment->object_transaction ),
	 NULL );

	libpff_write_transaction_free(
	 &( attachment->transaction ),
	 NULL );

	return( 1 );

on_error:
	attachment->state = LIBPFF_WRITE_ATTACHMENT_STATE_INVALID;

	libpff_write_handle_update_state(
	 write_handle,
	 NULL );

	return( -1 );
}

