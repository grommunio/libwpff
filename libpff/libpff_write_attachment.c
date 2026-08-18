/*
 * Write attachment functions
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
#include "libpff_write_attachment.h"
#include "libpff_write_attachment_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_item.h"
#include "libpff_write_message_builder.h"

/* Adds the embedded message of an attachment
 * An attachment has either data or one embedded message
 * The message becomes the data of the attachment when it is committed
 * At most 32 messages can be embedded in each other
 * Returns 1 if successful or -1 on error
 */
int libpff_write_attachment_add_embedded_message(
     libpff_write_item_t *attachment,
     libpff_write_item_t **message,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_message    = NULL;
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_attachment_add_embedded_message";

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
	internal_write_item = (libpff_internal_write_item_t *) attachment;

	if( libpff_internal_write_item_get_write_handle(
	     internal_write_item,
	     &write_handle,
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
	if( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported write item type: %" PRIu8 " - not an attachment.",
		 function,
		 internal_write_item->type );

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
	if( internal_write_item->attachment == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid attachment - missing attachment builder.",
		 function );

		return( -1 );
	}
	if( ( internal_write_item->attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_OPEN )
	 || ( internal_write_item->attachment->data_type != LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE )
	 || ( internal_write_item->attachment->number_of_open_sub_items != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid attachment - unsupported state or the attachment already has data or an embedded message.",
		 function );

		return( -1 );
	}
	/* The write item is created first, so that no message is added
	 * to the attachment of which the caller does not get the write item
	 */
	if( libpff_write_item_initialize(
	     message,
	     internal_write_item->internal_file,
	     LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE,
	     internal_write_item->folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create message write item.",
		 function );

		goto on_error;
	}
	internal_message = (libpff_internal_write_item_t *) *message;

	/* The parent is set first, since the embedded message refers to
	 * the attachment when it is discarded
	 */
	internal_message->parent_item = internal_write_item;

	internal_write_item->number_of_sub_items++;

	if( libpff_write_attachment_builder_add_embedded_message(
	     internal_write_item->attachment,
	     &( internal_message->message ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create embedded message.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *message != NULL )
	{
		libpff_write_item_free(
		 message,
		 NULL );
	}
	return( -1 );
}

