/*
 * Write folder functions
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
#include "libpff_write_definitions.h"
#include "libpff_write_folder.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_item.h"
#include "libpff_write_message_builder.h"

/* Retrieves the write handle and the folder (builder) of a folder write item
 * Returns 1 if successful or -1 on error
 */
static int libpff_write_folder_get_folder_builder(
            libpff_write_item_t *folder,
            libpff_write_handle_t **write_handle,
            libpff_write_folder_builder_t **folder_builder,
            libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	static char *function                             = "libpff_write_folder_get_folder_builder";

	if( folder == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folder.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) folder;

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
	if( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_FOLDER )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported write item type: %" PRIu8 " - not a folder.",
		 function,
		 internal_write_item->type );

		return( -1 );
	}
	if( libpff_write_handle_get_folder_by_index(
	     *write_handle,
	     internal_write_item->folder_index,
	     folder_builder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder: %d.",
		 function,
		 internal_write_item->folder_index );

		return( -1 );
	}
	return( 1 );
}

/* Adds a sub folder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_add_sub_folder(
     libpff_write_item_t *folder,
     libpff_write_item_t **sub_folder,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_folder_builder_t *folder_builder     = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_folder_add_sub_folder";
	int sub_folder_index                              = 0;

	if( libpff_write_folder_get_folder_builder(
	     folder,
	     &write_handle,
	     &folder_builder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) folder;

	if( sub_folder == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sub folder.",
		 function );

		return( -1 );
	}
	if( *sub_folder != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid sub folder value already set.",
		 function );

		return( -1 );
	}
	/* The write item is created first, so that no sub folder is added
	 * to the file of which the caller does not get the write item
	 */
	if( libpff_write_item_initialize(
	     sub_folder,
	     internal_write_item->internal_file,
	     LIBPFF_WRITE_ITEM_TYPE_FOLDER,
	     folder_builder->index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create sub folder write item.",
		 function );

		goto on_error;
	}
	if( libpff_write_handle_add_folder(
	     write_handle,
	     folder_builder->index,
	     &sub_folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add sub folder.",
		 function );

		goto on_error;
	}
	( (libpff_internal_write_item_t *) *sub_folder )->folder_index = sub_folder_index;

	return( 1 );

on_error:
	if( *sub_folder != NULL )
	{
		libpff_write_item_free(
		 sub_folder,
		 NULL );
	}
	return( -1 );
}

/* Determines if a message can be added to the folder
 * Returns 1 if a message can be added, 0 if the contents were sealed or
 * a format limit of the folder tables is reached, or -1 on error
 */
int libpff_write_folder_can_add_message(
     libpff_write_item_t *folder,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	static char *function                         = "libpff_write_folder_can_add_message";
	int result                                    = 0;

	if( libpff_write_folder_get_folder_builder(
	     folder,
	     &write_handle,
	     &folder_builder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder.",
		 function );

		return( -1 );
	}
	result = libpff_write_folder_builder_can_add_message(
	          folder_builder,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if a message can be added.",
		 function );

		return( -1 );
	}
	return( result );
}

/* Adds a message
 * The message becomes part of the folder when it is committed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_add_message(
     libpff_write_item_t *folder,
     libpff_write_item_t **message,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	static char *function                         = "libpff_write_folder_add_message";

	if( libpff_write_folder_get_folder_builder(
	     folder,
	     &write_handle,
	     &folder_builder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder.",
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
	if( folder_builder->contents_are_sealed != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder - contents were sealed.",
		 function );

		return( -1 );
	}
	/* The write item is created first, so that no message is added
	 * to the folder of which the caller does not get the write item
	 */
	if( libpff_write_item_initialize(
	     message,
	     ( (libpff_internal_write_item_t *) folder )->internal_file,
	     LIBPFF_WRITE_ITEM_TYPE_MESSAGE,
	     folder_builder->index,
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
	if( libpff_write_message_builder_initialize(
	     &( ( (libpff_internal_write_item_t *) *message )->message ),
	     write_handle,
	     LIBPFF_WRITE_ITEM_TYPE_MESSAGE,
	     folder_builder->index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create message.",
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

/* Seals the contents of the folder: writes the contents tables and
 * frees their buffers
 * No messages can be added afterwards, sub folders and entry values
 * remain possible
 * Fails if the folder has messages that are neither committed nor freed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_seal_contents(
     libpff_write_item_t *folder,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	static char *function                         = "libpff_write_folder_seal_contents";

	if( libpff_write_folder_get_folder_builder(
	     folder,
	     &write_handle,
	     &folder_builder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_seal_folder(
	     write_handle,
	     folder_builder->index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to seal contents of folder.",
		 function );

		return( -1 );
	}
	return( 1 );
}

