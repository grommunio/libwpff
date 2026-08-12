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

#include <common.h>
#include <byte_stream.h>
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_mapi.h"
#include "libpff_write_attachment_builder.h"
#include "libpff_write_columns.h"
#include "libpff_write_conversation.h"
#include "libpff_write_definitions.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_message_builder.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_context.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_table_context.h"
#include "libpff_write_transaction.h"
#include "libpff_write_value.h"

/* The entry types of the values of a message, also see [MS-PST] 2.4.5.1.1
 * and 2.5.2.3
 */
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_CLASS			0x001a
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SUBJECT				0x0037
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SUBJECT_PREFIX			0x003d
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_TOPIC		0x0070
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_INDEX		0x0071
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_BCC			0x0e02
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_CC			0x0e03
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_TO			0x0e04
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_FLAGS			0x0e07
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_SIZE			0x0e08
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_RECIPIENTS		0x0e12
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_ATTACHMENTS		0x0e13
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_STATUS			0x0e17
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_HAS_ATTACHMENTS			0x0e1b
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_NORMALIZED_SUBJECT		0x0e1d
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECORD_KEY			0x0ff9
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY				0x1000
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CREATION_TIME			0x3007
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_LAST_MODIFICATION_TIME		0x3008
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SEARCH_KEY			0x300b
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_IDENTIFIER		0x3013
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_INDEX_TRACKING	0x3016
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SECURE_SUBMIT_FLAGS		0x65c6
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY_PREFIX			0x6619

/* The entry types of the values of a recipient, also see [MS-PST] 2.4.5.3
 */
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECIPIENT_TYPE			0x0c15
#define LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_NAME			0x3001

/* The message flags
 * HAS_ATTACHMENTS: the message has attachments (mfHasAttach)
 * ASSOCIATED:      the message is an associated message (mfFAI)
 */
#define LIBPFF_WRITE_MESSAGE_FLAG_HAS_ATTACHMENTS			0x00000010UL
#define LIBPFF_WRITE_MESSAGE_FLAG_ASSOCIATED				0x00000040UL

/* The recipient types
 */
#define LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_TO				1
#define LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_CC				2
#define LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_BCC				3

/* The maximum size of a display name of a recipient that is part of
 * the display to, cc and bcc values: the data of a block
 */
#define LIBPFF_WRITE_MESSAGE_DISPLAY_NAME_MAXIMUM_SIZE			8176

/* The size of the search key the library creates
 */
#define LIBPFF_WRITE_MESSAGE_SEARCH_KEY_SIZE				16

/* The message class of a message for which none was set: IPM.Note
 * in UTF-16 little-endian without end-of-string character
 */
static const uint8_t libpff_write_message_builder_message_class[ 16 ] = {
	'I', 0, 'P', 0, 'M', 0, '.', 0, 'N', 0, 'o', 0, 't', 0, 'e', 0 };

/* The separator of the display names of the recipients: a semicolon and
 * a space in UTF-16 little-endian
 */
static const uint8_t libpff_write_message_builder_names_separator[ 4 ] = {
	';', 0, ' ', 0 };

/* The mirror properties of a message: those of
 * libpff_write_property_set_message_mirror_properties and the columns of
 * libpff_write_columns_extended_contents_tags, sorted by entry type
 */
const libpff_write_mirror_property_t libpff_write_message_builder_extended_mirror_properties[ LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES ] = {
	{ 0x0015, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x0017, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x001a, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0030, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x0036, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0037, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0039, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x0042, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0057, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x0058, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x0070, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0071, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x0e03, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0e04, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0e06, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x0e07, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0e08, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0e2b, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0ea2, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x1035, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x1080, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x1090, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x1095, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x1097, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x3001, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x3008, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x300b, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x3602, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x6619, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x6800, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x6803, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x6805, LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED },
	{ 0x682f, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x6e01, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x7003, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x7004, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x7005, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x7006, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x7007, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8010, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8011, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8012, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x8013, LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE },
	{ 0x8014, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8015, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x8016, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x8017, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x8018, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x8019, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x801a, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x801b, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x801c, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x801d, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x801e, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x801f, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8020, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8021, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x8022, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED } };

/* The values of a recipient that are columns of the recipient table template,
 * sorted by entry type, also see [MS-PST] 2.4.5.3.1
 * A value of a recipient with one of these entry types must have the value type
 * of the column
 */
const libpff_write_mirror_property_t libpff_write_message_builder_recipient_properties[ LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES ] = {
	{ 0x0c15, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0e0f, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x0ff9, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x0ffe, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0fff, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x3001, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x3002, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x3003, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x300b, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x3900, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x39ff, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x3a40, LIBPFF_VALUE_TYPE_BOOLEAN } };

/* Creates a message builder
 * Make sure the value message is referencing, is set to NULL
 * The type is the write item type of a message, an associated message or
 * an embedded message, the folder index must be -1 for an embedded message
 * The message is added to the messages of the folder and of the write handle
 * that are neither committed nor freed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_initialize(
     libpff_write_message_builder_t **message,
     libpff_write_handle_t *write_handle,
     uint8_t type,
     int folder_index,
     libcerror_error_t **error )
{
	const libpff_write_mirror_property_t *mirror_properties = NULL;
	libpff_write_folder_builder_t *folder                   = NULL;
	static char *function                                   = "libpff_write_message_builder_initialize";
	int number_of_mirror_properties                         = 0;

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
	if( *message != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message value already set.",
		 function );

		return( -1 );
	}
	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state != LIBPFF_WRITE_STATE_WRITING )
	 || ( write_handle->ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write handle - not writing.",
		 function );

		return( -1 );
	}
	if( ( type != LIBPFF_WRITE_ITEM_TYPE_MESSAGE )
	 && ( type != LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE )
	 && ( type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported type: %" PRIu8 ".",
		 function,
		 type );

		return( -1 );
	}
	if( type == LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
	{
		if( folder_index != -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported folder index: %d.",
			 function,
			 folder_index );

			return( -1 );
		}
	}
	else
	{
		if( libpff_write_handle_get_folder_by_index(
		     write_handle,
		     folder_index,
		     &folder,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve folder: %d.",
			 function,
			 folder_index );

			return( -1 );
		}
		if( folder->contents_are_sealed != 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
			 "%s: invalid folder: %d - contents were sealed.",
			 function,
			 folder_index );

			return( -1 );
		}
	}
	*message = memory_allocate_structure(
	            libpff_write_message_builder_t );

	if( *message == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create message.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *message,
	     0,
	     sizeof( libpff_write_message_builder_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear message.",
		 function );

		memory_free(
		 *message );

		*message = NULL;

		return( -1 );
	}
	( *message )->write_handle = write_handle;
	( *message )->type         = type;
	( *message )->state        = LIBPFF_WRITE_MESSAGE_STATE_OPEN;
	( *message )->folder_index = folder_index;

	if( libpff_write_transaction_initialize(
	     &( ( *message )->transaction ),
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
	/* The values that are columns of the contents tables must have
	 * the value type of the column, so that the row of the message
	 * can be created from its values
	 */
	if( ( write_handle->options & LIBPFF_WRITE_OPTION_TEMPLATE_CONTENTS_COLUMNS ) != 0 )
	{
		mirror_properties           = libpff_write_property_set_message_mirror_properties;
		number_of_mirror_properties = LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES;
	}
	else
	{
		mirror_properties           = libpff_write_message_builder_extended_mirror_properties;
		number_of_mirror_properties = LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES;
	}
	if( libpff_write_property_set_initialize(
	     &( ( *message )->property_set ),
	     LIBPFF_WRITE_SPILL_IMMEDIATELY,
	     mirror_properties,
	     number_of_mirror_properties,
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
	     &( ( *message )->sub_node_tree ),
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
	if( folder != NULL )
	{
		folder->number_of_open_messages++;
	}
	write_handle->number_of_uncommitted_items++;

	return( 1 );

on_error:
	if( *message != NULL )
	{
		if( ( *message )->sub_node_tree != NULL )
		{
			libpff_write_sub_node_tree_free(
			 &( ( *message )->sub_node_tree ),
			 NULL );
		}
		if( ( *message )->property_set != NULL )
		{
			libpff_write_property_set_free(
			 &( ( *message )->property_set ),
			 NULL,
			 0,
			 NULL );
		}
		if( ( *message )->transaction != NULL )
		{
			libpff_write_transaction_free(
			 &( ( *message )->transaction ),
			 NULL );
		}
		memory_free(
		 *message );

		*message = NULL;
	}
	return( -1 );
}

/* Frees a message builder
 * If discard is not 0 and the message was not committed, the blocks that
 * were written for the message and for its attachments that were committed
 * are marked as deleted and the message is removed from the messages of
 * the folder, or of the attachment, and of the write handle that are neither
 * committed nor freed
 * Discard must be 0 if the write handle, or the attachment of an embedded
 * message, no longer exists
 * The resources are freed even if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_free(
     libpff_write_message_builder_t **message,
     uint8_t discard,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder = NULL;
	libpff_write_ndb_t *ndb               = NULL;
	static char *function                 = "libpff_write_message_builder_free";
	int recipient_index                   = 0;
	int result                            = 1;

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
	if( *message != NULL )
	{
		if( ( discard != 0 )
		 && ( ( *message )->state != LIBPFF_WRITE_MESSAGE_STATE_COMMITTED )
		 && ( ( *message )->write_handle != NULL ) )
		{
			ndb = ( *message )->write_handle->ndb;

			if( ( ndb != NULL )
			 && ( ( *message )->transaction != NULL ) )
			{
				if( libpff_write_property_set_rollback_transaction(
				     ndb,
				     ( *message )->transaction,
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
			if( ( ( *message )->folder_index >= 0 )
			 && ( ( *message )->folder_index < ( *message )->write_handle->number_of_folders )
			 && ( ( *message )->write_handle->folders != NULL ) )
			{
				folder = ( *message )->write_handle->folders[ ( *message )->folder_index ];

				if( ( folder != NULL )
				 && ( folder->number_of_open_messages > 0 ) )
				{
					folder->number_of_open_messages--;
				}
			}
			if( ( ( *message )->attachment != NULL )
			 && ( ( *message )->attachment->number_of_open_sub_items > 0 ) )
			{
				( *message )->attachment->number_of_open_sub_items--;
			}
			if( ( *message )->write_handle->number_of_uncommitted_items > 0 )
			{
				( *message )->write_handle->number_of_uncommitted_items--;
			}
		}
		if( ( *message )->attachment_table != NULL )
		{
			/* The blocks of the attachment table are part of the transaction
			 */
			if( libpff_write_table_context_free(
			     &( ( *message )->attachment_table ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free attachment table.",
				 function );

				result = -1;
			}
		}
		if( ( *message )->property_set != NULL )
		{
			/* The values that are stored as the data of a sub node
			 * have their own transactions
			 */
			if( libpff_write_property_set_free(
			     &( ( *message )->property_set ),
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
		if( ( *message )->recipients != NULL )
		{
			for( recipient_index = 0;
			     recipient_index < ( *message )->number_of_recipients;
			     recipient_index++ )
			{
				if( ( *message )->recipients[ recipient_index ] == NULL )
				{
					continue;
				}
				if( libpff_write_property_set_free(
				     &( ( *message )->recipients[ recipient_index ] ),
				     NULL,
				     0,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
					 "%s: unable to free property set of recipient: %d.",
					 function,
					 recipient_index );

					result = -1;
				}
			}
			memory_free(
			 ( *message )->recipients );
		}
		if( ( *message )->recipient_row_identifiers != NULL )
		{
			memory_free(
			 ( *message )->recipient_row_identifiers );
		}
		if( ( *message )->sub_node_tree != NULL )
		{
			if( libpff_write_sub_node_tree_free(
			     &( ( *message )->sub_node_tree ),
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
		if( ( *message )->transaction != NULL )
		{
			if( libpff_write_transaction_free(
			     &( ( *message )->transaction ),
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
		 *message );

		*message = NULL;
	}
	return( result );
}

/* Sets whether a message is an associated (FAI) message
 * Which is only possible for a message of a folder that was not committed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_set_associated(
     libpff_write_message_builder_t *message,
     uint8_t is_associated,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_set_associated";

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
	if( ( message->type != LIBPFF_WRITE_ITEM_TYPE_MESSAGE )
	 && ( message->type != LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported message type: %" PRIu8 " - an embedded message cannot be an associated message.",
		 function,
		 message->type );

		return( -1 );
	}
	if( is_associated != 0 )
	{
		message->type = LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE;
	}
	else
	{
		message->type = LIBPFF_WRITE_ITEM_TYPE_MESSAGE;
	}
	return( 1 );
}

/* Sets a value
 * A value of the same entry type is replaced
 * The values the library maintains (0x0e02, 0x0e03, 0x0e04, 0x0e08, 0x3013 and
 * 0x6619) and those a message store provider computes (0x003d, 0x0e12, 0x0e13,
 * 0x0e1b, 0x0e1d, 0x0ff9 and 0x65c6) are not stored, also see [MS-PST] 2.5.2.3
 * The subject prefix (0x003d) is retained, also see
 * libpff_write_message_builder_set_subject_marker
 * The message status (0x0e17) is a value of the row of the message in
 * the contents table, it is not stored for an embedded message
 * A value that is a column of the contents tables must have the value type
 * of the column, the creation time (0x3007) must be a filetime
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_message_builder_set_value(
     libpff_write_message_builder_t *message,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_set_value";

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
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle or property set.",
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
	switch( entry_type )
	{
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SUBJECT_PREFIX:
			message->subject_prefix_size   = 0;
			message->subject_prefix_is_set = 0;

			if( ( value_type == LIBPFF_VALUE_TYPE_STRING_UNICODE )
			 && ( ( value_data != NULL )
			  ||  ( value_data_size == 0 ) )
			 && ( ( value_data_size % 2 ) == 0 )
			 && ( value_data_size <= LIBPFF_WRITE_MESSAGE_BUILDER_SUBJECT_PREFIX_MAXIMUM_SIZE ) )
			{
				if( value_data_size > 0 )
				{
					if( memory_copy(
					     message->subject_prefix,
					     value_data,
					     value_data_size ) == NULL )
					{
						libcerror_error_set(
						 error,
						 LIBCERROR_ERROR_DOMAIN_MEMORY,
						 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
						 "%s: unable to copy subject prefix.",
						 function );

						return( -1 );
					}
				}
				message->subject_prefix_size   = value_data_size;
				message->subject_prefix_is_set = 1;
			}
			return( 0 );

		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_BCC:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_CC:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_TO:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_SIZE:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_RECIPIENTS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_ATTACHMENTS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_HAS_ATTACHMENTS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_NORMALIZED_SUBJECT:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECORD_KEY:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_IDENTIFIER:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SECURE_SUBMIT_FLAGS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY_PREFIX:
			return( 0 );

		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_STATUS:
			if( message->type == LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
			{
				return( 0 );
			}
			if( ( value_type != LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED )
			 || ( value_data == NULL )
			 || ( value_data_size != 4 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: unsupported value type: 0x%04" PRIx16 " or value data size for entry type: 0x%04" PRIx16 ".",
				 function,
				 value_type,
				 entry_type );

				return( -1 );
			}
			byte_stream_copy_to_uint32_little_endian(
			 value_data,
			 message->message_status );

			return( 1 );

		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CREATION_TIME:
			/* The creation time is not a column, a value of another value type
			 * would be stored and leave the message without creation time
			 */
			if( value_type != LIBPFF_VALUE_TYPE_FILETIME )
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
			break;

		default:
			break;
	}
	if( libpff_write_property_set_set_value(
	     message->property_set,
	     message->write_handle->ndb,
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
		 message->write_handle,
		 NULL );

		return( -1 );
	}
	if( entry_type == LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_INDEX_TRACKING )
	{
		/* The value is retained for the conversation identifier
		 */
		message->conversation_index_tracking = 0;

		if( ( value_type == LIBPFF_VALUE_TYPE_BOOLEAN )
		 && ( value_data != NULL )
		 && ( value_data_size == 1 )
		 && ( value_data[ 0 ] != 0 ) )
		{
			message->conversation_index_tracking = 1;
		}
	}
	if( entry_type == LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY )
	{
		/* The start of the body is retained for the body prefix
		 */
		message->body_prefix_size = 0;

		if( ( value_type == LIBPFF_VALUE_TYPE_STRING_UNICODE )
		 && ( value_data != NULL ) )
		{
			message->body_prefix_size = value_data_size;

			if( message->body_prefix_size > LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE )
			{
				message->body_prefix_size = LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE;
			}
			if( message->body_prefix_size > 0 )
			{
				if( memory_copy(
				     message->body_prefix,
				     value_data,
				     message->body_prefix_size ) == NULL )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_MEMORY,
					 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
					 "%s: unable to copy start of body.",
					 function );

					message->body_prefix_size = 0;

					return( -1 );
				}
			}
		}
	}
	return( 1 );
}

/* Opens a stream to set a value in parts
 * The values that are not stored by libpff_write_message_builder_set_value
 * are not stored by a stream either, in which case no stream is opened
 * A subject prefix (0x003d) is not retained
 * A message can have a single open stream
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * no stream was opened or -1 on error
 */
int libpff_write_message_builder_open_stream(
     libpff_write_message_builder_t *message,
     uint16_t entry_type,
     uint16_t value_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_open_stream";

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
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle or property set.",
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
	if( message->property_set->stream_is_open != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message - an entry value stream is already open.",
		 function );

		return( -1 );
	}
	switch( entry_type )
	{
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SUBJECT_PREFIX:
			/* A subject prefix that is set in parts is not retained
			 */
			message->subject_prefix_size   = 0;
			message->subject_prefix_is_set = 0;

			return( 0 );

		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_BCC:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_CC:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_TO:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_SIZE:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_RECIPIENTS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_ATTACHMENTS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_HAS_ATTACHMENTS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_NORMALIZED_SUBJECT:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECORD_KEY:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_IDENTIFIER:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SECURE_SUBMIT_FLAGS:
		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY_PREFIX:
			return( 0 );

		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_STATUS:
			if( message->type == LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
			{
				return( 0 );
			}
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported entry type: 0x%04" PRIx16 " - not supported as stream.",
			 function,
			 entry_type );

			return( -1 );

		case LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CREATION_TIME:
			/* A filetime has a fixed size
			 */
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported entry type: 0x%04" PRIx16 " - not supported as stream.",
			 function,
			 entry_type );

			return( -1 );

		default:
			break;
	}
	if( libpff_write_property_set_open_stream(
	     message->property_set,
	     message->write_handle->ndb,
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
	message->stream_body_prefix_size = 0;

	return( 1 );
}

/* Writes data to the open stream
 * The stream is aborted if the data cannot be written or if it exceeds
 * a maximum, also see libpff_write_property_set_write_stream
 * Returns the number of bytes written or -1 on error
 */
ssize_t libpff_write_message_builder_write_stream(
         libpff_write_message_builder_t *message,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_write_stream";
	size_t prefix_size    = 0;
	ssize_t write_count   = 0;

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
	if( ( message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	 || ( message->property_set == NULL )
	 || ( message->property_set->stream_is_open == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - no open entry value stream.",
		 function );

		return( -1 );
	}
	write_count = libpff_write_property_set_write_stream(
	               message->property_set,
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
		 message->write_handle,
		 NULL );

		return( -1 );
	}
	/* The start of the body is retained for the body prefix
	 */
	if( ( message->property_set->stream_is_open != 0 )
	 && ( message->property_set->stream_entry_type == LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY )
	 && ( message->property_set->stream_value_type == LIBPFF_VALUE_TYPE_STRING_UNICODE )
	 && ( message->stream_body_prefix_size < LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE )
	 && ( buffer != NULL )
	 && ( buffer_size > 0 ) )
	{
		prefix_size = LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE - message->stream_body_prefix_size;

		if( prefix_size > buffer_size )
		{
			prefix_size = buffer_size;
		}
		if( memory_copy(
		     &( message->stream_body_prefix[ message->stream_body_prefix_size ] ),
		     buffer,
		     prefix_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy start of body.",
			 function );

			return( -1 );
		}
		message->stream_body_prefix_size += prefix_size;
	}
	return( write_count );
}

/* Closes the open stream and sets the value
 * The stream is aborted if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_close_stream(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_close_stream";
	uint16_t entry_type   = 0;
	uint16_t value_type   = 0;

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
	if( ( message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	 || ( message->property_set == NULL )
	 || ( message->property_set->stream_is_open == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - no open entry value stream.",
		 function );

		return( -1 );
	}
	entry_type = message->property_set->stream_entry_type;
	value_type = message->property_set->stream_value_type;

	if( libpff_write_property_set_close_stream(
	     message->property_set,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to close stream.",
		 function );

		libpff_write_handle_update_state(
		 message->write_handle,
		 NULL );

		return( -1 );
	}
	if( entry_type == LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY )
	{
		/* The stream has replaced the body
		 */
		message->body_prefix_size = 0;

		if( ( value_type == LIBPFF_VALUE_TYPE_STRING_UNICODE )
		 && ( message->stream_body_prefix_size > 0 ) )
		{
			if( memory_copy(
			     message->body_prefix,
			     message->stream_body_prefix,
			     message->stream_body_prefix_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy start of body.",
				 function );

				return( -1 );
			}
			message->body_prefix_size = message->stream_body_prefix_size;
		}
	}
	return( 1 );
}

/* Adds a recipient
 * Make sure the value recipient is referencing, is set to NULL
 * The recipient is a property set that becomes a row of the recipient
 * table when it is committed, also see [MS-PST] 2.4.5.3
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_add_recipient(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t **recipient,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_add_recipient";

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
	if( message->write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle.",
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
	if( libpff_write_property_set_initialize(
	     recipient,
	     LIBPFF_WRITE_SPILL_AT_WRITE,
	     NULL,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create property set of recipient.",
		 function );

		return( -1 );
	}
	message->number_of_open_sub_items++;

	message->write_handle->number_of_uncommitted_items++;

	return( 1 );
}

/* Sets a value of a recipient
 * A value of the same entry type is replaced
 * A value that is a column of the recipient table template must have
 * the value type of the column, also see [MS-PST] 2.4.5.3.1
 * The value type must be valid for a column, which the 32-bit floating
 * point (0x0004) value type is not
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_recipient_set_value(
     libpff_write_property_set_t *recipient,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_recipient_set_value";
	uint8_t cell_size     = 0;
	uint8_t storage_type  = 0;
	int property_index    = 0;

	if( recipient == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid recipient.",
		 function );

		return( -1 );
	}
	for( property_index = 0;
	     property_index < LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES;
	     property_index++ )
	{
		if( libpff_write_message_builder_recipient_properties[ property_index ].entry_type != entry_type )
		{
			continue;
		}
		if( libpff_write_message_builder_recipient_properties[ property_index ].value_type != value_type )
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
		break;
	}
	/* The value of a cell cannot be an object
	 */
	if( value_type == LIBPFF_VALUE_TYPE_OBJECT )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	/* Every value of a recipient is a cell of the recipient table,
	 * hence its value type must be valid for a column
	 */
	if( libpff_write_value_type_get_table_cell(
	     value_type,
	     &cell_size,
	     &storage_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 " for a value of a recipient.",
		 function,
		 value_type );

		return( -1 );
	}
	if( libpff_write_property_set_set_value(
	     recipient,
	     NULL,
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

		return( -1 );
	}
	return( 1 );
}

/* Adds the tags of the values of a recipient that are not a column of
 * the recipient table template to those of the recipients of the message
 * Every value of a recipient is a column of the recipient table, hence
 * the values of an entry type must have the same value type in all
 * the recipients of a message and the number of columns is limited
 * The tags of the message are not changed on error
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_add_recipient_tags(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t *recipient,
     libcerror_error_t **error )
{
	const libpff_write_property_t *property = NULL;
	static char *function                   = "libpff_write_message_builder_add_recipient_tags";
	uint32_t tag                            = 0;
	int first_index                         = 0;
	int last_index                          = 0;
	int number_of_tags                      = 0;
	int pass_index                          = 0;
	int property_index                      = 0;
	int tag_index                           = 0;
	int template_index                      = 0;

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
	if( recipient == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid recipient.",
		 function );

		return( -1 );
	}
	if( ( message->number_of_recipient_tags < 0 )
	 || ( message->number_of_recipient_tags > LIBPFF_WRITE_MESSAGE_BUILDER_MAXIMUM_NUMBER_OF_RECIPIENT_TAGS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid message - number of recipient tags value out of bounds.",
		 function );

		return( -1 );
	}
	/* The first pass compares the tags of the values that are not a column
	 * of the recipient table template with those of the recipients that
	 * were committed, the second pass adds the tags
	 */
	number_of_tags = message->number_of_recipient_tags;

	for( pass_index = 0;
	     pass_index < 2;
	     pass_index++ )
	{
		for( property_index = 0;
		     property_index < recipient->number_of_properties;
		     property_index++ )
		{
			property = &( recipient->properties[ property_index ] );

			for( template_index = 0;
			     template_index < LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES;
			     template_index++ )
			{
				if( libpff_write_message_builder_recipient_properties[ template_index ].entry_type == property->entry_type )
				{
					break;
				}
			}
			if( template_index < LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES )
			{
				continue;
			}
			tag = ( (uint32_t) property->entry_type << 16 ) | property->value_type;

			if( pass_index != 0 )
			{
				if( libpff_write_message_builder_insert_tag(
				     message->recipient_tags,
				     &( message->number_of_recipient_tags ),
				     LIBPFF_WRITE_MESSAGE_BUILDER_MAXIMUM_NUMBER_OF_RECIPIENT_TAGS,
				     tag,
				     error ) == -1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
					 "%s: unable to add column: 0x%08" PRIx32 ".",
					 function,
					 tag );

					return( -1 );
				}
				continue;
			}
			/* Find the first tag of the entry type
			 */
			first_index = 0;
			last_index  = message->number_of_recipient_tags;

			while( first_index < last_index )
			{
				tag_index = first_index + ( ( last_index - first_index ) / 2 );

				if( ( message->recipient_tags[ tag_index ] >> 16 ) < (uint32_t) property->entry_type )
				{
					first_index = tag_index + 1;
				}
				else
				{
					last_index = tag_index;
				}
			}
			if( ( first_index < message->number_of_recipient_tags )
			 && ( ( message->recipient_tags[ first_index ] >> 16 ) == (uint32_t) property->entry_type ) )
			{
				if( message->recipient_tags[ first_index ] != tag )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
					 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
					 "%s: unsupported value type: 0x%04" PRIx16 " for entry type: 0x%04" PRIx16 " - a recipient of the message has a value of this entry type with value type: 0x%04" PRIx16 ".",
					 function,
					 property->value_type,
					 property->entry_type,
					 (uint16_t) ( message->recipient_tags[ first_index ] & 0xffff ) );

					return( -1 );
				}
				continue;
			}
			if( number_of_tags >= LIBPFF_WRITE_MESSAGE_BUILDER_MAXIMUM_NUMBER_OF_RECIPIENT_TAGS )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
				 "%s: unable to add column: 0x%08" PRIx32 " - number of columns of recipient table exceeds maximum.",
				 function,
				 tag );

				return( -1 );
			}
			number_of_tags++;
		}
	}
	return( 1 );
}

/* Commits a recipient: the property set of the recipient becomes part of
 * the message and is set to NULL
 * The row identifier is a new unique value, the recipient type (0x0c15)
 * is set to 1 (To) and the display name (0x3001) to an empty string
 * if the recipient has none
 * Fails if a value of the recipient has the entry type and not the value
 * type of a value of a recipient that was committed or if the recipient
 * table would have more than 255 columns, since every value of a recipient
 * is a column of the recipient table
 * The recipient is not changed on error
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_commit_recipient(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t **recipient,
     uint32_t *row_identifier,
     libcerror_error_t **error )
{
	uint8_t recipient_type_data[ 4 ] = { LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_TO, 0, 0, 0 };

	void *reallocation               = NULL;
	static char *function            = "libpff_write_message_builder_commit_recipient";
	uint32_t safe_row_identifier     = 0;
	int capacity                     = 0;
	int property_index               = 0;
	int result                       = 0;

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
	 || ( message->write_handle->ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle.",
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
	if( ( recipient == NULL )
	 || ( *recipient == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid recipient.",
		 function );

		return( -1 );
	}
	if( row_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid row identifier.",
		 function );

		return( -1 );
	}
	if( message->number_of_recipients >= message->recipients_capacity )
	{
		if( message->recipients_capacity > (int) ( ( INT_MAX / 2 ) / sizeof( libpff_write_property_set_t * ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid number of recipients value exceeds maximum.",
			 function );

			return( -1 );
		}
		capacity = ( message->recipients_capacity == 0 ) ? 8 : message->recipients_capacity * 2;

		reallocation = memory_reallocate(
		                message->recipients,
		                sizeof( libpff_write_property_set_t * ) * capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize recipients.",
			 function );

			return( -1 );
		}
		message->recipients = (libpff_write_property_set_t **) reallocation;

		reallocation = memory_reallocate(
		                message->recipient_row_identifiers,
		                sizeof( uint32_t ) * capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize recipient row identifiers.",
			 function );

			return( -1 );
		}
		message->recipient_row_identifiers = (uint32_t *) reallocation;
		message->recipients_capacity       = capacity;
	}
	if( libpff_write_message_builder_add_recipient_tags(
	     message,
	     *recipient,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to add tags of recipient.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_property_index(
	          *recipient,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECIPIENT_TYPE,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of recipient type.",
		 function );

		return( -1 );
	}
	else if( result == 0 )
	{
		if( libpff_write_property_set_set_value(
		     *recipient,
		     NULL,
		     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECIPIENT_TYPE,
		     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		     recipient_type_data,
		     4,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set recipient type.",
			 function );

			return( -1 );
		}
	}
	/* The Inbox Repair Tool reports a message with a recipient table row
	 * that has no display name
	 */
	result = libpff_write_property_set_get_property_index(
	          *recipient,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_NAME,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of display name.",
		 function );

		return( -1 );
	}
	else if( result == 0 )
	{
		if( libpff_write_property_set_set_value(
		     *recipient,
		     NULL,
		     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_NAME,
		     LIBPFF_VALUE_TYPE_STRING_UNICODE,
		     NULL,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set display name.",
			 function );

			return( -1 );
		}
	}
	if( libpff_write_ndb_get_unique_value(
	     message->write_handle->ndb,
	     &safe_row_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve unique value.",
		 function );

		libpff_write_handle_update_state(
		 message->write_handle,
		 NULL );

		return( -1 );
	}
	message->recipients[ message->number_of_recipients ]                = *recipient;
	message->recipient_row_identifiers[ message->number_of_recipients ] = safe_row_identifier;

	message->number_of_recipients++;

	if( message->number_of_open_sub_items > 0 )
	{
		message->number_of_open_sub_items--;
	}
	if( message->write_handle->number_of_uncommitted_items > 0 )
	{
		message->write_handle->number_of_uncommitted_items--;
	}
	*recipient      = NULL;
	*row_identifier = safe_row_identifier;

	return( 1 );
}

/* Discards a recipient that was not committed: frees its property set
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_discard_recipient(
     libpff_write_message_builder_t *message,
     libpff_write_property_set_t **recipient,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_discard_recipient";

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
	if( recipient == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid recipient.",
		 function );

		return( -1 );
	}
	if( *recipient == NULL )
	{
		return( 1 );
	}
	if( message->number_of_open_sub_items > 0 )
	{
		message->number_of_open_sub_items--;
	}
	if( ( message->write_handle != NULL )
	 && ( message->write_handle->number_of_uncommitted_items > 0 ) )
	{
		message->write_handle->number_of_uncommitted_items--;
	}
	if( libpff_write_property_set_free(
	     recipient,
	     NULL,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free property set of recipient.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the display names (0x3001) of the recipients of a specific
 * recipient type (0x0c15) that were committed, separated by a semicolon and
 * a space, in UTF-16 little-endian without end-of-string character
 * The recipient type is 1 (To), 2 (Cc) or 3 (Bcc) and is compared with
 * the 2 LSB of the recipient type of a recipient
 * The names are those the Inbox Repair Tool determines from the recipient
 * table: it stops at the first recipient, of any recipient type, with
 * a display name that is larger than the data of a block
 * The names are cut after the last name with which their size does not
 * exceed 0x7fffffff
 * The names data is newly allocated or NULL if there is no such name
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_get_recipient_names(
     libpff_write_message_builder_t *message,
     uint32_t recipient_type,
     uint8_t **names_data,
     size_t *names_data_size,
     libcerror_error_t **error )
{
	uint8_t *safe_names_data   = NULL;
	const uint8_t *name_data   = NULL;
	const uint8_t *value_data  = NULL;
	static char *function      = "libpff_write_message_builder_get_recipient_names";
	size_t name_data_size      = 0;
	size_t names_data_offset   = 0;
	size_t safe_names_size     = 0;
	size_t separator_size      = 0;
	size_t value_data_size     = 0;
	uint32_t value_32bit       = 0;
	uint16_t value_type        = 0;
	int last_recipient_index   = -1;
	int pass_index             = 0;
	int recipient_index        = 0;
	int result                 = 0;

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
	if( names_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid names data.",
		 function );

		return( -1 );
	}
	if( *names_data != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid names data value already set.",
		 function );

		return( -1 );
	}
	if( names_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid names data size.",
		 function );

		return( -1 );
	}
	*names_data_size = 0;

	/* The first pass determines the size of the names and the last recipient
	 * of which the name is used, the second pass copies the names
	 */
	for( pass_index = 0;
	     pass_index < 2;
	     pass_index++ )
	{
		names_data_offset = 0;

		for( recipient_index = 0;
		     recipient_index < message->number_of_recipients;
		     recipient_index++ )
		{
			if( ( safe_names_data != NULL )
			 && ( recipient_index > last_recipient_index ) )
			{
				break;
			}
			result = libpff_write_property_set_get_value(
			          message->recipients[ recipient_index ],
			          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_NAME,
			          &value_type,
			          &name_data,
			          &name_data_size,
			          error );

			if( result == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve display name of recipient: %d.",
				 function,
				 recipient_index );

				goto on_error;
			}
			if( ( result == 0 )
			 || ( value_type != LIBPFF_VALUE_TYPE_STRING_UNICODE )
			 || ( name_data == NULL ) )
			{
				name_data_size = 0;
			}
			if( ( safe_names_data == NULL )
			 && ( name_data_size > (size_t) LIBPFF_WRITE_MESSAGE_DISPLAY_NAME_MAXIMUM_SIZE ) )
			{
				break;
			}
			result = libpff_write_property_set_get_value(
			          message->recipients[ recipient_index ],
			          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_RECIPIENT_TYPE,
			          &value_type,
			          &value_data,
			          &value_data_size,
			          error );

			if( result == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve recipient type of recipient: %d.",
				 function,
				 recipient_index );

				goto on_error;
			}
			if( ( result == 0 )
			 || ( value_type != LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED )
			 || ( value_data == NULL )
			 || ( value_data_size != 4 ) )
			{
				continue;
			}
			byte_stream_copy_to_uint32_little_endian(
			 value_data,
			 value_32bit );

			/* The Inbox Repair Tool uses the 2 LSB, other bits are flags
			 * such as MAPI_P1 (0x10000000) and MAPI_SUBMITTED (0x80000000)
			 */
			if( ( ( value_32bit & 0x00000003UL ) != recipient_type )
			 || ( name_data_size == 0 ) )
			{
				continue;
			}
			if( safe_names_data == NULL )
			{
				/* The separator only precedes a name that is not the first one
				 */
				separator_size = ( names_data_offset > 0 ) ? 4 : 0;

				if( ( names_data_offset + separator_size ) > ( (size_t) LIBPFF_WRITE_DISPLAY_NAMES_MAXIMUM_SIZE - name_data_size ) )
				{
					break;
				}
				last_recipient_index = recipient_index;
			}
			if( names_data_offset > 0 )
			{
				if( safe_names_data != NULL )
				{
					if( ( names_data_offset > safe_names_size )
					 || ( ( safe_names_size - names_data_offset ) < 4 ) )
					{
						libcerror_error_set(
						 error,
						 LIBCERROR_ERROR_DOMAIN_RUNTIME,
						 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
						 "%s: invalid names data offset value out of bounds.",
						 function );

						goto on_error;
					}
					safe_names_data[ names_data_offset ]     = libpff_write_message_builder_names_separator[ 0 ];
					safe_names_data[ names_data_offset + 1 ] = libpff_write_message_builder_names_separator[ 1 ];
					safe_names_data[ names_data_offset + 2 ] = libpff_write_message_builder_names_separator[ 2 ];
					safe_names_data[ names_data_offset + 3 ] = libpff_write_message_builder_names_separator[ 3 ];
				}
				names_data_offset += 4;
			}
			if( safe_names_data != NULL )
			{
				if( ( names_data_offset > safe_names_size )
				 || ( name_data_size > ( safe_names_size - names_data_offset ) ) )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
					 "%s: invalid names data offset value out of bounds.",
					 function );

					goto on_error;
				}
				if( memory_copy(
				     &( safe_names_data[ names_data_offset ] ),
				     name_data,
				     name_data_size ) == NULL )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_MEMORY,
					 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
					 "%s: unable to copy display name of recipient: %d.",
					 function,
					 recipient_index );

					goto on_error;
				}
			}
			names_data_offset += name_data_size;
		}
		if( ( pass_index != 0 )
		 || ( names_data_offset == 0 ) )
		{
			break;
		}
		safe_names_size = names_data_offset;

		safe_names_data = (uint8_t *) memory_allocate(
		                               sizeof( uint8_t ) * safe_names_size );

		if( safe_names_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create names data.",
			 function );

			goto on_error;
		}
	}
	*names_data      = safe_names_data;
	*names_data_size = names_data_offset;

	return( 1 );

on_error:
	if( safe_names_data != NULL )
	{
		memory_free(
		 safe_names_data );
	}
	return( -1 );
}

/* Sets a value if the message has no value of the entry type
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_set_default_value(
     libpff_write_message_builder_t *message,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_set_default_value";
	int property_index    = 0;
	int result            = 0;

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
	if( message->write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_property_index(
	          message->property_set,
	          entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( result != 0 )
	{
		return( 1 );
	}
	if( libpff_write_property_set_set_value(
	     message->property_set,
	     message->write_handle->ndb,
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

		return( -1 );
	}
	return( 1 );
}

/* Stores the length of the subject prefix in the subject (0x0037),
 * also see [MS-PST] 2.5.3.1.1.1
 * A subject is stored as the character U+0001, a character of which
 * the value is the length of the prefix plus one and the subject itself,
 * as written by Outlook, a subject in this form is left unchanged
 * A subject that starts with U+0001 and is not followed by the length
 * of a prefix it contains, is not in this form
 * The prefix is the subject prefix (0x003d) that was set if the subject
 * starts with it, otherwise one to three characters other than a space,
 * a digit or a colon that are followed by a colon and a space,
 * which is what a reader determines of a subject without the length
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_set_subject_marker(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	uint8_t *marked_subject_data = NULL;
	const uint8_t *subject_data  = NULL;
	static char *function        = "libpff_write_message_builder_set_subject_marker";
	size_t prefix_length         = 0;
	size_t subject_data_size     = 0;
	uint16_t character           = 0;
	uint16_t value_type          = 0;
	int result                   = 0;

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
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle or property set.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_value(
	          message->property_set,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SUBJECT,
	          &value_type,
	          &subject_data,
	          &subject_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve subject.",
		 function );

		return( -1 );
	}
	if( ( result == 0 )
	 || ( value_type != LIBPFF_VALUE_TYPE_STRING_UNICODE )
	 || ( ( subject_data == NULL )
	  &&  ( subject_data_size != 0 ) )
	 || ( ( subject_data_size % 2 ) != 0 ) )
	{
		return( 1 );
	}
	if( subject_data_size >= 4 )
	{
		byte_stream_copy_to_uint16_little_endian(
		 subject_data,
		 character );

		if( character == 0x0001 )
		{
			byte_stream_copy_to_uint16_little_endian(
			 &( subject_data[ 2 ] ),
			 character );

			if( ( character >= 1 )
			 && ( ( (size_t) character - 1 ) <= ( ( subject_data_size - 4 ) / 2 ) ) )
			{
				return( 1 );
			}
		}
	}
	if( ( message->subject_prefix_is_set != 0 )
	 && ( message->subject_prefix_size <= subject_data_size )
	 && ( ( message->subject_prefix_size == 0 )
	  ||  ( memory_compare(
	         subject_data,
	         message->subject_prefix,
	         message->subject_prefix_size ) == 0 ) ) )
	{
		prefix_length = message->subject_prefix_size / 2;
	}
	else
	{
		while( ( prefix_length < 3 )
		    && ( ( ( prefix_length + 1 ) * 2 ) <= subject_data_size ) )
		{
			byte_stream_copy_to_uint16_little_endian(
			 &( subject_data[ prefix_length * 2 ] ),
			 character );

			if( ( character <= 0x0020 )
			 || ( ( character >= 0x0030 )
			  &&  ( character <= 0x003a ) )
			 || ( ( character >= 0xd800 )
			  &&  ( character <= 0xdfff ) ) )
			{
				break;
			}
			prefix_length++;
		}
		if( ( prefix_length == 0 )
		 || ( ( ( prefix_length + 2 ) * 2 ) > subject_data_size )
		 || ( subject_data[ prefix_length * 2 ] != 0x3a )
		 || ( subject_data[ ( prefix_length * 2 ) + 1 ] != 0 )
		 || ( subject_data[ ( prefix_length * 2 ) + 2 ] != 0x20 )
		 || ( subject_data[ ( prefix_length * 2 ) + 3 ] != 0 ) )
		{
			prefix_length = 0;
		}
		else
		{
			prefix_length += 2;
		}
	}
	marked_subject_data = (uint8_t *) memory_allocate(
	                                   subject_data_size + 4 );

	if( marked_subject_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create subject data.",
		 function );

		goto on_error;
	}
	byte_stream_copy_from_uint16_little_endian(
	 marked_subject_data,
	 0x0001 );

	byte_stream_copy_from_uint16_little_endian(
	 &( marked_subject_data[ 2 ] ),
	 (uint16_t) ( prefix_length + 1 ) );

	if( subject_data_size > 0 )
	{
		if( memory_copy(
		     &( marked_subject_data[ 4 ] ),
		     subject_data,
		     subject_data_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy subject data.",
			 function );

			goto on_error;
		}
	}
	/* The value is replaced, which invalidates the subject data
	 * A subject of the mirror value maximum size is stored as well
	 */
	if( libpff_write_property_set_set_value_with_maximum_size(
	     message->property_set,
	     message->write_handle->ndb,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SUBJECT,
	     LIBPFF_VALUE_TYPE_STRING_UNICODE,
	     marked_subject_data,
	     subject_data_size + 4,
	     (size_t) LIBPFF_WRITE_MIRROR_VALUE_MAXIMUM_SIZE + 4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set subject.",
		 function );

		goto on_error;
	}
	memory_free(
	 marked_subject_data );

	return( 1 );

on_error:
	if( marked_subject_data != NULL )
	{
		memory_free(
		 marked_subject_data );
	}
	return( -1 );
}

/* Retrieves the conversation identifier (0x3013) of the message
 * Which is calculated of the conversation topic (0x0070), the conversation
 * index (0x0071) and the conversation index tracking value (0x3016),
 * also see [MS-PST] 5.4 and libpff_write_conversation_get_identifier_from_topic
 * The conversation identifier is a value of the row of the message in
 * the contents table only, as written by Outlook
 * Returns 1 if successful, 0 if the message has no conversation identifier
 * or -1 on error
 */
int libpff_write_message_builder_get_conversation_identifier(
     libpff_write_message_builder_t *message,
     uint8_t *identifier,
     size_t identifier_size,
     libcerror_error_t **error )
{
	const uint8_t *index_data = NULL;
	const uint8_t *topic_data = NULL;
	static char *function     = "libpff_write_message_builder_get_conversation_identifier";
	size_t index_data_size    = 0;
	size_t topic_data_size    = 0;
	uint16_t value_type       = 0;
	uint8_t has_topic         = 0;
	int result                = 0;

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
	if( message->property_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing property set.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_value(
	          message->property_set,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_INDEX,
	          &value_type,
	          &index_data,
	          &index_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve conversation index.",
		 function );

		return( -1 );
	}
	else if( ( result == 0 )
	      || ( value_type != LIBPFF_VALUE_TYPE_BINARY_DATA ) )
	{
		index_data      = NULL;
		index_data_size = 0;
	}
	result = libpff_write_property_set_get_value(
	          message->property_set,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CONVERSATION_TOPIC,
	          &value_type,
	          &topic_data,
	          &topic_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve conversation topic.",
		 function );

		return( -1 );
	}
	else if( ( result != 0 )
	      && ( value_type == LIBPFF_VALUE_TYPE_STRING_UNICODE )
	      && ( ( topic_data != NULL )
	       ||  ( topic_data_size == 0 ) ) )
	{
		has_topic = 1;
	}
	if( ( message->conversation_index_tracking != 0 )
	 && ( index_data != NULL ) )
	{
		result = libpff_write_conversation_get_identifier_from_index(
		          index_data,
		          index_data_size,
		          identifier,
		          identifier_size,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve conversation identifier from conversation index.",
			 function );

			return( -1 );
		}
		else if( result != 0 )
		{
			return( 1 );
		}
	}
	/* A message without a topic has no conversation identifier,
	 * a message with an empty topic has one
	 */
	if( has_topic == 0 )
	{
		return( 0 );
	}
	result = libpff_write_conversation_get_identifier_from_topic(
	          topic_data,
	          topic_data_size,
	          identifier,
	          identifier_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve conversation identifier from conversation topic.",
		 function );

		return( -1 );
	}
	return( result );
}

/* Sets the values the library maintains and those every message must
 * have, also see [MS-PST] 2.4.5.1.1
 * The length of the subject prefix is stored in the subject (0x0037),
 * also see libpff_write_message_builder_set_subject_marker
 * The has attachments and associated flags of the message flags (0x0e07) are
 * set according to the message, the message size (0x0e08) is added without
 * a value, a message without a message class (0x001a), creation time (0x3007),
 * last modification time (0x3008) or search key (0x300b) gets IPM.Note,
 * the creation time of the file and a pseudo-random search key
 * The display to (0x0e04), display cc (0x0e03) and display bcc (0x0e02)
 * values are the display names of the recipients of that recipient type,
 * as written by Outlook, a message without such a name has no such value
 * The Inbox Repair Tool determines the size of a message with the values
 * it creates from the recipient table itself and reports the row of
 * the message in the contents table ("row doesn't match sub-object") if
 * the message size (0x0e08) differs by more than a tenth
 * The body prefix (0x6619) is the first 255 characters of a body (0x1000)
 * of the value type string Unicode, as written by Outlook, a message
 * without such a body has no body prefix
 * The Inbox Repair Tool reports the row of a message that has such a body
 * and no body prefix if the contents table has the column 0x6619001f
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_set_default_values(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	uint8_t search_key_data[ LIBPFF_WRITE_MESSAGE_SEARCH_KEY_SIZE ];
	uint8_t value_data[ 8 ];

	uint8_t *names_data          = NULL;
	const uint8_t *body_data     = NULL;
	const uint8_t *flags_data    = NULL;
	static char *function        = "libpff_write_message_builder_set_default_values";
	size_t body_data_size        = 0;
	size_t body_prefix_size      = 0;
	size_t flags_data_size       = 0;
	size_t names_data_size       = 0;
	uint64_t random_value        = 0;
	uint32_t message_flags       = 0;
	uint32_t recipient_type      = 0;
	uint16_t display_entry_type  = 0;
	uint16_t value_type          = 0;
	int display_index            = 0;
	int property_index           = 0;
	int result                   = 0;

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
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle or property set.",
		 function );

		return( -1 );
	}
	if( libpff_write_message_builder_set_default_value(
	     message,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_CLASS,
	     LIBPFF_VALUE_TYPE_STRING_UNICODE,
	     libpff_write_message_builder_message_class,
	     16,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set message class.",
		 function );

		goto on_error;
	}
	if( libpff_write_message_builder_set_subject_marker(
	     message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set subject marker.",
		 function );

		goto on_error;
	}
	result = libpff_write_property_set_get_value(
	          message->property_set,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_FLAGS,
	          &value_type,
	          &flags_data,
	          &flags_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve message flags.",
		 function );

		goto on_error;
	}
	else if( result != 0 )
	{
		if( ( value_type != LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED )
		 || ( flags_data == NULL )
		 || ( flags_data_size != 4 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported message flags value.",
			 function );

			goto on_error;
		}
		byte_stream_copy_to_uint32_little_endian(
		 flags_data,
		 message_flags );
	}
	message_flags &= ~( LIBPFF_WRITE_MESSAGE_FLAG_HAS_ATTACHMENTS | LIBPFF_WRITE_MESSAGE_FLAG_ASSOCIATED );

	if( message->number_of_attachments > 0 )
	{
		message_flags |= LIBPFF_WRITE_MESSAGE_FLAG_HAS_ATTACHMENTS;
	}
	if( message->type == LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE )
	{
		message_flags |= LIBPFF_WRITE_MESSAGE_FLAG_ASSOCIATED;
	}
	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 message_flags );

	if( libpff_write_property_set_set_value(
	     message->property_set,
	     message->write_handle->ndb,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_FLAGS,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set message flags.",
		 function );

		goto on_error;
	}
	/* The message size is determined after all other values were set
	 */
	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 0 );

	if( libpff_write_property_set_set_value(
	     message->property_set,
	     message->write_handle->ndb,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_SIZE,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set message size.",
		 function );

		goto on_error;
	}
	byte_stream_copy_from_uint64_little_endian(
	 value_data,
	 message->write_handle->creation_time );

	if( libpff_write_message_builder_set_default_value(
	     message,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_CREATION_TIME,
	     LIBPFF_VALUE_TYPE_FILETIME,
	     value_data,
	     8,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set creation time.",
		 function );

		goto on_error;
	}
	if( libpff_write_message_builder_set_default_value(
	     message,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_LAST_MODIFICATION_TIME,
	     LIBPFF_VALUE_TYPE_FILETIME,
	     value_data,
	     8,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set last modification time.",
		 function );

		goto on_error;
	}
	result = libpff_write_property_set_get_property_index(
	          message->property_set,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SEARCH_KEY,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of search key.",
		 function );

		goto on_error;
	}
	else if( result == 0 )
	{
		if( libpff_write_handle_get_random_value(
		     message->write_handle,
		     &random_value,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve random value.",
			 function );

			goto on_error;
		}
		byte_stream_copy_from_uint64_little_endian(
		 search_key_data,
		 random_value );

		if( libpff_write_handle_get_random_value(
		     message->write_handle,
		     &random_value,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve random value.",
			 function );

			goto on_error;
		}
		byte_stream_copy_from_uint64_little_endian(
		 &( search_key_data[ 8 ] ),
		 random_value );

		if( libpff_write_property_set_set_value(
		     message->property_set,
		     message->write_handle->ndb,
		     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_SEARCH_KEY,
		     LIBPFF_VALUE_TYPE_BINARY_DATA,
		     search_key_data,
		     LIBPFF_WRITE_MESSAGE_SEARCH_KEY_SIZE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set search key.",
			 function );

			goto on_error;
		}
	}
	/* The display to, cc and bcc values
	 * The values are set again if the message is committed another time
	 */
	for( display_index = 0;
	     display_index < 3;
	     display_index++ )
	{
		if( display_index == 0 )
		{
			display_entry_type = LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_TO;
			recipient_type     = LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_TO;
		}
		else if( display_index == 1 )
		{
			display_entry_type = LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_CC;
			recipient_type     = LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_CC;
		}
		else
		{
			display_entry_type = LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_DISPLAY_BCC;
			recipient_type     = LIBPFF_WRITE_MESSAGE_RECIPIENT_TYPE_BCC;
		}
		if( libpff_write_message_builder_get_recipient_names(
		     message,
		     recipient_type,
		     &names_data,
		     &names_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve names of recipients.",
			 function );

			goto on_error;
		}
		if( names_data == NULL )
		{
			if( libpff_write_property_set_remove_value(
			     message->property_set,
			     message->write_handle->ndb,
			     display_entry_type,
			     error ) == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_REMOVE_FAILED,
				 "%s: unable to remove value: 0x%04" PRIx16 ".",
				 function,
				 display_entry_type );

				goto on_error;
			}
			continue;
		}
		/* The names are not bound to the mirror value maximum size,
		 * the recipients they are created from are retained as well
		 */
		if( libpff_write_property_set_set_value_with_maximum_size(
		     message->property_set,
		     message->write_handle->ndb,
		     display_entry_type,
		     LIBPFF_VALUE_TYPE_STRING_UNICODE,
		     names_data,
		     names_data_size,
		     (size_t) LIBPFF_WRITE_DISPLAY_NAMES_MAXIMUM_SIZE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set value: 0x%04" PRIx16 ".",
			 function,
			 display_entry_type );

			goto on_error;
		}
		memory_free(
		 names_data );

		names_data = NULL;
	}
	/* The body prefix
	 * The value is set again if the message is committed another time
	 */
	result = libpff_write_property_set_get_value(
	          message->property_set,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY,
	          &value_type,
	          &body_data,
	          &body_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve body.",
		 function );

		goto on_error;
	}
	if( ( result != 0 )
	 && ( value_type == LIBPFF_VALUE_TYPE_STRING_UNICODE ) )
	{
		body_prefix_size = message->body_prefix_size;

		if( body_prefix_size > LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE )
		{
			body_prefix_size = LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE;
		}
		body_prefix_size &= ~( (size_t) 1 );

		/* A prefix of the maximum size does not end within a surrogate pair
		 */
		if( ( body_prefix_size == LIBPFF_WRITE_MESSAGE_BUILDER_BODY_PREFIX_MAXIMUM_SIZE )
		 && ( ( message->body_prefix[ body_prefix_size - 1 ] & 0xfc ) == 0xd8 ) )
		{
			body_prefix_size -= 2;
		}
		if( libpff_write_property_set_set_value(
		     message->property_set,
		     message->write_handle->ndb,
		     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY_PREFIX,
		     LIBPFF_VALUE_TYPE_STRING_UNICODE,
		     message->body_prefix,
		     body_prefix_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set body prefix.",
			 function );

			goto on_error;
		}
	}
	else if( libpff_write_property_set_remove_value(
	          message->property_set,
	          message->write_handle->ndb,
	          LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_BODY_PREFIX,
	          error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_REMOVE_FAILED,
		 "%s: unable to remove body prefix.",
		 function );

		goto on_error;
	}
	/* The message status is a value of the row of the contents table,
	 * also see [MS-PST] 2.5.2.3 and 2.5.3, although 2.4.5.1.1 requires it
	 */
	if( ( ( message->write_handle->options & LIBPFF_WRITE_OPTION_MESSAGE_STATUS_IN_PC ) != 0 )
	 && ( message->type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE ) )
	{
		byte_stream_copy_from_uint32_little_endian(
		 value_data,
		 message->message_status );

		if( libpff_write_property_set_set_value(
		     message->property_set,
		     message->write_handle->ndb,
		     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_STATUS,
		     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		     value_data,
		     4,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set message status.",
			 function );

			goto on_error;
		}
	}
	return( 1 );

on_error:
	if( names_data != NULL )
	{
		memory_free(
		 names_data );
	}
	return( -1 );
}

/* Inserts a tag into an array of tags that is sorted and without duplicates
 * Returns 1 if the tag was inserted, 0 if the array contains the tag
 * or -1 on error
 */
int libpff_write_message_builder_insert_tag(
     uint32_t *tags,
     int *number_of_tags,
     int maximum_number_of_tags,
     uint32_t tag,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_message_builder_insert_tag";
	int first_index       = 0;
	int last_index        = 0;
	int tag_index         = 0;

	if( tags == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid tags.",
		 function );

		return( -1 );
	}
	if( number_of_tags == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of tags.",
		 function );

		return( -1 );
	}
	if( ( *number_of_tags < 0 )
	 || ( *number_of_tags > maximum_number_of_tags ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of tags value out of bounds.",
		 function );

		return( -1 );
	}
	last_index = *number_of_tags;

	while( first_index < last_index )
	{
		tag_index = first_index + ( ( last_index - first_index ) / 2 );

		if( tags[ tag_index ] == tag )
		{
			return( 0 );
		}
		if( tags[ tag_index ] < tag )
		{
			first_index = tag_index + 1;
		}
		else
		{
			last_index = tag_index;
		}
	}
	if( *number_of_tags >= maximum_number_of_tags )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of tags value exceeds maximum.",
		 function );

		return( -1 );
	}
	for( tag_index = *number_of_tags;
	     tag_index > first_index;
	     tag_index-- )
	{
		tags[ tag_index ] = tags[ tag_index - 1 ];
	}
	tags[ first_index ] = tag;

	*number_of_tags += 1;

	return( 1 );
}

/* Writes the recipient table as the sub node 0x692, also see [MS-PST] 2.4.5.3
 * The table has the columns of the recipient table template and a column for
 * every other value of the recipients, which are added in the order of their tags
 * The rows are stored in the order the recipients were committed, a row
 * version is a new unique value
 * A recipient table without rows is written unless the file has the omit
 * empty recipient table option
 * Fails without having written a block if the table would have more
 * than 255 columns or if values of the same entry type have different value types
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_write_recipient_table(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	uint32_t tags[ LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ];

	const libpff_write_property_t *property     = NULL;
	libpff_write_cell_t *cells                  = NULL;
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_ndb_t *ndb                     = NULL;
	libpff_write_property_set_t *recipient      = NULL;
	libpff_write_table_context_t *table_context = NULL;
	static char *function                       = "libpff_write_message_builder_write_recipient_table";
	uint64_t data_identifier                    = 0;
	uint64_t data_size                          = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint32_t row_version                        = 0;
	uint32_t tag                                = 0;
	int column_index                            = 0;
	int maximum_number_of_properties            = 0;
	int maximum_number_of_tags                  = 0;
	int number_of_columns                       = 0;
	int number_of_tags                          = 0;
	int property_index                          = 0;
	int recipient_index                         = 0;
	int result                                  = 0;
	int tag_index                               = 0;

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
	 || ( message->write_handle->ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle.",
		 function );

		return( -1 );
	}
	ndb = message->write_handle->ndb;

	if( ( message->number_of_recipients == 0 )
	 && ( ( message->write_handle->options & LIBPFF_WRITE_OPTION_OMIT_EMPTY_RECIPIENT_TABLE ) != 0 ) )
	{
		return( 1 );
	}
	if( libpff_write_column_set_initialize_from_template(
	     &column_set,
	     LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create column set.",
		 function );

		goto on_error;
	}
	if( libpff_write_column_set_get_number_of_columns(
	     column_set,
	     &number_of_columns,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve number of columns.",
		 function );

		goto on_error;
	}
	maximum_number_of_tags = LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS - number_of_columns;

	/* Determine the tags of the values that are not a column of the template
	 */
	for( recipient_index = 0;
	     recipient_index < message->number_of_recipients;
	     recipient_index++ )
	{
		recipient = message->recipients[ recipient_index ];

		if( recipient == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: missing recipient: %d.",
			 function,
			 recipient_index );

			goto on_error;
		}
		if( recipient->number_of_properties > maximum_number_of_properties )
		{
			maximum_number_of_properties = recipient->number_of_properties;
		}
		for( property_index = 0;
		     property_index < recipient->number_of_properties;
		     property_index++ )
		{
			property = &( recipient->properties[ property_index ] );

			tag = ( (uint32_t) property->entry_type << 16 ) | property->value_type;

			result = libpff_write_column_set_get_column_index_by_tag(
			          column_set,
			          tag,
			          &column_index,
			          error );

			if( result == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve column: 0x%08" PRIx32 ".",
				 function,
				 tag );

				goto on_error;
			}
			else if( result != 0 )
			{
				continue;
			}
			if( libpff_write_message_builder_insert_tag(
			     tags,
			     &number_of_tags,
			     maximum_number_of_tags,
			     tag,
			     error ) == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
				 "%s: unable to add column: 0x%08" PRIx32 " - number of columns of recipient table exceeds maximum.",
				 function,
				 tag );

				goto on_error;
			}
		}
	}
	for( tag_index = 0;
	     tag_index < number_of_tags;
	     tag_index++ )
	{
		if( libpff_write_column_set_add_column(
		     column_set,
		     tags[ tag_index ],
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add column: 0x%08" PRIx32 ".",
			 function,
			 tags[ tag_index ] );

			goto on_error;
		}
	}
	if( libpff_write_table_context_initialize(
	     &table_context,
	     ndb,
	     message->transaction,
	     column_set,
	     LIBPFF_WRITE_TABLE_MODE_BATCH,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create table context.",
		 function );

		goto on_error;
	}
	if( maximum_number_of_properties > 0 )
	{
		cells = (libpff_write_cell_t *) memory_allocate(
		                                 sizeof( libpff_write_cell_t ) * maximum_number_of_properties );

		if( cells == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create cells.",
			 function );

			goto on_error;
		}
	}
	for( recipient_index = 0;
	     recipient_index < message->number_of_recipients;
	     recipient_index++ )
	{
		recipient = message->recipients[ recipient_index ];

		for( property_index = 0;
		     property_index < recipient->number_of_properties;
		     property_index++ )
		{
			property = &( recipient->properties[ property_index ] );

			cells[ property_index ].tag       = ( (uint32_t) property->entry_type << 16 ) | property->value_type;
			cells[ property_index ].data      = property->value_data;
			cells[ property_index ].data_size = (size_t) property->value_data_size;
		}
		if( libpff_write_ndb_get_unique_value(
		     ndb,
		     &row_version,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve unique value.",
			 function );

			goto on_error;
		}
		if( libpff_write_table_context_append_row(
		     table_context,
		     message->recipient_row_identifiers[ recipient_index ],
		     row_version,
		     cells,
		     recipient->number_of_properties,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append row of recipient: %d.",
			 function,
			 recipient_index );

			goto on_error;
		}
	}
	if( libpff_write_table_context_write(
	     table_context,
	     &data_identifier,
	     &sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write table context.",
		 function );

		goto on_error;
	}
	if( libpff_write_table_context_get_data_size(
	     table_context,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of table context.",
		 function );

		goto on_error;
	}
	if( libpff_write_sub_node_tree_append(
	     message->sub_node_tree,
	     (uint32_t) LIBPFF_LOCAL_DESCRIPTOR_IDENTIFIER_RECIPIENTS,
	     data_identifier,
	     sub_nodes_identifier,
	     data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append recipient table to sub node tree.",
		 function );

		goto on_error;
	}
	if( cells != NULL )
	{
		memory_free(
		 cells );

		cells = NULL;
	}
	if( libpff_write_table_context_free(
	     &table_context,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free table context.",
		 function );

		goto on_error;
	}
	if( libpff_write_column_set_free(
	     &column_set,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free column set.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( cells != NULL )
	{
		memory_free(
		 cells );
	}
	if( table_context != NULL )
	{
		libpff_write_table_context_free(
		 &table_context,
		 NULL );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	return( -1 );
}

/* Creates the attachment table if the message has none, also see [MS-PST] 2.4.6.1
 * The table has the columns of the attachment table template, its blocks
 * are part of the transaction of the message
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_prepare_attachment_table(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	libpff_write_column_set_t *column_set = NULL;
	static char *function                 = "libpff_write_message_builder_prepare_attachment_table";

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
	 || ( message->write_handle->ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle.",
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
	if( message->attachment_table != NULL )
	{
		return( 1 );
	}
	if( libpff_write_column_set_initialize_from_template(
	     &column_set,
	     LIBPFF_WRITE_TABLE_TEMPLATE_ATTACHMENTS,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create column set.",
		 function );

		goto on_error;
	}
	if( libpff_write_table_context_initialize(
	     &( message->attachment_table ),
	     message->write_handle->ndb,
	     message->transaction,
	     column_set,
	     LIBPFF_WRITE_TABLE_MODE_BATCH,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create attachment table.",
		 function );

		goto on_error;
	}
	if( libpff_write_column_set_free(
	     &column_set,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free column set.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	return( -1 );
}

/* Adds an attachment that was written to the message, also see [MS-PST] 2.4.6
 * The attachment becomes a sub node of the message and a row of its attachment
 * table, which must have been created, the row identifier is the (sub node)
 * identifier of the attachment, the row version is a new unique value
 * The data size is the size of the data of the attachment and of the data
 * of its sub nodes
 * The blocks of the transaction, which must contain all the blocks that
 * were written for the attachment, become part of the transaction of the message
 * Fails if the sub node tree would not have room left for the sub nodes
 * that are added when the message is committed
 * The message and the transaction are not changed if the function fails,
 * unless the row could not be appended, in which case the state of the message
 * is changed into invalid
 * Returns 1 if successful or -1 on error
 */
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
     libcerror_error_t **error )
{
	static char *function               = "libpff_write_message_builder_add_attachment";
	uint32_t row_version                = 0;
	uint8_t sub_node_tree_is_sorted     = 0;
	int number_of_reserved_sub_nodes    = 0;
	int sub_node_tree_number_of_entries = 0;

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
	 || ( message->write_handle->ndb == NULL )
	 || ( message->sub_node_tree == NULL )
	 || ( message->transaction == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle, sub node tree or transaction.",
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
	if( message->attachment_table == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing attachment table.",
		 function );

		return( -1 );
	}
	if( message->number_of_attachments == INT_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid message - number of attachments exceeds maximum.",
		 function );

		return( -1 );
	}
	/* The recipient table, the attachment table, the display to, cc and bcc
	 * values and the values of the message can each become a sub node
	 * when the message is committed
	 */
	number_of_reserved_sub_nodes = 5;

	if( message->property_set != NULL )
	{
		number_of_reserved_sub_nodes += message->property_set->number_of_properties;
	}
	if( message->sub_node_tree->number_of_entries >= ( LIBPFF_WRITE_MAXIMUM_SUB_NODES - number_of_reserved_sub_nodes ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid message - number of sub nodes exceeds maximum.",
		 function );

		return( -1 );
	}
	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_get_unique_value(
	     message->write_handle->ndb,
	     &row_version,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve unique value.",
		 function );

		return( -1 );
	}
	sub_node_tree_number_of_entries = message->sub_node_tree->number_of_entries;
	sub_node_tree_is_sorted         = message->sub_node_tree->is_sorted;

	if( libpff_write_sub_node_tree_append(
	     message->sub_node_tree,
	     identifier,
	     data_identifier,
	     sub_nodes_identifier,
	     data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append attachment: 0x%08" PRIx32 " to sub node tree.",
		 function,
		 identifier );

		return( -1 );
	}
	if( libpff_write_transaction_merge(
	     message->transaction,
	     transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to merge transaction of attachment: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		message->sub_node_tree->number_of_entries = sub_node_tree_number_of_entries;
		message->sub_node_tree->is_sorted         = sub_node_tree_is_sorted;

		return( -1 );
	}
	/* From here on the blocks of the attachment are those of the message
	 */
	if( libpff_write_table_context_append_row_with_data_identifiers(
	     message->attachment_table,
	     identifier,
	     row_version,
	     cells,
	     cell_data_identifiers,
	     number_of_cells,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append row of attachment: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		message->state = LIBPFF_WRITE_MESSAGE_STATE_INVALID;

		return( -1 );
	}
	message->number_of_attachments++;

	return( 1 );
}

/* Writes the attachment table as the sub node 0x671, also see [MS-PST] 2.4.6.1
 * A message without attachments has no attachment table
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_write_attachment_table(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	static char *function         = "libpff_write_message_builder_write_attachment_table";
	uint64_t data_identifier      = 0;
	uint64_t data_size            = 0;
	uint64_t sub_nodes_identifier = 0;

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
	if( message->number_of_attachments == 0 )
	{
		return( 1 );
	}
	if( message->attachment_table == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing attachment table.",
		 function );

		return( -1 );
	}
	if( libpff_write_table_context_write(
	     message->attachment_table,
	     &data_identifier,
	     &sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write table context.",
		 function );

		return( -1 );
	}
	if( libpff_write_table_context_get_data_size(
	     message->attachment_table,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of table context.",
		 function );

		return( -1 );
	}
	if( libpff_write_sub_node_tree_append(
	     message->sub_node_tree,
	     (uint32_t) LIBPFF_LOCAL_DESCRIPTOR_IDENTIFIER_ATTACHMENTS,
	     data_identifier,
	     sub_nodes_identifier,
	     data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append attachment table to sub node tree.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Merges the transactions of the values of a property set that are stored
 * as the data of a sub node into a transaction
 * Afterwards the blocks of these values are those of the transaction,
 * on error some of the transactions can have been merged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_merge_value_transactions(
     libpff_write_property_set_t *property_set,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error )
{
	libpff_write_property_t *property = NULL;
	static char *function             = "libpff_write_message_builder_merge_value_transactions";
	int property_index                = 0;

	if( property_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property set.",
		 function );

		return( -1 );
	}
	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	for( property_index = 0;
	     property_index < property_set->number_of_properties;
	     property_index++ )
	{
		property = &( property_set->properties[ property_index ] );

		if( property->transaction == NULL )
		{
			continue;
		}
		if( libpff_write_transaction_merge(
		     transaction,
		     property->transaction,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to merge transaction of property: 0x%04" PRIx16 ".",
			 function,
			 property->entry_type );

			return( -1 );
		}
	}
	return( 1 );
}

/* Writes the message: the recipient table, the attachment table,
 * the property context and the sub node tree, also see [MS-PST] 2.4.5
 * The blocks are part of the transaction of the message
 * The message size is the size of the data of the node of the message and
 * of the data of all its sub nodes, including those of their sub nodes:
 * the property context, the recipient table, the attachment table,
 * the attachments and the values that are stored as the data of a sub node,
 * as written by Outlook, it does not exceed 0x7fffffff
 * The Inbox Repair Tool computes the size of an embedded message this way
 * On error the state of the message is changed into invalid and that of
 * the write handle into failed if that of the NDB is
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_write(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	const uint8_t *value_data    = NULL;
	static char *function        = "libpff_write_message_builder_write";
	size_t value_data_size       = 0;
	uint64_t data_size           = 0;
	uint64_t sub_nodes_data_size = 0;
	uint16_t value_type          = 0;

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
	 || ( message->write_handle->ndb == NULL )
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing write handle or property set.",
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
	if( libpff_write_message_builder_set_default_values(
	     message,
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
	if( libpff_write_message_builder_write_recipient_table(
	     message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write recipient table.",
		 function );

		goto on_error;
	}
	if( libpff_write_message_builder_write_attachment_table(
	     message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write attachment table.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_context_write(
	     message->property_set,
	     message->write_handle->ndb,
	     message->transaction,
	     message->sub_node_tree,
	     LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_SIZE,
	     &( message->data_identifier ),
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
	if( ( libpff_write_property_set_get_value(
	       message->property_set,
	       LIBPFF_WRITE_MESSAGE_ENTRY_TYPE_MESSAGE_SIZE,
	       &value_type,
	       &value_data,
	       &value_data_size,
	       error ) != 1 )
	 || ( value_data == NULL )
	 || ( value_data_size != 4 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve message size.",
		 function );

		goto on_error;
	}
	byte_stream_copy_to_uint32_little_endian(
	 value_data,
	 message->message_size );

	if( libpff_write_sub_node_tree_get_data_size(
	     message->sub_node_tree,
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
		message->data_size = (uint64_t) UINT64_MAX;
	}
	else
	{
		message->data_size = data_size + sub_nodes_data_size;
	}
	if( libpff_write_sub_node_tree_write(
	     message->sub_node_tree,
	     message->write_handle->ndb,
	     message->transaction,
	     &( message->sub_nodes_identifier ),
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
	return( 1 );

on_error:
	message->state = LIBPFF_WRITE_MESSAGE_STATE_INVALID;

	libpff_write_handle_update_state(
	 message->write_handle,
	 NULL );

	return( -1 );
}

/* Releases the resources of a message that was committed
 * A failure to free them has no effect on the file
 */
static void libpff_write_message_builder_release_resources(
             libpff_write_message_builder_t *message )
{
	int recipient_index = 0;

	if( message->property_set != NULL )
	{
		libpff_write_property_set_free(
		 &( message->property_set ),
		 NULL,
		 0,
		 NULL );
	}
	if( message->attachment_table != NULL )
	{
		libpff_write_table_context_free(
		 &( message->attachment_table ),
		 NULL );
	}
	if( message->recipients != NULL )
	{
		for( recipient_index = 0;
		     recipient_index < message->number_of_recipients;
		     recipient_index++ )
		{
			libpff_write_property_set_free(
			 &( message->recipients[ recipient_index ] ),
			 NULL,
			 0,
			 NULL );
		}
		memory_free(
		 message->recipients );

		message->recipients = NULL;
	}
	message->number_of_recipients     = 0;
	message->number_of_recipient_tags = 0;

	if( message->recipient_row_identifiers != NULL )
	{
		memory_free(
		 message->recipient_row_identifiers );

		message->recipient_row_identifiers = NULL;
	}
	message->recipients_capacity = 0;

	if( message->sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &( message->sub_node_tree ),
		 NULL );
	}
	if( message->transaction != NULL )
	{
		libpff_write_transaction_free(
		 &( message->transaction ),
		 NULL );
	}
}

/* Commits a message of a folder: writes the message, appends its row to the
 * contents table or to the associated contents table of the folder and
 * adds its node, also see [MS-PST] 2.6.3.2.6
 * The (node) identifier of the message is allocated here, so that
 * the row identifiers of a contents table ascend
 * Fails without changing the message if it has a stream, recipients or
 * attachments that are neither committed nor freed, if the contents of
 * the folder were sealed or if a limit of the table of the folder was reached
 * Any other error changes the state of the message into invalid, an error after
 * the message was written changes the state of the write handle into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_commit(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	uint8_t conversation_identifier[ LIBPFF_WRITE_CONVERSATION_IDENTIFIER_SIZE ];

	libpff_write_folder_builder_t *folder = NULL;
	libpff_write_handle_t *write_handle   = NULL;
	static char *function                 = "libpff_write_message_builder_commit";
	uint32_t identifier                   = 0;
	uint8_t is_associated                 = 0;
	int result                            = 0;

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
	write_handle = message->write_handle;

	if( ( write_handle == NULL )
	 || ( write_handle->ndb == NULL )
	 || ( write_handle->state != LIBPFF_WRITE_STATE_WRITING ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - write handle missing or not writing.",
		 function );

		return( -1 );
	}
	if( ( message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid message - unsupported state.",
		 function );

		return( -1 );
	}
	if( message->type == LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE )
	{
		is_associated = 1;
	}
	else if( message->type != LIBPFF_WRITE_ITEM_TYPE_MESSAGE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported message type: %" PRIu8 ".",
		 function,
		 message->type );

		return( -1 );
	}
	if( message->property_set->stream_is_open != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message - an entry value stream is open.",
		 function );

		return( -1 );
	}
	if( message->number_of_open_sub_items != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message - %d recipients or attachments are neither committed nor freed.",
		 function,
		 message->number_of_open_sub_items );

		return( -1 );
	}
	if( libpff_write_handle_get_folder_by_index(
	     write_handle,
	     message->folder_index,
	     &folder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder: %d.",
		 function,
		 message->folder_index );

		return( -1 );
	}
	if( folder->contents_are_sealed != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder: %d - contents were sealed.",
		 function,
		 message->folder_index );

		return( -1 );
	}
	/* The table is created before anything is written, so that
	 * a failure to do so leaves the message unchanged
	 */
	result = libpff_write_folder_builder_prepare_message_row(
	          folder,
	          write_handle->ndb,
	          is_associated,
	          error );

	libpff_write_handle_update_table_memory_usage(
	 write_handle,
	 folder,
	 NULL );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to prepare folder: %d for row of message.",
		 function,
		 message->folder_index );

		return( -1 );
	}
	else if( result == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_OUTPUT,
		 LIBCERROR_OUTPUT_ERROR_INSUFFICIENT_SPACE,
		 "%s: unable to add message to folder: %d - a limit of the contents table was reached.",
		 function,
		 message->folder_index );

		return( -1 );
	}
	if( libpff_write_message_builder_write(
	     message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write message.",
		 function );

		return( -1 );
	}
	/* From here on an error leaves a message that is not part of its folder
	 * or a row without message
	 */
	if( libpff_write_ndb_allocate_node_identifier(
	     write_handle->ndb,
	     (uint8_t) ( ( is_associated != 0 ) ? LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT : LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE ),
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
	result = libpff_write_message_builder_get_conversation_identifier(
	          message,
	          conversation_identifier,
	          LIBPFF_WRITE_CONVERSATION_IDENTIFIER_SIZE,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve conversation identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_folder_builder_append_message_row(
	     folder,
	     write_handle->ndb,
	     is_associated,
	     identifier,
	     message->property_set,
	     message->message_status,
	     ( result != 0 ) ? conversation_identifier : NULL,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append row of message: 0x%08" PRIx32 " to folder: %d.",
		 function,
		 identifier,
		 message->folder_index );

		goto on_error;
	}
	if( libpff_write_handle_update_table_memory_usage(
	     write_handle,
	     folder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to update table memory usage.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_add_node(
	     write_handle->ndb,
	     identifier,
	     folder->identifier,
	     message->data_identifier,
	     message->sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add node: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		goto on_error;
	}
	if( folder->number_of_open_messages > 0 )
	{
		folder->number_of_open_messages--;
	}
	if( write_handle->number_of_uncommitted_items > 0 )
	{
		write_handle->number_of_uncommitted_items--;
	}
	message->identifier = identifier;
	message->state      = LIBPFF_WRITE_MESSAGE_STATE_COMMITTED;

	/* The message is part of the file: its resources are no longer needed
	 */
	libpff_write_message_builder_release_resources(
	 message );

	return( 1 );

on_error:
	message->state      = LIBPFF_WRITE_MESSAGE_STATE_INVALID;
	write_handle->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

/* Commits an embedded message: writes the message and makes it the data of
 * its attachment, also see [MS-PST] 2.4.6.2.2
 * The message becomes a sub node of the attachment when the attachment is
 * committed, the blocks that were written for the message become part of
 * the transaction of the attachment
 * Fails without changing the message if it has a stream, recipients or
 * attachments that are neither committed nor freed
 * Any other error changes the state of the message into invalid
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_builder_commit_embedded(
     libpff_write_message_builder_t *message,
     libcerror_error_t **error )
{
	libpff_write_attachment_builder_t *attachment = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	static char *function                         = "libpff_write_message_builder_commit_embedded";
	uint32_t identifier                           = 0;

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
	write_handle = message->write_handle;

	if( ( write_handle == NULL )
	 || ( write_handle->ndb == NULL )
	 || ( write_handle->state != LIBPFF_WRITE_STATE_WRITING ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - write handle missing or not writing.",
		 function );

		return( -1 );
	}
	if( ( message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	 || ( message->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid message - unsupported state.",
		 function );

		return( -1 );
	}
	if( message->type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported message type: %" PRIu8 ".",
		 function,
		 message->type );

		return( -1 );
	}
	attachment = message->attachment;

	if( ( attachment == NULL )
	 || ( attachment->transaction == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing attachment.",
		 function );

		return( -1 );
	}
	if( ( attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	 || ( attachment->data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid attachment - unsupported state or data was already set.",
		 function );

		return( -1 );
	}
	if( message->property_set->stream_is_open != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message - an entry value stream is open.",
		 function );

		return( -1 );
	}
	if( message->number_of_open_sub_items != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message - %d recipients or attachments are neither committed nor freed.",
		 function,
		 message->number_of_open_sub_items );

		return( -1 );
	}
	if( libpff_write_message_builder_write(
	     message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write message.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_allocate_node_identifier(
	     write_handle->ndb,
	     LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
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
	/* All the blocks of the message become those of the attachment,
	 * until then they remain those of the message, hence are marked
	 * as deleted if the message is freed
	 */
	if( libpff_write_message_builder_merge_value_transactions(
	     message->property_set,
	     message->transaction,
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
	     message->transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to merge transaction into that of the attachment.",
		 function );

		goto on_error;
	}
	attachment->data_type                   = LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_EMBEDDED_MESSAGE;
	attachment->object_identifier           = identifier;
	attachment->object_data_identifier      = message->data_identifier;
	attachment->object_sub_nodes_identifier = message->sub_nodes_identifier;
	attachment->object_size                 = message->message_size;
	attachment->object_data_size            = message->data_size;

	if( attachment->number_of_open_sub_items > 0 )
	{
		attachment->number_of_open_sub_items--;
	}
	if( write_handle->number_of_uncommitted_items > 0 )
	{
		write_handle->number_of_uncommitted_items--;
	}
	message->identifier = identifier;
	message->state      = LIBPFF_WRITE_MESSAGE_STATE_COMMITTED;

	libpff_write_message_builder_release_resources(
	 message );

	return( 1 );

on_error:
	message->state = LIBPFF_WRITE_MESSAGE_STATE_INVALID;

	libpff_write_handle_update_state(
	 write_handle,
	 NULL );

	return( -1 );
}

