/*
 * Write property context functions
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
#include "libpff_write_bth.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_heap.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_context.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_transaction.h"
#include "libpff_write_value.h"

/* Sorts the indexes of properties by the entry type of the properties
 * Which uses an in-place heap sort
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_context_sort_property_indexes(
     libpff_write_property_set_t *property_set,
     int *property_indexes,
     int number_of_property_indexes,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_property_context_sort_property_indexes";
	int child_index       = 0;
	int end_index         = 0;
	int parent_index      = 0;
	int property_index    = 0;
	int start_index       = 0;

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
	if( property_indexes == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid property indexes.",
		 function );

		return( -1 );
	}
	if( ( number_of_property_indexes < 0 )
	 || ( number_of_property_indexes > property_set->number_of_properties ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of property indexes value out of bounds.",
		 function );

		return( -1 );
	}
	for( property_index = 0;
	     property_index < number_of_property_indexes;
	     property_index++ )
	{
		if( ( property_indexes[ property_index ] < 0 )
		 || ( property_indexes[ property_index ] >= property_set->number_of_properties ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid property index: %d value out of bounds.",
			 function,
			 property_index );

			return( -1 );
		}
	}
	start_index = number_of_property_indexes / 2;
	end_index   = number_of_property_indexes;

	while( end_index > 1 )
	{
		if( start_index > 0 )
		{
			/* Build the heap
			 */
			start_index--;
		}
		else
		{
			/* Move the largest value behind the heap
			 */
			end_index--;

			property_index                = property_indexes[ end_index ];
			property_indexes[ end_index ] = property_indexes[ 0 ];
			property_indexes[ 0 ]         = property_index;
		}
		parent_index   = start_index;
		property_index = property_indexes[ parent_index ];

		while( parent_index < ( end_index / 2 ) )
		{
			child_index = ( 2 * parent_index ) + 1;

			if( ( ( child_index + 1 ) < end_index )
			 && ( property_set->properties[ property_indexes[ child_index + 1 ] ].entry_type > property_set->properties[ property_indexes[ child_index ] ].entry_type ) )
			{
				child_index++;
			}
			if( property_set->properties[ property_index ].entry_type >= property_set->properties[ property_indexes[ child_index ] ].entry_type )
			{
				break;
			}
			property_indexes[ parent_index ] = property_indexes[ child_index ];

			parent_index = child_index;
		}
		property_indexes[ parent_index ] = property_index;
	}
	return( 1 );
}

/* Writes a property set as a property context, also see [MS-PST] 2.3.3
 * The property context is a heap with a b-tree-on-heap of a record per property
 * that consists of: the entry type as key, the value type and the value
 * The value is: the value data of a value type that is stored inline,
 * the heap identifier (HID) of a heap allocation with the value data,
 * the (sub) node identifier (NID) of value data larger than a heap allocation
 * or 0 if the value data has no size
 * The heap allocations of the values are made in the order the properties
 * were first set, the records are sorted by entry type
 * Value data larger than a heap allocation that was not spilled before is
 * written as the data of a sub node, the blocks are added to the transaction
 * A sub node of the sub node identifier, the data identifier and without
 * sub nodes of its own is appended to the sub node tree for every such value,
 * the sub node tree can be NULL if there is none
 * The sub node of an object value is the responsibility of the caller
 * The transaction can be NULL for blocks that are permanent
 * If the size entry type is not 0 the property set must contain a 32-bit
 * integer property of this entry type, its value is set to the size of
 * the object: the size of the data of the node, which is that of the heap,
 * and of the data of the sub nodes in the sub node tree, including those of
 * their sub nodes, as written by Outlook for the message size, of a size
 * of 4 GiB and more the lower 32 bits are stored
 * The data size is that of the data of the node, it can be NULL
 * Apart from the value of the size property the property set is not changed,
 * on error neither is the sub node tree
 * Returns 1 if successful or -1 on error
 */
int libpff_write_property_context_write(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint16_t size_entry_type,
     uint64_t *data_identifier,
     uint64_t *data_size,
     libcerror_error_t **error )
{
	uint8_t record_key[ LIBPFF_WRITE_PROPERTY_CONTEXT_KEY_SIZE ];
	uint8_t record_value[ LIBPFF_WRITE_PROPERTY_CONTEXT_VALUE_SIZE ];

	libpff_write_bth_t *bth              = NULL;
	libpff_write_data_tree_t *data_tree  = NULL;
	libpff_write_heap_t *heap            = NULL;
	libpff_write_property_t *property    = NULL;
	uint32_t *value_identifiers          = NULL;
	int *property_indexes                = NULL;
	int *sub_node_entry_indexes          = NULL;
	static char *function                = "libpff_write_property_context_write";
	uint64_t heap_data_size              = 0;
	uint64_t object_size                 = 0;
	uint64_t safe_data_identifier        = 0;
	uint64_t sub_node_data_identifier    = 0;
	uint64_t sub_node_data_size          = 0;
	uint64_t sub_nodes_data_size         = 0;
	uint32_t header_identifier           = 0;
	uint32_t value_identifier            = 0;
	uint8_t storage_type                 = 0;
	uint8_t sub_node_tree_is_sorted      = 0;
	int number_of_properties             = 0;
	int number_of_sub_node_entries       = 0;
	int number_of_sub_nodes              = 0;
	int property_index                   = 0;
	int record_index                     = 0;
	int size_property_index              = -1;
	int sub_node_tree_number_of_entries  = 0;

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
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid property set - a stream is open.",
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
	number_of_properties = property_set->number_of_properties;

	for( property_index = 0;
	     property_index < number_of_properties;
	     property_index++ )
	{
		property = &( property_set->properties[ property_index ] );

		if( ( ( property->flags & LIBPFF_WRITE_PROPERTY_FLAG_SPILLED ) != 0 )
		 || ( property->value_data_size > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) )
		{
			number_of_sub_nodes++;
		}
		if( ( size_entry_type != 0 )
		 && ( property->entry_type == size_entry_type ) )
		{
			size_property_index = property_index;
		}
	}
	if( size_entry_type != 0 )
	{
		if( size_property_index == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid property set - missing size property: 0x%04" PRIx16 ".",
			 function,
			 size_entry_type );

			return( -1 );
		}
		property = &( property_set->properties[ size_property_index ] );

		if( ( property->value_type != LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED )
		 || ( property->value_data == NULL )
		 || ( property->value_data_size != 4 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid property set - unsupported size property: 0x%04" PRIx16 ".",
			 function,
			 size_entry_type );

			return( -1 );
		}
	}
	if( number_of_sub_nodes > 0 )
	{
		if( sub_node_tree == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
			 "%s: invalid sub node tree.",
			 function );

			return( -1 );
		}
		sub_node_tree_number_of_entries = sub_node_tree->number_of_entries;
		sub_node_tree_is_sorted         = sub_node_tree->is_sorted;
	}
	if( number_of_properties > 0 )
	{
		property_indexes = (int *) memory_allocate(
		                            sizeof( int ) * number_of_properties );

		if( property_indexes == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create property indexes.",
			 function );

			goto on_error;
		}
		value_identifiers = (uint32_t *) memory_allocate(
		                                  sizeof( uint32_t ) * number_of_properties );

		if( value_identifiers == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create value identifiers.",
			 function );

			goto on_error;
		}
		/* The entry index in the sub node tree of the values
		 * that are written as the data of a sub node by this function
		 */
		sub_node_entry_indexes = (int *) memory_allocate(
		                                  sizeof( int ) * number_of_properties );

		if( sub_node_entry_indexes == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create sub node entry indexes.",
			 function );

			goto on_error;
		}
		for( property_index = 0;
		     property_index < number_of_properties;
		     property_index++ )
		{
			property_indexes[ property_index ]       = property_index;
			sub_node_entry_indexes[ property_index ] = -1;
		}
		if( libpff_write_property_context_sort_property_indexes(
		     property_set,
		     property_indexes,
		     number_of_properties,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to sort property indexes.",
			 function );

			goto on_error;
		}
	}
	if( libpff_write_heap_initialize(
	     &heap,
	     ndb,
	     transaction,
	     LIBPFF_WRITE_PROPERTY_CONTEXT_CLIENT_SIGNATURE,
	     LIBPFF_WRITE_HEAP_MODE_MEMORY,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_initialize(
	     &bth,
	     heap,
	     LIBPFF_WRITE_PROPERTY_CONTEXT_KEY_SIZE,
	     LIBPFF_WRITE_PROPERTY_CONTEXT_VALUE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create b-tree-on-heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_get_header_identifier(
	     bth,
	     &header_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve header identifier.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_set_user_root(
	     heap,
	     header_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set user root.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_reserve(
	     bth,
	     (uint64_t) number_of_properties,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to reserve records.",
		 function );

		goto on_error;
	}
	/* Determine the value of the records in the order
	 * the properties were first set
	 */
	for( property_index = 0;
	     property_index < number_of_properties;
	     property_index++ )
	{
		property = &( property_set->properties[ property_index ] );

		if( libpff_write_value_type_get_property_storage_type(
		     property->value_type,
		     &storage_type,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve storage type of property: 0x%04" PRIx16 ".",
			 function,
			 property->entry_type );

			goto on_error;
		}
		value_identifier = 0;

		if( storage_type == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
		{
			if( libpff_write_value_copy_to_inline_value(
			     property->value_type,
			     property->value_data,
			     (size_t) property->value_data_size,
			     &value_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
				 "%s: unable to copy value data of property: 0x%04" PRIx16 " to inline value.",
				 function,
				 property->entry_type );

				goto on_error;
			}
		}
		else if( ( property->flags & LIBPFF_WRITE_PROPERTY_FLAG_SPILLED ) != 0 )
		{
			if( storage_type != LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid property: 0x%04" PRIx16 " - unsupported storage type.",
				 function,
				 property->entry_type );

				goto on_error;
			}
			if( libpff_write_sub_node_tree_append(
			     sub_node_tree,
			     property->sub_node_identifier,
			     property->sub_node_data_identifier,
			     0,
			     (uint64_t) property->value_data_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to append sub node of property: 0x%04" PRIx16 ".",
				 function,
				 property->entry_type );

				goto on_error;
			}
			value_identifier = property->sub_node_identifier;
		}
		else if( property->value_data_size == 0 )
		{
			if( storage_type != LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: invalid property: 0x%04" PRIx16 " - missing value data.",
				 function,
				 property->entry_type );

				goto on_error;
			}
		}
		else if( property->value_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid property: 0x%04" PRIx16 " - missing value data.",
			 function,
			 property->entry_type );

			goto on_error;
		}
		else if( property->value_data_size <= LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
		{
			if( libpff_write_heap_allocate(
			     heap,
			     property->value_data,
			     (size_t) property->value_data_size,
			     &value_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate heap value of property: 0x%04" PRIx16 ".",
				 function,
				 property->entry_type );

				goto on_error;
			}
		}
		else
		{
			if( storage_type != LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid property: 0x%04" PRIx16 " - unsupported storage type.",
				 function,
				 property->entry_type );

				goto on_error;
			}
			/* The sub node is appended before its data is written, so that
			 * no memory needs to be allocated after a block was written
			 */
			if( libpff_write_ndb_allocate_node_identifier(
			     ndb,
			     LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
			     &value_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate sub node identifier of property: 0x%04" PRIx16 ".",
				 function,
				 property->entry_type );

				goto on_error;
			}
			if( libpff_write_sub_node_tree_append(
			     sub_node_tree,
			     value_identifier,
			     0,
			     0,
			     (uint64_t) property->value_data_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to append sub node of property: 0x%04" PRIx16 ".",
				 function,
				 property->entry_type );

				goto on_error;
			}
			sub_node_entry_indexes[ property_index ] = sub_node_tree->number_of_entries - 1;

			number_of_sub_node_entries++;
		}
		value_identifiers[ property_index ] = value_identifier;
	}
	/* The allocations of the heap are complete: the arrays of the records
	 * were reserved, hence the size of its data is known
	 */
	if( libpff_write_heap_get_data_size(
	     heap,
	     &heap_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of heap.",
		 function );

		goto on_error;
	}
	if( size_property_index != -1 )
	{
		if( sub_node_tree != NULL )
		{
			if( libpff_write_sub_node_tree_get_data_size(
			     sub_node_tree,
			     &sub_nodes_data_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve data size of sub nodes.",
				 function );

				goto on_error;
			}
		}
		/* The Inbox Repair Tool of Outlook determines the size as
		 * a 32-bit value and reports a message of which the message size
		 * differs by more than a tenth ("row doesn't match sub-object")
		 */
		object_size = ( heap_data_size + sub_nodes_data_size ) & 0xffffffffUL;
		property = &( property_set->properties[ size_property_index ] );

		byte_stream_copy_from_uint32_little_endian(
		 property->value_data,
		 (uint32_t) object_size );

		value_identifiers[ size_property_index ] = (uint32_t) object_size;
	}
	/* Set the records in the order of the entry type
	 */
	for( record_index = 0;
	     record_index < number_of_properties;
	     record_index++ )
	{
		property_index = property_indexes[ record_index ];
		property       = &( property_set->properties[ property_index ] );

		byte_stream_copy_from_uint16_little_endian(
		 record_key,
		 property->entry_type );

		byte_stream_copy_from_uint16_little_endian(
		 record_value,
		 property->value_type );

		byte_stream_copy_from_uint32_little_endian(
		 &( record_value[ 2 ] ),
		 value_identifiers[ property_index ] );

		if( libpff_write_bth_set_record(
		     bth,
		     (uint64_t) record_index,
		     record_key,
		     record_value,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set record: %d of property: 0x%04" PRIx16 ".",
			 function,
			 record_index,
			 property->entry_type );

			goto on_error;
		}
	}
	if( libpff_write_bth_finalize(
	     bth,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to finalize b-tree-on-heap.",
		 function );

		goto on_error;
	}
	/* Write the value data that is larger than a heap allocation
	 */
	for( property_index = 0;
	     ( property_index < number_of_properties ) && ( number_of_sub_node_entries > 0 );
	     property_index++ )
	{
		if( sub_node_entry_indexes[ property_index ] < 0 )
		{
			continue;
		}
		property = &( property_set->properties[ property_index ] );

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
		if( libpff_write_data_tree_write_buffer(
		     data_tree,
		     property->value_data,
		     (size_t) property->value_data_size,
		     error ) != (ssize_t) property->value_data_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write value data of property: 0x%04" PRIx16 " to data tree.",
			 function,
			 property->entry_type );

			goto on_error;
		}
		if( libpff_write_data_tree_finalize(
		     data_tree,
		     &sub_node_data_identifier,
		     &sub_node_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to finalize data tree of property: 0x%04" PRIx16 ".",
			 function,
			 property->entry_type );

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
		sub_node_tree->entries[ sub_node_entry_indexes[ property_index ] ].data_identifier = sub_node_data_identifier;

		number_of_sub_node_entries--;
	}
	if( libpff_write_heap_write(
	     heap,
	     &safe_data_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write heap.",
		 function );

		goto on_error;
	}
	/* The size of the object was determined before the heap was written
	 */
	if( libpff_write_heap_get_data_size(
	     heap,
	     &sub_node_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of heap.",
		 function );

		goto on_error;
	}
	if( sub_node_data_size != heap_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data size of heap value out of bounds.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_free(
	     &bth,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free b-tree-on-heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_free(
	     &heap,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free heap.",
		 function );

		goto on_error;
	}
	if( property_indexes != NULL )
	{
		memory_free(
		 property_indexes );
	}
	if( value_identifiers != NULL )
	{
		memory_free(
		 value_identifiers );
	}
	if( sub_node_entry_indexes != NULL )
	{
		memory_free(
		 sub_node_entry_indexes );
	}
	*data_identifier = safe_data_identifier;

	if( data_size != NULL )
	{
		*data_size = heap_data_size;
	}
	return( 1 );

on_error:
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	if( sub_node_entry_indexes != NULL )
	{
		memory_free(
		 sub_node_entry_indexes );
	}
	if( value_identifiers != NULL )
	{
		memory_free(
		 value_identifiers );
	}
	if( property_indexes != NULL )
	{
		memory_free(
		 property_indexes );
	}
	if( number_of_sub_nodes > 0 )
	{
		/* Remove the sub nodes that were appended
		 */
		sub_node_tree->number_of_entries = sub_node_tree_number_of_entries;
		sub_node_tree->is_sorted         = sub_node_tree_is_sorted;
	}
	return( -1 );
}

