/*
 * Write item functions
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
#include "libpff_file.h"
#include "libpff_libcerror.h"
#include "libpff_libuna.h"
#include "libpff_mapi.h"
#include "libpff_types.h"
#include "libpff_write_attachment_builder.h"
#include "libpff_write_definitions.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_item.h"
#include "libpff_write_message_builder.h"
#include "libpff_write_property_set.h"
#include "libpff_write_store_builder.h"
#include "libpff_write_value.h"

/* Creates a write item
 * Make sure the value write_item is referencing, is set to NULL
 * The write item is added to the write items of the file
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_initialize(
     libpff_write_item_t **write_item,
     libpff_internal_file_t *internal_file,
     uint8_t type,
     int folder_index,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	static char *function                             = "libpff_write_item_initialize";

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( *write_item != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write item value already set.",
		 function );

		return( -1 );
	}
	if( internal_file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid internal file.",
		 function );

		return( -1 );
	}
	if( internal_file->write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid internal file - missing write handle.",
		 function );

		return( -1 );
	}
	internal_write_item = memory_allocate_structure(
	                       libpff_internal_write_item_t );

	if( internal_write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create write item.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     internal_write_item,
	     0,
	     sizeof( libpff_internal_write_item_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear write item.",
		 function );

		goto on_error;
	}
	internal_write_item->internal_file = internal_file;
	internal_write_item->type          = type;
	internal_write_item->folder_index  = folder_index;
	internal_write_item->next_item     = internal_file->write_handle->first_item;

	if( internal_file->write_handle->first_item != NULL )
	{
		internal_file->write_handle->first_item->previous_item = internal_write_item;
	}
	internal_file->write_handle->first_item = internal_write_item;

	*write_item = (libpff_write_item_t *) internal_write_item;

	return( 1 );

on_error:
	if( internal_write_item != NULL )
	{
		memory_free(
		 internal_write_item );
	}
	return( -1 );
}

/* Detaches a write item: removes it from the write items of the file
 * The write items of which the write item is the parent are detached as well
 * Afterwards the write item can only be freed
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_write_item_detach(
     libpff_internal_write_item_t *internal_write_item,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *sub_item = NULL;
	libpff_write_handle_t *write_handle    = NULL;
	static char *function                  = "libpff_internal_write_item_detach";

	if( internal_write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( internal_write_item->internal_file == NULL )
	{
		return( 1 );
	}
	write_handle = internal_write_item->internal_file->write_handle;

	if( ( write_handle != NULL )
	 && ( internal_write_item->number_of_sub_items > 0 ) )
	{
		sub_item = write_handle->first_item;

		while( sub_item != NULL )
		{
			if( sub_item->parent_item != internal_write_item )
			{
				sub_item = sub_item->next_item;

				continue;
			}
			if( libpff_internal_write_item_detach(
			     sub_item,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to detach sub write item.",
				 function );

				return( -1 );
			}
			/* Detaching a write item changes the write items of the file
			 */
			sub_item = write_handle->first_item;
		}
	}
	if( internal_write_item->previous_item != NULL )
	{
		internal_write_item->previous_item->next_item = internal_write_item->next_item;
	}
	else if( ( write_handle != NULL )
	      && ( write_handle->first_item == internal_write_item ) )
	{
		write_handle->first_item = internal_write_item->next_item;
	}
	if( internal_write_item->next_item != NULL )
	{
		internal_write_item->next_item->previous_item = internal_write_item->previous_item;
	}
	if( ( internal_write_item->parent_item != NULL )
	 && ( internal_write_item->parent_item->number_of_sub_items > 0 ) )
	{
		internal_write_item->parent_item->number_of_sub_items--;
	}
	internal_write_item->internal_file = NULL;
	internal_write_item->parent_item   = NULL;
	internal_write_item->previous_item = NULL;
	internal_write_item->next_item     = NULL;

	return( 1 );
}

/* Discards what a write item of a message, of an attachment or of
 * a recipient owns
 * A message, an attachment or a recipient that was not committed is discarded:
 * nothing of it remains in the file
 * The write items of which the write item is the parent, those of
 * the recipients and attachments of a message and that of the embedded message
 * of an attachment, are discarded as well and detached
 * A write item that was detached only frees its resources, since
 * the file it was part of was finalized or closed or its parent was discarded
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_write_item_discard(
     libpff_internal_write_item_t *internal_write_item,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *sub_item = NULL;
	libpff_write_handle_t *write_handle    = NULL;
	static char *function                  = "libpff_internal_write_item_discard";
	int result                             = 1;

	if( internal_write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( internal_write_item->internal_file != NULL )
	{
		write_handle = internal_write_item->internal_file->write_handle;
	}
	/* The sub items are discarded first, since what they own refers to
	 * what the write item owns
	 */
	if( ( write_handle != NULL )
	 && ( internal_write_item->number_of_sub_items > 0 ) )
	{
		sub_item = write_handle->first_item;

		while( sub_item != NULL )
		{
			if( sub_item->parent_item != internal_write_item )
			{
				sub_item = sub_item->next_item;

				continue;
			}
			if( libpff_internal_write_item_discard(
			     sub_item,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to discard sub write item.",
				 function );

				result = -1;
			}
			if( libpff_internal_write_item_detach(
			     sub_item,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to detach sub write item.",
				 function );

				result = -1;

				break;
			}
			/* Detaching a write item changes the write items of the file
			 */
			sub_item = write_handle->first_item;
		}
	}
	if( internal_write_item->recipient != NULL )
	{
		if( ( write_handle != NULL )
		 && ( internal_write_item->parent_item != NULL )
		 && ( internal_write_item->parent_item->message != NULL ) )
		{
			if( libpff_write_message_builder_discard_recipient(
			     internal_write_item->parent_item->message,
			     &( internal_write_item->recipient ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to discard recipient.",
				 function );

				result = -1;
			}
		}
		if( internal_write_item->recipient != NULL )
		{
			if( libpff_write_property_set_free(
			     &( internal_write_item->recipient ),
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

				result = -1;
			}
		}
	}
	if( internal_write_item->message != NULL )
	{
		/* An embedded message refers to its attachment, which only
		 * exists as long as the write item has its parent
		 */
		if( libpff_write_message_builder_free(
		     &( internal_write_item->message ),
		     (uint8_t) ( ( write_handle != NULL )
		              && ( ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
		               ||  ( ( internal_write_item->parent_item != NULL )
		                &&   ( internal_write_item->parent_item->attachment != NULL ) ) ) ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free message.",
			 function );

			result = -1;
		}
	}
	if( internal_write_item->attachment != NULL )
	{
		/* An attachment refers to its message, which only exists
		 * as long as the write item has its parent
		 */
		if( libpff_write_attachment_builder_free(
		     &( internal_write_item->attachment ),
		     (uint8_t) ( ( write_handle != NULL )
		              && ( internal_write_item->parent_item != NULL )
		              && ( internal_write_item->parent_item->message != NULL ) ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free attachment.",
			 function );

			result = -1;
		}
	}
	return( result );
}

/* Detaches all write items of a file
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_detach_all(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_internal_write_item_t *next_item           = NULL;
	static char *function                             = "libpff_write_item_detach_all";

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
	internal_write_item = write_handle->first_item;

	while( internal_write_item != NULL )
	{
		next_item = internal_write_item->next_item;

		internal_write_item->internal_file = NULL;
		internal_write_item->parent_item   = NULL;
		internal_write_item->previous_item = NULL;
		internal_write_item->next_item     = NULL;

		internal_write_item = next_item;
	}
	write_handle->first_item = NULL;

	return( 1 );
}

/* Retrieves the write handle of a write item
 * Fails if the write item was detached or if the state of the file is not writing
 * Returns 1 if successful or -1 on error
 */
int libpff_internal_write_item_get_write_handle(
     libpff_internal_write_item_t *internal_write_item,
     libpff_write_handle_t **write_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_internal_write_item_get_write_handle";

	if( internal_write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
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
	if( ( internal_write_item->internal_file == NULL )
	 || ( internal_write_item->internal_file->write_handle == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - no longer part of a file.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_require_writing(
	     internal_write_item->internal_file->write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid write item - unsupported state of file.",
		 function );

		return( -1 );
	}
	*write_handle = internal_write_item->internal_file->write_handle;

	return( 1 );
}

/* Determines if a value of an entry type is stored
 * Not stored are the values a message store provider computes or
 * maintains: 0x0e09, 0x0ff8, 0x0ffa, 0x0ffb, 0x3414, 0x0ffe and 0x0fff,
 * except for a recipient, the replication values that are part of table
 * rows only: 0x0e30, 0x0e33, 0x0e34, 0x0e38, 0x0e3c and 0x0e3d and the values
 * that are private to the message store provider: 0x6600 up to 0x67ff,
 * except for 0x67ff of the message store, also see [MS-PST] 2.4.3.1 and 2.5.2
 * Of these the library maintains the body prefix (0x6619) of a message
 * Returns 1 if the value is stored or 0 if not
 */
int libpff_write_item_entry_type_is_stored(
     uint8_t item_type,
     uint32_t entry_type )
{
	if( ( entry_type >= 0x6600 )
	 && ( entry_type <= 0x67ff ) )
	{
		if( ( entry_type == 0x67ff )
		 && ( item_type == LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE ) )
		{
			return( 1 );
		}
		return( 0 );
	}
	switch( entry_type )
	{
		case 0x0e09:
		case 0x0e30:
		case 0x0e33:
		case 0x0e34:
		case 0x0e38:
		case 0x0e3c:
		case 0x0e3d:
		case 0x0ff8:
		case 0x0ffa:
		case 0x0ffb:
		case 0x3414:
			return( 0 );

		case 0x0ffe:
		case 0x0fff:
			if( item_type != LIBPFF_WRITE_ITEM_TYPE_RECIPIENT )
			{
				return( 0 );
			}
			break;

		default:
			break;
	}
	return( 1 );
}

/* Copies an UTF-8 string, without end-of-string character,
 * to a newly allocated UTF-16 little-endian stream without byte order mark
 * The UTF-16 stream is NULL if the UTF-8 string is empty
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_copy_utf8_to_utf16_stream(
     const uint8_t *utf8_string,
     size_t utf8_string_length,
     uint8_t **utf16_stream,
     size_t *utf16_stream_size,
     libcerror_error_t **error )
{
	uint8_t *safe_utf16_stream                   = NULL;
	static char *function                        = "libpff_write_item_copy_utf8_to_utf16_stream";
	libuna_unicode_character_t unicode_character = 0;
	size_t utf16_stream_index                    = 0;
	size_t utf8_string_index                     = 0;

	if( ( utf8_string == NULL )
	 && ( utf8_string_length != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-8 string.",
		 function );

		return( -1 );
	}
	if( utf8_string_length > (size_t) ( MEMORY_MAXIMUM_ALLOCATION_SIZE / 2 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid UTF-8 string length value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( utf16_stream == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 stream.",
		 function );

		return( -1 );
	}
	if( *utf16_stream != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid UTF-16 stream value already set.",
		 function );

		return( -1 );
	}
	if( utf16_stream_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 stream size.",
		 function );

		return( -1 );
	}
	*utf16_stream_size = 0;

	if( utf8_string_length == 0 )
	{
		return( 1 );
	}
	/* An UTF-8 byte sequence of 1 to 3 bytes is stored as 2 and
	 * one of 4 bytes as 4 bytes
	 */
	safe_utf16_stream = (uint8_t *) memory_allocate(
	                                 sizeof( uint8_t ) * utf8_string_length * 2 );

	if( safe_utf16_stream == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create UTF-16 stream.",
		 function );

		goto on_error;
	}
	while( utf8_string_index < utf8_string_length )
	{
		if( libuna_unicode_character_copy_from_utf8(
		     &unicode_character,
		     utf8_string,
		     utf8_string_length,
		     &utf8_string_index,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_INPUT_FAILED,
			 "%s: unable to copy Unicode character from UTF-8 string.",
			 function );

			goto on_error;
		}
		if( libuna_unicode_character_copy_to_utf16_stream(
		     unicode_character,
		     safe_utf16_stream,
		     utf8_string_length * 2,
		     &utf16_stream_index,
		     LIBUNA_ENDIAN_LITTLE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_OUTPUT_FAILED,
			 "%s: unable to copy Unicode character to UTF-16 stream.",
			 function );

			goto on_error;
		}
	}
	*utf16_stream      = safe_utf16_stream;
	*utf16_stream_size = utf16_stream_index;

	return( 1 );

on_error:
	if( safe_utf16_stream != NULL )
	{
		memory_free(
		 safe_utf16_stream );
	}
	return( -1 );
}

/* Copies an extended ASCII string of a specific codepage, without
 * end-of-string character, to an UTF-16 little-endian stream without
 * byte order mark
 * The UTF-16 stream must be at least 4 times the size of the byte stream
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_copy_byte_stream_to_utf16_stream(
     const uint8_t *byte_stream,
     size_t byte_stream_size,
     int codepage,
     uint8_t *utf16_stream,
     size_t utf16_stream_size,
     size_t *utf16_stream_index,
     libcerror_error_t **error )
{
	static char *function                        = "libpff_write_item_copy_byte_stream_to_utf16_stream";
	libuna_unicode_character_t unicode_character = 0;
	size_t byte_stream_index                     = 0;

	if( ( byte_stream == NULL )
	 && ( byte_stream_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid byte stream.",
		 function );

		return( -1 );
	}
	if( byte_stream_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid byte stream size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( utf16_stream_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 stream index.",
		 function );

		return( -1 );
	}
	while( byte_stream_index < byte_stream_size )
	{
		if( libuna_unicode_character_copy_from_byte_stream(
		     &unicode_character,
		     byte_stream,
		     byte_stream_size,
		     &byte_stream_index,
		     codepage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_INPUT_FAILED,
			 "%s: unable to copy Unicode character from byte stream.",
			 function );

			return( -1 );
		}
		if( libuna_unicode_character_copy_to_utf16_stream(
		     unicode_character,
		     utf16_stream,
		     utf16_stream_size,
		     utf16_stream_index,
		     LIBUNA_ENDIAN_LITTLE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_OUTPUT_FAILED,
			 "%s: unable to copy Unicode character to UTF-16 stream.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Copies the data of a value of the value type extended ASCII string (0x001e)
 * or multi value extended ASCII string (0x101e) to newly allocated data of
 * the value type Unicode string (0x001f) or multi value Unicode string (0x101f)
 * A Unicode file stores no extended ASCII strings, also see [MS-PST] 2.5
 * The UTF-16 value data is NULL if the value data is empty
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_copy_string_value_data_to_utf16(
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     int codepage,
     uint8_t **utf16_value_data,
     size_t *utf16_value_data_size,
     libcerror_error_t **error )
{
	uint8_t *safe_value_data  = NULL;
	static char *function     = "libpff_write_item_copy_string_value_data_to_utf16";
	size_t safe_value_size    = 0;
	size_t value_data_offset  = 0;
	uint32_t element_offset   = 0;
	uint32_t next_offset      = 0;
	uint32_t number_of_values = 0;
	uint32_t value_index      = 0;

	if( ( value_type != LIBPFF_VALUE_TYPE_STRING_ASCII )
	 && ( value_type != LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII ) )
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
	if( ( value_data == NULL )
	 && ( value_data_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data.",
		 function );

		return( -1 );
	}
	if( value_data_size > (size_t) ( MEMORY_MAXIMUM_ALLOCATION_SIZE / 4 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid value data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( utf16_value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 value data.",
		 function );

		return( -1 );
	}
	if( *utf16_value_data != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid UTF-16 value data value already set.",
		 function );

		return( -1 );
	}
	if( utf16_value_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 value data size.",
		 function );

		return( -1 );
	}
	*utf16_value_data_size = 0;

	if( value_data_size == 0 )
	{
		return( 1 );
	}
	/* A character of a byte stream is stored as 2 or 4 bytes
	 */
	safe_value_data = (uint8_t *) memory_allocate(
	                               sizeof( uint8_t ) * value_data_size * 4 );

	if( safe_value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create UTF-16 value data.",
		 function );

		goto on_error;
	}
	if( value_type == LIBPFF_VALUE_TYPE_STRING_ASCII )
	{
		if( libpff_write_item_copy_byte_stream_to_utf16_stream(
		     value_data,
		     value_data_size,
		     codepage,
		     safe_value_data,
		     value_data_size * 4,
		     &safe_value_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_GENERIC,
			 "%s: unable to copy string to UTF-16 stream.",
			 function );

			goto on_error;
		}
	}
	else
	{
		/* A multi value consists of the number of values, the offsets of
		 * the values and the values, also see [MS-PST] 2.3.3.4.2
		 */
		if( value_data_size < 4 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
			 "%s: invalid value data size value too small.",
			 function );

			goto on_error;
		}
		byte_stream_copy_to_uint32_little_endian(
		 value_data,
		 number_of_values );

		if( number_of_values > (uint32_t) ( ( value_data_size - 4 ) / 4 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid number of values value out of bounds.",
			 function );

			goto on_error;
		}
		byte_stream_copy_from_uint32_little_endian(
		 safe_value_data,
		 number_of_values );

		safe_value_size = 4 + ( (size_t) number_of_values * 4 );

		for( value_index = 0;
		     value_index < number_of_values;
		     value_index++ )
		{
			value_data_offset = 4 + ( (size_t) value_index * 4 );

			byte_stream_copy_to_uint32_little_endian(
			 &( value_data[ value_data_offset ] ),
			 element_offset );

			if( ( value_index + 1 ) < number_of_values )
			{
				byte_stream_copy_to_uint32_little_endian(
				 &( value_data[ value_data_offset + 4 ] ),
				 next_offset );
			}
			else
			{
				next_offset = (uint32_t) value_data_size;
			}
			if( ( (size_t) element_offset < ( 4 + ( (size_t) number_of_values * 4 ) ) )
			 || ( next_offset < element_offset )
			 || ( (size_t) next_offset > value_data_size ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid offset of value: %" PRIu32 " value out of bounds.",
				 function,
				 value_index );

				goto on_error;
			}
			byte_stream_copy_from_uint32_little_endian(
			 &( safe_value_data[ value_data_offset ] ),
			 (uint32_t) safe_value_size );

			if( libpff_write_item_copy_byte_stream_to_utf16_stream(
			     &( value_data[ element_offset ] ),
			     (size_t) ( next_offset - element_offset ),
			     codepage,
			     safe_value_data,
			     value_data_size * 4,
			     &safe_value_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_CONVERSION,
				 LIBCERROR_CONVERSION_ERROR_GENERIC,
				 "%s: unable to copy string: %" PRIu32 " to UTF-16 stream.",
				 function,
				 value_index );

				goto on_error;
			}
		}
	}
	*utf16_value_data      = safe_value_data;
	*utf16_value_data_size = safe_value_size;

	return( 1 );

on_error:
	if( safe_value_data != NULL )
	{
		memory_free(
		 safe_value_data );
	}
	return( -1 );
}

/* Copies an UTF-16 string in host byte order, without end-of-string character,
 * to a newly allocated UTF-16 little-endian stream without byte order mark
 * The UTF-16 stream is NULL if the UTF-16 string is empty
 * Fails if the UTF-16 string is not valid: if it contains a surrogate
 * that is not part of a surrogate pair, as libpff_write_item_copy_utf8_to_utf16_stream
 * does for an UTF-8 string that is not valid
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_copy_utf16_to_utf16_stream(
     const uint16_t *utf16_string,
     size_t utf16_string_length,
     uint8_t **utf16_stream,
     size_t *utf16_stream_size,
     libcerror_error_t **error )
{
	uint8_t *safe_utf16_stream = NULL;
	static char *function      = "libpff_write_item_copy_utf16_to_utf16_stream";
	size_t utf16_string_index  = 0;
	uint8_t is_valid           = 1;

	if( ( utf16_string == NULL )
	 && ( utf16_string_length != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 string.",
		 function );

		return( -1 );
	}
	if( utf16_string_length > (size_t) ( MEMORY_MAXIMUM_ALLOCATION_SIZE / 2 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid UTF-16 string length value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( utf16_stream == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 stream.",
		 function );

		return( -1 );
	}
	if( *utf16_stream != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid UTF-16 stream value already set.",
		 function );

		return( -1 );
	}
	if( utf16_stream_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 stream size.",
		 function );

		return( -1 );
	}
	*utf16_stream_size = 0;

	if( utf16_string_length == 0 )
	{
		return( 1 );
	}
	safe_utf16_stream = (uint8_t *) memory_allocate(
	                                 sizeof( uint8_t ) * utf16_string_length * 2 );

	if( safe_utf16_stream == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create UTF-16 stream.",
		 function );

		return( -1 );
	}
	for( utf16_string_index = 0;
	     utf16_string_index < utf16_string_length;
	     utf16_string_index++ )
	{
		/* A high surrogate is followed by a low surrogate,
		 * a low surrogate is preceded by a high surrogate
		 */
		if( ( utf16_string[ utf16_string_index ] & 0xfc00 ) == 0xd800 )
		{
			if( ( ( utf16_string_index + 1 ) >= utf16_string_length )
			 || ( ( utf16_string[ utf16_string_index + 1 ] & 0xfc00 ) != 0xdc00 ) )
			{
				is_valid = 0;
			}
		}
		else if( ( utf16_string[ utf16_string_index ] & 0xfc00 ) == 0xdc00 )
		{
			if( ( utf16_string_index == 0 )
			 || ( ( utf16_string[ utf16_string_index - 1 ] & 0xfc00 ) != 0xd800 ) )
			{
				is_valid = 0;
			}
		}
		if( is_valid == 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_INPUT_FAILED,
			 "%s: invalid UTF-16 string - surrogate at index: %" PRIzd " is not part of a surrogate pair.",
			 function,
			 utf16_string_index );

			memory_free(
			 safe_utf16_stream );

			return( -1 );
		}
		safe_utf16_stream[ utf16_string_index * 2 ]         = (uint8_t) ( utf16_string[ utf16_string_index ] & 0xff );
		safe_utf16_stream[ ( utf16_string_index * 2 ) + 1 ] = (uint8_t) ( ( utf16_string[ utf16_string_index ] >> 8 ) & 0xff );
	}
	*utf16_stream      = safe_utf16_stream;
	*utf16_stream_size = utf16_string_length * 2;

	return( 1 );
}

/* Frees a write item
 * A message, an attachment or a recipient that was not committed is discarded,
 * nothing of it remains in the file
 * Freeing the write item of the message store or of a folder changes nothing
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_free(
     libpff_write_item_t **write_item,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	static char *function                             = "libpff_write_item_free";
	int result                                        = 1;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( *write_item != NULL )
	{
		internal_write_item = (libpff_internal_write_item_t *) *write_item;
		*write_item         = NULL;

		if( libpff_internal_write_item_discard(
		     internal_write_item,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to discard write item.",
			 function );

			result = -1;
		}
		if( libpff_internal_write_item_detach(
		     internal_write_item,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to detach write item.",
			 function );

			result = -1;
		}
		memory_free(
		 internal_write_item );
	}
	return( result );
}

/* Retrieves the type
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_get_type(
     libpff_write_item_t *write_item,
     uint8_t *item_type,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	static char *function                             = "libpff_write_item_get_type";

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

	if( internal_write_item->internal_file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - no longer part of a file.",
		 function );

		return( -1 );
	}
	if( item_type == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid item type.",
		 function );

		return( -1 );
	}
	*item_type = internal_write_item->type;

	return( 1 );
}

/* Retrieves the (node) identifier
 * Returns 1 if successful, 0 if not available or -1 on error
 */
int libpff_write_item_get_identifier(
     libpff_write_item_t *write_item,
     uint32_t *identifier,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_folder_builder_t *folder             = NULL;
	static char *function                             = "libpff_write_item_get_identifier";

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

	if( ( internal_write_item->internal_file == NULL )
	 || ( internal_write_item->internal_file->write_handle == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - no longer part of a file.",
		 function );

		return( -1 );
	}
	if( identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid identifier.",
		 function );

		return( -1 );
	}
	switch( internal_write_item->type )
	{
		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE:
			*identifier = LIBPFF_WRITE_STORE_IDENTIFIER_MESSAGE_STORE;
			break;

		case LIBPFF_WRITE_ITEM_TYPE_FOLDER:
			if( libpff_write_handle_get_folder_by_index(
			     internal_write_item->internal_file->write_handle,
			     internal_write_item->folder_index,
			     &folder,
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
			*identifier = folder->identifier;
			break;

		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE:
		case LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE:
		case LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE:
			if( ( internal_write_item->message == NULL )
			 || ( internal_write_item->message->state != LIBPFF_WRITE_MESSAGE_STATE_COMMITTED ) )
			{
				return( 0 );
			}
			*identifier = internal_write_item->message->identifier;
			break;

		case LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT:
			if( ( internal_write_item->attachment == NULL )
			 || ( internal_write_item->attachment->state != LIBPFF_WRITE_ATTACHMENT_STATE_COMMITTED ) )
			{
				return( 0 );
			}
			*identifier = internal_write_item->attachment->identifier;
			break;

		case LIBPFF_WRITE_ITEM_TYPE_RECIPIENT:
			if( internal_write_item->is_committed == 0 )
			{
				return( 0 );
			}
			*identifier = internal_write_item->identifier;
			break;

		default:
			return( 0 );
	}
	return( 1 );
}

/* Retrieves the entry identifier
 * Returns 1 if successful, 0 if not available or -1 on error
 */
int libpff_write_item_get_entry_identifier(
     libpff_write_item_t *write_item,
     uint8_t *entry_identifier,
     size_t entry_identifier_size,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_folder_builder_t *folder             = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_item_get_entry_identifier";
	uint32_t identifier                               = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

	if( ( internal_write_item->internal_file == NULL )
	 || ( internal_write_item->internal_file->write_handle == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - no longer part of a file.",
		 function );

		return( -1 );
	}
	write_handle = internal_write_item->internal_file->write_handle;

	if( entry_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entry identifier.",
		 function );

		return( -1 );
	}
	if( entry_identifier_size < LIBPFF_ENTRY_IDENTIFIER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid entry identifier size value too small.",
		 function );

		return( -1 );
	}
	if( entry_identifier_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid entry identifier size value exceeds maximum.",
		 function );

		return( -1 );
	}
	switch( internal_write_item->type )
	{
		case LIBPFF_WRITE_ITEM_TYPE_FOLDER:
			if( libpff_write_handle_get_folder_by_index(
			     write_handle,
			     internal_write_item->folder_index,
			     &folder,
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
			identifier = folder->identifier;
			break;

		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE:
		case LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE:
			if( ( internal_write_item->message == NULL )
			 || ( internal_write_item->message->state != LIBPFF_WRITE_MESSAGE_STATE_COMMITTED ) )
			{
				return( 0 );
			}
			identifier = internal_write_item->message->identifier;
			break;

		default:
			return( 0 );
	}
	if( libpff_write_store_builder_copy_entry_identifier(
	     write_handle->record_key,
	     identifier,
	     entry_identifier,
	     entry_identifier_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
		 "%s: unable to copy entry identifier.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Sets an entry (property) value
 * The value data is in the on-disk format
 * A value of the value type extended ASCII string (0x001e) or multi value
 * extended ASCII string (0x101e) is stored as an Unicode string (0x001f,
 * 0x101f): a Unicode file stores no extended ASCII strings, the string
 * is converted with the ASCII codepage of the file
 * Returns 1 if successful, 0 if the entry is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_item_set_entry_value(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	uint8_t *utf16_value_data                         = NULL;
	static char *function                             = "libpff_write_item_set_entry_value";
	size_t utf16_value_data_size                      = 0;
	int number_of_named_properties                    = 0;
	int result                                        = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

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
	if( libpff_write_value_validate_entry_type(
	     entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported entry type: 0x%08" PRIx32 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	if( value_type > 0xffffUL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%08" PRIx32 ".",
		 function,
		 value_type );

		return( -1 );
	}
	if( entry_type >= 0x8000UL )
	{
		/* The entry type of a named property must have been
		 * retrieved from the name to id map of the file
		 */
		if( libpff_write_name_to_id_map_get_number_of_entries(
		     write_handle->name_to_id_map,
		     &number_of_named_properties,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve number of entries of name to id map.",
			 function );

			return( -1 );
		}
		if( ( entry_type - 0x8000UL ) >= (uint32_t) number_of_named_properties )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid entry type: 0x%04" PRIx32 " value out of bounds - not part of the name to id map.",
			 function,
			 entry_type );

			return( -1 );
		}
	}
	if( libpff_write_item_entry_type_is_stored(
	     internal_write_item->type,
	     entry_type ) == 0 )
	{
		return( 0 );
	}
	if( ( value_type == LIBPFF_VALUE_TYPE_STRING_ASCII )
	 || ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII ) )
	{
		if( ( internal_write_item->internal_file == NULL )
		 || ( internal_write_item->internal_file->io_handle == NULL ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid write item - missing IO handle of file.",
			 function );

			return( -1 );
		}
		if( libpff_write_item_copy_string_value_data_to_utf16(
		     (uint16_t) value_type,
		     value_data,
		     value_data_size,
		     internal_write_item->internal_file->io_handle->ascii_codepage,
		     &utf16_value_data,
		     &utf16_value_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_CONVERSION,
			 LIBCERROR_CONVERSION_ERROR_GENERIC,
			 "%s: unable to copy value data of entry: 0x%04" PRIx32 " 0x%04" PRIx32 " to UTF-16.",
			 function,
			 entry_type,
			 value_type );

			return( -1 );
		}
		/* The value type of the Unicode string follows that of the extended ASCII string
		 */
		result = libpff_write_item_set_entry_value(
		          write_item,
		          entry_type,
		          value_type + 1,
		          utf16_value_data,
		          utf16_value_data_size,
		          error );

		if( utf16_value_data != NULL )
		{
			memory_free(
			 utf16_value_data );
		}
		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set entry value: 0x%04" PRIx32 " as Unicode string.",
			 function,
			 entry_type );
		}
		return( result );
	}
	switch( internal_write_item->type )
	{
		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE:
			result = libpff_write_handle_set_store_value(
			          write_handle,
			          (uint16_t) entry_type,
			          (uint16_t) value_type,
			          value_data,
			          value_data_size,
			          error );
			break;

		case LIBPFF_WRITE_ITEM_TYPE_FOLDER:
			result = libpff_write_handle_set_folder_value(
			          write_handle,
			          internal_write_item->folder_index,
			          (uint16_t) entry_type,
			          (uint16_t) value_type,
			          value_data,
			          value_data_size,
			          error );
			break;

		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE:
		case LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE:
		case LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE:
			if( internal_write_item->message == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid write item - missing message.",
				 function );

				return( -1 );
			}
			result = libpff_write_message_builder_set_value(
			          internal_write_item->message,
			          (uint16_t) entry_type,
			          (uint16_t) value_type,
			          value_data,
			          value_data_size,
			          error );
			break;

		case LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT:
			if( internal_write_item->attachment == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid write item - missing attachment.",
				 function );

				return( -1 );
			}
			result = libpff_write_attachment_builder_set_value(
			          internal_write_item->attachment,
			          (uint16_t) entry_type,
			          (uint16_t) value_type,
			          value_data,
			          value_data_size,
			          error );
			break;

		case LIBPFF_WRITE_ITEM_TYPE_RECIPIENT:
			if( internal_write_item->recipient == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid write item - recipient was committed.",
				 function );

				return( -1 );
			}
			result = libpff_write_message_builder_recipient_set_value(
			          internal_write_item->recipient,
			          (uint16_t) entry_type,
			          (uint16_t) value_type,
			          value_data,
			          value_data_size,
			          error );
			break;

		default:
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported write item type: %" PRIu8 ".",
			 function,
			 internal_write_item->type );

			return( -1 );
	}
	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set entry value: 0x%04" PRIx32 " 0x%04" PRIx32 ".",
		 function,
		 entry_type,
		 value_type );

		return( -1 );
	}
	return( result );
}

/* Sets an entry value of type Unicode string from an UTF-8 encoded string
 * without end-of-string character
 * Returns 1 if successful, 0 if the entry is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_item_set_entry_value_utf8_string(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     const uint8_t *utf8_string,
     size_t utf8_string_length,
     libcerror_error_t **error )
{
	uint8_t *value_data    = NULL;
	static char *function  = "libpff_write_item_set_entry_value_utf8_string";
	size_t value_data_size = 0;
	int result             = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_copy_utf8_to_utf16_stream(
	     utf8_string,
	     utf8_string_length,
	     &value_data,
	     &value_data_size,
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
	result = libpff_write_item_set_entry_value(
	          write_item,
	          entry_type,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          value_data,
	          value_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set entry value: 0x%04" PRIx32 ".",
		 function,
		 entry_type );

		goto on_error;
	}
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( result );

on_error:
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( -1 );
}

/* Sets an entry value of type Unicode string from an UTF-16 encoded string
 * in host byte order without end-of-string character
 * Returns 1 if successful, 0 if the entry is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_item_set_entry_value_utf16_string(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     const uint16_t *utf16_string,
     size_t utf16_string_length,
     libcerror_error_t **error )
{
	uint8_t *value_data    = NULL;
	static char *function  = "libpff_write_item_set_entry_value_utf16_string";
	size_t value_data_size = 0;
	int result             = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_copy_utf16_to_utf16_stream(
	     utf16_string,
	     utf16_string_length,
	     &value_data,
	     &value_data_size,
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
	result = libpff_write_item_set_entry_value(
	          write_item,
	          entry_type,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          value_data,
	          value_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set entry value: 0x%04" PRIx32 ".",
		 function,
		 entry_type );

		goto on_error;
	}
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( result );

on_error:
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( -1 );
}

/* Sets a multi value entry from its elements
 * The elements are in the on-disk format
 * Returns 1 if successful, 0 if the entry is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_item_set_entry_multi_value(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t * const *values_data,
     const size_t *values_data_sizes,
     int number_of_values,
     libcerror_error_t **error )
{
	uint8_t *value_data    = NULL;
	static char *function  = "libpff_write_item_set_entry_multi_value";
	size_t value_data_size = 0;
	int result             = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	if( value_type > 0xffffUL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%08" PRIx32 ".",
		 function,
		 value_type );

		return( -1 );
	}
	if( libpff_write_value_pack_multi_value(
	     (uint16_t) value_type,
	     (uint8_t * const *) values_data,
	     values_data_sizes,
	     number_of_values,
	     &value_data,
	     &value_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to pack multi value.",
		 function );

		goto on_error;
	}
	result = libpff_write_item_set_entry_value(
	          write_item,
	          entry_type,
	          value_type,
	          value_data,
	          value_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set entry value: 0x%04" PRIx32 " 0x%04" PRIx32 ".",
		 function,
		 entry_type,
		 value_type );

		goto on_error;
	}
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( result );

on_error:
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( -1 );
}

/* Opens a stream to write the value of an entry in parts
 * Which is supported for messages and attachments and for the value types
 * Unicode string (0x001f) and binary data (0x0102), and for the entry type
 * 0x3701 of an attachment with the value type object (0x000d)
 * An extended ASCII string (0x001e) is not supported: a Unicode file stores
 * Unicode strings and a string that is set in parts is not converted
 * A write item can have a single open stream
 * Returns 1 if successful, 0 if the entry is maintained by the library,
 * in which case no stream is opened, or -1 on error
 */
int libpff_write_item_open_entry_value_stream(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_item_open_entry_value_stream";
	int number_of_named_properties                    = 0;
	int result                                        = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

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
	if( libpff_write_value_validate_entry_type(
	     entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported entry type: 0x%08" PRIx32 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	if( value_type == LIBPFF_VALUE_TYPE_STRING_ASCII )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%08" PRIx32 " - an extended ASCII string is not supported as entry value stream, a Unicode file stores Unicode strings.",
		 function,
		 value_type );

		return( -1 );
	}
	if( ( value_type != LIBPFF_VALUE_TYPE_STRING_UNICODE )
	 && ( value_type != LIBPFF_VALUE_TYPE_BINARY_DATA )
	 && ( ( value_type != LIBPFF_VALUE_TYPE_OBJECT )
	  ||  ( entry_type != LIBPFF_ENTRY_TYPE_ATTACHMENT_DATA_OBJECT )
	  ||  ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%08" PRIx32 " - not supported as entry value stream.",
		 function,
		 value_type );

		return( -1 );
	}
	if( ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_MESSAGE )
	 && ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE )
	 && ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
	 && ( internal_write_item->type != LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported write item type: %" PRIu8 " - entry value streams are supported for messages and attachments only.",
		 function,
		 internal_write_item->type );

		return( -1 );
	}
	if( entry_type >= 0x8000UL )
	{
		/* The entry type of a named property must have been
		 * retrieved from the name to id map of the file
		 */
		if( libpff_write_name_to_id_map_get_number_of_entries(
		     write_handle->name_to_id_map,
		     &number_of_named_properties,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve number of entries of name to id map.",
			 function );

			return( -1 );
		}
		if( ( entry_type - 0x8000UL ) >= (uint32_t) number_of_named_properties )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid entry type: 0x%04" PRIx32 " value out of bounds - not part of the name to id map.",
			 function,
			 entry_type );

			return( -1 );
		}
	}
	if( internal_write_item->type == LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT )
	{
		if( internal_write_item->attachment == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid write item - missing attachment.",
			 function );

			return( -1 );
		}
	}
	else if( internal_write_item->message == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - missing message.",
		 function );

		return( -1 );
	}
	/* A stream that is open is reported before an entry
	 * that is not stored
	 */
	if( ( ( internal_write_item->attachment != NULL )
	  &&  ( ( internal_write_item->attachment->object_stream_is_open != 0 )
	   ||   ( ( internal_write_item->attachment->property_set != NULL )
	    &&    ( internal_write_item->attachment->property_set->stream_is_open != 0 ) ) ) )
	 || ( ( internal_write_item->message != NULL )
	  &&  ( internal_write_item->message->property_set != NULL )
	  &&  ( internal_write_item->message->property_set->stream_is_open != 0 ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write item - an entry value stream is already open.",
		 function );

		return( -1 );
	}
	if( libpff_write_item_entry_type_is_stored(
	     internal_write_item->type,
	     entry_type ) == 0 )
	{
		return( 0 );
	}
	if( internal_write_item->type == LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT )
	{
		result = libpff_write_attachment_builder_open_stream(
		          internal_write_item->attachment,
		          (uint16_t) entry_type,
		          (uint16_t) value_type,
		          error );
	}
	else
	{
		result = libpff_write_message_builder_open_stream(
		          internal_write_item->message,
		          (uint16_t) entry_type,
		          (uint16_t) value_type,
		          error );
	}
	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to open stream of entry value: 0x%04" PRIx32 " 0x%04" PRIx32 ".",
		 function,
		 entry_type,
		 value_type );

		return( -1 );
	}
	return( result );
}

/* Writes data to the open entry value stream
 * The stream is closed without setting the entry value, hence nothing of it
 * remains in the file, if the function fails for another reason than
 * an invalid argument
 * Returns the number of bytes written or -1 on error
 */
ssize_t libpff_write_item_write_entry_value_buffer(
         libpff_write_item_t *write_item,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_item_write_entry_value_buffer";
	ssize_t write_count                               = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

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
	if( internal_write_item->attachment != NULL )
	{
		write_count = libpff_write_attachment_builder_write_stream(
		               internal_write_item->attachment,
		               buffer,
		               buffer_size,
		               error );
	}
	else if( internal_write_item->message != NULL )
	{
		write_count = libpff_write_message_builder_write_stream(
		               internal_write_item->message,
		               buffer,
		               buffer_size,
		               error );
	}
	else
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - no open entry value stream.",
		 function );

		return( -1 );
	}
	if( write_count != (ssize_t) buffer_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write buffer to entry value stream.",
		 function );

		return( -1 );
	}
	return( write_count );
}

/* Closes the open entry value stream and sets the entry value
 * Nothing of the stream remains in the file if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_close_entry_value_stream(
     libpff_write_item_t *write_item,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_item_close_entry_value_stream";
	int result                                        = 0;

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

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
	if( internal_write_item->attachment != NULL )
	{
		result = libpff_write_attachment_builder_close_stream(
		          internal_write_item->attachment,
		          error );
	}
	else if( internal_write_item->message != NULL )
	{
		result = libpff_write_message_builder_close_stream(
		          internal_write_item->message,
		          error );
	}
	else
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write item - no open entry value stream.",
		 function );

		return( -1 );
	}
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to close entry value stream.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Commits a message, attachment or recipient
 * A message is written and becomes part of its folder, an embedded message
 * is written and becomes the data of its attachment, an attachment is written
 * and becomes part of its message, a recipient becomes part of its message
 * For a folder or the message store this function has no effect,
 * these are written when the file is finalized
 * Returns 1 if successful or -1 on error
 */
int libpff_write_item_commit(
     libpff_write_item_t *write_item,
     libcerror_error_t **error )
{
	libpff_internal_write_item_t *internal_write_item = NULL;
	libpff_write_handle_t *write_handle               = NULL;
	static char *function                             = "libpff_write_item_commit";

	if( write_item == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write item.",
		 function );

		return( -1 );
	}
	internal_write_item = (libpff_internal_write_item_t *) write_item;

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
	switch( internal_write_item->type )
	{
		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE:
		case LIBPFF_WRITE_ITEM_TYPE_FOLDER:
			break;

		case LIBPFF_WRITE_ITEM_TYPE_MESSAGE:
		case LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE:
			if( internal_write_item->message == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid write item - missing message.",
				 function );

				return( -1 );
			}
			if( libpff_write_message_builder_commit(
			     internal_write_item->message,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to commit message.",
				 function );

				return( -1 );
			}
			break;

		case LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE:
			if( internal_write_item->message == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid write item - missing message.",
				 function );

				return( -1 );
			}
			if( libpff_write_message_builder_commit_embedded(
			     internal_write_item->message,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to commit embedded message.",
				 function );

				return( -1 );
			}
			break;

		case LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT:
			if( internal_write_item->attachment == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid write item - missing attachment.",
				 function );

				return( -1 );
			}
			if( libpff_write_attachment_builder_commit(
			     internal_write_item->attachment,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to commit attachment.",
				 function );

				return( -1 );
			}
			break;

		case LIBPFF_WRITE_ITEM_TYPE_RECIPIENT:
			if( internal_write_item->recipient == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
				 "%s: invalid write item - recipient was already committed.",
				 function );

				return( -1 );
			}
			if( ( internal_write_item->parent_item == NULL )
			 || ( internal_write_item->parent_item->message == NULL ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid write item - missing message.",
				 function );

				return( -1 );
			}
			if( libpff_write_message_builder_commit_recipient(
			     internal_write_item->parent_item->message,
			     &( internal_write_item->recipient ),
			     &( internal_write_item->identifier ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to commit recipient.",
				 function );

				return( -1 );
			}
			internal_write_item->is_committed = 1;

			break;

		default:
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported write item type: %" PRIu8 ".",
			 function,
			 internal_write_item->type );

			return( -1 );
	}
	return( 1 );
}

