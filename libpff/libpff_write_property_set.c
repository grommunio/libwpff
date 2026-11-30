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

#include <common.h>
#include <byte_stream.h>
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_mapi.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_set.h"
#include "libpff_write_transaction.h"
#include "libpff_write_value.h"

/* The initial number of properties memory is allocated for,
 * a lookup table is created if more properties are stored
 */
#define LIBPFF_WRITE_PROPERTY_SET_INITIAL_CAPACITY		16

/* The maximum number of properties
 * Which is the number of entry types in the range 0x0001 to 0xfffe
 */
#define LIBPFF_WRITE_PROPERTY_SET_MAXIMUM_NUMBER_OF_PROPERTIES	65534

/* The initial size of a stream buffer that can grow
 */
#define LIBPFF_WRITE_PROPERTY_SET_INITIAL_STREAM_BUFFER_SIZE	4096

/* Determines the slot of an entry type in a lookup table
 */
#define libpff_write_property_set_get_lookup_slot( entry_type, lookup_size ) \
	( ( (uint32_t) ( entry_type ) * 40503UL ) & ( ( lookup_size ) - 1 ) )

/* The mirror properties of a message sorted by entry type
 * These are the columns of the contents and the associated contents table
 * that are copied from the properties of the message, also see [MS-PST] 2.4.4.5.1
 * and 2.4.4.5.2
 * The conversation identifier (0x3013) is not one of them: it is a value of
 * the row only, which is calculated
 */
const libpff_write_mirror_property_t libpff_write_property_set_message_mirror_properties[ LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES ] = {
	{ 0x0017, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x001a, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0036, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0037, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0039, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x0042, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0057, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x0058, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x0070, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0071, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x0e03, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0e04, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x0e06, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x0e07, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x0e08, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x1097, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x3001, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x3008, LIBPFF_VALUE_TYPE_FILETIME },
	{ 0x6800, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x6803, LIBPFF_VALUE_TYPE_BOOLEAN },
	{ 0x6805, LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED },
	{ 0x682f, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x7003, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED },
	{ 0x7004, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x7005, LIBPFF_VALUE_TYPE_BINARY_DATA },
	{ 0x7006, LIBPFF_VALUE_TYPE_STRING_UNICODE },
	{ 0x7007, LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED } };

/* Creates a property set
 * Make sure the value property_set is referencing, is set to NULL
 * The mirror properties must be sorted by entry type, they are not copied
 * and must remain available until the property set is freed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_initialize(
     libpff_write_property_set_t **property_set,
     uint8_t spill_policy,
     const libpff_write_mirror_property_t *mirror_properties,
     int number_of_mirror_properties,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_initialize";
	uint8_t storage_type  = 0;
	int property_index    = 0;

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
	if( *property_set != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid property set value already set.",
		 function );

		return( -1 );
	}
	if( ( spill_policy != LIBPFF_WRITE_SPILL_IMMEDIATELY )
	 && ( spill_policy != LIBPFF_WRITE_SPILL_AT_WRITE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported spill policy: %" PRIu8 ".",
		 function,
		 spill_policy );

		return( -1 );
	}
	if( number_of_mirror_properties < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_LESS_THAN_ZERO,
		 "%s: invalid number of mirror properties value less than zero.",
		 function );

		return( -1 );
	}
	if( ( mirror_properties == NULL )
	 && ( number_of_mirror_properties != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid mirror properties.",
		 function );

		return( -1 );
	}
	for( property_index = 0;
	     property_index < number_of_mirror_properties;
	     property_index++ )
	{
		if( ( property_index > 0 )
		 && ( mirror_properties[ property_index ].entry_type <= mirror_properties[ property_index - 1 ].entry_type ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid mirror properties - not sorted by entry type.",
			 function );

			return( -1 );
		}
		if( ( libpff_write_value_validate_entry_type(
		       (uint32_t) mirror_properties[ property_index ].entry_type,
		       error ) != 1 )
		 || ( libpff_write_value_type_get_property_storage_type(
		       mirror_properties[ property_index ].value_type,
		       &storage_type,
		       error ) != 1 )
		 || ( mirror_properties[ property_index ].value_type == LIBPFF_VALUE_TYPE_OBJECT ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported mirror property: %d.",
			 function,
			 property_index );

			return( -1 );
		}
	}
	*property_set = memory_allocate_structure(
	                 libpff_write_property_set_t );

	if( *property_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create property set.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *property_set,
	     0,
	     sizeof( libpff_write_property_set_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear property set.",
		 function );

		goto on_error;
	}
	( *property_set )->spill_policy                = spill_policy;
	( *property_set )->mirror_properties           = mirror_properties;
	( *property_set )->number_of_mirror_properties = number_of_mirror_properties;

	return( 1 );

on_error:
	if( *property_set != NULL )
	{
		memory_free(
		 *property_set );

		*property_set = NULL;
	}
	return( -1 );
}

/* Frees a property set
 * If rollback is not 0 the blocks of the values that were spilled and of
 * an open stream are marked as deleted, the NDB can be NULL otherwise
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_free(
     libpff_write_property_set_t **property_set,
     libpff_write_ndb_t *ndb,
     uint8_t rollback,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_free";
	int property_index    = 0;
	int result            = 1;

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
	if( *property_set != NULL )
	{
		if( ( *property_set )->stream_is_open != 0 )
		{
			if( libpff_write_property_set_discard_stream(
			     *property_set,
			     ndb,
			     rollback,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to discard stream.",
				 function );

				result = -1;
			}
		}
		for( property_index = 0;
		     property_index < ( *property_set )->number_of_properties;
		     property_index++ )
		{
			if( libpff_write_property_set_release_property(
			     &( ( *property_set )->properties[ property_index ] ),
			     ndb,
			     rollback,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to release property: %d.",
				 function,
				 property_index );

				result = -1;
			}
		}
		if( ( *property_set )->properties != NULL )
		{
			memory_free(
			 ( *property_set )->properties );
		}
		if( ( *property_set )->lookup != NULL )
		{
			memory_free(
			 ( *property_set )->lookup );
		}
		memory_free(
		 *property_set );

		*property_set = NULL;
	}
	return( result );
}

/* Rolls back a transaction of a value
 * The blocks cannot be marked as deleted if the state of the NDB is not writing,
 * which is not considered an error since no valid file can result
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_rollback_transaction(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_rollback_transaction";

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
	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		return( 1 );
	}
	if( libpff_write_ndb_rollback(
	     ndb,
	     transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to roll back transaction.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Releases the resources of a property
 * If rollback is not 0 the blocks of a value that was spilled
 * are marked as deleted, the NDB can be NULL otherwise
 * The resources are freed even if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_release_property(
     libpff_write_property_t *property,
     libpff_write_ndb_t *ndb,
     uint8_t rollback,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_release_property";
	int result            = 1;

	if( property == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property.",
		 function );

		return( -1 );
	}
	if( property->transaction != NULL )
	{
		if( rollback != 0 )
		{
			if( libpff_write_property_set_rollback_transaction(
			     ndb,
			     property->transaction,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to roll back transaction.",
				 function );

				result = -1;
			}
		}
		if( libpff_write_transaction_free(
		     &( property->transaction ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free transaction.",
			 function );

			result = -1;
		}
		property->transaction = NULL;
	}
	if( property->value_data != NULL )
	{
		memory_free(
		 property->value_data );

		property->value_data = NULL;
	}
	return( result );
}

/* Rebuilds the lookup table from the properties
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_rebuild_lookup(
     libpff_write_property_set_t *property_set,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_rebuild_lookup";
	uint32_t slot         = 0;
	int property_index    = 0;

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
	if( property_set->lookup == NULL )
	{
		return( 1 );
	}
	if( memory_set(
	     property_set->lookup,
	     0,
	     sizeof( uint16_t ) * property_set->lookup_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear lookup table.",
		 function );

		return( -1 );
	}
	for( property_index = 0;
	     property_index < property_set->number_of_properties;
	     property_index++ )
	{
		slot = libpff_write_property_set_get_lookup_slot(
		        property_set->properties[ property_index ].entry_type,
		        property_set->lookup_size );

		while( property_set->lookup[ slot ] != 0 )
		{
			slot = ( slot + 1 ) & ( property_set->lookup_size - 1 );
		}
		property_set->lookup[ slot ] = (uint16_t) ( property_index + 1 );
	}
	return( 1 );
}

/* Makes sure a number of properties can be stored
 * The property set is not changed if the memory cannot be allocated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_reserve(
     libpff_write_property_set_t *property_set,
     int number_of_properties,
     libcerror_error_t **error )
{
	uint16_t *lookup      = NULL;
	void *reallocation    = NULL;
	static char *function = "libpff_write_property_set_reserve";
	uint32_t lookup_size  = 0;
	int capacity          = 0;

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
	if( ( number_of_properties < 0 )
	 || ( number_of_properties > LIBPFF_WRITE_PROPERTY_SET_MAXIMUM_NUMBER_OF_PROPERTIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of properties value out of bounds.",
		 function );

		return( -1 );
	}
	if( number_of_properties <= property_set->capacity )
	{
		return( 1 );
	}
	capacity = property_set->capacity;

	if( capacity == 0 )
	{
		capacity = LIBPFF_WRITE_PROPERTY_SET_INITIAL_CAPACITY;
	}
	while( capacity < number_of_properties )
	{
		capacity *= 2;
	}
	if( capacity > LIBPFF_WRITE_PROPERTY_SET_INITIAL_CAPACITY )
	{
		/* The lookup table is at most half full
		 */
		lookup_size = 2 * (uint32_t) capacity;

		lookup = (uint16_t *) memory_allocate(
		                       sizeof( uint16_t ) * lookup_size );

		if( lookup == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create lookup table.",
			 function );

			return( -1 );
		}
	}
	reallocation = memory_reallocate(
	                property_set->properties,
	                sizeof( libpff_write_property_t ) * capacity );

	if( reallocation == NULL )
	{
		if( lookup != NULL )
		{
			memory_free(
			 lookup );
		}
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to resize properties.",
		 function );

		return( -1 );
	}
	property_set->properties = (libpff_write_property_t *) reallocation;
	property_set->capacity   = capacity;

	if( lookup != NULL )
	{
		if( property_set->lookup != NULL )
		{
			memory_free(
			 property_set->lookup );
		}
		property_set->lookup      = lookup;
		property_set->lookup_size = lookup_size;

		if( libpff_write_property_set_rebuild_lookup(
		     property_set,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to rebuild lookup table.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Retrieves the index of the property of a specific entry type
 * Returns 1 if successful, 0 if no such property or -1 on error
 */
int libpff_write_property_set_get_property_index(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     int *property_index,
     libcerror_error_t **error )
{
	static char *function   = "libpff_write_property_set_get_property_index";
	uint32_t slot           = 0;
	int safe_property_index = 0;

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
	if( property_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property index.",
		 function );

		return( -1 );
	}
	if( property_set->lookup != NULL )
	{
		slot = libpff_write_property_set_get_lookup_slot(
		        entry_type,
		        property_set->lookup_size );

		while( property_set->lookup[ slot ] != 0 )
		{
			safe_property_index = (int) property_set->lookup[ slot ] - 1;

			if( property_set->properties[ safe_property_index ].entry_type == entry_type )
			{
				*property_index = safe_property_index;

				return( 1 );
			}
			slot = ( slot + 1 ) & ( property_set->lookup_size - 1 );
		}
		return( 0 );
	}
	for( safe_property_index = 0;
	     safe_property_index < property_set->number_of_properties;
	     safe_property_index++ )
	{
		if( property_set->properties[ safe_property_index ].entry_type == entry_type )
		{
			*property_index = safe_property_index;

			return( 1 );
		}
	}
	return( 0 );
}

/* Retrieves the value type of the mirror property of a specific entry type
 * Returns 1 if successful, 0 if no such mirror property or -1 on error
 */
int libpff_write_property_set_get_mirror_value_type(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint16_t *value_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_get_mirror_value_type";
	int first_index       = 0;
	int last_index        = 0;
	int middle_index      = 0;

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
	if( value_type == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value type.",
		 function );

		return( -1 );
	}
	last_index = property_set->number_of_mirror_properties - 1;

	while( first_index <= last_index )
	{
		middle_index = first_index + ( ( last_index - first_index ) / 2 );

		if( property_set->mirror_properties[ middle_index ].entry_type == entry_type )
		{
			*value_type = property_set->mirror_properties[ middle_index ].value_type;

			return( 1 );
		}
		if( property_set->mirror_properties[ middle_index ].entry_type < entry_type )
		{
			first_index = middle_index + 1;
		}
		else
		{
			last_index = middle_index - 1;
		}
	}
	return( 0 );
}

/* Writes value data as the data of a sub node, also see [MS-PST] 2.3.3.2
 * The (sub) node identifier, the data identifier and the transaction of
 * the property are set, the transaction contains the blocks that were written
 * The (sub) node identifier is allocated before a block is written
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_spill_value_data(
     libpff_write_ndb_t *ndb,
     const uint8_t *value_data,
     size_t value_data_size,
     libpff_write_property_t *property,
     libcerror_error_t **error )
{
	libpff_write_data_tree_t *data_tree     = NULL;
	libpff_write_transaction_t *transaction = NULL;
	static char *function                   = "libpff_write_property_set_spill_value_data";
	uint64_t data_identifier                = 0;
	uint64_t data_size                      = 0;
	uint32_t sub_node_identifier            = 0;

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
	if( value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data.",
		 function );

		return( -1 );
	}
	if( ( value_data_size == 0 )
	 || ( value_data_size > (size_t) SSIZE_MAX )
	 || ( (uint64_t) value_data_size > (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid value data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( property == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property.",
		 function );

		return( -1 );
	}
	if( property->transaction != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid property - transaction value already set.",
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
	if( libpff_write_data_tree_initialize(
	     &data_tree,
	     ndb,
	     transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create data tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_allocate_node_identifier(
	     ndb,
	     LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
	     &sub_node_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to allocate sub node identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_write_buffer(
	     data_tree,
	     value_data,
	     value_data_size,
	     error ) != (ssize_t) value_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write value data to data tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_finalize(
	     data_tree,
	     &data_identifier,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finalize data tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_free(
	     &data_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free data tree.",
		 function );

		goto on_error;
	}
	property->sub_node_identifier      = sub_node_identifier;
	property->sub_node_data_identifier = data_identifier;
	property->transaction              = transaction;
	property->flags                   |= LIBPFF_WRITE_PROPERTY_FLAG_SPILLED;

	return( 1 );

on_error:
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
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

/* Stores a property
 * A property of the same entry type is replaced and keeps its position,
 * the blocks of a replaced value that was spilled are marked as deleted,
 * otherwise the property is appended
 * On success the property set takes over the value data and the transaction
 * of the property, on error the property and the property set are not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_store_property(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     libpff_write_property_t *property,
     libcerror_error_t **error )
{
	libpff_write_property_t *existing_property = NULL;
	static char *function                      = "libpff_write_property_set_store_property";
	uint32_t slot                              = 0;
	int property_index                         = 0;
	int result                                 = 0;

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
	if( property == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          property->entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 property->entry_type );

		return( -1 );
	}
	else if( result != 0 )
	{
		existing_property = &( property_set->properties[ property_index ] );

		if( existing_property->transaction != NULL )
		{
			if( libpff_write_property_set_rollback_transaction(
			     ndb,
			     existing_property->transaction,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to roll back transaction of property: 0x%04" PRIx16 ".",
				 function,
				 property->entry_type );

				return( -1 );
			}
		}
		property_set->total_value_data_size -= existing_property->value_data_size;

		if( libpff_write_property_set_release_property(
		     existing_property,
		     NULL,
		     0,
		     error ) != 1 )
		{
			/* The resources were freed
			 */
			libcerror_error_free(
			 error );
		}
	}
	else
	{
		if( libpff_write_property_set_reserve(
		     property_set,
		     property_set->number_of_properties + 1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
			 "%s: unable to reserve property.",
			 function );

			return( -1 );
		}
		property_index = property_set->number_of_properties;

		if( property_set->lookup != NULL )
		{
			slot = libpff_write_property_set_get_lookup_slot(
			        property->entry_type,
			        property_set->lookup_size );

			while( property_set->lookup[ slot ] != 0 )
			{
				slot = ( slot + 1 ) & ( property_set->lookup_size - 1 );
			}
			property_set->lookup[ slot ] = (uint16_t) ( property_index + 1 );
		}
		property_set->number_of_properties += 1;
	}
	property_set->properties[ property_index ] = *property;

	property_set->total_value_data_size += property->value_data_size;

	return( 1 );
}

/* Retrieves the number of properties
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_get_number_of_properties(
     libpff_write_property_set_t *property_set,
     int *number_of_properties,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_get_number_of_properties";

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
	if( number_of_properties == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of properties.",
		 function );

		return( -1 );
	}
	*number_of_properties = property_set->number_of_properties;

	return( 1 );
}

/* Retrieves a specific property
 * The properties are stored in the order they were first set
 * The property remains valid until the property set is changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_get_property_by_index(
     libpff_write_property_set_t *property_set,
     int property_index,
     const libpff_write_property_t **property,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_get_property_by_index";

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
	if( ( property_index < 0 )
	 || ( property_index >= property_set->number_of_properties ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid property index value out of bounds.",
		 function );

		return( -1 );
	}
	if( property == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property.",
		 function );

		return( -1 );
	}
	*property = &( property_set->properties[ property_index ] );

	return( 1 );
}

/* Retrieves the memory usage
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_get_memory_usage(
     libpff_write_property_set_t *property_set,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	libpff_write_property_t *property = NULL;
	static char *function             = "libpff_write_property_set_get_memory_usage";
	size64_t safe_memory_usage        = 0;
	int property_index                = 0;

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
	safe_memory_usage  = sizeof( libpff_write_property_set_t );
	safe_memory_usage += (size64_t) property_set->capacity * sizeof( libpff_write_property_t );
	safe_memory_usage += (size64_t) property_set->lookup_size * sizeof( uint16_t );
	safe_memory_usage += property_set->stream_buffer_capacity;

	if( property_set->stream_transaction != NULL )
	{
		safe_memory_usage += sizeof( libpff_write_transaction_t );
		safe_memory_usage += (size64_t) property_set->stream_transaction->capacity * 2 * sizeof( uint64_t );
	}
	if( property_set->stream_data_tree != NULL )
	{
		/* The data tree and its buffers of a block
		 * and of the identifiers of a data array
		 */
		safe_memory_usage += sizeof( libpff_write_data_tree_t );
		safe_memory_usage += 3 * LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE;
	}
	for( property_index = 0;
	     property_index < property_set->number_of_properties;
	     property_index++ )
	{
		property = &( property_set->properties[ property_index ] );

		if( property->value_data != NULL )
		{
			safe_memory_usage += property->value_data_size;
		}
		if( property->transaction != NULL )
		{
			safe_memory_usage += sizeof( libpff_write_transaction_t );
			safe_memory_usage += (size64_t) property->transaction->capacity * 2 * sizeof( uint64_t );
		}
	}
	*memory_usage = safe_memory_usage;

	return( 1 );
}

/* Sets a value
 * The value data is in the encoding used by the file, also see
 * libpff_write_value_validate
 * A value of the same entry type is replaced and keeps its position
 * The value type of a mirror property must be that of the table column and
 * its value data cannot be larger than the mirror value maximum size
 * With the spill policy immediately, value data larger than a heap allocation
 * is written as the data of a sub node, a copy is only kept of a mirror property
 * The value data of a mirror property is written as the data of a sub node
 * if it has the mirror value sub node minimum size or more, the row of
 * the table refers to the same data, also see
 * libpff_write_property_set_get_value_data_identifier
 * With the spill policy at write the value data is kept in memory and
 * cannot be larger than the retained value maximum size
 * The NDB is only needed for a value that is spilled or that replaces
 * one that was spilled
 * The property set is not changed on error
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_set_value(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_set_value";

	if( libpff_write_property_set_set_value_with_maximum_size(
	     property_set,
	     ndb,
	     entry_type,
	     value_type,
	     value_data,
	     value_data_size,
	     (size_t) LIBPFF_WRITE_MIRROR_VALUE_MAXIMUM_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	return( 1 );
}

/* Sets a value, with the maximum size of the value data of a mirror property
 * Does the same as libpff_write_property_set_set_value, which has the mirror
 * value maximum size as the maximum size of the value data of a mirror property
 * A value the library derives from values it retains, such as the display
 * names of the recipients of a message, is not bound to that size
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_set_value_with_maximum_size(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     size_t mirror_value_maximum_size,
     libcerror_error_t **error )
{
	libpff_write_property_t property;

	static char *function      = "libpff_write_property_set_set_value_with_maximum_size";
	uint16_t mirror_value_type = 0;
	int is_mirror_property     = 0;
	int property_index         = 0;
	int result                 = 0;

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
	if( memory_set(
	     &property,
	     0,
	     sizeof( libpff_write_property_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear property.",
		 function );

		return( -1 );
	}
	if( libpff_write_value_validate_entry_type(
	     (uint32_t) entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported entry type: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	if( libpff_write_value_validate(
	     value_type,
	     value_data,
	     value_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value of property: 0x%04" PRIx16 " with value type: 0x%04" PRIx16 ".",
		 function,
		 entry_type,
		 value_type );

		return( -1 );
	}
	is_mirror_property = libpff_write_property_set_get_mirror_value_type(
	                      property_set,
	                      entry_type,
	                      &mirror_value_type,
	                      error );

	if( is_mirror_property == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve mirror value type of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( is_mirror_property != 0 )
	{
		if( value_type != mirror_value_type )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported value type: 0x%04" PRIx16 " of property: 0x%04" PRIx16 " - the property is a column of a table and must have the value type: 0x%04" PRIx16 ".",
			 function,
			 value_type,
			 entry_type,
			 mirror_value_type );

			return( -1 );
		}
		if( value_data_size > mirror_value_maximum_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid value data size of property: 0x%04" PRIx16 " value exceeds maximum of: %" PRIzd " - the property is a column of a table.",
			 function,
			 entry_type,
			 mirror_value_maximum_size );

			return( -1 );
		}
	}
	if( ( property_set->spill_policy == LIBPFF_WRITE_SPILL_AT_WRITE )
	 && ( value_data_size > (size_t) LIBPFF_WRITE_RETAINED_VALUE_MAXIMUM_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid value data size of property: 0x%04" PRIx16 " value exceeds maximum.",
		 function,
		 entry_type );

		return( -1 );
	}
	property.entry_type      = entry_type;
	property.value_type      = value_type;
	property.value_data_size = (uint32_t) value_data_size;

	if( ( property_set->spill_policy == LIBPFF_WRITE_SPILL_IMMEDIATELY )
	 && ( ( value_data_size > (size_t) LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
	  ||  ( ( is_mirror_property != 0 )
	   &&   ( value_data_size >= (size_t) LIBPFF_WRITE_MIRROR_VALUE_SUB_NODE_MINIMUM_SIZE ) ) ) )
	{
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
		property.flags |= LIBPFF_WRITE_PROPERTY_FLAG_SPILLED;

		if( is_mirror_property != 0 )
		{
			property.flags |= LIBPFF_WRITE_PROPERTY_FLAG_MIRRORED;
		}
	}
	if( ( value_data_size > 0 )
	 && ( ( ( property.flags & LIBPFF_WRITE_PROPERTY_FLAG_SPILLED ) == 0 )
	  ||  ( ( property.flags & LIBPFF_WRITE_PROPERTY_FLAG_MIRRORED ) != 0 ) ) )
	{
		property.value_data = (uint8_t *) memory_allocate(
		                                   sizeof( uint8_t ) * value_data_size );

		if( property.value_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create value data.",
			 function );

			goto on_error;
		}
		if( memory_copy(
		     property.value_data,
		     value_data,
		     value_data_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy value data.",
			 function );

			goto on_error;
		}
		if( ( value_type == LIBPFF_VALUE_TYPE_BOOLEAN )
		 && ( property.value_data[ 0 ] != 0 ) )
		{
			property.value_data[ 0 ] = 1;
		}
	}
	/* Make sure the property can be stored before a block is written
	 */
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		goto on_error;
	}
	else if( result == 0 )
	{
		if( libpff_write_property_set_reserve(
		     property_set,
		     property_set->number_of_properties + 1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
			 "%s: unable to reserve property.",
			 function );

			goto on_error;
		}
	}
	else if( ( property_set->properties[ property_index ].transaction != NULL )
	      && ( ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		goto on_error;
	}
	if( ( property.flags & LIBPFF_WRITE_PROPERTY_FLAG_SPILLED ) != 0 )
	{
		/* The flag is set again by the function
		 */
		if( libpff_write_property_set_spill_value_data(
		     ndb,
		     value_data,
		     value_data_size,
		     &property,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write value data of property: 0x%04" PRIx16 " as sub node.",
			 function,
			 entry_type );

			goto on_error;
		}
	}
	if( libpff_write_property_set_store_property(
	     property_set,
	     ndb,
	     &property,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to store property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		goto on_error;
	}
	return( 1 );

on_error:
	libpff_write_property_set_release_property(
	 &property,
	 ndb,
	 1,
	 NULL );

	return( -1 );
}

/* Sets an object value, also see [MS-PST] 2.3.3.5
 * The object is stored in the sub node with the identifier, the caller
 * is responsible for the sub node
 * A value of the same entry type is replaced and keeps its position
 * The NDB is only needed if the object replaces a value that was spilled
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_set_object(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint32_t sub_node_identifier,
     uint32_t object_size,
     libcerror_error_t **error )
{
	libpff_write_property_t property;

	static char *function      = "libpff_write_property_set_set_object";
	uint16_t mirror_value_type = 0;
	int property_index         = 0;
	int result                 = 0;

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
	if( memory_set(
	     &property,
	     0,
	     sizeof( libpff_write_property_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear property.",
		 function );

		return( -1 );
	}
	if( libpff_write_value_validate_entry_type(
	     (uint32_t) entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported entry type: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	if( sub_node_identifier == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid sub node identifier value out of bounds.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_mirror_value_type(
	          property_set,
	          entry_type,
	          &mirror_value_type,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve mirror value type of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( result != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 " of property: 0x%04" PRIx16 " - expected: 0x%04" PRIx16 ".",
		 function,
		 (uint16_t) LIBPFF_VALUE_TYPE_OBJECT,
		 entry_type,
		 mirror_value_type );

		return( -1 );
	}
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( ( result != 0 )
	      && ( property_set->properties[ property_index ].transaction != NULL )
	      && ( ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	property.entry_type      = entry_type;
	property.value_type      = LIBPFF_VALUE_TYPE_OBJECT;
	property.flags           = LIBPFF_WRITE_PROPERTY_FLAG_OBJECT;
	property.value_data_size = LIBPFF_WRITE_VALUE_OBJECT_DATA_SIZE;

	property.value_data = (uint8_t *) memory_allocate(
	                                   sizeof( uint8_t ) * LIBPFF_WRITE_VALUE_OBJECT_DATA_SIZE );

	if( property.value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create value data.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 property.value_data,
	 sub_node_identifier );

	byte_stream_copy_from_uint32_little_endian(
	 &( property.value_data[ 4 ] ),
	 object_size );

	if( libpff_write_property_set_store_property(
	     property_set,
	     ndb,
	     &property,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to store property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		goto on_error;
	}
	return( 1 );

on_error:
	memory_free(
	 property.value_data );

	return( -1 );
}

/* Retrieves a value
 * The value data is NULL if it has no size or if it was spilled and is not
 * mirrored, it remains valid until the property set is changed
 * Returns 1 if successful, 0 if no such value or -1 on error
 */
int libpff_write_property_set_get_value(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint16_t *value_type,
     const uint8_t **value_data,
     size_t *value_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_get_value";
	int property_index    = 0;
	int result            = 0;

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
	if( value_type == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value type.",
		 function );

		return( -1 );
	}
	if( value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data.",
		 function );

		return( -1 );
	}
	if( value_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data size.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( result != 0 )
	{
		*value_type      = property_set->properties[ property_index ].value_type;
		*value_data      = property_set->properties[ property_index ].value_data;
		*value_data_size = (size_t) property_set->properties[ property_index ].value_data_size;
	}
	return( result );
}

/* Retrieves the data identifier of a value that was spilled:
 * the identifier of the data of its sub node
 * The row of a table refers to this data instead of to a copy of it
 * Returns 1 if successful, 0 if no such value or if the value was not spilled
 * or -1 on error
 */
int libpff_write_property_set_get_value_data_identifier(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint64_t *data_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_get_value_data_identifier";
	int property_index    = 0;
	int result            = 0;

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
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( ( result == 0 )
	      || ( ( property_set->properties[ property_index ].flags & LIBPFF_WRITE_PROPERTY_FLAG_SPILLED ) == 0 )
	      || ( property_set->properties[ property_index ].sub_node_data_identifier == 0 ) )
	{
		return( 0 );
	}
	*data_identifier = property_set->properties[ property_index ].sub_node_data_identifier;

	return( 1 );
}

/* Removes a value
 * The blocks of a value that was spilled are marked as deleted,
 * the NDB is only needed for such a value
 * Returns 1 if successful, 0 if no such value or -1 on error
 */
int libpff_write_property_set_remove_value(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     libcerror_error_t **error )
{
	libpff_write_property_t *property = NULL;
	static char *function             = "libpff_write_property_set_remove_value";
	int property_index                = 0;
	int result                        = 0;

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
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( result == 0 )
	{
		return( 0 );
	}
	property = &( property_set->properties[ property_index ] );

	if( property->transaction != NULL )
	{
		if( libpff_write_property_set_rollback_transaction(
		     ndb,
		     property->transaction,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to roll back transaction of property: 0x%04" PRIx16 ".",
			 function,
			 entry_type );

			return( -1 );
		}
	}
	property_set->total_value_data_size -= property->value_data_size;

	if( libpff_write_property_set_release_property(
	     property,
	     NULL,
	     0,
	     error ) != 1 )
	{
		/* The resources were freed
		 */
		libcerror_error_free(
		 error );
	}
	property_set->number_of_properties -= 1;

	while( property_index < property_set->number_of_properties )
	{
		property_set->properties[ property_index ] = property_set->properties[ property_index + 1 ];

		property_index++;
	}
	if( libpff_write_property_set_rebuild_lookup(
	     property_set,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to rebuild lookup table.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Opens a stream to set a value in parts
 * A property set can have a single open stream
 * The stream of a value type of fixed size or of a multi value of elements
 * of variable size is not supported
 * The data of the stream is kept in memory up to: the size of a heap
 * allocation with the spill policy immediately, the mirror value maximum size
 * for a mirror property, the retained value maximum size with the spill
 * policy at write
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_open_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint16_t entry_type,
     uint16_t value_type,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_property_set_open_stream";
	size_t element_size          = 0;
	size_t fixed_size            = 0;
	size_t stream_buffer_limit   = 0;
	size_t stream_buffer_size    = 0;
	uint16_t mirror_value_type   = 0;
	int result                   = 0;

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
	if( property_set->stream_is_open != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid property set - a stream is already open.",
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
	if( libpff_write_value_validate_entry_type(
	     (uint32_t) entry_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported entry type: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	if( libpff_write_value_type_get_sizes(
	     value_type,
	     &fixed_size,
	     &element_size,
	     error ) != 1 )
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
	if( ( fixed_size != 0 )
	 || ( libpff_write_value_type_is_variable_multi_value(
	       value_type ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 " - not supported as stream.",
		 function,
		 value_type );

		return( -1 );
	}
	result = libpff_write_property_set_get_mirror_value_type(
	          property_set,
	          entry_type,
	          &mirror_value_type,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve mirror value type of property: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( result != 0 )
	{
		if( value_type != mirror_value_type )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported value type: 0x%04" PRIx16 " of property: 0x%04" PRIx16 " - expected: 0x%04" PRIx16 ".",
			 function,
			 value_type,
			 entry_type,
			 mirror_value_type );

			return( -1 );
		}
		stream_buffer_limit = LIBPFF_WRITE_MIRROR_VALUE_MAXIMUM_SIZE;
	}
	else if( property_set->spill_policy == LIBPFF_WRITE_SPILL_AT_WRITE )
	{
		stream_buffer_limit = LIBPFF_WRITE_RETAINED_VALUE_MAXIMUM_SIZE;
	}
	else
	{
		stream_buffer_limit = LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE;
	}
	stream_buffer_size = stream_buffer_limit;

	if( stream_buffer_size > LIBPFF_WRITE_PROPERTY_SET_INITIAL_STREAM_BUFFER_SIZE )
	{
		stream_buffer_size = LIBPFF_WRITE_PROPERTY_SET_INITIAL_STREAM_BUFFER_SIZE;
	}
	property_set->stream_buffer = (uint8_t *) memory_allocate(
	                                           sizeof( uint8_t ) * stream_buffer_size );

	if( property_set->stream_buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create stream buffer.",
		 function );

		return( -1 );
	}
	property_set->stream_buffer_size     = 0;
	property_set->stream_buffer_capacity = stream_buffer_size;
	property_set->stream_buffer_limit    = stream_buffer_limit;
	property_set->stream_data_size       = 0;
	property_set->stream_entry_type      = entry_type;
	property_set->stream_value_type      = value_type;
	property_set->stream_ndb             = ndb;
	property_set->stream_is_open         = 1;

	return( 1 );
}

/* Discards the open stream
 * If rollback is not 0 the blocks that were written are marked as deleted
 * The NDB can be NULL, in which case that of the stream is used
 * The resources are freed even if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_discard_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     uint8_t rollback,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_discard_stream";
	int result            = 1;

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
		ndb = property_set->stream_ndb;
	}
	if( property_set->stream_data_tree != NULL )
	{
		if( libpff_write_data_tree_free(
		     &( property_set->stream_data_tree ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free data tree.",
			 function );

			result = -1;
		}
		property_set->stream_data_tree = NULL;
	}
	if( property_set->stream_transaction != NULL )
	{
		if( rollback != 0 )
		{
			if( libpff_write_property_set_rollback_transaction(
			     ndb,
			     property_set->stream_transaction,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to roll back transaction.",
				 function );

				result = -1;
			}
		}
		if( libpff_write_transaction_free(
		     &( property_set->stream_transaction ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free transaction.",
			 function );

			result = -1;
		}
		property_set->stream_transaction = NULL;
	}
	if( property_set->stream_buffer != NULL )
	{
		memory_free(
		 property_set->stream_buffer );

		property_set->stream_buffer = NULL;
	}
	property_set->stream_buffer_size     = 0;
	property_set->stream_buffer_capacity = 0;
	property_set->stream_buffer_limit    = 0;
	property_set->stream_data_size       = 0;
	property_set->stream_entry_type      = 0;
	property_set->stream_value_type      = 0;
	property_set->stream_ndb             = NULL;
	property_set->stream_is_open         = 0;

	return( result );
}

/* Writes data to the open stream
 * The data is kept in memory until it exceeds the maximum size of the stream
 * buffer, after that it is written as the data of a sub node if the spill
 * policy is immediately and the property is not a mirror property
 * The stream is aborted, hence the blocks that were written are marked as
 * deleted, if the data exceeds the maximum size of a mirror property or of
 * a retained value, or the maximum data size of a node, or if the data
 * cannot be written
 * Returns the number of bytes written or -1 on error
 */
ssize_t libpff_write_property_set_write_stream(
         libpff_write_property_set_t *property_set,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error )
{
	void *reallocation            = NULL;
	static char *function         = "libpff_write_property_set_write_stream";
	size_t stream_buffer_capacity = 0;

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
	if( property_set->stream_is_open == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid property set - no stream is open.",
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
	if( buffer_size == 0 )
	{
		return( 0 );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( ( property_set->stream_data_size > (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE )
	 || ( (uint64_t) buffer_size > ( (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE - property_set->stream_data_size ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid buffer size - size of stream of property: 0x%04" PRIx16 " exceeds maximum.",
		 function,
		 property_set->stream_entry_type );

		goto on_error;
	}
	if( property_set->stream_data_tree == NULL )
	{
		if( buffer_size <= ( property_set->stream_buffer_limit - property_set->stream_buffer_size ) )
		{
			stream_buffer_capacity = property_set->stream_buffer_capacity;

			while( ( property_set->stream_buffer_size + buffer_size ) > stream_buffer_capacity )
			{
				stream_buffer_capacity *= 2;
			}
			if( stream_buffer_capacity > property_set->stream_buffer_limit )
			{
				stream_buffer_capacity = property_set->stream_buffer_limit;
			}
			if( stream_buffer_capacity > property_set->stream_buffer_capacity )
			{
				reallocation = memory_reallocate(
				                property_set->stream_buffer,
				                sizeof( uint8_t ) * stream_buffer_capacity );

				if( reallocation == NULL )
				{
					/* The stream is not changed
					 */
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_MEMORY,
					 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
					 "%s: unable to resize stream buffer.",
					 function );

					return( -1 );
				}
				property_set->stream_buffer          = (uint8_t *) reallocation;
				property_set->stream_buffer_capacity = stream_buffer_capacity;
			}
			if( memory_copy(
			     &( property_set->stream_buffer[ property_set->stream_buffer_size ] ),
			     buffer,
			     buffer_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy buffer to stream buffer.",
				 function );

				goto on_error;
			}
			property_set->stream_buffer_size += buffer_size;
			property_set->stream_data_size   += buffer_size;

			return( (ssize_t) buffer_size );
		}
		if( property_set->stream_buffer_limit != (size_t) LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid buffer size - size of stream of property: 0x%04" PRIx16 " exceeds maximum of: %" PRIzd ".",
			 function,
			 property_set->stream_entry_type,
			 property_set->stream_buffer_limit );

			goto on_error;
		}
		/* The data no longer fits a heap allocation
		 */
		if( libpff_write_transaction_initialize(
		     &( property_set->stream_transaction ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create stream transaction.",
			 function );

			goto on_error;
		}
		if( libpff_write_data_tree_initialize(
		     &( property_set->stream_data_tree ),
		     property_set->stream_ndb,
		     property_set->stream_transaction,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create stream data tree.",
			 function );

			goto on_error;
		}
		if( property_set->stream_buffer_size > 0 )
		{
			if( libpff_write_data_tree_write_buffer(
			     property_set->stream_data_tree,
			     property_set->stream_buffer,
			     property_set->stream_buffer_size,
			     error ) != (ssize_t) property_set->stream_buffer_size )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write stream buffer to data tree.",
				 function );

				goto on_error;
			}
		}
		memory_free(
		 property_set->stream_buffer );

		property_set->stream_buffer          = NULL;
		property_set->stream_buffer_size     = 0;
		property_set->stream_buffer_capacity = 0;
	}
	if( libpff_write_data_tree_write_buffer(
	     property_set->stream_data_tree,
	     buffer,
	     buffer_size,
	     error ) != (ssize_t) buffer_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write buffer to data tree.",
		 function );

		goto on_error;
	}
	property_set->stream_data_size += buffer_size;

	return( (ssize_t) buffer_size );

on_error:
	libpff_write_property_set_discard_stream(
	 property_set,
	 NULL,
	 1,
	 NULL );

	return( -1 );
}

/* Closes the open stream
 * The data of the stream is validated and stored as libpff_write_property_set_set_value
 * would, a value of the same entry type is replaced and keeps its position
 * The stream is aborted, hence the blocks that were written are marked as deleted,
 * if the function fails
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_close_stream(
     libpff_write_property_set_t *property_set,
     libcerror_error_t **error )
{
	libpff_write_property_t property;

	static char *function        = "libpff_write_property_set_close_stream";
	uint64_t data_identifier     = 0;
	uint64_t data_size           = 0;
	uint32_t sub_node_identifier = 0;
	int property_index           = 0;
	int result                   = 0;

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
	if( property_set->stream_is_open == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid property set - no stream is open.",
		 function );

		return( -1 );
	}
	if( property_set->stream_data_tree == NULL )
	{
		/* The stream is no longer open for the function that stores the value
		 */
		result = libpff_write_property_set_set_value(
		          property_set,
		          property_set->stream_ndb,
		          property_set->stream_entry_type,
		          property_set->stream_value_type,
		          property_set->stream_buffer,
		          property_set->stream_buffer_size,
		          error );

		if( result != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set value of property: 0x%04" PRIx16 ".",
			 function,
			 property_set->stream_entry_type );

			goto on_error;
		}
		if( libpff_write_property_set_discard_stream(
		     property_set,
		     NULL,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free stream.",
			 function );

			return( -1 );
		}
		return( 1 );
	}
	if( memory_set(
	     &property,
	     0,
	     sizeof( libpff_write_property_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear property.",
		 function );

		goto on_error;
	}
	if( libpff_write_value_validate_size(
	     property_set->stream_value_type,
	     (size64_t) property_set->stream_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported size of stream of property: 0x%04" PRIx16 " with value type: 0x%04" PRIx16 ".",
		 function,
		 property_set->stream_entry_type,
		 property_set->stream_value_type );

		goto on_error;
	}
	/* Make sure the property can be stored before the last block is written
	 */
	result = libpff_write_property_set_get_property_index(
	          property_set,
	          property_set->stream_entry_type,
	          &property_index,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve index of property: 0x%04" PRIx16 ".",
		 function,
		 property_set->stream_entry_type );

		goto on_error;
	}
	else if( result == 0 )
	{
		if( libpff_write_property_set_reserve(
		     property_set,
		     property_set->number_of_properties + 1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
			 "%s: unable to reserve property.",
			 function );

			goto on_error;
		}
	}
	if( libpff_write_ndb_allocate_node_identifier(
	     property_set->stream_ndb,
	     LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
	     &sub_node_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to allocate sub node identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_finalize(
	     property_set->stream_data_tree,
	     &data_identifier,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finalize stream data tree.",
		 function );

		goto on_error;
	}
	property.entry_type               = property_set->stream_entry_type;
	property.value_type               = property_set->stream_value_type;
	property.flags                    = LIBPFF_WRITE_PROPERTY_FLAG_SPILLED;
	property.value_data_size          = (uint32_t) property_set->stream_data_size;
	property.sub_node_identifier      = sub_node_identifier;
	property.sub_node_data_identifier = data_identifier;
	property.transaction              = property_set->stream_transaction;

	if( libpff_write_property_set_store_property(
	     property_set,
	     property_set->stream_ndb,
	     &property,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to store property: 0x%04" PRIx16 ".",
		 function,
		 property_set->stream_entry_type );

		goto on_error;
	}
	/* The transaction was taken over by the property
	 */
	property_set->stream_transaction = NULL;

	if( libpff_write_property_set_discard_stream(
	     property_set,
	     NULL,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free stream.",
		 function );

		return( -1 );
	}
	return( 1 );

on_error:
	libpff_write_property_set_discard_stream(
	 property_set,
	 NULL,
	 1,
	 NULL );

	return( -1 );
}

/* Aborts the open stream
 * The blocks that were written are marked as deleted
 * The function has no effect if no stream is open
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_set_abort_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_set_abort_stream";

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
	if( property_set->stream_is_open == 0 )
	{
		return( 1 );
	}
	if( libpff_write_property_set_discard_stream(
	     property_set,
	     ndb,
	     1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to discard stream.",
		 function );

		return( -1 );
	}
	return( 1 );
}

