/*
 * Write property set functions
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

#if !defined( _LIBPFF_WRITE_PROPERTY_SET_H )
#define _LIBPFF_WRITE_PROPERTY_SET_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_ndb.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The property flags
 * SPILLED:  the value data was written as the data of a sub node
 * MIRRORED: the value data was written as the data of a sub node and
 *           a copy is kept, so that it can be used as a table value
 * OBJECT:   the value is an object, the value data contains
 *           the (sub) node identifier and the size of the object
 */
enum LIBPFF_WRITE_PROPERTY_FLAGS
{
	LIBPFF_WRITE_PROPERTY_FLAG_SPILLED	= 0x01,
	LIBPFF_WRITE_PROPERTY_FLAG_MIRRORED	= 0x02,
	LIBPFF_WRITE_PROPERTY_FLAG_OBJECT	= 0x04
};

/* The spill policies
 * IMMEDIATELY: value data larger than a heap allocation is written
 *              as the data of a sub node when the value is set
 * AT_WRITE:    all value data is kept in memory until the property context
 *              or table row is written
 */
enum LIBPFF_WRITE_SPILL_POLICIES
{
	LIBPFF_WRITE_SPILL_IMMEDIATELY		= 1,
	LIBPFF_WRITE_SPILL_AT_WRITE		= 2
};

/* The number of mirror properties of a message
 */
#define LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES	27

typedef struct libpff_write_mirror_property libpff_write_mirror_property_t;

/* A mirror property
 * Which is a property that is also the value of a table column
 */
struct libpff_write_mirror_property
{
	/* The entry type
	 */
	uint16_t entry_type;

	/* The value type
	 * Which is the value type of the table column
	 */
	uint16_t value_type;
};

typedef struct libpff_write_property libpff_write_property_t;

struct libpff_write_property
{
	/* The entry type
	 */
	uint16_t entry_type;

	/* The value type
	 */
	uint16_t value_type;

	/* The flags
	 */
	uint8_t flags;

	/* The value data size
	 */
	uint32_t value_data_size;

	/* The value data
	 * Which is a copy that is owned by the property, it is NULL
	 * if the value data has no size or if it was spilled and is not mirrored
	 */
	uint8_t *value_data;

	/* The (sub) node identifier
	 * Which is only set if the value data was spilled
	 */
	uint32_t sub_node_identifier;

	/* The data identifier of the sub node
	 * Which is only set if the value data was spilled
	 */
	uint64_t sub_node_data_identifier;

	/* The transaction of the blocks of the sub node
	 * Which is only set if the value data was spilled
	 */
	libpff_write_transaction_t *transaction;
};

typedef struct libpff_write_property_set libpff_write_property_set_t;

struct libpff_write_property_set
{
	/* The properties
	 * Which are stored in the order they were first set
	 */
	libpff_write_property_t *properties;

	/* The number of properties
	 */
	int number_of_properties;

	/* The number of properties that can be stored in the allocated memory
	 */
	int capacity;

	/* The lookup table
	 * Which is a hash table with open addressing by entry type that
	 * contains the index of the property + 1 or 0 if a slot is not used,
	 * it is created for more than 16 properties
	 */
	uint16_t *lookup;

	/* The number of slots of the lookup table
	 * Which is a power of 2
	 */
	uint32_t lookup_size;

	/* The spill policy
	 */
	uint8_t spill_policy;

	/* The mirror properties
	 * Which are sorted by entry type and not owned by the property set, can be NULL
	 */
	const libpff_write_mirror_property_t *mirror_properties;

	/* The number of mirror properties
	 */
	int number_of_mirror_properties;

	/* The total value data size
	 * Which is the sum of the value data sizes of the properties
	 */
	uint64_t total_value_data_size;

	/* Value to indicate a stream is open
	 */
	uint8_t stream_is_open;

	/* The entry type of the stream
	 */
	uint16_t stream_entry_type;

	/* The value type of the stream
	 */
	uint16_t stream_value_type;

	/* The NDB of the stream
	 * Which is not owned by the property set
	 */
	libpff_write_ndb_t *stream_ndb;

	/* The stream buffer
	 * Which contains the data of the stream until it is spilled
	 */
	uint8_t *stream_buffer;

	/* The size of the data in the stream buffer
	 */
	size_t stream_buffer_size;

	/* The size of the memory allocated for the stream buffer
	 */
	size_t stream_buffer_capacity;

	/* The maximum size of the data in the stream buffer
	 */
	size_t stream_buffer_limit;

	/* The size of the data that was written to the stream
	 */
	uint64_t stream_data_size;

	/* The data tree of the stream
	 * Which is only set after the data of the stream was spilled
	 */
	libpff_write_data_tree_t *stream_data_tree;

	/* The transaction of the blocks of the data tree of the stream
	 */
	libpff_write_transaction_t *stream_transaction;
};

extern const libpff_write_mirror_property_t libpff_write_property_set_message_mirror_properties[ LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES ];

int libpff_write_property_set_initialize(
     libpff_write_property_set_t **property_set,
     uint8_t spill_policy,
     const libpff_write_mirror_property_t *mirror_properties,
     int number_of_mirror_properties,
     libcerror_error_t **error );

int libpff_write_property_set_free(
     libpff_write_property_set_t **property_set,
     libpff_write_ndb_t *ndb,
     uint8_t rollback,
     libcerror_error_t **error );

int libpff_write_property_set_rollback_transaction(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error );

int libpff_write_property_set_release_property(
     libpff_write_property_t *property,
     libpff_write_ndb_t *ndb,
     uint8_t rollback,
     libcerror_error_t **error );

int libpff_write_property_set_rebuild_lookup(
     libpff_write_property_set_t *property_set,
     libcerror_error_t **error );

int libpff_write_property_set_reserve(
     libpff_write_property_set_t *property_set,
     int number_of_properties,
     libcerror_error_t **error );

int libpff_write_property_set_get_property_index(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     int *property_index,
     libcerror_error_t **error );

int libpff_write_property_set_get_mirror_value_type(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint16_t *value_type,
     libcerror_error_t **error );

int libpff_write_property_set_spill_value_data(
     libpff_write_ndb_t *ndb,
     const uint8_t *value_data,
     size_t value_data_size,
     libpff_write_property_t *property,
     libcerror_error_t **error );

int libpff_write_property_set_store_property(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     libpff_write_property_t *property,
     libcerror_error_t **error );

int libpff_write_property_set_get_number_of_properties(
     libpff_write_property_set_t *property_set,
     int *number_of_properties,
     libcerror_error_t **error );

int libpff_write_property_set_get_property_by_index(
     libpff_write_property_set_t *property_set,
     int property_index,
     const libpff_write_property_t **property,
     libcerror_error_t **error );

int libpff_write_property_set_get_memory_usage(
     libpff_write_property_set_t *property_set,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_property_set_set_value(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_property_set_set_value_with_maximum_size(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     size_t mirror_value_maximum_size,
     libcerror_error_t **error );

int libpff_write_property_set_set_object(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint32_t sub_node_identifier,
     uint32_t object_size,
     libcerror_error_t **error );

int libpff_write_property_set_get_value(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint16_t *value_type,
     const uint8_t **value_data,
     size_t *value_data_size,
     libcerror_error_t **error );

int libpff_write_property_set_get_value_data_identifier(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint64_t *data_identifier,
     libcerror_error_t **error );

int libpff_write_property_set_remove_value(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     libcerror_error_t **error );

int libpff_write_property_set_open_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     libcerror_error_t **error );

int libpff_write_property_set_discard_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint8_t rollback,
     libcerror_error_t **error );

ssize_t libpff_write_property_set_write_stream(
         libpff_write_property_set_t *property_set,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error );

int libpff_write_property_set_close_stream(
     libpff_write_property_set_t *property_set,
     libcerror_error_t **error );

int libpff_write_property_set_abort_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_PROPERTY_SET_H ) */

