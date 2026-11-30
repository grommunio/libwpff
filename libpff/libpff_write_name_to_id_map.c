/*
 * Write name to id map functions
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

#include "libpff_checksum.h"
#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_mapi.h"
#include "libpff_write_definitions.h"
#include "libpff_write_name_to_id_map.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_context.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_transaction.h"

/* The initial number of slots of the lookup table
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_LOOKUP_TABLE_SIZE	128

/* The initial capacities
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_ENTRIES_CAPACITY	64
#define LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_GUID_STREAM_CAPACITY	256
#define LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_STRING_STREAM_CAPACITY	1024

/* The maximum size of the string stream
 * Which is the size of the maximum number of string names of the maximum size
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_MAXIMUM_STRING_STREAM_SIZE \
	( (size_t) LIBPFF_WRITE_MAXIMUM_NAMED_PROPERTIES * ( 4 + LIBPFF_WRITE_NAME_TO_ID_MAP_MAXIMUM_NAME_SIZE ) )

/* The GUID of the property set PS_MAPI,
 * which is {00020328-0000-0000-C000-000000000046}
 */
const uint8_t libpff_write_name_to_id_map_guid_mapi[ 16 ] = {
	0x28, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

/* The GUID of the property set PS_PUBLIC_STRINGS,
 * which is {00020329-0000-0000-C000-000000000046}
 */
const uint8_t libpff_write_name_to_id_map_guid_public_strings[ 16 ] = {
	0x29, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

/* The GUIDs of the default entries
 */
enum LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUIDS
{
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_PUBLIC_STRINGS,
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_INTERNET_HEADERS,
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_MESSAGING,
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_SHARING,
	LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_TASK,
	LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_DEFAULT_GUIDS
};

const uint8_t libpff_write_name_to_id_map_default_guids[ LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_DEFAULT_GUIDS ][ 16 ] = {
	/* PS_PUBLIC_STRINGS {00020329-0000-0000-C000-000000000046} */
	{ 0x29, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 },
	/* PSETID_Appointment {00062002-0000-0000-C000-000000000046} */
	{ 0x02, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 },
	/* PS_INTERNET_HEADERS {00020386-0000-0000-C000-000000000046} */
	{ 0x86, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 },
	/* PSETID_Common {00062008-0000-0000-C000-000000000046} */
	{ 0x08, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 },
	/* PSETID_Messaging {41F28F13-83F4-4114-A584-EEDB5A6B0BFF} */
	{ 0x13, 0x8f, 0xf2, 0x41, 0xf4, 0x83, 0x14, 0x41, 0xa5, 0x84, 0xee, 0xdb, 0x5a, 0x6b, 0x0b, 0xff },
	/* PSETID_Sharing {00062014-0000-0000-C000-000000000046} */
	{ 0x14, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 },
	/* PSETID_Task {00062003-0000-0000-C000-000000000046} */
	{ 0x03, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 } };

typedef struct libpff_write_name_to_id_map_default_entry libpff_write_name_to_id_map_default_entry_t;

struct libpff_write_name_to_id_map_default_entry
{
	/* The index of the GUID in the GUIDs of the default entries
	 */
	uint8_t guid;

	/* The numeric name
	 * Which is only used if the string name is NULL
	 */
	uint32_t number;

	/* The string name
	 * Which consists of 7-bit ASCII characters
	 */
	const char *name;
};

/* The default entries
 * Which are the named properties of an empty file created by Outlook, in
 * the same order, so that they have the same entry types: 0x8000 to 0x8022
 */
const libpff_write_name_to_id_map_default_entry_t libpff_write_name_to_id_map_default_entries[ LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_DEFAULT_ENTRIES ] = {
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8205, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8223, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8231, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8216, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x820d, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x820e, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8235, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8236, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_APPOINTMENT,      0x8233, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_INTERNET_HEADERS, 0,      "content-class" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_PUBLIC_STRINGS,   0,      "DRMLicense" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_INTERNET_HEADERS, 0,      "x-cr-hashedpuzzle" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_INTERNET_HEADERS, 0,      "x-cr-puzzleid" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8580, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8581, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_PUBLIC_STRINGS,   0,      "urn:schemas-microsoft-com:office:outlook#storetypeprivate" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8510, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8578, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_MESSAGING,        0,      "IsMentioned" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_PUBLIC_STRINGS,   0,      "Keywords" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_SHARING,          0x8f05, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8514, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_SHARING,          0x8f07, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8503, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x85a8, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8502, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_TASK,             0x8104, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_TASK,             0x8105, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_TASK,             0x811c, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_INTERNET_HEADERS, 0,      "x-ms-exchange-organization-authdomain" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_PUBLIC_STRINGS,   0,      "DoNotForward" },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8570, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_TASK,             0x8101, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x85e0, NULL },
	{ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_COMMON,           0x8552, NULL } };

/* Determines the slot of the lookup table to start the search
 * for an entry with
 */
#define libpff_write_name_to_id_map_get_first_lookup_slot( lookup_slot, guid_and_kind, hash_base, lookup_table_size ) \
	lookup_slot  = (uint32_t) hash_base ^ ( (uint32_t) guid_and_kind * 0x9e3779b1UL ); \
	lookup_slot ^= lookup_slot >> 15; \
	lookup_slot *= 0x85ebca6bUL; \
	lookup_slot ^= lookup_slot >> 13; \
	lookup_slot &= (uint32_t) lookup_table_size - 1;

/* Creates a name to id map that contains the default entries
 * Make sure the value name_to_id_map is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_initialize(
     libpff_write_name_to_id_map_t **name_to_id_map,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_name_to_id_map_initialize";

	if( libpff_write_name_to_id_map_initialize_empty(
	     name_to_id_map,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create name to id map.",
		 function );

		return( -1 );
	}
	if( libpff_write_name_to_id_map_add_default_entries(
	     *name_to_id_map,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add default entries.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	libpff_write_name_to_id_map_free(
	 name_to_id_map,
	 NULL );

	return( -1 );
}

/* Creates a name to id map without entries
 * Make sure the value name_to_id_map is referencing, is set to NULL
 * Note that a name to id map without entries or without a GUID in
 * the GUID stream cannot be written, the name to id map of a file is
 * created with libpff_write_name_to_id_map_initialize
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_initialize_empty(
     libpff_write_name_to_id_map_t **name_to_id_map,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_name_to_id_map_initialize_empty";

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( *name_to_id_map != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid name to id map value already set.",
		 function );

		return( -1 );
	}
	*name_to_id_map = memory_allocate_structure(
	                   libpff_write_name_to_id_map_t );

	if( *name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create name to id map.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *name_to_id_map,
	     0,
	     sizeof( libpff_write_name_to_id_map_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear name to id map.",
		 function );

		memory_free(
		 *name_to_id_map );

		*name_to_id_map = NULL;

		return( -1 );
	}
	( *name_to_id_map )->lookup_table = (int *) memory_allocate(
	                                             sizeof( int ) * LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_LOOKUP_TABLE_SIZE );

	if( ( *name_to_id_map )->lookup_table == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create lookup table.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     ( *name_to_id_map )->lookup_table,
	     0,
	     sizeof( int ) * LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_LOOKUP_TABLE_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear lookup table.",
		 function );

		goto on_error;
	}
	( *name_to_id_map )->lookup_table_size = LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_LOOKUP_TABLE_SIZE;

	return( 1 );

on_error:
	if( *name_to_id_map != NULL )
	{
		if( ( *name_to_id_map )->lookup_table != NULL )
		{
			memory_free(
			 ( *name_to_id_map )->lookup_table );
		}
		memory_free(
		 *name_to_id_map );

		*name_to_id_map = NULL;
	}
	return( -1 );
}

/* Frees a name to id map
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_free(
     libpff_write_name_to_id_map_t **name_to_id_map,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_name_to_id_map_free";

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( *name_to_id_map != NULL )
	{
		if( ( *name_to_id_map )->entries != NULL )
		{
			memory_free(
			 ( *name_to_id_map )->entries );
		}
		if( ( *name_to_id_map )->guid_stream != NULL )
		{
			memory_free(
			 ( *name_to_id_map )->guid_stream );
		}
		if( ( *name_to_id_map )->string_stream != NULL )
		{
			memory_free(
			 ( *name_to_id_map )->string_stream );
		}
		if( ( *name_to_id_map )->lookup_table != NULL )
		{
			memory_free(
			 ( *name_to_id_map )->lookup_table );
		}
		memory_free(
		 *name_to_id_map );

		*name_to_id_map = NULL;
	}
	return( 1 );
}

/* Adds the default entries to a name to id map
 * An entry that already exists is not added again
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_add_default_entries(
     libpff_write_name_to_id_map_t *name_to_id_map,
     libcerror_error_t **error )
{
	uint8_t utf16le_name[ 128 ];

	const libpff_write_name_to_id_map_default_entry_t *default_entry = NULL;
	static char *function                                            = "libpff_write_name_to_id_map_add_default_entries";
	size_t name_index                                                = 0;
	uint32_t entry_type                                              = 0;
	int entry_index                                                  = 0;
	int result                                                       = 0;

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	for( entry_index = 0;
	     entry_index < LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_DEFAULT_ENTRIES;
	     entry_index++ )
	{
		default_entry = &( libpff_write_name_to_id_map_default_entries[ entry_index ] );

		if( default_entry->name == NULL )
		{
			result = libpff_write_name_to_id_map_add_by_number(
			          name_to_id_map,
			          libpff_write_name_to_id_map_default_guids[ default_entry->guid ],
			          default_entry->number,
			          &entry_type,
			          error );
		}
		else
		{
			for( name_index = 0;
			     default_entry->name[ name_index ] != 0;
			     name_index++ )
			{
				if( name_index >= ( sizeof( utf16le_name ) / 2 ) )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
					 "%s: invalid default entry: %d - name size value out of bounds.",
					 function,
					 entry_index );

					return( -1 );
				}
				utf16le_name[ name_index * 2 ]         = (uint8_t) default_entry->name[ name_index ];
				utf16le_name[ ( name_index * 2 ) + 1 ] = 0;
			}
			result = libpff_write_name_to_id_map_add_by_name(
			          name_to_id_map,
			          libpff_write_name_to_id_map_default_guids[ default_entry->guid ],
			          utf16le_name,
			          name_index * 2,
			          &entry_type,
			          error );
		}
		if( result != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add default entry: %d.",
			 function,
			 entry_index );

			return( -1 );
		}
	}
	return( 1 );
}

/* Retrieves the number of entries
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_get_number_of_entries(
     libpff_write_name_to_id_map_t *name_to_id_map,
     int *number_of_entries,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_name_to_id_map_get_number_of_entries";

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( number_of_entries == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of entries.",
		 function );

		return( -1 );
	}
	*number_of_entries = name_to_id_map->number_of_entries;

	return( 1 );
}

/* Retrieves the size of the memory used by a name to id map
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_get_memory_usage(
     libpff_write_name_to_id_map_t *name_to_id_map,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_name_to_id_map_get_memory_usage";

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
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
	*memory_usage = (size64_t) sizeof( libpff_write_name_to_id_map_t )
	              + ( (size64_t) name_to_id_map->entries_capacity * sizeof( libpff_write_named_property_t ) )
	              + (size64_t) name_to_id_map->guid_stream_capacity
	              + (size64_t) name_to_id_map->string_stream_capacity
	              + ( (size64_t) name_to_id_map->lookup_table_size * sizeof( int ) );

	return( 1 );
}

/* Retrieves the identifier (wGuid) of a GUID
 * Returns 1 if successful, 0 if the GUID is not stored in the GUID stream or -1 on error
 */
int libpff_write_name_to_id_map_get_guid_index(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     uint16_t *guid_index,
     libcerror_error_t **error )
{
	static char *function     = "libpff_write_name_to_id_map_get_guid_index";
	size_t guid_stream_offset = 0;

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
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
	if( guid_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid GUID index.",
		 function );

		return( -1 );
	}
	if( memory_compare(
	     guid_data,
	     libpff_write_name_to_id_map_guid_mapi,
	     16 ) == 0 )
	{
		*guid_index = LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_MAPI;

		return( 1 );
	}
	if( memory_compare(
	     guid_data,
	     libpff_write_name_to_id_map_guid_public_strings,
	     16 ) == 0 )
	{
		*guid_index = LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_PUBLIC_STRINGS;

		return( 1 );
	}
	/* The number of different GUIDs is small in practice
	 */
	for( guid_stream_offset = 0;
	     guid_stream_offset < name_to_id_map->guid_stream_size;
	     guid_stream_offset += 16 )
	{
		if( memory_compare(
		     guid_data,
		     &( name_to_id_map->guid_stream[ guid_stream_offset ] ),
		     16 ) == 0 )
		{
			*guid_index = (uint16_t) ( LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_FIRST_IN_STREAM + ( guid_stream_offset / 16 ) );

			return( 1 );
		}
	}
	return( 0 );
}

/* Searches the lookup table for an entry
 * The name must be NULL for a numeric name, in which case the hash base
 * is the numeric name
 * If the entry does not exist the lookup slot is set to the unused slot
 * the entry should be stored in
 * Returns 1 if successful, 0 if no such entry or -1 on error
 */
int libpff_write_name_to_id_map_get_lookup_slot(
     libpff_write_name_to_id_map_t *name_to_id_map,
     uint16_t guid_and_kind,
     uint32_t hash_base,
     const uint8_t *utf16le_name,
     size_t utf16le_name_size,
     int *lookup_slot,
     int *entry_index,
     libcerror_error_t **error )
{
	const libpff_write_named_property_t *named_property = NULL;
	const uint8_t *string_data                          = NULL;
	static char *function                               = "libpff_write_name_to_id_map_get_lookup_slot";
	uint32_t safe_lookup_slot                           = 0;
	uint32_t string_size                                = 0;
	int number_of_slots                                 = 0;
	int safe_entry_index                                = 0;

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( ( name_to_id_map->lookup_table == NULL )
	 || ( name_to_id_map->lookup_table_size <= 0 )
	 || ( ( name_to_id_map->lookup_table_size & ( name_to_id_map->lookup_table_size - 1 ) ) != 0 )
	 || ( name_to_id_map->number_of_entries >= name_to_id_map->lookup_table_size ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid name to id map - lookup table value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( ( guid_and_kind & 0x0001 ) != 0 )
	 && ( utf16le_name == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 little-endian name.",
		 function );

		return( -1 );
	}
	if( lookup_slot == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid lookup slot.",
		 function );

		return( -1 );
	}
	if( entry_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entry index.",
		 function );

		return( -1 );
	}
	libpff_write_name_to_id_map_get_first_lookup_slot(
	 safe_lookup_slot,
	 guid_and_kind,
	 hash_base,
	 name_to_id_map->lookup_table_size );

	/* The lookup table always has unused slots
	 */
	for( number_of_slots = 0;
	     number_of_slots < name_to_id_map->lookup_table_size;
	     number_of_slots++ )
	{
		safe_entry_index = name_to_id_map->lookup_table[ safe_lookup_slot ];

		if( safe_entry_index == 0 )
		{
			*lookup_slot = (int) safe_lookup_slot;

			return( 0 );
		}
		safe_entry_index -= 1;

		if( ( safe_entry_index < 0 )
		 || ( safe_entry_index >= name_to_id_map->number_of_entries ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid lookup table - entry index value out of bounds.",
			 function );

			return( -1 );
		}
		named_property = &( name_to_id_map->entries[ safe_entry_index ] );

		if( ( named_property->guid_and_kind == guid_and_kind )
		 && ( named_property->hash_base == hash_base ) )
		{
			if( ( guid_and_kind & 0x0001 ) == 0 )
			{
				break;
			}
			if( ( (size_t) named_property->value > name_to_id_map->string_stream_size )
			 || ( ( name_to_id_map->string_stream_size - named_property->value ) < 4 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid entry: %d - string offset value out of bounds.",
				 function,
				 safe_entry_index );

				return( -1 );
			}
			string_data = &( name_to_id_map->string_stream[ named_property->value ] );

			byte_stream_copy_to_uint32_little_endian(
			 string_data,
			 string_size );

			string_data += 4;

			if( (size_t) string_size > ( name_to_id_map->string_stream_size - named_property->value - 4 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid entry: %d - string size value out of bounds.",
				 function,
				 safe_entry_index );

				return( -1 );
			}
			if( ( (size_t) string_size == utf16le_name_size )
			 && ( memory_compare(
			       string_data,
			       utf16le_name,
			       utf16le_name_size ) == 0 ) )
			{
				break;
			}
		}
		safe_lookup_slot = ( safe_lookup_slot + 1 ) & ( (uint32_t) name_to_id_map->lookup_table_size - 1 );
	}
	if( number_of_slots >= name_to_id_map->lookup_table_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid lookup table - missing unused slot.",
		 function );

		return( -1 );
	}
	*lookup_slot = (int) safe_lookup_slot;
	*entry_index = safe_entry_index;

	return( 1 );
}

/* Makes sure the name to id map can store a number of entries and
 * GUID and string streams of a certain size without further allocations
 * On error the name to id map is not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_reserve(
     libpff_write_name_to_id_map_t *name_to_id_map,
     int number_of_entries,
     size_t guid_stream_size,
     size_t string_stream_size,
     libcerror_error_t **error )
{
	const libpff_write_named_property_t *named_property = NULL;
	int *lookup_table                                   = NULL;
	void *reallocation                                  = NULL;
	static char *function                               = "libpff_write_name_to_id_map_reserve";
	size_t capacity                                     = 0;
	uint32_t lookup_slot                                = 0;
	int entries_capacity                                = 0;
	int entry_index                                     = 0;
	int lookup_table_size                               = 0;

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( ( number_of_entries < 0 )
	 || ( number_of_entries > (int) LIBPFF_WRITE_MAXIMUM_NAMED_PROPERTIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( guid_stream_size > ( (size_t) 16 * ( LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_MAXIMUM - LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_FIRST_IN_STREAM + 1 ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid GUID stream size value out of bounds.",
		 function );

		return( -1 );
	}
	if( string_stream_size > LIBPFF_WRITE_NAME_TO_ID_MAP_MAXIMUM_STRING_STREAM_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid string stream size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( name_to_id_map->lookup_table == NULL )
	 || ( name_to_id_map->lookup_table_size <= 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid name to id map - missing lookup table.",
		 function );

		return( -1 );
	}
	/* Every reallocation leaves the name to id map in a consistent state,
	 * the lookup table is replaced last since it is the only step
	 * that changes more than a capacity
	 */
	if( number_of_entries > name_to_id_map->entries_capacity )
	{
		entries_capacity = name_to_id_map->entries_capacity;

		if( entries_capacity == 0 )
		{
			entries_capacity = LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_ENTRIES_CAPACITY;
		}
		while( entries_capacity < number_of_entries )
		{
			entries_capacity *= 2;
		}
		reallocation = memory_reallocate(
		                name_to_id_map->entries,
		                sizeof( libpff_write_named_property_t ) * (size_t) entries_capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize entries.",
			 function );

			return( -1 );
		}
		name_to_id_map->entries          = (libpff_write_named_property_t *) reallocation;
		name_to_id_map->entries_capacity = entries_capacity;
	}
	if( guid_stream_size > name_to_id_map->guid_stream_capacity )
	{
		capacity = name_to_id_map->guid_stream_capacity;

		if( capacity == 0 )
		{
			capacity = LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_GUID_STREAM_CAPACITY;
		}
		while( capacity < guid_stream_size )
		{
			capacity *= 2;
		}
		reallocation = memory_reallocate(
		                name_to_id_map->guid_stream,
		                capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize GUID stream.",
			 function );

			return( -1 );
		}
		name_to_id_map->guid_stream          = (uint8_t *) reallocation;
		name_to_id_map->guid_stream_capacity = capacity;
	}
	if( string_stream_size > name_to_id_map->string_stream_capacity )
	{
		capacity = name_to_id_map->string_stream_capacity;

		if( capacity == 0 )
		{
			capacity = LIBPFF_WRITE_NAME_TO_ID_MAP_INITIAL_STRING_STREAM_CAPACITY;
		}
		while( capacity < string_stream_size )
		{
			capacity *= 2;
		}
		reallocation = memory_reallocate(
		                name_to_id_map->string_stream,
		                capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize string stream.",
			 function );

			return( -1 );
		}
		name_to_id_map->string_stream          = (uint8_t *) reallocation;
		name_to_id_map->string_stream_capacity = capacity;
	}
	/* At most half of the slots of the lookup table are used
	 */
	if( number_of_entries > ( name_to_id_map->lookup_table_size / 2 ) )
	{
		lookup_table_size = name_to_id_map->lookup_table_size;

		while( ( lookup_table_size / 2 ) < number_of_entries )
		{
			lookup_table_size *= 2;
		}
		lookup_table = (int *) memory_allocate(
		                        sizeof( int ) * (size_t) lookup_table_size );

		if( lookup_table == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create lookup table.",
			 function );

			return( -1 );
		}
		if( memory_set(
		     lookup_table,
		     0,
		     sizeof( int ) * (size_t) lookup_table_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear lookup table.",
			 function );

			memory_free(
			 lookup_table );

			return( -1 );
		}
		for( entry_index = 0;
		     entry_index < name_to_id_map->number_of_entries;
		     entry_index++ )
		{
			named_property = &( name_to_id_map->entries[ entry_index ] );

			libpff_write_name_to_id_map_get_first_lookup_slot(
			 lookup_slot,
			 named_property->guid_and_kind,
			 named_property->hash_base,
			 lookup_table_size );

			while( lookup_table[ lookup_slot ] != 0 )
			{
				lookup_slot = ( lookup_slot + 1 ) & ( (uint32_t) lookup_table_size - 1 );
			}
			lookup_table[ lookup_slot ] = entry_index + 1;
		}
		memory_free(
		 name_to_id_map->lookup_table );

		name_to_id_map->lookup_table      = lookup_table;
		name_to_id_map->lookup_table_size = lookup_table_size;
	}
	return( 1 );
}

/* Adds an entry to the name to id map, also see [MS-PST] 2.4.7
 * The name must be NULL for a numeric name
 * If the entry exists its entry type is retrieved
 * On error the name to id map is not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_add_entry(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     uint32_t number,
     const uint8_t *utf16le_name,
     size_t utf16le_name_size,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	libpff_write_named_property_t *named_property = NULL;
	uint8_t *string_data                          = NULL;
	static char *function                         = "libpff_write_name_to_id_map_add_entry";
	size_t guid_stream_size                       = 0;
	size_t string_size                            = 0;
	size_t string_stream_size                     = 0;
	uint32_t hash_base                            = 0;
	uint16_t guid_and_kind                        = 0;
	uint16_t guid_index                           = 0;
	int entry_index                               = 0;
	int guid_exists                               = 0;
	int lookup_slot                               = 0;
	int result                                    = 0;

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( ( name_to_id_map->number_of_entries < 0 )
	 || ( name_to_id_map->number_of_entries > (int) LIBPFF_WRITE_MAXIMUM_NAMED_PROPERTIES )
	 || ( ( name_to_id_map->guid_stream_size % 16 ) != 0 )
	 || ( ( name_to_id_map->string_stream_size % 4 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid name to id map - values out of bounds.",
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
	if( utf16le_name != NULL )
	{
		if( ( utf16le_name_size == 0 )
		 || ( utf16le_name_size > (size_t) LIBPFF_WRITE_NAME_TO_ID_MAP_MAXIMUM_NAME_SIZE ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid UTF-16 little-endian name size value out of bounds.",
			 function );

			return( -1 );
		}
		if( ( utf16le_name_size % 2 ) != 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported UTF-16 little-endian name size - not a multitude of 2.",
			 function );

			return( -1 );
		}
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
	guid_exists = libpff_write_name_to_id_map_get_guid_index(
	               name_to_id_map,
	               guid_data,
	               &guid_index,
	               error );

	if( guid_exists == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve GUID index.",
		 function );

		return( -1 );
	}
	guid_stream_size = name_to_id_map->guid_stream_size;

	if( guid_exists == 0 )
	{
		/* The GUID is added to the GUID stream
		 */
		if( ( guid_stream_size / 16 ) > (size_t) ( LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_MAXIMUM - LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_FIRST_IN_STREAM ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: unable to add GUID - maximum number of GUIDs reached.",
			 function );

			return( -1 );
		}
		guid_index = (uint16_t) ( LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_FIRST_IN_STREAM + ( guid_stream_size / 16 ) );

		guid_stream_size += 16;
	}
	guid_and_kind = (uint16_t) ( guid_index << 1 );

	if( utf16le_name == NULL )
	{
		hash_base = number;
	}
	else
	{
		guid_and_kind |= 0x0001;

		/* The hash base of a string name is the CRC-32 without initial and
		 * final inversion of the string as stored, also see [MS-PST] 2.4.7.5
		 */
		if( libpff_checksum_calculate_weak_crc32(
		     &hash_base,
		     utf16le_name,
		     utf16le_name_size,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to calculate weak CRC-32 of name.",
			 function );

			return( -1 );
		}
	}
	if( guid_exists != 0 )
	{
		result = libpff_write_name_to_id_map_get_lookup_slot(
		          name_to_id_map,
		          guid_and_kind,
		          hash_base,
		          utf16le_name,
		          utf16le_name_size,
		          &lookup_slot,
		          &entry_index,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve lookup slot.",
			 function );

			return( -1 );
		}
		else if( result != 0 )
		{
			*entry_type = (uint32_t) 0x8000UL + (uint32_t) entry_index;

			return( 1 );
		}
	}
	if( name_to_id_map->number_of_entries >= (int) LIBPFF_WRITE_MAXIMUM_NAMED_PROPERTIES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: unable to add entry - maximum number of named properties reached.",
		 function );

		return( -1 );
	}
	string_stream_size = name_to_id_map->string_stream_size;

	if( utf16le_name != NULL )
	{
		/* The size and the string are followed by 0-byte values
		 * up to the next multitude of 4 bytes
		 */
		string_size = ( 4 + utf16le_name_size + 3 ) & ~( (size_t) 3 );

		string_stream_size += string_size;
	}
	if( libpff_write_name_to_id_map_reserve(
	     name_to_id_map,
	     name_to_id_map->number_of_entries + 1,
	     guid_stream_size,
	     string_stream_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
		 "%s: unable to reserve memory for entry.",
		 function );

		return( -1 );
	}
	/* The lookup table can have been replaced
	 */
	result = libpff_write_name_to_id_map_get_lookup_slot(
	          name_to_id_map,
	          guid_and_kind,
	          hash_base,
	          utf16le_name,
	          utf16le_name_size,
	          &lookup_slot,
	          &entry_index,
	          error );

	if( result != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve unused lookup slot.",
		 function );

		return( -1 );
	}
	/* Nothing can fail from here on
	 */
	entry_index    = name_to_id_map->number_of_entries;
	named_property = &( name_to_id_map->entries[ entry_index ] );

	named_property->value         = number;
	named_property->hash_base     = hash_base;
	named_property->guid_and_kind = guid_and_kind;

	if( guid_exists == 0 )
	{
		memory_copy(
		 &( name_to_id_map->guid_stream[ name_to_id_map->guid_stream_size ] ),
		 guid_data,
		 16 );

		name_to_id_map->guid_stream_size = guid_stream_size;
	}
	if( utf16le_name != NULL )
	{
		named_property->value = (uint32_t) name_to_id_map->string_stream_size;

		string_data = &( name_to_id_map->string_stream[ name_to_id_map->string_stream_size ] );

		memory_set(
		 string_data,
		 0,
		 string_size );

		byte_stream_copy_from_uint32_little_endian(
		 string_data,
		 (uint32_t) utf16le_name_size );

		memory_copy(
		 &( string_data[ 4 ] ),
		 utf16le_name,
		 utf16le_name_size );

		name_to_id_map->string_stream_size = string_stream_size;
	}
	name_to_id_map->lookup_table[ lookup_slot ] = entry_index + 1;

	name_to_id_map->number_of_entries += 1;

	*entry_type = (uint32_t) 0x8000UL + (uint32_t) entry_index;

	return( 1 );
}

/* Adds a named property with a numeric name
 * The GUID data consists of 16 bytes in on-disk byte order
 * If the named property exists its entry type is retrieved
 * On error the name to id map is not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_add_by_number(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     uint32_t number,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_name_to_id_map_add_by_number";

	if( libpff_write_name_to_id_map_add_entry(
	     name_to_id_map,
	     guid_data,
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
		 "%s: unable to add entry.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Adds a named property with a string name
 * The GUID data consists of 16 bytes in on-disk byte order, the name is
 * an UTF-16 little-endian string without end-of-string character
 * Names are compared byte for byte, except for those of the property set
 * PS_INTERNET_HEADERS: Outlook stores and looks up the names of that
 * property set in lower case, hence the upper case letters A up to Z
 * of such a name are stored in lower case
 * If the named property exists its entry type is retrieved
 * On error the name to id map is not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_add_by_name(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     const uint8_t *utf16le_name,
     size_t utf16le_name_size,
     uint32_t *entry_type,
     libcerror_error_t **error )
{
	uint8_t *lower_case_name = NULL;
	static char *function    = "libpff_write_name_to_id_map_add_by_name";
	size_t name_offset       = 0;
	int result               = 0;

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
	if( utf16le_name == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid UTF-16 little-endian name.",
		 function );

		return( -1 );
	}
	if( ( utf16le_name_size > 0 )
	 && ( utf16le_name_size <= (size_t) LIBPFF_WRITE_NAME_TO_ID_MAP_MAXIMUM_NAME_SIZE )
	 && ( ( utf16le_name_size % 2 ) == 0 )
	 && ( memory_compare(
	       guid_data,
	       libpff_write_name_to_id_map_default_guids[ LIBPFF_WRITE_NAME_TO_ID_MAP_DEFAULT_GUID_INTERNET_HEADERS ],
	       16 ) == 0 ) )
	{
		lower_case_name = (uint8_t *) memory_allocate(
		                               sizeof( uint8_t ) * utf16le_name_size );

		if( lower_case_name == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create lower case name.",
			 function );

			return( -1 );
		}
		for( name_offset = 0;
		     name_offset < utf16le_name_size;
		     name_offset += 2 )
		{
			lower_case_name[ name_offset ]     = utf16le_name[ name_offset ];
			lower_case_name[ name_offset + 1 ] = utf16le_name[ name_offset + 1 ];

			if( ( utf16le_name[ name_offset + 1 ] == 0 )
			 && ( utf16le_name[ name_offset ] >= (uint8_t) 'A' )
			 && ( utf16le_name[ name_offset ] <= (uint8_t) 'Z' ) )
			{
				lower_case_name[ name_offset ] += 0x20;
			}
		}
		utf16le_name = lower_case_name;
	}
	result = libpff_write_name_to_id_map_add_entry(
	          name_to_id_map,
	          guid_data,
	          0,
	          utf16le_name,
	          utf16le_name_size,
	          entry_type,
	          error );

	if( lower_case_name != NULL )
	{
		memory_free(
		 lower_case_name );
	}
	if( result != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add entry.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Writes the name to id map as a property context, also see [MS-PST] 2.4.7
 * The caller adds the node with the data and sub nodes identifiers
 * The name to id map needs at least 1 entry and 1 GUID in the GUID stream,
 * libpff_name_to_id_map_read does not support a name to id map without
 * entry stream or with an empty GUID stream and a file with such a name
 * to id map cannot be opened, the default entries meet both conditions
 * On error the blocks that were written are marked as deleted
 * Returns 1 if successful or -1 on error
 */
int libpff_write_name_to_id_map_write(
     libpff_write_name_to_id_map_t *name_to_id_map,
     libpff_write_ndb_t *ndb,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	uint8_t bucket_count_data[ 4 ];

	uint32_t bucket_offsets[ LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS + 1 ];

	const libpff_write_named_property_t *named_property = NULL;
	libpff_write_property_set_t *property_set           = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree         = NULL;
	libpff_write_transaction_t *transaction             = NULL;
	uint8_t *bucket_data                                = NULL;
	uint8_t *entry_data                                 = NULL;
	uint8_t *stream_data                                = NULL;
	static char *function                               = "libpff_write_name_to_id_map_write";
	size_t stream_data_size                             = 0;
	uint64_t safe_data_identifier                       = 0;
	uint64_t safe_sub_nodes_identifier                  = 0;
	uint32_t bucket_index                               = 0;
	uint32_t bucket_size                                = 0;
	int entry_index                                     = 0;

	if( name_to_id_map == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid name to id map.",
		 function );

		return( -1 );
	}
	if( ( name_to_id_map->number_of_entries < 0 )
	 || ( name_to_id_map->number_of_entries > (int) LIBPFF_WRITE_MAXIMUM_NAMED_PROPERTIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid name to id map - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( name_to_id_map->number_of_entries == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported name to id map - missing entries.",
		 function );

		return( -1 );
	}
	if( ( name_to_id_map->guid_stream == NULL )
	 || ( name_to_id_map->guid_stream_size < 16 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported name to id map - missing GUIDs in GUID stream.",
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
	if( sub_nodes_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sub nodes identifier.",
		 function );

		return( -1 );
	}
	if( libpff_write_transaction_initialize(
	     &transaction,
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
	if( libpff_write_property_set_initialize(
	     &property_set,
	     LIBPFF_WRITE_SPILL_IMMEDIATELY,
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
	byte_stream_copy_from_uint32_little_endian(
	 bucket_count_data,
	 LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS );

	if( libpff_write_property_set_set_value(
	     property_set,
	     ndb,
	     LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_TYPE_BUCKET_COUNT,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     bucket_count_data,
	     4,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set bucket count.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     ndb,
	     LIBPFF_ENTRY_TYPE_NAME_TO_ID_MAP_CLASS_IDENTIFIERS,
	     LIBPFF_VALUE_TYPE_BINARY_DATA,
	     name_to_id_map->guid_stream,
	     name_to_id_map->guid_stream_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set GUID stream.",
		 function );

		goto on_error;
	}
	/* The entry stream and the hash buckets are created in a single
	 * buffer, the entries of the hash buckets are stored after
	 * the entry stream ordered by bucket and property index
	 */
	stream_data_size = (size_t) name_to_id_map->number_of_entries * LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_SIZE;

	stream_data = (uint8_t *) memory_allocate(
	                           stream_data_size * 2 );

	if( stream_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create stream data.",
		 function );

		goto on_error;
	}
	bucket_data = &( stream_data[ stream_data_size ] );

	if( memory_set(
	     bucket_offsets,
	     0,
	     sizeof( bucket_offsets ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear bucket offsets.",
		 function );

		goto on_error;
	}
	/* Determine the offsets of the hash buckets, also see [MS-PST] 2.4.7.5
	 */
	for( entry_index = 0;
	     entry_index < name_to_id_map->number_of_entries;
	     entry_index++ )
	{
		named_property = &( name_to_id_map->entries[ entry_index ] );

		bucket_index = ( named_property->hash_base ^ (uint32_t) named_property->guid_and_kind ) % LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS;

		bucket_offsets[ bucket_index + 1 ] += LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_SIZE;
	}
	for( bucket_index = 0;
	     bucket_index < LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS;
	     bucket_index++ )
	{
		bucket_offsets[ bucket_index + 1 ] += bucket_offsets[ bucket_index ];
	}
	for( entry_index = 0;
	     entry_index < name_to_id_map->number_of_entries;
	     entry_index++ )
	{
		named_property = &( name_to_id_map->entries[ entry_index ] );

		entry_data = &( stream_data[ (size_t) entry_index * LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_SIZE ] );

		byte_stream_copy_from_uint32_little_endian(
		 entry_data,
		 named_property->value );

		byte_stream_copy_from_uint16_little_endian(
		 &( entry_data[ 4 ] ),
		 named_property->guid_and_kind );

		byte_stream_copy_from_uint16_little_endian(
		 &( entry_data[ 6 ] ),
		 (uint16_t) entry_index );

		bucket_index = ( named_property->hash_base ^ (uint32_t) named_property->guid_and_kind ) % LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS;

		entry_data = &( bucket_data[ bucket_offsets[ bucket_index ] ] );

		byte_stream_copy_from_uint32_little_endian(
		 entry_data,
		 named_property->hash_base );

		byte_stream_copy_from_uint16_little_endian(
		 &( entry_data[ 4 ] ),
		 named_property->guid_and_kind );

		byte_stream_copy_from_uint16_little_endian(
		 &( entry_data[ 6 ] ),
		 (uint16_t) entry_index );

		bucket_offsets[ bucket_index ] += LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_SIZE;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     ndb,
	     LIBPFF_ENTRY_TYPE_NAME_TO_ID_MAP_ENTRIES,
	     LIBPFF_VALUE_TYPE_BINARY_DATA,
	     stream_data,
	     stream_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set entry stream.",
		 function );

		goto on_error;
	}
	if( libpff_write_property_set_set_value(
	     property_set,
	     ndb,
	     LIBPFF_ENTRY_TYPE_NAME_TO_ID_MAP_STRINGS,
	     LIBPFF_VALUE_TYPE_BINARY_DATA,
	     name_to_id_map->string_stream,
	     name_to_id_map->string_stream_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set string stream.",
		 function );

		goto on_error;
	}
	/* After the entries were copied the offset of a hash bucket
	 * is the offset of the end of its entries
	 */
	for( bucket_index = 0;
	     bucket_index < LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS;
	     bucket_index++ )
	{
		if( bucket_index == 0 )
		{
			bucket_size = bucket_offsets[ bucket_index ];
		}
		else
		{
			bucket_size = bucket_offsets[ bucket_index ] - bucket_offsets[ bucket_index - 1 ];
		}
		if( bucket_size == 0 )
		{
			continue;
		}
		if( libpff_write_property_set_set_value(
		     property_set,
		     ndb,
		     (uint16_t) ( LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_TYPE_BUCKET_BASE + bucket_index ),
		     LIBPFF_VALUE_TYPE_BINARY_DATA,
		     &( bucket_data[ bucket_offsets[ bucket_index ] - bucket_size ] ),
		     (size_t) bucket_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set hash bucket: %" PRIu32 ".",
			 function,
			 bucket_index );

			goto on_error;
		}
	}
	memory_free(
	 stream_data );

	stream_data = NULL;
	if( libpff_write_property_context_write(
	     property_set,
	     ndb,
	     transaction,
	     sub_node_tree,
	     0,
	     &safe_data_identifier,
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
	     transaction,
	     &safe_sub_nodes_identifier,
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
	if( libpff_write_property_set_free(
	     &property_set,
	     ndb,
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
	if( libpff_write_transaction_free(
	     &transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free transaction.",
		 function );

		goto on_error;
	}
	*data_identifier      = safe_data_identifier;
	*sub_nodes_identifier = safe_sub_nodes_identifier;

	return( 1 );

on_error:
	if( stream_data != NULL )
	{
		memory_free(
		 stream_data );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 ndb,
		 1,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_property_set_rollback_transaction(
		 ndb,
		 transaction,
		 NULL );

		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	return( -1 );
}

