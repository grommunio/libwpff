/*
 * File write functions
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
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_file.h"
#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_types.h"
#include "libpff_write_definitions.h"
#include "libpff_write_file.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_item.h"
#include "libpff_write_name_to_id_map.h"
#include "libpff_write_store_builder.h"

/* Opens a file for writing
 * The file IO handle must be open for writing and the file must be empty:
 * a file is created, the library cannot truncate a file that contains data
 * Nothing is written until the first write item is retrieved
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_file_open_write(
     libpff_internal_file_t *internal_file,
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_internal_file_open_write";
	size64_t file_size    = 0;
	int access_flags      = 0;

	if( internal_file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( internal_file->write_handle != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid file - write handle value already set.",
		 function );

		return( -1 );
	}
	if( internal_file->io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid file - missing IO handle.",
		 function );

		return( -1 );
	}
	if( libbfio_handle_get_access_flags(
	     file_io_handle,
	     &access_flags,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve access flags of file IO handle.",
		 function );

		return( -1 );
	}
	if( ( access_flags & LIBBFIO_ACCESS_FLAG_WRITE ) == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file IO handle - not open for writing.",
		 function );

		return( -1 );
	}
	if( libbfio_handle_get_size(
	     file_io_handle,
	     &file_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve size of file IO handle.",
		 function );

		return( -1 );
	}
	if( file_size != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file IO handle - file is not empty.",
		 function );

		return( -1 );
	}
	/* The abort value of the IO handle exists as long as the file,
	 * an abort that was signalled before is not reset
	 */
	if( libpff_write_handle_initialize(
	     &( internal_file->write_handle ),
	     file_io_handle,
	     &( internal_file->io_handle->abort ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create write handle.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Closes a file opened for writing
 * The write items are detached and the write handle is freed in every case
 * Returns 0 if the file was finalized or aborted or -1 on error
 */
int libpff_internal_file_close_write(
     libpff_internal_file_t *internal_file,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_internal_file_close_write";
	int result                          = 0;

	if( internal_file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( internal_file->write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid file - missing write handle.",
		 function );

		return( -1 );
	}
	write_handle = internal_file->write_handle;

	if( libpff_write_item_detach_all(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to detach write items.",
		 function );

		result = -1;
	}
	if( libpff_write_handle_close(
	     write_handle,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_CLOSE_FAILED,
		 "%s: unable to close write handle.",
		 function );

		result = -1;
	}
	internal_file->write_handle = NULL;

	if( libpff_write_handle_free(
	     &write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free write handle.",
		 function );

		result = -1;
	}
	return( result );
}

/* Retrieves the write handle of a file opened for writing
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_file_get_write_handle(
     libpff_file_t *file,
     libpff_write_handle_t **write_handle,
     libcerror_error_t **error )
{
	libpff_internal_file_t *internal_file = NULL;
	static char *function                 = "libpff_internal_file_get_write_handle";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	internal_file = (libpff_internal_file_t *) file;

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
	if( ( internal_file->file_io_handle == NULL )
	 || ( internal_file->write_handle == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - not opened for writing.",
		 function );

		return( -1 );
	}
	*write_handle = internal_file->write_handle;

	return( 1 );
}

/* Sets the (internal) write options, see LIBPFF_WRITE_OPTIONS
 * Which are used to create variants of a file and can only be set
 * before the first write item is retrieved or named property is added
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_file_set_write_options(
     libpff_file_t *file,
     uint32_t write_options,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_internal_file_set_write_options";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( libpff_write_handle_set_options(
	     write_handle,
	     write_options,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set write options.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Sets the encryption type
 * Which can only be set before the first write item is retrieved or
 * named property is added
 * Returns 1 if successful or -1 on error
 */
int libpff_file_set_encryption_type(
     libpff_file_t *file,
     uint8_t encryption_type,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_set_encryption_type";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( libpff_write_handle_set_encryption_type(
	     write_handle,
	     encryption_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set encryption type.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Sets the record key of the message store
 * Which can only be set before the first write item is retrieved or
 * named property is added
 * Returns 1 if successful or -1 on error
 */
int libpff_file_set_record_key(
     libpff_file_t *file,
     const uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_set_record_key";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( libpff_write_handle_set_record_key(
	     write_handle,
	     record_key,
	     record_key_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set record key.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the record key of the message store of a file opened for writing
 * If no record key was set a random one is generated, which can be replaced
 * until the first write item is retrieved or named property is added
 * Returns 1 if successful or -1 on error
 */
int libpff_file_get_record_key(
     libpff_file_t *file,
     uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_get_record_key";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	/* The file is not started to retrieve the record key
	 */
	if( libpff_write_handle_check_abort(
	     write_handle,
	     error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if abort was signalled.",
		 function );

		return( -1 );
	}
	if( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	{
		if( libpff_write_handle_require_writing(
		     write_handle,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid file - unsupported state.",
			 function );

			return( -1 );
		}
	}
	if( libpff_write_handle_get_record_key(
	     write_handle,
	     record_key,
	     record_key_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve record key.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the message store write item
 * Returns 1 if successful or -1 on error
 */
int libpff_file_get_write_message_store(
     libpff_file_t *file,
     libpff_write_item_t **message_store,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_get_write_message_store";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( message_store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid message store.",
		 function );

		return( -1 );
	}
	if( *message_store != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid message store value already set.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_require_writing(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - unsupported state.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_initialize(
	     message_store,
	     (libpff_internal_file_t *) file,
	     LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE,
	     -1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create message store write item.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the write item of a predefined folder, see LIBPFF_WRITE_FOLDER_TYPES
 * Returns 1 if successful or -1 on error
 */
int libpff_file_get_write_folder(
     libpff_file_t *file,
     int folder_type,
     libpff_write_item_t **folder,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_get_write_folder";
	int folder_index                    = 0;

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( *folder != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder value already set.",
		 function );

		return( -1 );
	}
	switch( folder_type )
	{
		case LIBPFF_WRITE_FOLDER_TYPE_ROOT:
			folder_index = LIBPFF_WRITE_FOLDER_INDEX_ROOT;
			break;

		case LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE:
			folder_index = LIBPFF_WRITE_FOLDER_INDEX_IPM_SUBTREE;
			break;

		case LIBPFF_WRITE_FOLDER_TYPE_SEARCH_ROOT:
			folder_index = LIBPFF_WRITE_FOLDER_INDEX_SEARCH_ROOT;
			break;

		case LIBPFF_WRITE_FOLDER_TYPE_DELETED_ITEMS:
			folder_index = LIBPFF_WRITE_FOLDER_INDEX_DELETED_ITEMS;
			break;

		default:
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported folder type: %d.",
			 function,
			 folder_type );

			return( -1 );
	}
	if( libpff_write_handle_require_writing(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - unsupported state.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_initialize(
	     folder,
	     (libpff_internal_file_t *) file,
	     LIBPFF_WRITE_ITEM_TYPE_FOLDER,
	     folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create folder write item.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the write item of a folder for a specific (node) identifier
 * If there is no such folder no write item is retrieved
 * Returns 1 if successful, 0 if no such folder or -1 on error
 */
int libpff_file_get_write_folder_by_identifier(
     libpff_file_t *file,
     uint32_t identifier,
     libpff_write_item_t **folder,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_get_write_folder_by_identifier";
	int folder_index                    = 0;
	int result                          = 0;

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( *folder != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder value already set.",
		 function );

		return( -1 );
	}
	result = libpff_write_handle_check_abort(
	          write_handle,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if abort was signalled.",
		 function );

		return( -1 );
	}
	else if( ( result == 0 )
	      && ( write_handle->state == LIBPFF_WRITE_STATE_CONFIGURING ) )
	{
		/* The file is not started if it will not contain the folder
		 */
		result = libpff_write_handle_get_folder_index_by_identifier(
		          write_handle,
		          identifier,
		          &folder_index,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve folder: 0x%08" PRIx32 ".",
			 function,
			 identifier );

			return( -1 );
		}
		else if( result == 0 )
		{
			return( 0 );
		}
	}
	if( libpff_write_handle_require_writing(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - unsupported state.",
		 function );

		return( -1 );
	}
	result = libpff_write_handle_get_folder_index_by_identifier(
	          write_handle,
	          identifier,
	          &folder_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		return( -1 );
	}
	else if( result != 0 )
	{
		if( libpff_write_item_initialize(
		     folder,
		     (libpff_internal_file_t *) file,
		     LIBPFF_WRITE_ITEM_TYPE_FOLDER,
		     folder_index,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create folder write item.",
			 function );

			return( -1 );
		}
	}
	return( result );
}

/* Adds a named property to the name to id map and retrieves its entry type
 * The name is a number or, if the UTF-16 stream is not NULL, an UTF-16
 * little-endian string without end-of-string character
 * If the named property exists its entry type is retrieved
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_file_add_named_property(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     uint32_t number,
     const uint8_t *utf16_stream,
     size_t utf16_stream_size,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_internal_file_add_named_property";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( guid_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid GUID data.",
		 function );

		return( -1 );
	}
	if( guid_data_size != 16 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid GUID data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( entry_type == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entry type.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_require_writing(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - unsupported state.",
		 function );

		return( -1 );
	}
	if( utf16_stream == NULL )
	{
		if( libpff_write_name_to_id_map_add_by_number(
		     write_handle->name_to_id_map,
		     guid_data,
		     number,
		     entry_type,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add named property: 0x%08" PRIx32 " to name to id map.",
			 function,
			 number );

			return( -1 );
		}
	}
	else
	{
		if( libpff_write_name_to_id_map_add_by_name(
		     write_handle->name_to_id_map,
		     guid_data,
		     utf16_stream,
		     utf16_stream_size,
		     entry_type,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add named property to name to id map.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Adds a named property with a numeric name to the name to id map
 * and retrieves its entry type
 * If the named property exists its entry type is retrieved
 * The GUID is in little-endian byte order
 * Returns 1 if successful or -1 on error
 */
int libpff_file_add_named_property_by_number(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     uint32_t number,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_file_add_named_property_by_number";

	if( libpff_internal_file_add_named_property(
	     file,
	     guid_data,
	     guid_data_size,
	     number,
	     NULL,
	     0,
	     entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add named property: 0x%08" PRIx32 ".",
		 function,
		 number );

		return( -1 );
	}
	return( 1 );
}

/* Adds a named property with an UTF-8 encoded string name, without
 * end-of-string character, to the name to id map and retrieves its entry type
 * If the named property exists its entry type is retrieved
 * Returns 1 if successful or -1 on error
 */
int libpff_file_add_named_property_by_utf8_name(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     const uint8_t *utf8_string,
     size_t utf8_string_length,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	uint8_t *utf16_stream    = NULL;
	static char *function    = "libpff_file_add_named_property_by_utf8_name";
	size_t utf16_stream_size = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( ( utf8_string == NULL )
	 || ( utf8_string_length == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-8 string.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_copy_utf8_to_utf16_stream(
	     utf8_string,
	     utf8_string_length,
	     &utf16_stream,
	     &utf16_stream_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to copy UTF-8 string to UTF-16 stream.",
		 function );

		goto on_error;
	}
	if( libpff_internal_file_add_named_property(
	     file,
	     guid_data,
	     guid_data_size,
	     0,
	     utf16_stream,
	     utf16_stream_size,
	     entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add named property.",
		 function );

		goto on_error;
	}
	memory_free(
	 utf16_stream );

	return( 1 );

on_error:
	if( utf16_stream != NULL )
	{
		memory_free(
		 utf16_stream );
	}
	return( -1 );
}

/* Adds a named property with an UTF-16 encoded string name, without
 * end-of-string character, to the name to id map and retrieves its entry type
 * If the named property exists its entry type is retrieved
 * Returns 1 if successful or -1 on error
 */
int libpff_file_add_named_property_by_utf16_name(
     libpff_file_t *file,
     const uint8_t *guid_data,
     size_t guid_data_size,
     const uint16_t *utf16_string,
     size_t utf16_string_length,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	uint8_t *utf16_stream    = NULL;
	static char *function    = "libpff_file_add_named_property_by_utf16_name";
	size_t utf16_stream_size = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( ( utf16_string == NULL )
	 || ( utf16_string_length == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 string.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_copy_utf16_to_utf16_stream(
	     utf16_string,
	     utf16_string_length,
	     &utf16_stream,
	     &utf16_stream_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to copy UTF-16 string to UTF-16 stream.",
		 function );

		goto on_error;
	}
	if( libpff_internal_file_add_named_property(
	     file,
	     guid_data,
	     guid_data_size,
	     0,
	     utf16_stream,
	     utf16_stream_size,
	     entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add named property.",
		 function );

		goto on_error;
	}
	memory_free(
	 utf16_stream );

	return( 1 );

on_error:
	if( utf16_stream != NULL )
	{
		memory_free(
		 utf16_stream );
	}
	return( -1 );
}

/* Sets the receive folder for a message class, an UTF-8 encoded string
 * without end-of-string character
 * An empty message class sets the default receive folder
 * Setting a message class again replaces the folder
 * Returns 1 if successful or -1 on error
 */
int libpff_file_set_receive_folder(
     libpff_file_t *file,
     const uint8_t *utf8_message_class,
     size_t utf8_message_class_length,
     libpff_write_item_t *folder,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_folder_builder_t *folder_builder     = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	uint8_t *utf16_stream                             = NULL;
	static char *function                             = "libpff_file_set_receive_folder";
	size_t utf16_stream_size                          = 0;

	if( libpff_internal_file_get_write_handle(
	     file,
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

	if( ( internal_write_item->internal_file != (libpff_internal_file_t *) file )
	 || ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_FOLDER ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid folder - not a folder of the file.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_require_writing(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - unsupported state.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_get_folder_by_index(
	     write_handle,
	     internal_write_item->folder_index,
	     &folder_builder,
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
	if( libpff_write_item_copy_utf8_to_utf16_stream(
	     utf8_message_class,
	     utf8_message_class_length,
	     &utf16_stream,
	     &utf16_stream_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_CONVERSION,
		 LIBCERROR_CONVERSION_ERROR_GENERIC,
		 "%s: unable to copy UTF-8 message class to UTF-16 stream.",
		 function );

		goto on_error;
	}
	if( libpff_write_store_builder_set_receive_folder(
	     write_handle->store,
	     utf16_stream,
	     utf16_stream_size,
	     folder_builder->identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set receive folder.",
		 function );

		goto on_error;
	}
	if( utf16_stream != NULL )
	{
		memory_free(
		 utf16_stream );
	}
	return( 1 );

on_error:
	if( utf16_stream != NULL )
	{
		memory_free(
		 utf16_stream );
	}
	return( -1 );
}

/* Retrieves an estimate of the size the file has when it is finalized now
 * The estimate is not smaller than the number of bytes written so far and
 * not smaller than the size of the file after it was finalized, it includes
 * the folders, the receive folders and the named properties that are
 * written when the file is finalized
 * After the file was finalized its size is retrieved
 * Returns 1 if successful or -1 on error
 */
int libpff_file_get_write_size(
     libpff_file_t *file,
     size64_t *size,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_get_write_size";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid size.",
		 function );

		return( -1 );
	}
	/* The file is not started to retrieve the value
	 */
	if( libpff_write_handle_check_abort(
	     write_handle,
	     error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if abort was signalled.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	 && ( write_handle->state != LIBPFF_WRITE_STATE_FINALIZED ) )
	{
		if( libpff_write_handle_require_writing(
		     write_handle,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid file - unsupported state.",
			 function );

			return( -1 );
		}
	}
	if( libpff_write_handle_get_estimated_final_size(
	     write_handle,
	     size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve estimated final size.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the memory in use by the write support
 * Returns 1 if successful or -1 on error
 */
int libpff_file_get_write_memory_usage(
     libpff_file_t *file,
     size64_t *index_memory_usage,
     size64_t *table_memory_usage,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_get_write_memory_usage";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( index_memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index memory usage.",
		 function );

		return( -1 );
	}
	if( table_memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table memory usage.",
		 function );

		return( -1 );
	}
	/* The file is not started to retrieve the value
	 */
	if( libpff_write_handle_check_abort(
	     write_handle,
	     error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if abort was signalled.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	 && ( write_handle->state != LIBPFF_WRITE_STATE_FINALIZED ) )
	{
		if( libpff_write_handle_require_writing(
		     write_handle,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid file - unsupported state.",
			 function );

			return( -1 );
		}
	}
	if( libpff_write_handle_get_memory_usage(
	     write_handle,
	     index_memory_usage,
	     table_memory_usage,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve memory usage.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Finalizes a file opened for writing
 * Fails if messages, attachments or recipients are neither committed nor freed
 * Afterwards the write items can only be freed
 * Returns 1 if successful or -1 on error
 */
int libpff_file_write_finalize(
     libpff_file_t *file,
     libcerror_error_t **error )
{
	libpff_write_handle_t *write_handle = NULL;
	static char *function               = "libpff_file_write_finalize";

	if( libpff_internal_file_get_write_handle(
	     file,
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
	if( libpff_write_handle_finalize(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finalize file.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_detach_all(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to detach write items.",
		 function );

		return( -1 );
	}
	return( 1 );
}

