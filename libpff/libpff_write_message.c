/*
 * Write message functions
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
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_types.h"
#include "libpff_write_attachment_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_item.h"
#include "libpff_write_message.h"
#include "libpff_write_message_builder.h"

/* Retrieves the write handle of a message write item
 * Returns 1 if successful or -1 on error
 */
static int libpff_write_message_get_write_handle(
            libpff_write_item_t *message,
            libpff_write_handle_t **write_handle,
            libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	static char *function                             = "libpff_write_message_get_write_handle";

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
	internal_write_item = (libpff_internal_write_item_t *) message;

	if( libpff_internal_write_item_get_write_handle(
	     internal_write_item,
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve write handle.",
		 function );

		return( -1 );
	}
	if( ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_MESSAGE )
	 && ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE )
	 && ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported write item type: %" PRIu8 " - not a message.",
		 function,
		 internal_write_item->type );

		return( -1 );
	}
	if( internal_write_item->message == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid message - missing message builder.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Sets whether a message added to a folder is an associated (FAI) message
 * Which can be set until the message is committed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_set_associated(
     libpff_write_item_t *message,
     uint8_t is_associated,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_message_set_associated";

	if( libpff_write_message_get_write_handle(
	     message,
	     &write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve message.",
		 function );

		return( -1 );
	}
	if( is_associated > 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported is associated value: %" PRIu8 ".",
		 function,
		 is_associated );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) message;

	if( libpff_write_message_builder_set_associated(
	     internal_write_item->message,
	     is_associated,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set is associated value.",
		 function );

		return( -1 );
	}
	internal_write_item->type = internal_write_item->message->type;

	return( 1 );
}

/* Adds a recipient
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_add_recipient(
     libpff_write_item_t *message,
     libpff_write_item_t **recipient,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_recipient  = NULL;
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_message_add_recipient";

	if( libpff_write_message_get_write_handle(
	     message,
	     &write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve message.",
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
	if( *recipient != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid recipient value already set.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) message;

	if( internal_write_item->message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid message - unsupported state.",
		 function );

		return( -1 );
	}
	/* The write item is created first, so that no recipient is added
	 * to the message of which the caller does not get the write item
	 */
	if( libpff_write_item_initialize(
	     recipient,
	     internal_write_item->internal_file,
	     LIBPFF_WRITE_ITEM_TYPE_RECIPIENT,
	     internal_write_item->folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create recipient write item.",
		 function );

		goto on_error;
	}
	internal_recipient = (libpff_internal_write_item_t *) *recipient;

	if( libpff_write_message_builder_add_recipient(
	     internal_write_item->message,
	     &( internal_recipient->recipient ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add recipient.",
		 function );

		goto on_error;
	}
	internal_recipient->parent_item = internal_write_item;

	internal_write_item->number_of_sub_items++;

	return( 1 );

on_error:
	if( *recipient != NULL )
	{
		libpff_write_item_free(
		 recipient,
		 NULL );
	}
	return( -1 );
}

/* Adds an attachment
 * The attachment becomes part of the message when it is committed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_message_add_attachment(
     libpff_write_item_t *message,
     libpff_write_item_t **attachment,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_attachment = NULL;
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_message_add_attachment";

	if( libpff_write_message_get_write_handle(
	     message,
	     &write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve message.",
		 function );

		return( -1 );
	}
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
	internal_write_item = (libpff_internal_write_item_t *) message;

	if( internal_write_item->message->state != LIBPFF_WRITE_MESSAGE_STATE_OPEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid message - unsupported state.",
		 function );

		return( -1 );
	}
	/* The write item is created first, so that no attachment is added
	 * to the message of which the caller does not get the write item
	 */
	if( libpff_write_item_initialize(
	     attachment,
	     internal_write_item->internal_file,
	     LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT,
	     internal_write_item->folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create attachment write item.",
		 function );

		goto on_error;
	}
	internal_attachment = (libpff_internal_write_item_t *) *attachment;

	if( libpff_write_attachment_builder_initialize(
	     &( internal_attachment->attachment ),
	     internal_write_item->message,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create attachment.",
		 function );

		goto on_error;
	}
	internal_attachment->parent_item = internal_write_item;

	internal_write_item->number_of_sub_items++;

	return( 1 );

on_error:
	if( *attachment != NULL )
	{
		libpff_write_item_free(
		 attachment,
		 NULL );
	}
	return( -1 );
}

