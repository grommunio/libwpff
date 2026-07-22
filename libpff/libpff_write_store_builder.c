/*
 * Write (message) store builder functions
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
#include "libpff_write_store_builder.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_table_context.h"

/* The entry types of the values of the message store, also see [MS-PST] 2.4.3.1
 */
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_REPLICATION_FLAGS		0x0e38
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_RECORD_KEY		0x0ff9
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_DISPLAY_NAME		0x3001
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_STORE_STATE		0x340e
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_VALID_FOLDER_MASK		0x35df
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_IPM_SUB_TREE		0x35e0
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_OUTBOX			0x35e2
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_WASTEBASKET		0x35e3
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_SENT_ITEMS		0x35e4
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_VIEWS			0x35e5
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_COMMON_VIEWS		0x35e6
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_FINDER			0x35e7
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_SEARCH_CRITERIA_FLAGS	0x660b
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_BEST_BODY_PROPTAG	0x6633
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_SUBTREE_CONTAINER	0x66fa
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_PASSWORD		0x67ff

#define LIBPFF_WRITE_STORE_ENTRY_TYPE_PROVIDER_FIRST		0x6600
#define LIBPFF_WRITE_STORE_ENTRY_TYPE_PROVIDER_LAST		0x67fe

/* The value types of the values of the message store
 */
#define LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT		0x0003
#define LIBPFF_WRITE_STORE_VALUE_TYPE_BOOLEAN			0x000b
#define LIBPFF_WRITE_STORE_VALUE_TYPE_STRING_UNICODE		0x001f
#define LIBPFF_WRITE_STORE_VALUE_TYPE_BINARY_DATA		0x0102

/* The flags of the valid folder mask, also see [MS-PST] 2.4.3.1
 */
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_IPM_SUB_TREE	0x00000001UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_INBOX		0x00000002UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_OUTBOX		0x00000004UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_WASTEBASKET	0x00000008UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_SENT_ITEMS		0x00000010UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_VIEWS		0x00000020UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_COMMON_VIEWS	0x00000040UL
#define LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_FINDER		0x00000080UL

/* The tags of the columns of the receive folder table
 */
#define LIBPFF_WRITE_STORE_COLUMN_TAG_MESSAGE_CLASS		0x001a001fUL
#define LIBPFF_WRITE_STORE_COLUMN_TAG_FOLDER_IDENTIFIER		0x66050003UL

/* The default display name: Personal Folders
 * in UTF-16 little-endian without end-of-string character
 */
static const uint8_t libpff_write_store_builder_display_name[ 32 ] = {
	'P', 0, 'e', 0, 'r', 0, 's', 0, 'o', 0, 'n', 0, 'a', 0, 'l', 0,
	' ', 0, 'F', 0, 'o', 0, 'l', 0, 'd', 0, 'e', 0, 'r', 0, 's', 0 };

/* The data of the search activity list of a newly created file
 * of a message store created by Outlook
 */
static const uint8_t libpff_write_store_builder_search_activity_list[ 4 ] = {
	0x23, 0x22, 0x00, 0x00 };

/* The data of the item identifier map without entries
 * Which is a heap-on-node with the client signature 0x9c, its user root
 * is an allocation that contains the heap identifier of the header of
 * a b-tree-on-heap with keys of 16 bytes and values of 4 bytes
 * The node is not described by [MS-PST], this is the data
 * of the node 0xc01 of a message store created by Outlook
 */
static const uint8_t libpff_write_store_builder_item_identifier_map[ 34 ] = {
	0x18, 0x00, 0xec, 0x9c, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
	0xb5, 0x10, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x10, 0x00,
	0x18, 0x00 };

/* Copies an entry identifier, also see [MS-PST] 2.4.3.2
 * Which consists of 4 bytes of flags (0), the record key of
 * the message store and the (node) identifier
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_copy_entry_identifier(
     const uint8_t *record_key,
     uint32_t identifier,
     uint8_t *entry_identifier,
     size_t entry_identifier_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_store_builder_copy_entry_identifier";

	if( record_key == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid record key.",
		 function );

		return( -1 );
	}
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
	if( entry_identifier_size < LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE )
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
	entry_identifier[ 0 ] = 0;
	entry_identifier[ 1 ] = 0;
	entry_identifier[ 2 ] = 0;
	entry_identifier[ 3 ] = 0;

	if( memory_copy(
	     &( entry_identifier[ 4 ] ),
	     record_key,
	     LIBPFF_WRITE_STORE_RECORD_KEY_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy record key.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 &( entry_identifier[ 20 ] ),
	 identifier );

	return( 1 );
}

/* Creates a (message) store builder
 * Make sure the value store is referencing, is set to NULL
 * The property set contains the values the library maintains and
 * the default display name and password, that can be replaced
 * The default receive folder is the root folder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_initialize(
     libpff_write_store_builder_t **store,
     const uint8_t *record_key,
     uint32_t ipm_sub_tree_identifier,
     uint32_t search_root_identifier,
     uint32_t deleted_items_identifier,
     uint32_t options,
     libcerror_error_t **error )
{
	uint8_t entry_identifier[ LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE ];
	uint8_t value_data[ 4 ]                    = { 0, 0, 0, 0 };

	libpff_write_property_set_t *property_set  = NULL;
	static char *function                      = "libpff_write_store_builder_initialize";

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
		 function );

		return( -1 );
	}
	if( *store != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid store value already set.",
		 function );

		return( -1 );
	}
	if( record_key == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid record key.",
		 function );

		return( -1 );
	}
	*store = memory_allocate_structure(
	          libpff_write_store_builder_t );

	if( *store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create store.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *store,
	     0,
	     sizeof( libpff_write_store_builder_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear store.",
		 function );

		memory_free(
		 *store );

		*store = NULL;

		return( -1 );
	}
	if( memory_copy(
	     ( *store )->record_key,
	     record_key,
	     LIBPFF_WRITE_STORE_RECORD_KEY_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy record key.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_initialize(
	     &( ( *store )->property_set ),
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
	property_set = ( *store )->property_set;

	/* The values are stored in the property context in the order they were first set
	 */
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_RECORD_KEY,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_BINARY_DATA,
	     record_key,
	     LIBPFF_WRITE_STORE_RECORD_KEY_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set record key.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_DISPLAY_NAME,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_STRING_UNICODE,
	     libpff_write_store_builder_display_name,
	     32,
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
	if( libpff_write_store_builder_copy_entry_identifier(
	     record_key,
	     ipm_sub_tree_identifier,
	     entry_identifier,
	     LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
		 "%s: unable to copy entry identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_IPM_SUB_TREE,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_BINARY_DATA,
	     entry_identifier,
	     LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set IPM sub tree entry identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_store_builder_copy_entry_identifier(
	     record_key,
	     search_root_identifier,
	     entry_identifier,
	     LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
		 "%s: unable to copy entry identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_FINDER,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_BINARY_DATA,
	     entry_identifier,
	     LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set finder entry identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_store_builder_copy_entry_identifier(
	     record_key,
	     deleted_items_identifier,
	     entry_identifier,
	     LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
		 "%s: unable to copy entry identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_WASTEBASKET,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_BINARY_DATA,
	     entry_identifier,
	     LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set wastebasket entry identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_VALID_FOLDER_MASK,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set valid folder mask.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_PASSWORD,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set password.",
		 function );

		goto on_error;
	}
	if( ( options & LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES ) != 0 )
	{
		if( libpff_write_property_set_set_value(
		     property_set,
		     NULL,
		     LIBPFF_WRITE_STORE_ENTRY_TYPE_REPLICATION_FLAGS,
		     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
		     value_data,
		     4,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set replication flags.",
			 function );

			goto on_error;
		}
		value_data[ 0 ] = 1;

		if( libpff_write_property_set_set_value(
		     property_set,
		     NULL,
		     LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_BEST_BODY_PROPTAG,
		     LIBPFF_WRITE_STORE_VALUE_TYPE_BOOLEAN,
		     value_data,
		     1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set value: 0x6633.",
			 function );

			goto on_error;
		}
		byte_stream_copy_from_uint32_little_endian(
		 value_data,
		 0x000e0011UL );

		if( libpff_write_property_set_set_value(
		     property_set,
		     NULL,
		     LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_SUBTREE_CONTAINER,
		     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
		     value_data,
		     4,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set value: 0x66fa.",
			 function );

			goto on_error;
		}
	}
	/* The receive folder of the empty message class always exists,
	 * also see [MS-PST] 2.4.5
	 */
	if( libpff_write_store_builder_set_receive_folder(
	     *store,
	     NULL,
	     0,
	     LIBPFF_WRITE_FOLDER_IDENTIFIER_ROOT,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set default receive folder.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *store != NULL )
	{
		libpff_write_store_builder_free(
		 store,
		 NULL );
	}
	return( -1 );
}

/* Frees a (message) store builder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_free(
     libpff_write_store_builder_t **store,
     libcerror_error_t **error )
{
	static char *function    = "libpff_write_store_builder_free";
	int receive_folder_index = 0;
	int result               = 1;

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
		 function );

		return( -1 );
	}
	if( *store != NULL )
	{
		if( ( *store )->receive_folders != NULL )
		{
			for( receive_folder_index = 0;
			     receive_folder_index < ( *store )->number_of_receive_folders;
			     receive_folder_index++ )
			{
				if( ( *store )->receive_folders[ receive_folder_index ].message_class != NULL )
				{
					memory_free(
					 ( *store )->receive_folders[ receive_folder_index ].message_class );
				}
			}
			memory_free(
			 ( *store )->receive_folders );
		}
		if( ( *store )->property_set != NULL )
		{
			if( libpff_write_property_set_free(
			     &( ( *store )->property_set ),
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
		 *store );

		*store = NULL;
	}
	return( result );
}

/* Sets a value
 * A value of the same entry type is replaced
 * The record key (0x0ff9), the IPM sub tree, finder and wastebasket entry
 * identifiers (0x35e0, 0x35e7, 0x35e3), the valid folder mask (0x35df),
 * the store state (0x340e) and the values of the message store provider
 * (0x6600 up to 0x67fe) are maintained by the library and not stored,
 * also see [MS-PST] 2.4.3.1
 * The display name (0x3001) must be an Unicode string, the outbox, sent items,
 * views and common views entry identifiers (0x35e2, 0x35e4, 0x35e5, 0x35e6)
 * binary data of the size of an entry identifier and the password (0x67ff)
 * a 32-bit integer
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_store_builder_set_value(
     libpff_write_store_builder_t *store,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_store_builder_set_value";
	uint16_t required_value_type = 0;

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
		 function );

		return( -1 );
	}
	if( store->property_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid store - missing property set.",
		 function );

		return( -1 );
	}
	if( ( entry_type >= LIBPFF_WRITE_STORE_ENTRY_TYPE_PROVIDER_FIRST )
	 && ( entry_type <= LIBPFF_WRITE_STORE_ENTRY_TYPE_PROVIDER_LAST ) )
	{
		return( 0 );
	}
	switch( entry_type )
	{
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_RECORD_KEY:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_STORE_STATE:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_VALID_FOLDER_MASK:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_IPM_SUB_TREE:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_WASTEBASKET:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_FINDER:
			return( 0 );

		case LIBPFF_WRITE_STORE_ENTRY_TYPE_DISPLAY_NAME:
			required_value_type = LIBPFF_WRITE_STORE_VALUE_TYPE_STRING_UNICODE;
			break;

		case LIBPFF_WRITE_STORE_ENTRY_TYPE_OUTBOX:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_SENT_ITEMS:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_VIEWS:
		case LIBPFF_WRITE_STORE_ENTRY_TYPE_COMMON_VIEWS:
			required_value_type = LIBPFF_WRITE_STORE_VALUE_TYPE_BINARY_DATA;

			if( value_data_size != LIBPFF_WRITE_STORE_ENTRY_IDENTIFIER_SIZE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: unsupported value data size: %" PRIzd " for entry type: 0x%04" PRIx16 ".",
				 function,
				 value_data_size,
				 entry_type );

				return( -1 );
			}
			break;

		case LIBPFF_WRITE_STORE_ENTRY_TYPE_PST_PASSWORD:
			required_value_type = LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT;
			break;

		default:
			break;
	}
	if( ( required_value_type != 0 )
	 && ( value_type != required_value_type ) )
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
	if( libpff_write_property_set_set_value(
	     store->property_set,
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

/* Sets the receive folder of a message class, also see [MS-PST] 2.4.5
 * The message class is an UTF-16 little-endian string without end-of-string
 * character, it is compared without regard to the case of ASCII letters
 * A message class consists of the characters 0x20 up to 0x7e and does not
 * start or end with a period or contain 2 successive periods, also see
 * [MS-OXCSTOR] 2.2.1.2.1.1, the Inbox Repair Tool removes the row of any
 * other message class
 * Setting a message class again replaces the folder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_set_receive_folder(
     libpff_write_store_builder_t *store,
     const uint8_t *message_class,
     size_t message_class_size,
     uint32_t folder_identifier,
     libcerror_error_t **error )
{
	libpff_write_receive_folder_t *receive_folder = NULL;
	uint8_t *message_class_copy                   = NULL;
	void *reallocation                            = NULL;
	static char *function                         = "libpff_write_store_builder_set_receive_folder";
	size_t data_offset                            = 0;
	uint16_t character1                           = 0;
	uint16_t character2                           = 0;
	int capacity                                  = 0;
	int receive_folder_index                      = 0;

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
		 function );

		return( -1 );
	}
	if( ( message_class == NULL )
	 && ( message_class_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid message class.",
		 function );

		return( -1 );
	}
	if( ( message_class_size > LIBPFF_WRITE_STORE_MAXIMUM_MESSAGE_CLASS_SIZE )
	 || ( ( message_class_size % 2 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid message class size value out of bounds.",
		 function );

		return( -1 );
	}
	for( data_offset = 0;
	     data_offset < message_class_size;
	     data_offset += 2 )
	{
		byte_stream_copy_to_uint16_little_endian(
		 &( message_class[ data_offset ] ),
		 character1 );

		if( ( character1 < 0x0020 )
		 || ( character1 > 0x007e )
		 || ( ( character1 == (uint16_t) '.' )
		  &&  ( ( data_offset == 0 )
		   ||   ( ( data_offset + 2 ) == message_class_size )
		   ||   ( character2 == (uint16_t) '.' ) ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported message class - invalid character at offset: %" PRIzd ".",
			 function,
			 data_offset );

			return( -1 );
		}
		character2 = character1;
	}
	if( ( folder_identifier & 0x1f ) != LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported folder identifier: 0x%08" PRIx32 ".",
		 function,
		 folder_identifier );

		return( -1 );
	}
	for( receive_folder_index = 0;
	     receive_folder_index < store->number_of_receive_folders;
	     receive_folder_index++ )
	{
		receive_folder = &( store->receive_folders[ receive_folder_index ] );

		if( receive_folder->message_class_size != message_class_size )
		{
			continue;
		}
		for( data_offset = 0;
		     data_offset < message_class_size;
		     data_offset += 2 )
		{
			byte_stream_copy_to_uint16_little_endian(
			 &( message_class[ data_offset ] ),
			 character1 );

			byte_stream_copy_to_uint16_little_endian(
			 &( receive_folder->message_class[ data_offset ] ),
			 character2 );

			if( ( character1 >= (uint16_t) 'A' )
			 && ( character1 <= (uint16_t) 'Z' ) )
			{
				character1 += (uint16_t) ( 'a' - 'A' );
			}
			if( ( character2 >= (uint16_t) 'A' )
			 && ( character2 <= (uint16_t) 'Z' ) )
			{
				character2 += (uint16_t) ( 'a' - 'A' );
			}
			if( character1 != character2 )
			{
				break;
			}
		}
		if( data_offset >= message_class_size )
		{
			receive_folder->folder_identifier = folder_identifier;

			return( 1 );
		}
	}
	if( store->number_of_receive_folders >= LIBPFF_WRITE_STORE_MAXIMUM_NUMBER_OF_RECEIVE_FOLDERS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of receive folders value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( message_class_size > 0 )
	{
		message_class_copy = (uint8_t *) memory_allocate(
		                                  sizeof( uint8_t ) * message_class_size );

		if( message_class_copy == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create message class.",
			 function );

			goto on_error;
		}
		if( memory_copy(
		     message_class_copy,
		     message_class,
		     message_class_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy message class.",
			 function );

			goto on_error;
		}
	}
	if( store->number_of_receive_folders >= store->receive_folders_capacity )
	{
		capacity = ( store->receive_folders_capacity == 0 ) ? 4 : store->receive_folders_capacity * 2;

		reallocation = memory_reallocate(
		                store->receive_folders,
		                sizeof( libpff_write_receive_folder_t ) * (size_t) capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize receive folders.",
			 function );

			goto on_error;
		}
		store->receive_folders          = (libpff_write_receive_folder_t *) reallocation;
		store->receive_folders_capacity = capacity;
	}
	receive_folder = &( store->receive_folders[ store->number_of_receive_folders ] );

	receive_folder->message_class      = message_class_copy;
	receive_folder->message_class_size = message_class_size;
	receive_folder->folder_identifier  = folder_identifier;

	store->number_of_receive_folders += 1;
	store->receive_folders_data_size += (size64_t) message_class_size;

	return( 1 );

on_error:
	if( message_class_copy != NULL )
	{
		memory_free(
		 message_class_copy );
	}
	return( -1 );
}

/* Retrieves the valid folder mask, also see [MS-PST] 2.4.3.1
 * The IPM sub tree, wastebasket and finder flags are always set, the outbox,
 * sent items, views and common views flags if the corresponding entry
 * identifier was set and the inbox flag if the receive folder of the empty
 * message class or of the message class IPM is not the root folder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_get_valid_folder_mask(
     libpff_write_store_builder_t *store,
     uint32_t *valid_folder_mask,
     libcerror_error_t **error )
{
	static const uint16_t entry_types[ 4 ] = {
		LIBPFF_WRITE_STORE_ENTRY_TYPE_OUTBOX,
		LIBPFF_WRITE_STORE_ENTRY_TYPE_SENT_ITEMS,
		LIBPFF_WRITE_STORE_ENTRY_TYPE_VIEWS,
		LIBPFF_WRITE_STORE_ENTRY_TYPE_COMMON_VIEWS };

	static const uint32_t flags[ 4 ] = {
		LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_OUTBOX,
		LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_SENT_ITEMS,
		LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_VIEWS,
		LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_COMMON_VIEWS };

	libpff_write_receive_folder_t *receive_folder = NULL;
	const uint8_t *message_class                  = NULL;
	const uint8_t *value_data                     = NULL;
	static char *function                         = "libpff_write_store_builder_get_valid_folder_mask";
	size_t value_data_size                        = 0;
	uint32_t safe_valid_folder_mask               = 0;
	uint16_t value_type                           = 0;
	int entry_index                               = 0;
	int is_inbox                                  = 0;
	int receive_folder_index                      = 0;
	int result                                    = 0;

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
		 function );

		return( -1 );
	}
	if( valid_folder_mask == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid valid folder mask.",
		 function );

		return( -1 );
	}
	safe_valid_folder_mask = LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_IPM_SUB_TREE
	                       | LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_WASTEBASKET
	                       | LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_FINDER;

	for( entry_index = 0;
	     entry_index < 4;
	     entry_index++ )
	{
		result = libpff_write_property_set_get_value(
		          store->property_set,
		          entry_types[ entry_index ],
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
			 entry_types[ entry_index ] );

			return( -1 );
		}
		else if( result != 0 )
		{
			safe_valid_folder_mask |= flags[ entry_index ];
		}
	}
	for( receive_folder_index = 0;
	     receive_folder_index < store->number_of_receive_folders;
	     receive_folder_index++ )
	{
		receive_folder = &( store->receive_folders[ receive_folder_index ] );
		message_class  = receive_folder->message_class;
		is_inbox       = 0;

		if( receive_folder->message_class_size == 0 )
		{
			is_inbox = 1;
		}
		else if( ( receive_folder->message_class_size == 6 )
		      && ( ( message_class[ 0 ] == (uint8_t) 'I' ) || ( message_class[ 0 ] == (uint8_t) 'i' ) )
		      && ( message_class[ 1 ] == 0 )
		      && ( ( message_class[ 2 ] == (uint8_t) 'P' ) || ( message_class[ 2 ] == (uint8_t) 'p' ) )
		      && ( message_class[ 3 ] == 0 )
		      && ( ( message_class[ 4 ] == (uint8_t) 'M' ) || ( message_class[ 4 ] == (uint8_t) 'm' ) )
		      && ( message_class[ 5 ] == 0 ) )
		{
			is_inbox = 1;
		}
		if( ( is_inbox != 0 )
		 && ( receive_folder->folder_identifier != LIBPFF_WRITE_FOLDER_IDENTIFIER_ROOT ) )
		{
			safe_valid_folder_mask |= LIBPFF_WRITE_STORE_VALID_FOLDER_FLAG_INBOX;
		}
	}
	*valid_folder_mask = safe_valid_folder_mask;

	return( 1 );
}

/* Writes a property set as the property context of a node and adds the node
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_write_property_context(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint32_t identifier,
     uint32_t parent_identifier,
     libcerror_error_t **error )
{
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	static char *function                       = "libpff_write_store_builder_write_property_context";
	uint64_t data_identifier                    = 0;
	uint64_t sub_nodes_identifier               = 0;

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
	     property_set,
	     ndb,
	     NULL,
	     sub_node_tree,
	     0,
	     &data_identifier,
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
	if( libpff_write_ndb_add_node(
	     ndb,
	     identifier,
	     parent_identifier,
	     data_identifier,
	     sub_nodes_identifier,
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

/* Writes the table templates, also see [MS-PST] 2.7.1
 * Which are tables without rows, every template is a block of its own
 * The outgoing queue table (0x64c) and the table templates 0x6b6, 0x6d7
 * and 0x6f8 are written as well, these are not described by [MS-PST] but
 * the Inbox Repair Tool reports a file without them ("Missing the outgoing
 * queue", "Missing template")
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_write_templates(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	static const uint32_t identifiers[ 10 ] = {
		LIBPFF_WRITE_STORE_IDENTIFIER_HIERARCHY_TEMPLATE,
		LIBPFF_WRITE_STORE_IDENTIFIER_CONTENTS_TEMPLATE,
		LIBPFF_WRITE_STORE_IDENTIFIER_ASSOCIATED_TEMPLATE,
		LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_CONTENTS_TEMPLATE,
		LIBPFF_WRITE_STORE_IDENTIFIER_RECIPIENTS_TEMPLATE,
		LIBPFF_WRITE_STORE_IDENTIFIER_ATTACHMENTS_TEMPLATE,
		LIBPFF_WRITE_STORE_IDENTIFIER_OUTGOING_QUEUE,
		LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_TEMPLATE_16,
		LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_TEMPLATE_17,
		LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_TEMPLATE_18 };

	static const int template_types[ 10 ] = {
		LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,
		LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,
		LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS,
		LIBPFF_WRITE_TABLE_TEMPLATE_SEARCH_CONTENTS,
		LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,
		LIBPFF_WRITE_TABLE_TEMPLATE_ATTACHMENTS,
		LIBPFF_WRITE_TABLE_TEMPLATE_OUTGOING_QUEUE,
		LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_16,
		LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_17,
		LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_18 };

	static char *function    = "libpff_write_store_builder_write_templates";
	uint64_t data_identifier = 0;
	int number_of_templates  = 10;
	int template_index       = 0;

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
	for( template_index = 0;
	     template_index < number_of_templates;
	     template_index++ )
	{
		if( libpff_write_folder_builder_write_empty_table(
		     ndb,
		     template_types[ template_index ],
		     &data_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write template: 0x%08" PRIx32 ".",
			 function,
			 identifiers[ template_index ] );

			return( -1 );
		}
		if( libpff_write_ndb_add_node(
		     ndb,
		     identifiers[ template_index ],
		     0,
		     data_identifier,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add node: 0x%08" PRIx32 ".",
			 function,
			 identifiers[ template_index ] );

			return( -1 );
		}
	}
	return( 1 );
}

/* Writes the internal nodes Outlook creates in every message store
 * Which are not described by [MS-PST] but the Inbox Repair Tool reports
 * a file without them:
 * the item identifier map (0xc01, "HMP not found"), which maps the 16-byte
 * item identifiers of the folders and messages (0x0e30) to their (node)
 * identifiers and has no entries since no such identifiers are written
 * the update queue (0xec1, "Search folder (nid=EC1) missing update queue"),
 * a node without data unless search update descriptors are pending
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_write_internal_nodes(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	static char *function    = "libpff_write_store_builder_write_internal_nodes";
	uint64_t data_identifier = 0;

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
	if( libpff_write_ndb_write_block(
	     ndb,
	     NULL,
	     libpff_write_store_builder_item_identifier_map,
	     34,
	     0,
	     &data_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write item identifier map.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_ITEM_IDENTIFIER_MAP,
	     0,
	     data_identifier,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add item identifier map node.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_INTERNAL_UPDATE_QUEUE,
	     0,
	     0,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add update queue node.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Writes the nodes of the search, also see [MS-PST] 2.4.8 and 2.7.1
 * Which are the search management queue (0x1e1), the search activity list (0x201),
 * the search folder (0x2223), the search domain object (0x261) and the search
 * update queue (0x2226), search criteria (0x2227) and search contents table
 * (0x2230) of the search folder
 * The nodes [MS-PST] 2.7.1 does not list and a search activity list with
 * the search folder are written as well: the Inbox Repair Tool reports
 * a file without them
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_write_search_nodes(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	uint8_t value_data[ 4 ]                   = { 0, 0, 0, 0 };

	libpff_write_property_set_t *property_set = NULL;
	static char *function                     = "libpff_write_store_builder_write_search_nodes";
	uint64_t data_identifier                  = 0;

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
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_MANAGEMENT_QUEUE,
	     0,
	     0,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add search management queue node.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_write_block(
	     ndb,
	     NULL,
	     libpff_write_store_builder_search_activity_list,
	     4,
	     0,
	     &data_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write search activity list.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_ACTIVITY_LIST,
	     0,
	     data_identifier,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add search activity list node.",
		 function );

		goto on_error;
	}
	/* The search folder
	 */
	if( libpff_write_property_set_initialize(
	     &property_set,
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
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     0x3001,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_STRING_UNICODE,
	     libpff_write_folder_builder_search_folder_name,
	     LIBPFF_WRITE_FOLDER_SEARCH_FOLDER_NAME_SIZE,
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
	     property_set,
	     NULL,
	     0x3602,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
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
	     property_set,
	     NULL,
	     0x3603,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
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
	     property_set,
	     NULL,
	     0x360a,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_BOOLEAN,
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
	if( libpff_write_store_builder_write_property_context(
	     property_set,
	     ndb,
	     LIBPFF_WRITE_FOLDER_IDENTIFIER_SEARCH_FOLDER,
	     LIBPFF_WRITE_FOLDER_IDENTIFIER_ROOT,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write search folder.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_free(
	     &property_set,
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

		goto on_error;
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_DOMAIN_OBJECT,
	     0,
	     0,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add search domain object node.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_UPDATE_QUEUE,
	     0,
	     0,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add search update queue node.",
		 function );

		goto on_error;
	}
	/* The search criteria
	 */
	if( libpff_write_property_set_initialize(
	     &property_set,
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
	if( libpff_write_property_set_set_value(
	     property_set,
	     NULL,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_SEARCH_CRITERIA_FLAGS,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set search criteria flags.",
		 function );

		goto on_error;
	}
	if( libpff_write_store_builder_write_property_context(
	     property_set,
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_CRITERIA,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write search criteria.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_free(
	     &property_set,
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

		goto on_error;
	}
	/* The search contents table
	 */
	if( libpff_write_folder_builder_write_empty_table(
	     ndb,
	     LIBPFF_WRITE_TABLE_TEMPLATE_SEARCH_CONTENTS,
	     &data_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write search contents table.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_SEARCH_CONTENTS,
	     0,
	     data_identifier,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add search contents table node.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	return( -1 );
}

/* Writes the receive folder table and adds its node, also see [MS-PST] 2.4.5
 * The row identifiers are 1, 2, 3 and so on in the order the message
 * classes were first set, the empty message class is a value without data
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_write_receive_folder_table(
     libpff_write_store_builder_t *store,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	libpff_write_cell_t cells[ 2 ];
	uint8_t folder_identifier_data[ 4 ];

	libpff_write_column_set_t *column_set         = NULL;
	libpff_write_receive_folder_t *receive_folder = NULL;
	libpff_write_table_context_t *table_context   = NULL;
	static char *function                         = "libpff_write_store_builder_write_receive_folder_table";
	uint64_t data_identifier                      = 0;
	uint64_t sub_nodes_identifier                 = 0;
	uint32_t row_version                          = 0;
	int receive_folder_index                      = 0;

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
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
	     LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,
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
	for( receive_folder_index = 0;
	     receive_folder_index < store->number_of_receive_folders;
	     receive_folder_index++ )
	{
		receive_folder = &( store->receive_folders[ receive_folder_index ] );

		byte_stream_copy_from_uint32_little_endian(
		 folder_identifier_data,
		 receive_folder->folder_identifier );

		cells[ 0 ].tag       = LIBPFF_WRITE_STORE_COLUMN_TAG_MESSAGE_CLASS;
		cells[ 0 ].data      = receive_folder->message_class;
		cells[ 0 ].data_size = receive_folder->message_class_size;
		cells[ 1 ].tag       = LIBPFF_WRITE_STORE_COLUMN_TAG_FOLDER_IDENTIFIER;
		cells[ 1 ].data      = folder_identifier_data;
		cells[ 1 ].data_size = 4;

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
		     (uint32_t) ( receive_folder_index + 1 ),
		     row_version,
		     cells,
		     2,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append row: %d.",
			 function,
			 receive_folder_index + 1 );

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
	if( libpff_write_ndb_add_node(
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_RECEIVE_FOLDERS,
	     0,
	     data_identifier,
	     sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add receive folder table node.",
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

/* Writes the message store: the nodes of the search, the internal nodes,
 * the receive folder table and the property context of the message store
 * with the valid folder mask
 * Returns 1 if successful or -1 on error
 */
int libpff_write_store_builder_write(
     libpff_write_store_builder_t *store,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	uint8_t value_data[ 4 ];

	static char *function      = "libpff_write_store_builder_write";
	uint32_t valid_folder_mask = 0;

	if( store == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid store.",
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
	if( libpff_write_store_builder_write_search_nodes(
	     ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write search nodes.",
		 function );

		return( -1 );
	}
	if( libpff_write_store_builder_write_internal_nodes(
	     ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write internal nodes.",
		 function );

		return( -1 );
	}
	if( libpff_write_store_builder_write_receive_folder_table(
	     store,
	     ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write receive folder table.",
		 function );

		return( -1 );
	}
	if( libpff_write_store_builder_get_valid_folder_mask(
	     store,
	     &valid_folder_mask,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve valid folder mask.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 valid_folder_mask );

	if( libpff_write_property_set_set_value(
	     store->property_set,
	     ndb,
	     LIBPFF_WRITE_STORE_ENTRY_TYPE_VALID_FOLDER_MASK,
	     LIBPFF_WRITE_STORE_VALUE_TYPE_INTEGER_32BIT,
	     value_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set valid folder mask.",
		 function );

		return( -1 );
	}
	if( libpff_write_store_builder_write_property_context(
	     store->property_set,
	     ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_MESSAGE_STORE,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write message store.",
		 function );

		return( -1 );
	}
	return( 1 );
}

