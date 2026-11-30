/*
 * The write sub node tree functions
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

#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_ndb.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_transaction.h"

#include "pff_local_descriptors_node.h"

/* The initial number of entries that can be stored
 */
#define LIBPFF_WRITE_SUB_NODE_TREE_INITIAL_CAPACITY	16

/* Creates a sub node tree
 * Make sure the value sub_node_tree is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_initialize(
     libpff_write_sub_node_tree_t **sub_node_tree,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_sub_node_tree_initialize";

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
	if( *sub_node_tree != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid sub node tree value already set.",
		 function );

		return( -1 );
	}
	*sub_node_tree = memory_allocate_structure(
	                  libpff_write_sub_node_tree_t );

	if( *sub_node_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create sub node tree.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *sub_node_tree,
	     0,
	     sizeof( libpff_write_sub_node_tree_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear sub node tree.",
		 function );

		goto on_error;
	}
	( *sub_node_tree )->is_sorted = 1;

	return( 1 );

on_error:
	if( *sub_node_tree != NULL )
	{
		memory_free(
		 *sub_node_tree );

		*sub_node_tree = NULL;
	}
	return( -1 );
}

/* Frees a sub node tree
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_free(
     libpff_write_sub_node_tree_t **sub_node_tree,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_sub_node_tree_free";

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
	if( *sub_node_tree != NULL )
	{
		if( ( *sub_node_tree )->entries != NULL )
		{
			memory_free(
			 ( *sub_node_tree )->entries );
		}
		memory_free(
		 *sub_node_tree );

		*sub_node_tree = NULL;
	}
	return( 1 );
}

/* Retrieves the number of entries
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_get_number_of_entries(
     libpff_write_sub_node_tree_t *sub_node_tree,
     int *number_of_entries,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_sub_node_tree_get_number_of_entries";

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
	*number_of_entries = sub_node_tree->number_of_entries;

	return( 1 );
}

/* Retrieves the size of the data of the sub nodes
 * Which is the sum of the data sizes the sub nodes were appended with:
 * the size of the data of every sub node and of the data of its sub nodes
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_get_data_size(
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint64_t *data_size,
     libcerror_error_t **error )
{
	static char *function   = "libpff_write_sub_node_tree_get_data_size";
	uint64_t safe_data_size = 0;
	int entry_index         = 0;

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
	if( ( sub_node_tree->number_of_entries < 0 )
	 || ( sub_node_tree->number_of_entries > sub_node_tree->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid sub node tree - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data size.",
		 function );

		return( -1 );
	}
	for( entry_index = 0;
	     entry_index < sub_node_tree->number_of_entries;
	     entry_index++ )
	{
		if( sub_node_tree->entries[ entry_index ].data_size > ( (uint64_t) UINT64_MAX - safe_data_size ) )
		{
			safe_data_size = (uint64_t) UINT64_MAX;

			break;
		}
		safe_data_size += sub_node_tree->entries[ entry_index ].data_size;
	}
	*data_size = safe_data_size;

	return( 1 );
}

/* Appends a sub node
 * The sub nodes identifier is 0 if the sub node has no sub nodes
 * The data size is the size of the data of the sub node and of the data
 * of its sub nodes, it is not stored
 * The maximum number of sub nodes is 173400, that of a branch node (SIBLOCK)
 * of 510 entries with leaf nodes (SLBLOCK) of 340 entries
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_append(
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint32_t identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     uint64_t data_size,
     libcerror_error_t **error )
{
	libpff_write_sub_node_entry_t *entry = NULL;
	void *reallocation                   = NULL;
	static char *function                = "libpff_write_sub_node_tree_append";
	int capacity                         = 0;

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
	if( ( sub_node_tree->number_of_entries < 0 )
	 || ( sub_node_tree->number_of_entries > sub_node_tree->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid sub node tree - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( sub_node_tree->number_of_entries >= LIBPFF_WRITE_MAXIMUM_SUB_NODES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of sub nodes value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( identifier == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid identifier value out of bounds.",
		 function );

		return( -1 );
	}
	if( sub_node_tree->number_of_entries == sub_node_tree->capacity )
	{
		if( sub_node_tree->capacity == 0 )
		{
			capacity = LIBPFF_WRITE_SUB_NODE_TREE_INITIAL_CAPACITY;
		}
		else if( sub_node_tree->capacity > ( LIBPFF_WRITE_MAXIMUM_SUB_NODES / 2 ) )
		{
			capacity = LIBPFF_WRITE_MAXIMUM_SUB_NODES;
		}
		else
		{
			capacity = sub_node_tree->capacity * 2;
		}
		reallocation = memory_reallocate(
		                sub_node_tree->entries,
		                sizeof( libpff_write_sub_node_entry_t ) * (size_t) capacity );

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
		sub_node_tree->entries  = (libpff_write_sub_node_entry_t *) reallocation;
		sub_node_tree->capacity = capacity;
	}
	/* The entries are sorted as long as the identifiers are appended in ascending order
	 */
	if( ( sub_node_tree->number_of_entries > 0 )
	 && ( identifier <= sub_node_tree->entries[ sub_node_tree->number_of_entries - 1 ].identifier ) )
	{
		sub_node_tree->is_sorted = 0;
	}
	entry = &( sub_node_tree->entries[ sub_node_tree->number_of_entries ] );

	entry->identifier           = identifier;
	entry->data_identifier      = data_identifier;
	entry->sub_nodes_identifier = sub_nodes_identifier;
	entry->data_size            = data_size;

	sub_node_tree->number_of_entries += 1;

	return( 1 );
}

/* Sorts the entries by identifier
 * The entries are sorted in place using heap sort, which needs no additional memory
 * Returns 1 if successful or -1 on error, which includes an identifier
 * that is used by more than one entry
 */
int libpff_write_sub_node_tree_sort(
     libpff_write_sub_node_tree_t *sub_node_tree,
     libcerror_error_t **error )
{
	libpff_write_sub_node_entry_t entry;

	libpff_write_sub_node_entry_t *entries = NULL;
	static char *function                  = "libpff_write_sub_node_tree_sort";
	int child_index                        = 0;
	int entry_index                        = 0;
	int heap_size                          = 0;
	int number_of_entries                  = 0;
	int parent_index                       = 0;
	int sift_index                         = 0;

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
	if( sub_node_tree->is_sorted != 0 )
	{
		return( 1 );
	}
	if( ( sub_node_tree->entries == NULL )
	 || ( sub_node_tree->number_of_entries < 0 )
	 || ( sub_node_tree->number_of_entries > sub_node_tree->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid sub node tree - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	entries           = sub_node_tree->entries;
	number_of_entries = sub_node_tree->number_of_entries;

	/* Build a max-heap by sifting down the entries of the first half in reverse order,
	 * then repeatedly move the largest entry behind the heap and restore the heap
	 */
	parent_index = number_of_entries / 2;
	heap_size    = number_of_entries;

	while( heap_size > 1 )
	{
		if( parent_index > 0 )
		{
			parent_index -= 1;

			entry = entries[ parent_index ];
		}
		else
		{
			heap_size -= 1;

			entry                = entries[ heap_size ];
			entries[ heap_size ] = entries[ 0 ];
		}
		/* Sift down the entry, starting at the position that became available
		 */
		sift_index = parent_index;

		while( sift_index < ( heap_size / 2 ) )
		{
			child_index = ( sift_index * 2 ) + 1;

			if( ( ( child_index + 1 ) < heap_size )
			 && ( entries[ child_index + 1 ].identifier > entries[ child_index ].identifier ) )
			{
				child_index += 1;
			}
			if( entries[ child_index ].identifier <= entry.identifier )
			{
				break;
			}
			entries[ sift_index ] = entries[ child_index ];

			sift_index = child_index;
		}
		entries[ sift_index ] = entry;
	}
	for( entry_index = 1;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		if( entries[ entry_index ].identifier == entries[ entry_index - 1 ].identifier )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
			 "%s: invalid sub node tree - identifier: %" PRIu32 " (0x%08" PRIx32 ") used by more than one entry.",
			 function,
			 entries[ entry_index ].identifier,
			 entries[ entry_index ].identifier );

			return( -1 );
		}
	}
	sub_node_tree->is_sorted = 1;

	return( 1 );
}

/* Writes the data of a leaf node (SLBLOCK), also see [MS-PST] 2.2.2.8.3.3.1
 * The entries must be sorted by identifier
 * The data size must be at least 8 + ( 24 x number of entries )
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_write_leaf_node_data(
     uint8_t *data,
     size_t data_size,
     const libpff_write_sub_node_entry_t *entries,
     int number_of_entries,
     size_t *node_data_size,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_sub_node_tree_write_leaf_node_data";
	size_t data_offset         = 0;
	size_t safe_node_data_size = 0;
	int entry_index            = 0;

	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( entries == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entries.",
		 function );

		return( -1 );
	}
	if( ( number_of_entries <= 0 )
	 || ( number_of_entries > LIBPFF_WRITE_SUB_NODE_LEAF_MAXIMUM_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( node_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node data size.",
		 function );

		return( -1 );
	}
	safe_node_data_size = sizeof( pff_local_descriptors_node_64bit_t )
	                    + ( (size_t) number_of_entries * sizeof( pff_local_descriptor_leaf_node_entry_type_64bit_t ) );

	if( data_size < safe_node_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid data size value too small.",
		 function );

		return( -1 );
	}
	for( entry_index = 1;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		if( entries[ entry_index ].identifier <= entries[ entry_index - 1 ].identifier )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported entry: %d - identifier: %" PRIu32 " (0x%08" PRIx32 ") not in ascending order.",
			 function,
			 entry_index,
			 entries[ entry_index ].identifier,
			 entries[ entry_index ].identifier );

			return( -1 );
		}
	}
	( (pff_local_descriptors_node_64bit_t *) data )->signature = 0x02;
	( (pff_local_descriptors_node_64bit_t *) data )->level     = 0x00;

	byte_stream_copy_from_uint16_little_endian(
	 ( (pff_local_descriptors_node_64bit_t *) data )->number_of_entries,
	 (uint16_t) number_of_entries );

	byte_stream_copy_from_uint32_little_endian(
	 ( (pff_local_descriptors_node_64bit_t *) data )->padding1,
	 0 );

	data_offset = sizeof( pff_local_descriptors_node_64bit_t );

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		/* The identifier is stored as a 64-bit value of which the upper 32 bits are 0
		 */
		byte_stream_copy_from_uint64_little_endian(
		 ( (pff_local_descriptor_leaf_node_entry_type_64bit_t *) &( data[ data_offset ] ) )->identifier,
		 (uint64_t) entries[ entry_index ].identifier );

		byte_stream_copy_from_uint64_little_endian(
		 ( (pff_local_descriptor_leaf_node_entry_type_64bit_t *) &( data[ data_offset ] ) )->data_identifier,
		 entries[ entry_index ].data_identifier );

		byte_stream_copy_from_uint64_little_endian(
		 ( (pff_local_descriptor_leaf_node_entry_type_64bit_t *) &( data[ data_offset ] ) )->local_descriptors_identifier,
		 entries[ entry_index ].sub_nodes_identifier );

		data_offset += sizeof( pff_local_descriptor_leaf_node_entry_type_64bit_t );
	}
	*node_data_size = safe_node_data_size;

	return( 1 );
}

/* Writes the data of a branch node (SIBLOCK), also see [MS-PST] 2.2.2.8.3.3.2
 * The identifier of an entry is the first identifier of a leaf node (SLBLOCK)
 * and its data identifier the (block) identifier of that leaf node
 * The entries must be sorted by identifier
 * The data size must be at least 8 + ( 16 x number of entries )
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_write_branch_node_data(
     uint8_t *data,
     size_t data_size,
     const libpff_write_sub_node_entry_t *entries,
     int number_of_entries,
     size_t *node_data_size,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_sub_node_tree_write_branch_node_data";
	size_t data_offset         = 0;
	size_t safe_node_data_size = 0;
	int entry_index            = 0;

	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( entries == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entries.",
		 function );

		return( -1 );
	}
	if( ( number_of_entries <= 0 )
	 || ( number_of_entries > LIBPFF_WRITE_SUB_NODE_BRANCH_MAXIMUM_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( node_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node data size.",
		 function );

		return( -1 );
	}
	safe_node_data_size = sizeof( pff_local_descriptors_node_64bit_t )
	                    + ( (size_t) number_of_entries * sizeof( pff_local_descriptor_branch_node_entry_type_64bit_t ) );

	if( data_size < safe_node_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid data size value too small.",
		 function );

		return( -1 );
	}
	for( entry_index = 1;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		if( entries[ entry_index ].identifier <= entries[ entry_index - 1 ].identifier )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: unsupported entry: %d - identifier: %" PRIu32 " (0x%08" PRIx32 ") not in ascending order.",
			 function,
			 entry_index,
			 entries[ entry_index ].identifier,
			 entries[ entry_index ].identifier );

			return( -1 );
		}
	}
	( (pff_local_descriptors_node_64bit_t *) data )->signature = 0x02;
	( (pff_local_descriptors_node_64bit_t *) data )->level     = 0x01;

	byte_stream_copy_from_uint16_little_endian(
	 ( (pff_local_descriptors_node_64bit_t *) data )->number_of_entries,
	 (uint16_t) number_of_entries );

	byte_stream_copy_from_uint32_little_endian(
	 ( (pff_local_descriptors_node_64bit_t *) data )->padding1,
	 0 );

	data_offset = sizeof( pff_local_descriptors_node_64bit_t );

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		/* The identifier is stored as a 64-bit value of which the upper 32 bits are 0
		 */
		byte_stream_copy_from_uint64_little_endian(
		 ( (pff_local_descriptor_branch_node_entry_type_64bit_t *) &( data[ data_offset ] ) )->identifier,
		 (uint64_t) entries[ entry_index ].identifier );

		byte_stream_copy_from_uint64_little_endian(
		 ( (pff_local_descriptor_branch_node_entry_type_64bit_t *) &( data[ data_offset ] ) )->sub_node_identifier,
		 entries[ entry_index ].data_identifier );

		data_offset += sizeof( pff_local_descriptor_branch_node_entry_type_64bit_t );
	}
	*node_data_size = safe_node_data_size;

	return( 1 );
}

/* Writes the sub node tree
 * The entries are sorted by identifier first
 * The sub nodes identifier is: 0 if there are no entries, that of a leaf node (SLBLOCK)
 * for up to 340 entries or that of a branch node (SIBLOCK) with leaf nodes
 * of 340 entries otherwise
 * The transaction can be NULL for blocks that are permanent
 * Returns 1 if successful or -1 on error
 */
int libpff_write_sub_node_tree_write(
     libpff_write_sub_node_tree_t *sub_node_tree,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	libpff_write_sub_node_entry_t *branch_entries = NULL;
	uint8_t *node_data                            = NULL;
	static char *function                         = "libpff_write_sub_node_tree_write";
	size_t node_data_size                         = 0;
	uint64_t identifier                           = 0;
	int entry_index                               = 0;
	int number_of_branch_entries                  = 0;
	int number_of_leaf_entries                    = 0;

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
	if( ( sub_node_tree->number_of_entries < 0 )
	 || ( sub_node_tree->number_of_entries > LIBPFF_WRITE_MAXIMUM_SUB_NODES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid sub node tree - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( sub_node_tree->number_of_entries == 0 )
	{
		*sub_nodes_identifier = 0;

		return( 1 );
	}
	if( libpff_write_sub_node_tree_sort(
	     sub_node_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to sort entries.",
		 function );

		return( -1 );
	}
	node_data = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

	if( node_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create node data.",
		 function );

		goto on_error;
	}
	if( sub_node_tree->number_of_entries > LIBPFF_WRITE_SUB_NODE_LEAF_MAXIMUM_ENTRIES )
	{
		branch_entries = (libpff_write_sub_node_entry_t *) memory_allocate(
		                                                    sizeof( libpff_write_sub_node_entry_t ) * LIBPFF_WRITE_SUB_NODE_BRANCH_MAXIMUM_ENTRIES );

		if( branch_entries == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create branch entries.",
			 function );

			goto on_error;
		}
	}
	while( entry_index < sub_node_tree->number_of_entries )
	{
		number_of_leaf_entries = sub_node_tree->number_of_entries - entry_index;

		if( number_of_leaf_entries > LIBPFF_WRITE_SUB_NODE_LEAF_MAXIMUM_ENTRIES )
		{
			number_of_leaf_entries = LIBPFF_WRITE_SUB_NODE_LEAF_MAXIMUM_ENTRIES;
		}
		if( libpff_write_sub_node_tree_write_leaf_node_data(
		     node_data,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
		     &( sub_node_tree->entries[ entry_index ] ),
		     number_of_leaf_entries,
		     &node_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to write leaf node data.",
			 function );

			goto on_error;
		}
		if( libpff_write_ndb_write_block(
		     ndb,
		     transaction,
		     node_data,
		     (uint16_t) node_data_size,
		     1,
		     &identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write leaf node block.",
			 function );

			goto on_error;
		}
		if( branch_entries != NULL )
		{
			/* The key of a branch node entry is the first identifier of the leaf node
			 */
			branch_entries[ number_of_branch_entries ].identifier           = sub_node_tree->entries[ entry_index ].identifier;
			branch_entries[ number_of_branch_entries ].data_identifier      = identifier;
			branch_entries[ number_of_branch_entries ].sub_nodes_identifier = 0;

			number_of_branch_entries += 1;
		}
		entry_index += number_of_leaf_entries;
	}
	if( branch_entries != NULL )
	{
		if( libpff_write_sub_node_tree_write_branch_node_data(
		     node_data,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
		     branch_entries,
		     number_of_branch_entries,
		     &node_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to write branch node data.",
			 function );

			goto on_error;
		}
		if( libpff_write_ndb_write_block(
		     ndb,
		     transaction,
		     node_data,
		     (uint16_t) node_data_size,
		     1,
		     &identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write branch node block.",
			 function );

			goto on_error;
		}
		memory_free(
		 branch_entries );

		branch_entries = NULL;
	}
	memory_free(
	 node_data );

	*sub_nodes_identifier = identifier;

	return( 1 );

on_error:
	if( branch_entries != NULL )
	{
		memory_free(
		 branch_entries );
	}
	if( node_data != NULL )
	{
		memory_free(
		 node_data );
	}
	return( -1 );
}

