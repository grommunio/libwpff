/*
 * Write node index functions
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
#include "libpff_write_definitions.h"
#include "libpff_write_node_index.h"

/* The initial number of other entries memory is allocated for
 */
#define LIBPFF_WRITE_NODE_INDEX_OTHER_INITIAL_CAPACITY	64

/* Creates a node index
 * Make sure the value node_index is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_initialize(
     libpff_write_node_index_t **node_index,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_initialize";

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
		 function );

		return( -1 );
	}
	if( *node_index != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid node index value already set.",
		 function );

		return( -1 );
	}
	*node_index = memory_allocate_structure(
	               libpff_write_node_index_t );

	if( *node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create node index.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *node_index,
	     0,
	     sizeof( libpff_write_node_index_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear node index.",
		 function );

		goto on_error;
	}
	( *node_index )->other_is_sorted = 1;

	return( 1 );

on_error:
	if( *node_index != NULL )
	{
		memory_free(
		 *node_index );

		*node_index = NULL;
	}
	return( -1 );
}

/* Frees a node index
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_free(
     libpff_write_node_index_t **node_index,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_free";
	int chunk_index       = 0;
	int run_index         = 0;

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
		 function );

		return( -1 );
	}
	if( *node_index != NULL )
	{
		for( run_index = 0;
		     run_index < LIBPFF_WRITE_NODE_INDEX_NUMBER_OF_RUNS;
		     run_index++ )
		{
			if( ( *node_index )->run_chunks[ run_index ] != NULL )
			{
				for( chunk_index = 0;
				     chunk_index < ( *node_index )->run_number_of_chunks[ run_index ];
				     chunk_index++ )
				{
					if( ( *node_index )->run_chunks[ run_index ][ chunk_index ] != NULL )
					{
						memory_free(
						 ( *node_index )->run_chunks[ run_index ][ chunk_index ] );
					}
				}
				memory_free(
				 ( *node_index )->run_chunks[ run_index ] );
			}
		}
		if( ( *node_index )->other_entries != NULL )
		{
			memory_free(
			 ( *node_index )->other_entries );
		}
		memory_free(
		 *node_index );

		*node_index = NULL;
	}
	return( 1 );
}

/* Sets the values of an entry
 * The entry data must be at least LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE bytes of size
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_entry_set_values(
     uint8_t *entry_data,
     uint32_t identifier,
     uint32_t parent_identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_entry_set_values";

	if( entry_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entry data.",
		 function );

		return( -1 );
	}
	if( data_identifier >= LIBPFF_WRITE_NODE_INDEX_MAXIMUM_BLOCK_IDENTIFIER )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data identifier value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( sub_nodes_identifier >= LIBPFF_WRITE_NODE_INDEX_MAXIMUM_BLOCK_IDENTIFIER )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid sub nodes identifier value exceeds maximum.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 &( entry_data[ 0 ] ),
	 identifier );

	byte_stream_copy_from_uint32_little_endian(
	 &( entry_data[ 4 ] ),
	 parent_identifier );

	byte_stream_copy_from_uint32_little_endian(
	 &( entry_data[ 8 ] ),
	 (uint32_t) ( data_identifier & 0xffffffffUL ) );

	byte_stream_copy_from_uint16_little_endian(
	 &( entry_data[ 12 ] ),
	 (uint16_t) ( ( data_identifier >> 32 ) & 0xffffUL ) );

	byte_stream_copy_from_uint32_little_endian(
	 &( entry_data[ 14 ] ),
	 (uint32_t) ( sub_nodes_identifier & 0xffffffffUL ) );

	byte_stream_copy_from_uint16_little_endian(
	 &( entry_data[ 18 ] ),
	 (uint16_t) ( ( sub_nodes_identifier >> 32 ) & 0xffffUL ) );

	return( 1 );
}

/* Retrieves the values of an entry
 * The entry data must be at least LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE bytes of size
 * The parent identifier, data identifier and sub nodes identifier are optional and can be NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_entry_get_values(
     const uint8_t *entry_data,
     uint32_t *identifier,
     uint32_t *parent_identifier,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_entry_get_values";
	uint32_t value_32bit  = 0;
	uint16_t value_16bit  = 0;

	if( entry_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid entry data.",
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
	byte_stream_copy_to_uint32_little_endian(
	 &( entry_data[ 0 ] ),
	 *identifier );

	if( parent_identifier != NULL )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( entry_data[ 4 ] ),
		 *parent_identifier );
	}
	if( data_identifier != NULL )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( entry_data[ 8 ] ),
		 value_32bit );

		byte_stream_copy_to_uint16_little_endian(
		 &( entry_data[ 12 ] ),
		 value_16bit );

		*data_identifier = ( (uint64_t) value_16bit << 32 ) | value_32bit;
	}
	if( sub_nodes_identifier != NULL )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( entry_data[ 14 ] ),
		 value_32bit );

		byte_stream_copy_to_uint16_little_endian(
		 &( entry_data[ 18 ] ),
		 value_16bit );

		*sub_nodes_identifier = ( (uint64_t) value_16bit << 32 ) | value_32bit;
	}
	return( 1 );
}

/* Appends an entry to the node index
 * The entries of (normal) messages and of associated messages must be appended
 * in strict ascending order of their identifier, the entries of other
 * node (identifier) types can be appended in any order
 * On error the node index is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_append(
     libpff_write_node_index_t *node_index,
     uint32_t identifier,
     uint32_t parent_identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     libcerror_error_t **error )
{
	uint8_t entry_data[ LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ];

	uint8_t **chunks_reallocation = NULL;
	uint8_t *chunk                = NULL;
	uint8_t *reallocation         = NULL;
	static char *function         = "libpff_write_node_index_append";
	uint64_t chunk_entry_index    = 0;
	uint64_t new_capacity         = 0;
	uint32_t last_identifier      = 0;
	int chunk_index               = 0;
	int run_index                 = 0;

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
		 function );

		return( -1 );
	}
	if( identifier == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_ZERO_OR_LESS,
		 "%s: invalid identifier value zero.",
		 function );

		return( -1 );
	}
	/* The function validates the bounds of the block identifiers
	 */
	if( libpff_write_node_index_entry_set_values(
	     entry_data,
	     identifier,
	     parent_identifier,
	     data_identifier,
	     sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set entry values.",
		 function );

		return( -1 );
	}
	switch( identifier & 0x0000001fUL )
	{
		case LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE:
			run_index = LIBPFF_WRITE_NODE_INDEX_RUN_MESSAGE;
			break;

		case LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT:
			run_index = LIBPFF_WRITE_NODE_INDEX_RUN_ASSOCIATED;
			break;

		default:
			run_index = -1;
			break;
	}
	if( run_index != -1 )
	{
		if( node_index->run_number_of_entries[ run_index ] > ( (uint64_t) node_index->run_number_of_chunks[ run_index ] * LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid node index - number of entries of run: %d value out of bounds.",
			 function,
			 run_index );

			return( -1 );
		}
		if( ( node_index->run_number_of_entries[ run_index ] > 0 )
		 && ( identifier <= node_index->run_last_identifier[ run_index ] ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid identifier: %" PRIu32 " (0x%08" PRIx32 ") value not greater than last identifier: %" PRIu32 " (0x%08" PRIx32 ") of run: %d.",
			 function,
			 identifier,
			 identifier,
			 node_index->run_last_identifier[ run_index ],
			 node_index->run_last_identifier[ run_index ],
			 run_index );

			return( -1 );
		}
		chunk_index       = (int) ( node_index->run_number_of_entries[ run_index ] / LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES );
		chunk_entry_index = node_index->run_number_of_entries[ run_index ] % LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES;

		if( chunk_index >= node_index->run_number_of_chunks[ run_index ] )
		{
			if( node_index->run_number_of_chunks[ run_index ] >= (int) ( INT_MAX - 1 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
				 "%s: invalid number of chunks value exceeds maximum.",
				 function );

				return( -1 );
			}
			chunk = (uint8_t *) memory_allocate(
			                     sizeof( uint8_t ) * LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE );

			if( chunk == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
				 "%s: unable to create chunk.",
				 function );

				return( -1 );
			}
			chunks_reallocation = (uint8_t **) memory_reallocate(
			                                    node_index->run_chunks[ run_index ],
			                                    sizeof( uint8_t * ) * ( (size_t) node_index->run_number_of_chunks[ run_index ] + 1 ) );

			if( chunks_reallocation == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
				 "%s: unable to resize chunks.",
				 function );

				memory_free(
				 chunk );

				return( -1 );
			}
			node_index->run_chunks[ run_index ] = chunks_reallocation;

			node_index->run_chunks[ run_index ][ node_index->run_number_of_chunks[ run_index ] ] = chunk;

			node_index->run_number_of_chunks[ run_index ] += 1;
		}
		if( memory_copy(
		     &( node_index->run_chunks[ run_index ][ chunk_index ][ chunk_entry_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
		     entry_data,
		     LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy entry data.",
			 function );

			return( -1 );
		}
		node_index->run_number_of_entries[ run_index ] += 1;
		node_index->run_last_identifier[ run_index ]    = identifier;
	}
	else
	{
		if( node_index->other_number_of_entries > node_index->other_capacity )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid node index - number of other entries value out of bounds.",
			 function );

			return( -1 );
		}
		if( node_index->other_number_of_entries == node_index->other_capacity )
		{
			if( node_index->other_capacity == 0 )
			{
				new_capacity = LIBPFF_WRITE_NODE_INDEX_OTHER_INITIAL_CAPACITY;
			}
			else
			{
				new_capacity = node_index->other_capacity * 2;
			}
			if( new_capacity > (uint64_t) ( (size_t) SSIZE_MAX / LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
				 "%s: invalid number of other entries value exceeds maximum.",
				 function );

				return( -1 );
			}
			reallocation = (uint8_t *) memory_reallocate(
			                            node_index->other_entries,
			                            sizeof( uint8_t ) * (size_t) new_capacity * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE );

			if( reallocation == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
				 "%s: unable to resize other entries.",
				 function );

				return( -1 );
			}
			node_index->other_entries  = reallocation;
			node_index->other_capacity = new_capacity;
		}
		if( node_index->other_number_of_entries > 0 )
		{
			byte_stream_copy_to_uint32_little_endian(
			 &( node_index->other_entries[ ( node_index->other_number_of_entries - 1 ) * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
			 last_identifier );
		}
		if( memory_copy(
		     &( node_index->other_entries[ node_index->other_number_of_entries * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
		     entry_data,
		     LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy entry data.",
			 function );

			return( -1 );
		}
		if( ( node_index->other_number_of_entries > 0 )
		 && ( identifier <= last_identifier ) )
		{
			node_index->other_is_sorted = 0;
		}
		node_index->other_number_of_entries += 1;
	}
	return( 1 );
}

/* Sorts the entries of the other node (identifier) types by identifier
 * The entries are sorted in place using heap sort, which needs no additional memory
 * An identifier that is used by more than one entry is considered an error
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_sort(
     libpff_write_node_index_t *node_index,
     libcerror_error_t **error )
{
	uint8_t entry_data[ LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ];

	uint8_t *child_entry        = NULL;
	uint8_t *entries            = NULL;
	static char *function       = "libpff_write_node_index_sort";
	uint64_t child_index        = 0;
	uint64_t entry_index        = 0;
	uint64_t heap_size          = 0;
	uint64_t number_of_entries  = 0;
	uint64_t parent_index       = 0;
	uint64_t sift_index         = 0;
	uint32_t child_identifier   = 0;
	uint32_t identifier         = 0;
	uint32_t last_identifier    = 0;
	uint32_t sibling_identifier = 0;

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
		 function );

		return( -1 );
	}
	if( node_index->other_number_of_entries > node_index->other_capacity )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid node index - number of other entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( node_index->other_is_sorted != 0 )
	{
		return( 1 );
	}
	entries           = node_index->other_entries;
	number_of_entries = node_index->other_number_of_entries;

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

			if( memory_copy(
			     entry_data,
			     &( entries[ parent_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
			     LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy entry data.",
				 function );

				return( -1 );
			}
		}
		else
		{
			heap_size -= 1;

			/* The heap size is at least 1 hence the entries do not overlap
			 */
			if( ( memory_copy(
			       entry_data,
			       &( entries[ heap_size * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
			       LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL )
			 || ( memory_copy(
			       &( entries[ heap_size * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
			       entries,
			       LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy entry data.",
				 function );

				return( -1 );
			}
		}
		/* Sift down the entry in entry_data, starting at the position that became available
		 */
		byte_stream_copy_to_uint32_little_endian(
		 entry_data,
		 identifier );

		sift_index = parent_index;

		while( sift_index < ( heap_size / 2 ) )
		{
			child_index = ( sift_index * 2 ) + 1;
			child_entry = &( entries[ child_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] );

			byte_stream_copy_to_uint32_little_endian(
			 child_entry,
			 child_identifier );

			if( ( child_index + 1 ) < heap_size )
			{
				byte_stream_copy_to_uint32_little_endian(
				 &( child_entry[ LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
				 sibling_identifier );

				if( sibling_identifier > child_identifier )
				{
					child_index     += 1;
					child_entry      = &( child_entry[ LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] );
					child_identifier = sibling_identifier;
				}
			}
			if( child_identifier <= identifier )
			{
				break;
			}
			if( memory_copy(
			     &( entries[ sift_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
			     child_entry,
			     LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy entry data.",
				 function );

				return( -1 );
			}
			sift_index = child_index;
		}
		if( memory_copy(
		     &( entries[ sift_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
		     entry_data,
		     LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy entry data.",
			 function );

			return( -1 );
		}
	}
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( entries[ entry_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] ),
		 identifier );

		if( ( entry_index > 0 )
		 && ( identifier == last_identifier ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
			 "%s: invalid node index - identifier: %" PRIu32 " (0x%08" PRIx32 ") used by more than one entry.",
			 function,
			 identifier,
			 identifier );

			return( -1 );
		}
		last_identifier = identifier;
	}
	node_index->other_is_sorted = 1;

	return( 1 );
}

/* Retrieves the number of entries
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_get_number_of_entries(
     libpff_write_node_index_t *node_index,
     uint64_t *number_of_entries,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_get_number_of_entries";

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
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
	*number_of_entries = node_index->run_number_of_entries[ 0 ]
	                   + node_index->run_number_of_entries[ 1 ]
	                   + node_index->other_number_of_entries;

	return( 1 );
}

/* Retrieves the amount of memory used by the node index
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_get_memory_usage(
     libpff_write_node_index_t *node_index,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_get_memory_usage";

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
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
	*memory_usage = (size64_t) sizeof( libpff_write_node_index_t )
	              + ( ( (size64_t) node_index->run_number_of_chunks[ 0 ] + (size64_t) node_index->run_number_of_chunks[ 1 ] )
	                * ( sizeof( uint8_t * ) + ( (size64_t) LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ) ) )
	              + ( (size64_t) node_index->other_capacity * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE );

	return( 1 );
}

/* Initializes an iterator
 * The iterator is positioned at the first entry
 * Returns 1 if successful or -1 on error
 */
int libpff_write_node_index_iterator_initialize(
     libpff_write_node_index_iterator_t *iterator,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_node_index_iterator_initialize";

	if( iterator == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid iterator.",
		 function );

		return( -1 );
	}
	iterator->run_entry_index[ 0 ] = 0;
	iterator->run_entry_index[ 1 ] = 0;
	iterator->other_entry_index    = 0;

	return( 1 );
}

/* Retrieves the next entry in the order of the identifiers
 * The entries of the runs and the other entries are merged,
 * the other entries must have been sorted
 * The parent identifier, data identifier and sub nodes identifier are optional and can be NULL
 * Returns 1 if successful, 0 if no more entries are available or -1 on error
 */
int libpff_write_node_index_get_next_entry(
     libpff_write_node_index_t *node_index,
     libpff_write_node_index_iterator_t *iterator,
     uint32_t *identifier,
     uint32_t *parent_identifier,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	const uint8_t *entry_data      = NULL;
	const uint8_t *next_entry_data = NULL;
	static char *function          = "libpff_write_node_index_get_next_entry";
	uint64_t entry_index           = 0;
	uint32_t entry_identifier      = 0;
	uint32_t next_identifier       = 0;
	int next_source                = -1;
	int run_index                  = 0;

	if( node_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid node index.",
		 function );

		return( -1 );
	}
	if( node_index->other_is_sorted == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid node index - entries were not sorted.",
		 function );

		return( -1 );
	}
	if( iterator == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid iterator.",
		 function );

		return( -1 );
	}
	if( ( iterator->run_entry_index[ 0 ] > node_index->run_number_of_entries[ 0 ] )
	 || ( iterator->run_entry_index[ 1 ] > node_index->run_number_of_entries[ 1 ] )
	 || ( iterator->other_entry_index > node_index->other_number_of_entries ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid iterator value out of bounds.",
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
	for( run_index = 0;
	     run_index < LIBPFF_WRITE_NODE_INDEX_NUMBER_OF_RUNS;
	     run_index++ )
	{
		entry_index = iterator->run_entry_index[ run_index ];

		if( entry_index >= node_index->run_number_of_entries[ run_index ] )
		{
			continue;
		}
		entry_data = &( node_index->run_chunks[ run_index ][ entry_index / LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES ][ ( entry_index % LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES ) * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] );

		byte_stream_copy_to_uint32_little_endian(
		 entry_data,
		 entry_identifier );

		if( ( next_source == -1 )
		 || ( entry_identifier < next_identifier ) )
		{
			next_source     = run_index;
			next_entry_data = entry_data;
			next_identifier = entry_identifier;
		}
	}
	if( iterator->other_entry_index < node_index->other_number_of_entries )
	{
		entry_data = &( node_index->other_entries[ iterator->other_entry_index * LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE ] );

		byte_stream_copy_to_uint32_little_endian(
		 entry_data,
		 entry_identifier );

		if( ( next_source == -1 )
		 || ( entry_identifier < next_identifier ) )
		{
			next_source     = LIBPFF_WRITE_NODE_INDEX_NUMBER_OF_RUNS;
			next_entry_data = entry_data;
		}
	}
	if( next_source == -1 )
	{
		return( 0 );
	}
	if( libpff_write_node_index_entry_get_values(
	     next_entry_data,
	     identifier,
	     parent_identifier,
	     data_identifier,
	     sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve entry values.",
		 function );

		return( -1 );
	}
	if( next_source == LIBPFF_WRITE_NODE_INDEX_NUMBER_OF_RUNS )
	{
		iterator->other_entry_index += 1;
	}
	else
	{
		iterator->run_entry_index[ next_source ] += 1;
	}
	return( 1 );
}

