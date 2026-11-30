/*
 * Write folder builder functions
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
#include "libpff_write_columns.h"
#include "libpff_write_definitions.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_context.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_table_context.h"

/* The entry types of the values of a folder, also see [MS-PST] 2.4.4.1
 */
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_RECORD_KEY		0x0ff9
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_DISPLAY_NAME		0x3001
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_FOLDER_TYPE		0x3601
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_COUNT		0x3602
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_UNREAD_COUNT	0x3603
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_SUB_FOLDERS		0x360a
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_HIERARCHY_TABLE		0x360e
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENTS_TABLE		0x360f
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_ASSOCIATED_TABLE		0x3610
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTAINER_CLASS		0x3613
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_ASSOCIATED_COUNT		0x3617

/* The value types of the values of a folder
 */
#define LIBPFF_WRITE_FOLDER_VALUE_TYPE_INTEGER_32BIT		0x0003
#define LIBPFF_WRITE_FOLDER_VALUE_TYPE_BOOLEAN			0x000b
#define LIBPFF_WRITE_FOLDER_VALUE_TYPE_STRING_UNICODE		0x001f
#define LIBPFF_WRITE_FOLDER_VALUE_TYPE_BINARY_DATA		0x0102

/* The tags of the columns of the hierarchy table, also see [MS-PST] 2.4.4.4.1
 */
#define LIBPFF_WRITE_FOLDER_COLUMN_TAG_DISPLAY_NAME		0x3001001fUL
#define LIBPFF_WRITE_FOLDER_COLUMN_TAG_CONTENT_COUNT		0x36020003UL
#define LIBPFF_WRITE_FOLDER_COLUMN_TAG_CONTENT_UNREAD_COUNT	0x36030003UL
#define LIBPFF_WRITE_FOLDER_COLUMN_TAG_SUB_FOLDERS		0x360a000bUL
#define LIBPFF_WRITE_FOLDER_COLUMN_TAG_CONTAINER_CLASS		0x3613001fUL

/* The entry types of the values of a message that have a meaning for
 * the contents table, also see [MS-PST] 2.4.4.5
 */
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_MESSAGE_FLAGS		0x0e07
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_MESSAGE_STATUS		0x0e17
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONVERSATION_IDENTIFIER	0x3013
#define LIBPFF_WRITE_FOLDER_ENTRY_TYPE_SECURE_SUBMIT_FLAGS	0x65c6

/* The message flag that indicates the message was read (mfRead)
 */
#define LIBPFF_WRITE_FOLDER_MESSAGE_FLAG_READ			0x00000001UL

/* The name of the search folder: SPAM Search Folder 2
 * in UTF-16 little-endian without end-of-string character
 */
const uint8_t libpff_write_folder_builder_search_folder_name[ LIBPFF_WRITE_FOLDER_SEARCH_FOLDER_NAME_SIZE ] = {
	'S', 0, 'P', 0, 'A', 0, 'M', 0, ' ', 0, 'S', 0, 'e', 0, 'a', 0, 'r', 0, 'c', 0,
	'h', 0, ' ', 0, 'F', 0, 'o', 0, 'l', 0, 'd', 0, 'e', 0, 'r', 0, ' ', 0, '2', 0 };

/* Creates a folder builder
 * Make sure the value folder is referencing, is set to NULL
 * The property set contains the values the library maintains: an empty
 * display name, that can be replaced, the content count, the content
 * unread count and the sub folders value
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_initialize(
     libpff_write_folder_builder_t **folder,
     uint32_t identifier,
     int index,
     int parent_index,
     uint16_t depth,
     libcerror_error_t **error )
{
	uint8_t value_data[ 4 ] = { 0, 0, 0, 0 };
	static char *function   = "libpff_write_folder_builder_initialize";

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
	if( ( identifier & 0x1f ) != LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported identifier: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		return( -1 );
	}
	if( ( index < 0 )
	 || ( parent_index < 0 )
	 || ( parent_index > index ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid index value out of bounds.",
		 function );

		return( -1 );
	}
	if( depth > LIBPFF_WRITE_MAXIMUM_FOLDER_DEPTH )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid depth value exceeds maximum.",
		 function );

		return( -1 );
	}
	*folder = memory_allocate_structure(
	           libpff_write_folder_builder_t );

	if( *folder == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create folder.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *folder,
	     0,
	     sizeof( libpff_write_folder_builder_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear folder.",
		 function );

		memory_free(
		 *folder );

		*folder = NULL;

		return( -1 );
	}
	( *folder )->identifier             = identifier;
	( *folder )->index                  = index;
	( *folder )->parent_index           = parent_index;
	( *folder )->first_sub_folder_index = -1;
	( *folder )->last_sub_folder_index  = -1;
	( *folder )->next_sibling_index     = -1;
	( *folder )->depth                  = depth;

	if( libpff_write_property_set_initialize(
	     &( ( *folder )->property_set ),
	     LIBPFF_WRITE_SPILL_AT_WRITE,
	     NULL,
	     0,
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
	/* The values are stored in the property context in the order they were first set
	 */
	if( libpff_write_property_set_set_value(
	     ( *folder )->property_set,
	     NULL,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_DISPLAY_NAME,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_STRING_UNICODE,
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

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     ( *folder )->property_set,
	     NULL,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_COUNT,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set content count.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     ( *folder )->property_set,
	     NULL,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_UNREAD_COUNT,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set content unread count.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     ( *folder )->property_set,
	     NULL,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_SUB_FOLDERS,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_BOOLEAN,
	     value_data,
	     1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set sub folders.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *folder != NULL )
	{
		if( ( *folder )->property_set != NULL )
		{
			libpff_write_property_set_free(
			 &( ( *folder )->property_set ),
			 NULL,
			 0,
			 NULL );
		}
		memory_free(
		 *folder );

		*folder = NULL;
	}
	return( -1 );
}

/* Frees a folder builder
 * The blocks that were written are not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_free(
     libpff_write_folder_builder_t **folder,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_folder_builder_free";
	int result            = 1;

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
		if( ( *folder )->contents_table != NULL )
		{
			if( libpff_write_table_context_free(
			     &( ( *folder )->contents_table ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free contents table.",
				 function );

				result = -1;
			}
		}
		if( ( *folder )->associated_contents_table != NULL )
		{
			if( libpff_write_table_context_free(
			     &( ( *folder )->associated_contents_table ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free associated contents table.",
				 function );

				result = -1;
			}
		}
		if( ( *folder )->property_set != NULL )
		{
			if( libpff_write_property_set_free(
			     &( ( *folder )->property_set ),
			     NULL,
			     0,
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
		memory_free(
		 *folder );

		*folder = NULL;
	}
	return( result );
}

/* Sets a value
 * A value of the same entry type is replaced
 * The content count (0x3602), the content unread count (0x3603), the sub
 * folders value (0x360a) and the values a message store provider computes
 * (0x0ff9, 0x3601, 0x360e, 0x360f, 0x3610, 0x3617) are maintained by
 * the library and not stored, also see [MS-PST] 2.4.4.1
 * The display name (0x3001) and the container class (0x3613) must be
 * Unicode strings, since these are also columns of the hierarchy table,
 * of at most 1023 characters: the Inbox Repair Tool reports the row of
 * a folder with a longer one ("row doesn't match sub-object")
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_folder_builder_set_value(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_folder_builder_set_value";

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
	if( folder->property_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid folder - missing property set.",
		 function );

		return( -1 );
	}
	switch( entry_type )
	{
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_RECORD_KEY:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_FOLDER_TYPE:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_COUNT:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_UNREAD_COUNT:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_SUB_FOLDERS:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_HIERARCHY_TABLE:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENTS_TABLE:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_ASSOCIATED_TABLE:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_ASSOCIATED_COUNT:
			return( 0 );

		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_DISPLAY_NAME:
		case LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTAINER_CLASS:
			if( value_type != LIBPFF_WRITE_FOLDER_VALUE_TYPE_STRING_UNICODE )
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
			if( value_data_size > (size_t) LIBPFF_WRITE_FOLDER_MAXIMUM_STRING_SIZE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
				 "%s: invalid value data size value exceeds maximum for entry type: 0x%04" PRIx16 ".",
				 function,
				 entry_type );

				return( -1 );
			}
			break;

		default:
			break;
	}
	if( libpff_write_property_set_set_value(
	     folder->property_set,
	     ndb,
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

/* Determines if a message can be added to the folder
 * Returns 1 if a message can be added, 0 if the contents were sealed or
 * a limit of the contents tables was reached, or -1 on error
 */
int libpff_write_folder_builder_can_add_message(
     libpff_write_folder_builder_t *folder,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_folder_builder_can_add_message";
	int result            = 0;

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
	if( folder->contents_are_sealed != 0 )
	{
		return( 0 );
	}
	if( folder->contents_table != NULL )
	{
		result = libpff_write_table_context_can_append_row(
		          folder->contents_table,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to determine if a row can be appended to contents table.",
			 function );

			return( -1 );
		}
		else if( result == 0 )
		{
			return( 0 );
		}
	}
	if( folder->associated_contents_table != NULL )
	{
		result = libpff_write_table_context_can_append_row(
		          folder->associated_contents_table,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to determine if a row can be appended to associated contents table.",
			 function );

			return( -1 );
		}
		else if( result == 0 )
		{
			return( 0 );
		}
	}
	return( 1 );
}

/* Retrieves the amount of memory used by the contents tables
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_get_table_memory_usage(
     libpff_write_folder_builder_t *folder,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function            = "libpff_write_folder_builder_get_table_memory_usage";
	size64_t safe_memory_usage       = 0;
	size64_t table_memory_usage      = 0;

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
	if( memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid memory usage.",
		 function );

		return( -1 );
	}
	if( folder->contents_table != NULL )
	{
		if( libpff_write_table_context_get_memory_usage(
		     folder->contents_table,
		     &table_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of contents table.",
			 function );

			return( -1 );
		}
		safe_memory_usage += table_memory_usage;
	}
	if( folder->associated_contents_table != NULL )
	{
		if( libpff_write_table_context_get_memory_usage(
		     folder->associated_contents_table,
		     &table_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of associated contents table.",
			 function );

			return( -1 );
		}
		safe_memory_usage += table_memory_usage;
	}
	*memory_usage = safe_memory_usage;

	return( 1 );
}

/* Writes a table without rows that has the columns of a template
 * The table is a single block, the caller adds the node
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_write_empty_table(
     libpff_write_ndb_t *ndb,
     int template_type,
     uint64_t *data_identifier,
     libcerror_error_t **error )
{
	libpff_write_column_set_t *column_set       = NULL;
	libpff_write_table_context_t *table_context = NULL;
	static char *function                       = "libpff_write_folder_builder_write_empty_table";
	uint64_t sub_nodes_identifier               = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( data_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data identifier.",
		 function );

		return( -1 );
	}
	if( libpff_write_column_set_initialize_from_template(
	     &column_set,
	     template_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create column set of template: %d.",
		 function,
		 template_type );

		goto on_error;
	}
	if( libpff_write_table_context_initialize(
	     &table_context,
	     ndb,
	     NULL,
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
	if( libpff_write_table_context_write(
	     table_context,
	     data_identifier,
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

/* Creates a contents table or an associated contents table,
 * also see [MS-PST] 2.4.4.5 and 2.4.4.6
 * Which has the columns of the template and, if extended columns were
 * requested for a contents table, the extended set of columns: the columns
 * of the contents table of a folder Outlook has shown, as written by Outlook
 * Outlook adds the columns it needs to a contents table that lacks them,
 * for which it writes all rows of the table again, a table of the template
 * only is extended the first time its folder is opened
 * A contents table without rows has the columns of the template, as
 * the one of a folder Outlook has created and not shown
 * With the template contents columns option every contents table has
 * the columns of the template only
 * The rows are written when they are appended once the table no longer
 * fits a single block, the blocks are not part of a transaction
 * Make sure the value table_context is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_create_contents_table(
     libpff_write_ndb_t *ndb,
     uint8_t is_associated,
     uint8_t has_extended_columns,
     libpff_write_table_context_t **table_context,
     libcerror_error_t **error )
{
	libpff_write_column_set_t *column_set = NULL;
	static char *function                 = "libpff_write_folder_builder_create_contents_table";
	int tag_index                         = 0;
	int template_type                     = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( *table_context != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid table context value already set.",
		 function );

		return( -1 );
	}
	if( is_associated != 0 )
	{
		template_type = LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS;
	}
	else
	{
		template_type = LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS;
	}
	if( libpff_write_column_set_initialize_from_template(
	     &column_set,
	     template_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create column set of template: %d.",
		 function,
		 template_type );

		goto on_error;
	}
	if( ( is_associated == 0 )
	 && ( has_extended_columns != 0 )
	 && ( ( ndb->options & LIBPFF_WRITE_OPTION_TEMPLATE_CONTENTS_COLUMNS ) == 0 ) )
	{
		/* The order in which the columns are added determines their layout
		 */
		for( tag_index = 0;
		     tag_index < LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS;
		     tag_index++ )
		{
			if( libpff_write_column_set_add_column(
			     column_set,
			     libpff_write_columns_extended_contents_tags[ tag_index ],
			     error ) == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to add column: 0x%08" PRIx32 ".",
				 function,
				 libpff_write_columns_extended_contents_tags[ tag_index ] );

				goto on_error;
			}
		}
	}
	if( libpff_write_table_context_initialize(
	     table_context,
	     ndb,
	     NULL,
	     column_set,
	     LIBPFF_WRITE_TABLE_MODE_STREAMING,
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
	if( *table_context != NULL )
	{
		libpff_write_table_context_free(
		 table_context,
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

/* Prepares the folder for the row of a message: creates the contents table
 * or the associated contents table if needed and determines if a row
 * can be appended to it
 * Returns 1 if a row can be appended, 0 if the contents were sealed or
 * a limit of the table was reached, or -1 on error
 */
int libpff_write_folder_builder_prepare_message_row(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     uint8_t is_associated,
     libcerror_error_t **error )
{
	libpff_write_table_context_t **table_context = NULL;
	static char *function                        = "libpff_write_folder_builder_prepare_message_row";
	int result                                   = 0;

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
	if( folder->contents_are_sealed != 0 )
	{
		return( 0 );
	}
	if( is_associated != 0 )
	{
		table_context = &( folder->associated_contents_table );
	}
	else
	{
		table_context = &( folder->contents_table );
	}
	if( *table_context == NULL )
	{
		if( libpff_write_folder_builder_create_contents_table(
		     ndb,
		     is_associated,
		     1,
		     table_context,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create contents table.",
			 function );

			return( -1 );
		}
	}
	result = libpff_write_table_context_can_append_row(
	          *table_context,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if a row can be appended to contents table.",
		 function );

		return( -1 );
	}
	return( result );
}

/* Appends the row of a message to the contents table or to the associated
 * contents table and updates the number of messages, also see [MS-PST] 2.4.4.5
 * The row identifier is the (node) identifier of the message,
 * the row version a new unique value
 * A cell is created for every column of which the property set contains
 * a value of the value type of the column and for the message status,
 * the replication and the secure submit flags values are not set
 * The conversation identifier is a value of the row only, it consists of
 * 16 bytes or is NULL if the message has none, in which case the cell
 * is not set and Outlook calculates the value itself
 * The cell of a value that is stored as the data of a sub node of the message
 * refers to the same data, as written by Outlook
 * The table must have been created by libpff_write_folder_builder_prepare_message_row
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_append_message_row(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     uint8_t is_associated,
     uint32_t identifier,
     libpff_write_property_set_t *property_set,
     uint32_t message_status,
     const uint8_t *conversation_identifier,
     libcerror_error_t **error )
{
	libpff_write_cell_t cells[ LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ];
	uint64_t cell_data_identifiers[ LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ];
	uint8_t message_status_data[ 4 ];

	const libpff_write_column_t *column         = NULL;
	libpff_write_table_context_t *table_context = NULL;
	const uint8_t *value_data                   = NULL;
	static char *function                       = "libpff_write_folder_builder_append_message_row";
	size_t value_data_size                      = 0;
	uint64_t data_identifier                    = 0;
	uint32_t message_flags                      = 0;
	uint32_t row_version                        = 0;
	uint16_t entry_type                         = 0;
	uint16_t value_type                         = 0;
	int column_index                            = 0;
	int number_of_cells                         = 0;
	int result                                  = 0;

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
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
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
	if( folder->contents_are_sealed != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder - contents were sealed.",
		 function );

		return( -1 );
	}
	if( is_associated != 0 )
	{
		table_context = folder->associated_contents_table;
	}
	else
	{
		table_context = folder->contents_table;
	}
	if( ( table_context == NULL )
	 || ( table_context->column_set == NULL )
	 || ( table_context->column_set->number_of_columns > LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid folder - missing contents table.",
		 function );

		return( -1 );
	}
	for( column_index = 0;
	     column_index < table_context->column_set->number_of_columns;
	     column_index++ )
	{
		column     = &( table_context->column_set->columns[ column_index ] );
		entry_type = (uint16_t) ( column->tag >> 16 );

		if( ( column->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER )
		 || ( column->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION ) )
		{
			continue;
		}
		/* The replication values are maintained by the message store provider
		 * and the secure submit flags have no value, also see [MS-PST] 2.5.2.3
		 */
		if( ( entry_type == 0x0e30 )
		 || ( entry_type == 0x0e33 )
		 || ( entry_type == 0x0e34 )
		 || ( entry_type == 0x0e38 )
		 || ( entry_type == 0x0e3c )
		 || ( entry_type == 0x0e3d )
		 || ( entry_type == LIBPFF_WRITE_FOLDER_ENTRY_TYPE_SECURE_SUBMIT_FLAGS ) )
		{
			continue;
		}
		/* The message status is a value of the row only, also see [MS-PST] 2.5.3
		 */
		if( entry_type == LIBPFF_WRITE_FOLDER_ENTRY_TYPE_MESSAGE_STATUS )
		{
			if( ( column->tag & 0x0000ffffUL ) != LIBPFF_WRITE_FOLDER_VALUE_TYPE_INTEGER_32BIT )
			{
				continue;
			}
			byte_stream_copy_from_uint32_little_endian(
			 message_status_data,
			 message_status );

			cells[ number_of_cells ].tag       = column->tag;
			cells[ number_of_cells ].data      = message_status_data;
			cells[ number_of_cells ].data_size = 4;

			cell_data_identifiers[ number_of_cells ] = 0;

			number_of_cells++;

			continue;
		}
		/* The conversation identifier is a value of the row only,
		 * also see [MS-PST] 2.5.2.3 and 5.4
		 */
		if( entry_type == LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONVERSATION_IDENTIFIER )
		{
			if( ( conversation_identifier == NULL )
			 || ( ( column->tag & 0x0000ffffUL ) != LIBPFF_WRITE_FOLDER_VALUE_TYPE_BINARY_DATA ) )
			{
				continue;
			}
			cells[ number_of_cells ].tag       = column->tag;
			cells[ number_of_cells ].data      = conversation_identifier;
			cells[ number_of_cells ].data_size = 16;

			cell_data_identifiers[ number_of_cells ] = 0;

			number_of_cells++;

			continue;
		}
		result = libpff_write_property_set_get_value(
		          property_set,
		          entry_type,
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
			 "%s: unable to retrieve value: 0x%04" PRIx16 ".",
			 function,
			 entry_type );

			return( -1 );
		}
		else if( ( result == 0 )
		      || ( (uint32_t) value_type != ( column->tag & 0x0000ffffUL ) ) )
		{
			continue;
		}
		if( ( value_data == NULL )
		 && ( value_data_size != 0 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid value: 0x%04" PRIx16 " - missing value data.",
			 function,
			 entry_type );

			return( -1 );
		}
		if( entry_type == LIBPFF_WRITE_FOLDER_ENTRY_TYPE_MESSAGE_FLAGS )
		{
			if( value_data_size != 4 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
				 "%s: unsupported message flags value data size.",
				 function );

				return( -1 );
			}
			byte_stream_copy_to_uint32_little_endian(
			 value_data,
			 message_flags );
		}
		/* The row refers to the data of a value that is stored as the data
		 * of a sub node of the message
		 */
		data_identifier = 0;

		if( libpff_write_property_set_get_value_data_identifier(
		     property_set,
		     entry_type,
		     &data_identifier,
		     error ) == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve data identifier of value: 0x%04" PRIx16 ".",
			 function,
			 entry_type );

			return( -1 );
		}
		cells[ number_of_cells ].tag       = column->tag;
		cells[ number_of_cells ].data      = value_data;
		cells[ number_of_cells ].data_size = value_data_size;

		cell_data_identifiers[ number_of_cells ] = data_identifier;

		number_of_cells++;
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

		return( -1 );
	}
	if( libpff_write_table_context_append_row_with_data_identifiers(
	     table_context,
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
		 "%s: unable to append row: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		return( -1 );
	}
	if( is_associated != 0 )
	{
		folder->number_of_associated_messages++;
	}
	else
	{
		folder->number_of_messages++;

		if( ( message_flags & LIBPFF_WRITE_FOLDER_MESSAGE_FLAG_READ ) == 0 )
		{
			folder->number_of_unread_messages++;
		}
	}
	return( 1 );
}

/* Seals the contents: writes the contents table and the associated
 * contents table and frees them, a table that never received a row
 * is written as a table without rows
 * Fails if the folder has messages that are neither committed nor freed,
 * in which case nothing is changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_seal_contents(
     libpff_write_folder_builder_t *folder,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_folder_builder_seal_contents";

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
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( folder->contents_are_sealed != 0 )
	{
		return( 1 );
	}
	if( folder->number_of_open_messages != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder - %" PRIu32 " messages are neither committed nor freed.",
		 function,
		 folder->number_of_open_messages );

		return( -1 );
	}
	if( ( folder->contents_table == NULL )
	 && ( folder->contents_data_identifier == 0 ) )
	{
		if( libpff_write_folder_builder_create_contents_table(
		     ndb,
		     0,
		     0,
		     &( folder->contents_table ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create contents table without rows.",
			 function );

			return( -1 );
		}
	}
	if( folder->contents_table != NULL )
	{
		if( libpff_write_table_context_write(
		     folder->contents_table,
		     &( folder->contents_data_identifier ),
		     &( folder->contents_sub_nodes_identifier ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write contents table.",
			 function );

			return( -1 );
		}
		if( libpff_write_table_context_free(
		     &( folder->contents_table ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free contents table.",
			 function );

			return( -1 );
		}
	}
	if( ( folder->associated_contents_table == NULL )
	 && ( folder->associated_data_identifier == 0 ) )
	{
		if( libpff_write_folder_builder_create_contents_table(
		     ndb,
		     1,
		     0,
		     &( folder->associated_contents_table ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create associated contents table without rows.",
			 function );

			return( -1 );
		}
	}
	if( folder->associated_contents_table != NULL )
	{
		if( libpff_write_table_context_write(
		     folder->associated_contents_table,
		     &( folder->associated_data_identifier ),
		     &( folder->associated_sub_nodes_identifier ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write associated contents table.",
			 function );

			return( -1 );
		}
		if( libpff_write_table_context_free(
		     &( folder->associated_contents_table ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free associated contents table.",
			 function );

			return( -1 );
		}
	}
	folder->contents_are_sealed = 1;

	return( 1 );
}

/* Appends a row of a (sub) folder to a hierarchy table, also see [MS-PST] 2.4.4.4
 * The row identifier is the (node) identifier of the folder,
 * the row version a new unique value
 * The replication and the offline address book values are not set
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_append_hierarchy_row(
     libpff_write_table_context_t *table_context,
     libpff_write_ndb_t *ndb,
     uint32_t identifier,
     const uint8_t *name,
     size_t name_size,
     uint32_t number_of_messages,
     uint32_t number_of_unread_messages,
     uint8_t has_sub_folders,
     const uint8_t *container_class,
     size_t container_class_size,
     uint8_t has_container_class,
     libcerror_error_t **error )
{
	libpff_write_cell_t cells[ 5 ];
	uint8_t content_count_data[ 4 ];
	uint8_t content_unread_count_data[ 4 ];
	uint8_t sub_folders_data[ 1 ];

	static char *function = "libpff_write_folder_builder_append_hierarchy_row";
	uint32_t row_version  = 0;
	int number_of_cells   = 4;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 content_count_data,
	 number_of_messages );

	byte_stream_copy_from_uint32_little_endian(
	 content_unread_count_data,
	 number_of_unread_messages );

	sub_folders_data[ 0 ] = ( has_sub_folders != 0 ) ? 1 : 0;

	cells[ 0 ].tag       = LIBPFF_WRITE_FOLDER_COLUMN_TAG_DISPLAY_NAME;
	cells[ 0 ].data      = name;
	cells[ 0 ].data_size = name_size;
	cells[ 1 ].tag       = LIBPFF_WRITE_FOLDER_COLUMN_TAG_CONTENT_COUNT;
	cells[ 1 ].data      = content_count_data;
	cells[ 1 ].data_size = 4;
	cells[ 2 ].tag       = LIBPFF_WRITE_FOLDER_COLUMN_TAG_CONTENT_UNREAD_COUNT;
	cells[ 2 ].data      = content_unread_count_data;
	cells[ 2 ].data_size = 4;
	cells[ 3 ].tag       = LIBPFF_WRITE_FOLDER_COLUMN_TAG_SUB_FOLDERS;
	cells[ 3 ].data      = sub_folders_data;
	cells[ 3 ].data_size = 1;

	if( has_container_class != 0 )
	{
		cells[ 4 ].tag       = LIBPFF_WRITE_FOLDER_COLUMN_TAG_CONTAINER_CLASS;
		cells[ 4 ].data      = container_class;
		cells[ 4 ].data_size = container_class_size;

		number_of_cells = 5;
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

		return( -1 );
	}
	if( libpff_write_table_context_append_row(
	     table_context,
	     identifier,
	     row_version,
	     cells,
	     number_of_cells,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append row: 0x%08" PRIx32 ".",
		 function,
		 identifier );

		return( -1 );
	}
	return( 1 );
}

/* Writes the hierarchy table, also see [MS-PST] 2.4.4.4
 * Which contains a row per sub folder in the order the sub folders were added,
 * the hierarchy table of the root folder has a row of the search folder
 * after those of the IPM sub tree and the search root
 * The sub folders must have been written, since a row contains their final values
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_write_hierarchy_table(
     libpff_write_folder_builder_t *folder,
     libpff_write_folder_builder_t * const *folders,
     int number_of_folders,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	libpff_write_column_set_t *column_set           = NULL;
	libpff_write_folder_builder_t *sub_folder       = NULL;
	libpff_write_table_context_t *table_context     = NULL;
	const uint8_t *container_class                  = NULL;
	const uint8_t *name                             = NULL;
	static char *function                           = "libpff_write_folder_builder_write_hierarchy_table";
	size_t container_class_size                     = 0;
	size_t name_size                                = 0;
	uint32_t number_of_sub_folders                  = 0;
	uint16_t value_type                             = 0;
	int has_container_class                         = 0;
	int result                                      = 0;
	int sub_folder_index                            = 0;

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
	if( folders == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folders.",
		 function );

		return( -1 );
	}
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( libpff_write_column_set_initialize_from_template(
	     &column_set,
	     LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,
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
	/* The rows are stored in the order they are appended, which the batch mode
	 * allows to differ from the order of the row identifiers
	 */
	if( libpff_write_table_context_initialize(
	     &table_context,
	     ndb,
	     NULL,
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
	sub_folder_index = folder->first_sub_folder_index;

	while( sub_folder_index != -1 )
	{
		if( ( sub_folder_index <= folder->index )
		 || ( sub_folder_index >= number_of_folders )
		 || ( number_of_sub_folders >= folder->number_of_sub_folders ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid sub folder index value out of bounds.",
			 function );

			goto on_error;
		}
		sub_folder = folders[ sub_folder_index ];

		if( ( sub_folder == NULL )
		 || ( sub_folder->property_set == NULL )
		 || ( sub_folder->parent_index != folder->index ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid sub folder: %d.",
			 function,
			 sub_folder_index );

			goto on_error;
		}
		if( sub_folder->is_written == 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid sub folder: %d - not written.",
			 function,
			 sub_folder_index );

			goto on_error;
		}
		if( libpff_write_property_set_get_value(
		     sub_folder->property_set,
		     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_DISPLAY_NAME,
		     &value_type,
		     &name,
		     &name_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve display name of sub folder: %d.",
			 function,
			 sub_folder_index );

			goto on_error;
		}
		has_container_class = libpff_write_property_set_get_value(
		                       sub_folder->property_set,
		                       LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTAINER_CLASS,
		                       &value_type,
		                       &container_class,
		                       &container_class_size,
		                       error );

		if( has_container_class == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve container class of sub folder: %d.",
			 function,
			 sub_folder_index );

			goto on_error;
		}
		if( libpff_write_folder_builder_append_hierarchy_row(
		     table_context,
		     ndb,
		     sub_folder->identifier,
		     name,
		     name_size,
		     sub_folder->number_of_messages,
		     sub_folder->number_of_unread_messages,
		     (uint8_t) ( sub_folder->number_of_sub_folders != 0 ),
		     container_class,
		     container_class_size,
		     (uint8_t) has_container_class,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append row of sub folder: %d.",
			 function,
			 sub_folder_index );

			goto on_error;
		}
		if( ( folder->index == LIBPFF_WRITE_FOLDER_INDEX_ROOT )
		 && ( sub_folder_index == LIBPFF_WRITE_FOLDER_INDEX_SEARCH_ROOT ) )
		{
			if( libpff_write_folder_builder_append_hierarchy_row(
			     table_context,
			     ndb,
			     LIBPFF_WRITE_FOLDER_IDENTIFIER_SEARCH_FOLDER,
			     libpff_write_folder_builder_search_folder_name,
			     LIBPFF_WRITE_FOLDER_SEARCH_FOLDER_NAME_SIZE,
			     0,
			     0,
			     0,
			     NULL,
			     0,
			     0,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to append row of search folder.",
				 function );

				goto on_error;
			}
		}
		sub_folder_index = sub_folder->next_sibling_index;

		number_of_sub_folders++;
	}
	if( number_of_sub_folders != folder->number_of_sub_folders )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of sub folders value out of bounds.",
		 function );

		goto on_error;
	}
	result = libpff_write_table_context_write(
	          table_context,
	          &( folder->hierarchy_data_identifier ),
	          &( folder->hierarchy_sub_nodes_identifier ),
	          error );

	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write table context.",
		 function );

		goto on_error;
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

/* Writes the folder: seals the contents if needed, writes the hierarchy table
 * and the property context with the values the library maintains
 * The sub folders must have been written
 * The property set is kept, the row of the folder in the hierarchy table of
 * its parent folder is created from it
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_write(
     libpff_write_folder_builder_t *folder,
     libpff_write_folder_builder_t * const *folders,
     int number_of_folders,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	uint8_t value_data[ 4 ];

	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	static char *function                       = "libpff_write_folder_builder_write";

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
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( folder->property_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid folder - missing property set.",
		 function );

		return( -1 );
	}
	if( folder->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder - already written.",
		 function );

		return( -1 );
	}
	if( libpff_write_folder_builder_seal_contents(
	     folder,
	     ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to seal contents.",
		 function );

		goto on_error;
	}
	if( libpff_write_folder_builder_write_hierarchy_table(
	     folder,
	     folders,
	     number_of_folders,
	     ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write hierarchy table.",
		 function );

		goto on_error;
	}
	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 folder->number_of_messages );

	if( libpff_write_property_set_set_value(
	     folder->property_set,
	     ndb,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_COUNT,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set content count.",
		 function );

		goto on_error;
	}
	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 folder->number_of_unread_messages );

	if( libpff_write_property_set_set_value(
	     folder->property_set,
	     ndb,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_CONTENT_UNREAD_COUNT,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set content unread count.",
		 function );

		goto on_error;
	}
	/* The root folder always has the sub folders value set, also see [MS-PST] 2.7.3.4.1
	 */
	value_data[ 0 ] = 0;

	if( ( folder->index == LIBPFF_WRITE_FOLDER_INDEX_ROOT )
	 || ( folder->number_of_sub_folders != 0 ) )
	{
		value_data[ 0 ] = 1;
	}
	if( libpff_write_property_set_set_value(
	     folder->property_set,
	     ndb,
	     LIBPFF_WRITE_FOLDER_ENTRY_TYPE_SUB_FOLDERS,
	     LIBPFF_WRITE_FOLDER_VALUE_TYPE_BOOLEAN,
	     value_data,
	     1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set sub folders.",
		 function );

		goto on_error;
	}
	if( libpff_write_sub_node_tree_initialize(
	     &sub_node_tree,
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
	if( libpff_write_property_context_write(
	     folder->property_set,
	     ndb,
	     NULL,
	     sub_node_tree,
	     0,
	     &( folder->data_identifier ),
	     NULL,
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
	if( libpff_write_sub_node_tree_write(
	     sub_node_tree,
	     ndb,
	     NULL,
	     &( folder->sub_nodes_identifier ),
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
	if( libpff_write_sub_node_tree_free(
	     &sub_node_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free sub node tree.",
		 function );

		goto on_error;
	}
	folder->is_written = 1;

	return( 1 );

on_error:
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	return( -1 );
}

/* Adds the nodes of the folder: the property context, the hierarchy table,
 * the contents table and the associated contents table, also see [MS-PST] 2.4.4
 * The parent of the property context is the parent folder, that of
 * the root folder the root folder itself
 * Returns 1 if successful or -1 on error
 */
int libpff_write_folder_builder_add_nodes(
     libpff_write_folder_builder_t *folder,
     libpff_write_folder_builder_t * const *folders,
     int number_of_folders,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_folder_builder_add_nodes";
	uint32_t base_identifier   = 0;
	uint32_t parent_identifier = 0;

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
	if( folders == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folders.",
		 function );

		return( -1 );
	}
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ( folder->is_written == 0 )
	 || ( folder->contents_are_sealed == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid folder - not written.",
		 function );

		return( -1 );
	}
	if( ( folder->parent_index < 0 )
	 || ( folder->parent_index >= number_of_folders )
	 || ( folders[ folder->parent_index ] == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid folder - parent index value out of bounds.",
		 function );

		return( -1 );
	}
	parent_identifier = folders[ folder->parent_index ]->identifier;
	base_identifier   = folder->identifier & 0xffffffe0UL;

	if( libpff_write_ndb_add_node(
	     ndb,
	     folder->identifier,
	     parent_identifier,
	     folder->data_identifier,
	     folder->sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add node: 0x%08" PRIx32 ".",
		 function,
		 folder->identifier );

		return( -1 );
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     base_identifier | LIBPFF_NODE_IDENTIFIER_TYPE_SUB_FOLDERS,
	     0,
	     folder->hierarchy_data_identifier,
	     folder->hierarchy_sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add hierarchy table node of folder: 0x%08" PRIx32 ".",
		 function,
		 folder->identifier );

		return( -1 );
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     base_identifier | LIBPFF_NODE_IDENTIFIER_TYPE_SUB_MESSAGES,
	     0,
	     folder->contents_data_identifier,
	     folder->contents_sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add contents table node of folder: 0x%08" PRIx32 ".",
		 function,
		 folder->identifier );

		return( -1 );
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     base_identifier | LIBPFF_NODE_IDENTIFIER_TYPE_SUB_ASSOCIATED_CONTENTS,
	     0,
	     folder->associated_data_identifier,
	     folder->associated_sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add associated contents table node of folder: 0x%08" PRIx32 ".",
		 function,
		 folder->identifier );

		return( -1 );
	}
	return( 1 );
}

