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

#if !defined( _LIBPFF_WRITE_NAME_TO_ID_MAP_H )
#define _LIBPFF_WRITE_NAME_TO_ID_MAP_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_ndb.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The number of hash buckets,
 * also see [MS-PST] 2.4.7.5 and 2.7.3.2
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_BUCKETS		251

/* The entry types of the values of the name to id map,
 * also see [MS-PST] 2.4.7
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_TYPE_BUCKET_COUNT	0x0001
#define LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_TYPE_BUCKET_BASE	0x1000

/* The size of an entry of the entry stream and of a hash bucket,
 * also see [MS-PST] 2.4.7.1
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_ENTRY_SIZE			8

/* The identifiers (wGuid) of the GUIDs that are not stored in the GUID stream,
 * also see [MS-PST] 2.4.7.1
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_MAPI		1
#define LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_PUBLIC_STRINGS	2
#define LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_FIRST_IN_STREAM	3
#define LIBPFF_WRITE_NAME_TO_ID_MAP_GUID_INDEX_MAXIMUM		0x7fff

/* The maximum size of a string name in bytes
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_MAXIMUM_NAME_SIZE		4096

/* The number of named properties that are added to a new name to id map
 */
#define LIBPFF_WRITE_NAME_TO_ID_MAP_NUMBER_OF_DEFAULT_ENTRIES	35

typedef struct libpff_write_named_property libpff_write_named_property_t;

struct libpff_write_named_property
{
	/* The value
	 * Which is the numeric name or the offset of the string name
	 * in the string stream
	 */
	uint32_t value;

	/* The hash base
	 * Which is the numeric name or the weak CRC-32 of the bytes of
	 * the UTF-16 little-endian string name
	 */
	uint32_t hash_base;

	/* The GUID identifier (wGuid) and the kind of the name
	 * Which is ( wGuid << 1 ) | N, where N is 1 for a string name
	 */
	uint16_t guid_and_kind;
};

typedef struct libpff_write_name_to_id_map libpff_write_name_to_id_map_t;

struct libpff_write_name_to_id_map
{
	/* The entries
	 * The index of an entry is its property index (wPropIdx),
	 * its entry type is 0x8000 + index
	 */
	libpff_write_named_property_t *entries;

	/* The number of entries
	 */
	int number_of_entries;

	/* The number of entries that can be stored in the allocated memory
	 */
	int entries_capacity;

	/* The GUID stream
	 * Which contains 16 bytes per GUID in on-disk byte order
	 */
	uint8_t *guid_stream;

	/* The size of the data in the GUID stream
	 */
	size_t guid_stream_size;

	/* The size of the memory allocated for the GUID stream
	 */
	size_t guid_stream_capacity;

	/* The string stream
	 * Which contains per string name: the size in bytes (4 bytes),
	 * the UTF-16 little-endian string without end-of-string character
	 * and 0-byte values up to the next multitude of 4 bytes
	 */
	uint8_t *string_stream;

	/* The size of the data in the string stream
	 */
	size_t string_stream_size;

	/* The size of the memory allocated for the string stream
	 */
	size_t string_stream_capacity;

	/* The lookup table
	 * Which is a hash table with open addressing by GUID identifier, kind
	 * and name that contains the index of the entry + 1 or 0 if a slot
	 * is not used
	 */
	int *lookup_table;

	/* The number of slots of the lookup table
	 * Which is a power of 2
	 */
	int lookup_table_size;
};

int libpff_write_name_to_id_map_initialize(
     libpff_write_name_to_id_map_t **name_to_id_map,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_initialize_empty(
     libpff_write_name_to_id_map_t **name_to_id_map,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_free(
     libpff_write_name_to_id_map_t **name_to_id_map,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_add_default_entries(
     libpff_write_name_to_id_map_t *name_to_id_map,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_get_number_of_entries(
     libpff_write_name_to_id_map_t *name_to_id_map,
     int *number_of_entries,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_get_memory_usage(
     libpff_write_name_to_id_map_t *name_to_id_map,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_get_guid_index(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     uint16_t *guid_index,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_get_lookup_slot(
     libpff_write_name_to_id_map_t *name_to_id_map,
     uint16_t guid_and_kind,
     uint32_t hash_base,
     const uint8_t *utf16le_name,
     size_t utf16le_name_size,
     int *lookup_slot,
     int *entry_index,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_reserve(
     libpff_write_name_to_id_map_t *name_to_id_map,
     int number_of_entries,
     size_t guid_stream_size,
     size_t string_stream_size,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_add_entry(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     uint32_t number,
     const uint8_t *utf16le_name,
     size_t utf16le_name_size,
     uint32_t *entry_type,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_add_by_number(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     uint32_t number,
     uint32_t *entry_type,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_add_by_name(
     libpff_write_name_to_id_map_t *name_to_id_map,
     const uint8_t *guid_data,
     const uint8_t *utf16le_name,
     size_t utf16le_name_size,
     uint32_t *entry_type,
     libcerror_error_t **error );

int libpff_write_name_to_id_map_write(
     libpff_write_name_to_id_map_t *name_to_id_map,
     libpff_write_ndb_t *ndb,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_NAME_TO_ID_MAP_H ) */

