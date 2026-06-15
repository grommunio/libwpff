/*
 * The write b-tree-on-heap (BTH) functions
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
#include "libpff_write_bth.h"
#include "libpff_write_definitions.h"
#include "libpff_write_heap.h"

/* The maximum number of arrays of a level
 * Which is the maximum number of allocations of a heap
 */
#define LIBPFF_WRITE_BTH_MAXIMUM_ARRAYS \
	( (uint64_t) LIBPFF_WRITE_HEAP_MAXIMUM_PAGES * LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS )

/* Compares two keys
 * The keys are compared as unsigned little-endian integers of the key size
 * Returns -1 if the first key is less than the second, 0 if the keys
 * are equal or 1 if the first key is greater than the second
 */
int libpff_write_bth_compare_keys(
     const uint8_t *first_key,
     const uint8_t *second_key,
     uint8_t key_size )
{
	uint8_t key_index = 0;

	if( ( first_key == NULL )
	 || ( second_key == NULL ) )
	{
		return( 0 );
	}
	key_index = key_size;

	while( key_index > 0 )
	{
		key_index--;

		if( first_key[ key_index ] < second_key[ key_index ] )
		{
			return( -1 );
		}
		if( first_key[ key_index ] > second_key[ key_index ] )
		{
			return( 1 );
		}
	}
	return( 0 );
}

/* Creates a b-tree-on-heap
 * Make sure the value bth is referencing, is set to NULL
 * The heap is not owned by the b-tree-on-heap
 * The header (BTHHEADER) is allocated in the heap and describes
 * a b-tree-on-heap without records, also see [MS-PST] 2.3.2.1
 * The header of a b-tree-on-heap in a heap in streaming mode must be
 * stored in the first page, which is kept in memory until the heap is written
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_initialize(
     libpff_write_bth_t **bth,
     libpff_write_heap_t *heap,
     uint8_t key_size,
     uint8_t value_size,
     libcerror_error_t **error )
{
	uint8_t header_data[ LIBPFF_WRITE_BTH_HEADER_SIZE ];

	static char *function = "libpff_write_bth_initialize";
	int result            = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( *bth != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid b-tree-on-heap value already set.",
		 function );

		return( -1 );
	}
	if( heap == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid heap.",
		 function );

		return( -1 );
	}
	if( ( key_size != 2 )
	 && ( key_size != 4 )
	 && ( key_size != 8 )
	 && ( key_size != 16 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported key size: %" PRIu8 ".",
		 function,
		 key_size );

		return( -1 );
	}
	if( ( value_size == 0 )
	 || ( value_size > LIBPFF_WRITE_BTH_MAXIMUM_VALUE_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid value size value out of bounds.",
		 function );

		return( -1 );
	}
	if( heap->mode == LIBPFF_WRITE_HEAP_MODE_STREAMING )
	{
		/* Make sure the header fits in the first page before it is allocated,
		 * an allocation in a heap in streaming mode cannot be undone
		 */
		if( ( heap->number_of_pages != 1 )
		 || ( heap->first_page_is_sealed != 0 )
		 || ( heap->current_page == NULL )
		 || ( heap->current_page != heap->first_page ) )
		{
			result = 0;
		}
		else
		{
			result = libpff_write_heap_page_has_space(
			          heap->current_page,
			          LIBPFF_WRITE_BTH_HEADER_SIZE,
			          error );

			if( result == -1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to determine if the first page has space.",
				 function );

				return( -1 );
			}
		}
		if( result == 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid heap - unable to store the header in the first page.",
			 function );

			return( -1 );
		}
	}
	*bth = memory_allocate_structure(
	        libpff_write_bth_t );

	if( *bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create b-tree-on-heap.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *bth,
	     0,
	     sizeof( libpff_write_bth_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear b-tree-on-heap.",
		 function );

		goto on_error;
	}
	header_data[ 0 ] = LIBPFF_WRITE_BTH_SIGNATURE;
	header_data[ 1 ] = key_size;
	header_data[ 2 ] = value_size;
	header_data[ 3 ] = 0;
	header_data[ 4 ] = 0;
	header_data[ 5 ] = 0;
	header_data[ 6 ] = 0;
	header_data[ 7 ] = 0;

	if( libpff_write_heap_allocate(
	     heap,
	     header_data,
	     LIBPFF_WRITE_BTH_HEADER_SIZE,
	     &( ( *bth )->header_identifier ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to allocate header.",
		 function );

		goto on_error;
	}
	if( ( heap->mode == LIBPFF_WRITE_HEAP_MODE_STREAMING )
	 && ( ( ( *bth )->header_identifier >> 16 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - unable to store the header in the first page.",
		 function );

		goto on_error;
	}
	( *bth )->heap       = heap;
	( *bth )->key_size   = key_size;
	( *bth )->value_size = value_size;
	( *bth )->mode       = LIBPFF_WRITE_BTH_MODE_UNSET;

	/* The arrays are cut at a fill of 90 percent, also see [MS-PST] 2.6.2.2.2
	 */
	( *bth )->maximum_leaf_records  = (uint16_t) ( LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE / ( (uint16_t) key_size + value_size ) );
	( *bth )->leaf_records_cut      = (uint16_t) ( ( (uint32_t) ( *bth )->maximum_leaf_records * LIBPFF_WRITE_BTH_FILL_PERCENTAGE ) / 100 );
	( *bth )->maximum_index_records = (uint16_t) ( LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE / ( (uint16_t) key_size + 4 ) );
	( *bth )->index_records_cut     = (uint16_t) ( ( (uint32_t) ( *bth )->maximum_index_records * LIBPFF_WRITE_BTH_FILL_PERCENTAGE ) / 100 );

	return( 1 );

on_error:
	if( *bth != NULL )
	{
		memory_free(
		 *bth );

		*bth = NULL;
	}
	return( -1 );
}

/* Frees a b-tree-on-heap
 * The heap is not affected
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_free(
     libpff_write_bth_t **bth,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_bth_free";
	uint8_t level         = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( *bth != NULL )
	{
		/* The heap reference is freed elsewhere
		 */
		for( level = 0;
		     level < LIBPFF_WRITE_BTH_MAXIMUM_LEVELS;
		     level++ )
		{
			if( ( *bth )->level_data[ level ] != NULL )
			{
				memory_free(
				 ( *bth )->level_data[ level ] );
			}
		}
		if( ( *bth )->leaf_identifiers != NULL )
		{
			memory_free(
			 ( *bth )->leaf_identifiers );
		}
		if( ( *bth )->index_identifiers != NULL )
		{
			memory_free(
			 ( *bth )->index_identifiers );
		}
		memory_free(
		 *bth );

		*bth = NULL;
	}
	return( 1 );
}

/* Retrieves the heap identifier of the header (BTHHEADER)
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_get_header_identifier(
     libpff_write_bth_t *bth,
     uint32_t *heap_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_bth_get_header_identifier";

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( heap_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid heap identifier.",
		 function );

		return( -1 );
	}
	*heap_identifier = bth->header_identifier;

	return( 1 );
}

/* Retrieves the number of records
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_get_number_of_records(
     libpff_write_bth_t *bth,
     uint64_t *number_of_records,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_bth_get_number_of_records";

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( number_of_records == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of records.",
		 function );

		return( -1 );
	}
	*number_of_records = bth->number_of_records;

	return( 1 );
}

/* Retrieves the memory usage
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_get_memory_usage(
     libpff_write_bth_t *bth,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_bth_get_memory_usage";
	size64_t safe_memory_usage = 0;
	uint8_t level              = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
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
	safe_memory_usage = (size64_t) sizeof( libpff_write_bth_t );

	for( level = 0;
	     level < LIBPFF_WRITE_BTH_MAXIMUM_LEVELS;
	     level++ )
	{
		if( bth->level_data[ level ] != NULL )
		{
			if( level == 0 )
			{
				safe_memory_usage += (size64_t) bth->leaf_records_cut * ( (size64_t) bth->key_size + bth->value_size );
			}
			else
			{
				safe_memory_usage += (size64_t) bth->index_records_cut * ( (size64_t) bth->key_size + 4 );
			}
		}
	}
	if( bth->leaf_identifiers != NULL )
	{
		safe_memory_usage += (size64_t) sizeof( uint32_t ) * bth->number_of_leaf_identifiers;
	}
	if( bth->index_identifiers != NULL )
	{
		safe_memory_usage += (size64_t) sizeof( uint32_t ) * bth->number_of_index_identifiers;
	}
	*memory_usage = safe_memory_usage;

	return( 1 );
}

/* Allocates the pending array of a level in the heap and
 * adds an index record of it to the pending array of the next level,
 * also see [MS-PST] 2.3.2.2
 * A next level that is cut is flushed first
 * The memory of the next level is allocated before the heap is changed,
 * the b-tree-on-heap is not changed if the array cannot be allocated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_flush_level(
     libpff_write_bth_t *bth,
     uint8_t level,
     libcerror_error_t **error )
{
	uint8_t *index_record      = NULL;
	static char *function      = "libpff_write_bth_flush_level";
	size_t index_record_size   = 0;
	size_t record_size         = 0;
	uint32_t array_identifier  = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( (int) level >= ( LIBPFF_WRITE_BTH_MAXIMUM_LEVELS - 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid level value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( bth->level_data[ level ] == NULL )
	 || ( bth->level_number_of_records[ level ] == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid b-tree-on-heap - missing records of level: %" PRIu8 ".",
		 function,
		 level );

		return( -1 );
	}
	index_record_size = (size_t) bth->key_size + 4;

	if( level == 0 )
	{
		record_size = (size_t) bth->key_size + bth->value_size;
	}
	else
	{
		record_size = index_record_size;
	}
	if( bth->level_data[ level + 1 ] == NULL )
	{
		bth->level_data[ level + 1 ] = (uint8_t *) memory_allocate(
		                                            index_record_size * bth->index_records_cut );

		if( bth->level_data[ level + 1 ] == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create data of level: %d.",
			 function,
			 level + 1 );

			return( -1 );
		}
	}
	if( bth->level_number_of_records[ level + 1 ] >= bth->index_records_cut )
	{
		if( libpff_write_bth_flush_level(
		     bth,
		     (uint8_t) ( level + 1 ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to flush level: %d.",
			 function,
			 level + 1 );

			return( -1 );
		}
	}
	if( libpff_write_heap_allocate(
	     bth->heap,
	     bth->level_data[ level ],
	     record_size * bth->level_number_of_records[ level ],
	     &array_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to allocate array of level: %" PRIu8 ".",
		 function,
		 level );

		return( -1 );
	}
	/* The key of an index record is the key of the first record of the array it refers to
	 */
	index_record = &( bth->level_data[ level + 1 ][ index_record_size * bth->level_number_of_records[ level + 1 ] ] );

	if( memory_copy(
	     index_record,
	     bth->level_data[ level ],
	     (size_t) bth->key_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy key.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 &( index_record[ bth->key_size ] ),
	 array_identifier );

	bth->level_number_of_records[ level + 1 ] += 1;
	bth->level_number_of_records[ level ]      = 0;

	if( bth->number_of_levels < ( level + 2 ) )
	{
		bth->number_of_levels = (uint8_t) ( level + 2 );
	}
	return( 1 );
}

/* Appends a record, also see [MS-PST] 2.3.2.3
 * The key must be greater than the key of the previous record,
 * the keys are compared as unsigned little-endian integers
 * A (leaf) array is allocated in the heap when it contains the number of
 * records of a fill of 90 percent and another record is appended
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_append_record(
     libpff_write_bth_t *bth,
     const uint8_t *key,
     const uint8_t *value,
     libcerror_error_t **error )
{
	uint8_t *record       = NULL;
	static char *function = "libpff_write_bth_append_record";
	size_t record_size    = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( bth->is_finalized != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - already finalized.",
		 function );

		return( -1 );
	}
	if( ( bth->mode != LIBPFF_WRITE_BTH_MODE_UNSET )
	 && ( bth->mode != LIBPFF_WRITE_BTH_MODE_APPEND ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( key == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid key.",
		 function );

		return( -1 );
	}
	if( value == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value.",
		 function );

		return( -1 );
	}
	if( ( bth->number_of_records > 0 )
	 && ( libpff_write_bth_compare_keys(
	       key,
	       bth->last_key,
	       bth->key_size ) <= 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid key - not greater than the key of the previous record.",
		 function );

		return( -1 );
	}
	record_size = (size_t) bth->key_size + bth->value_size;

	if( bth->level_data[ 0 ] == NULL )
	{
		bth->level_data[ 0 ] = (uint8_t *) memory_allocate(
		                                    record_size * bth->leaf_records_cut );

		if( bth->level_data[ 0 ] == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create data of level: 0.",
			 function );

			return( -1 );
		}
	}
	if( bth->level_number_of_records[ 0 ] >= bth->leaf_records_cut )
	{
		if( libpff_write_bth_flush_level(
		     bth,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to flush level: 0.",
			 function );

			return( -1 );
		}
	}
	record = &( bth->level_data[ 0 ][ record_size * bth->level_number_of_records[ 0 ] ] );

	if( memory_copy(
	     record,
	     key,
	     (size_t) bth->key_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy key.",
		 function );

		return( -1 );
	}
	if( memory_copy(
	     &( record[ bth->key_size ] ),
	     value,
	     (size_t) bth->value_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy value.",
		 function );

		return( -1 );
	}
	if( memory_copy(
	     bth->last_key,
	     key,
	     (size_t) bth->key_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy last key.",
		 function );

		return( -1 );
	}
	bth->level_number_of_records[ 0 ] += 1;
	bth->number_of_records            += 1;
	bth->mode                          = LIBPFF_WRITE_BTH_MODE_APPEND;

	if( bth->number_of_levels == 0 )
	{
		bth->number_of_levels = 1;
	}
	return( 1 );
}

/* Reserves the arrays of a number of records
 * Which is only supported for a heap in memory mode and once per b-tree-on-heap
 * Up to the maximum number of records of an array are stored in a single array,
 * more records in arrays with a fill of 90 percent, the index (branch) arrays
 * are created the same way, also see [MS-PST] 2.6.2.2.2
 * The arrays are allocated in the order: leaf arrays, index arrays of level 1
 * and those of the higher levels and consist of 0-byte values until
 * the records are set and the b-tree-on-heap is finalized
 * If the function fails the b-tree-on-heap and the heap are not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_reserve(
     libpff_write_bth_t *bth,
     uint64_t number_of_records,
     libcerror_error_t **error )
{
	uint64_t level_number_of_arrays[ LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ];

	libpff_write_heap_mark_t heap_mark;

	uint32_t *index_identifiers          = NULL;
	uint32_t *leaf_identifiers           = NULL;
	static char *function                = "libpff_write_bth_reserve";
	size_t array_size                    = 0;
	size_t index_record_size             = 0;
	size_t record_size                   = 0;
	uint64_t array_index                 = 0;
	uint64_t number_of_array_records     = 0;
	uint64_t number_of_index_identifiers = 0;
	uint64_t records_per_array           = 0;
	uint64_t remaining_records           = 0;
	uint32_t *identifiers                = NULL;
	uint8_t level                        = 0;
	uint8_t number_of_levels             = 0;
	int heap_is_marked                   = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( bth->heap == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid b-tree-on-heap - missing heap.",
		 function );

		return( -1 );
	}
	if( bth->is_finalized != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - already finalized.",
		 function );

		return( -1 );
	}
	if( bth->mode != LIBPFF_WRITE_BTH_MODE_UNSET )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( bth->heap->mode != LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( ( bth->maximum_leaf_records == 0 )
	 || ( bth->leaf_records_cut == 0 )
	 || ( bth->maximum_index_records == 0 )
	 || ( bth->index_records_cut < 2 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid b-tree-on-heap - number of records per array value out of bounds.",
		 function );

		return( -1 );
	}
	if( number_of_records == 0 )
	{
		bth->mode = LIBPFF_WRITE_BTH_MODE_RESERVE;

		return( 1 );
	}
	record_size       = (size_t) bth->key_size + bth->value_size;
	index_record_size = (size_t) bth->key_size + 4;

	/* Determine the number of arrays per level
	 */
	if( number_of_records <= (uint64_t) bth->maximum_leaf_records )
	{
		level_number_of_arrays[ 0 ] = 1;
	}
	else
	{
		level_number_of_arrays[ 0 ] = number_of_records / bth->leaf_records_cut;

		if( ( number_of_records % bth->leaf_records_cut ) != 0 )
		{
			level_number_of_arrays[ 0 ] += 1;
		}
	}
	if( level_number_of_arrays[ 0 ] > LIBPFF_WRITE_BTH_MAXIMUM_ARRAYS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of records value exceeds maximum.",
		 function );

		return( -1 );
	}
	number_of_levels = 1;

	while( level_number_of_arrays[ number_of_levels - 1 ] > 1 )
	{
		if( number_of_levels >= LIBPFF_WRITE_BTH_MAXIMUM_LEVELS )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid number of records value exceeds maximum.",
			 function );

			return( -1 );
		}
		if( level_number_of_arrays[ number_of_levels - 1 ] <= (uint64_t) bth->maximum_index_records )
		{
			level_number_of_arrays[ number_of_levels ] = 1;
		}
		else
		{
			level_number_of_arrays[ number_of_levels ] = level_number_of_arrays[ number_of_levels - 1 ] / bth->index_records_cut;

			if( ( level_number_of_arrays[ number_of_levels - 1 ] % bth->index_records_cut ) != 0 )
			{
				level_number_of_arrays[ number_of_levels ] += 1;
			}
		}
		number_of_index_identifiers += level_number_of_arrays[ number_of_levels ];

		number_of_levels++;
	}
	leaf_identifiers = (uint32_t *) memory_allocate(
	                                 sizeof( uint32_t ) * (size_t) level_number_of_arrays[ 0 ] );

	if( leaf_identifiers == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create leaf identifiers.",
		 function );

		goto on_error;
	}
	if( number_of_index_identifiers > 0 )
	{
		index_identifiers = (uint32_t *) memory_allocate(
		                                  sizeof( uint32_t ) * (size_t) number_of_index_identifiers );

		if( index_identifiers == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create index identifiers.",
			 function );

			goto on_error;
		}
	}
	/* Mark the heap, so that the arrays can be removed if one of them cannot be allocated
	 */
	if( libpff_write_heap_get_mark(
	     bth->heap,
	     &heap_mark,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve mark of heap.",
		 function );

		goto on_error;
	}
	heap_is_marked = 1;

	/* Allocate the arrays level by level
	 */
	identifiers       = leaf_identifiers;
	remaining_records = number_of_records;

	for( level = 0;
	     level < number_of_levels;
	     level++ )
	{
		if( level_number_of_arrays[ level ] == 1 )
		{
			records_per_array = remaining_records;
		}
		else if( level == 0 )
		{
			records_per_array = bth->leaf_records_cut;
		}
		else
		{
			records_per_array = bth->index_records_cut;
		}
		if( level == 0 )
		{
			bth->records_per_leaf = (uint16_t) records_per_array;
		}
		for( array_index = 0;
		     array_index < level_number_of_arrays[ level ];
		     array_index++ )
		{
			number_of_array_records = records_per_array;

			if( number_of_array_records > remaining_records )
			{
				number_of_array_records = remaining_records;
			}
			if( level == 0 )
			{
				array_size = record_size * (size_t) number_of_array_records;
			}
			else
			{
				array_size = index_record_size * (size_t) number_of_array_records;
			}
			if( libpff_write_heap_allocate(
			     bth->heap,
			     NULL,
			     array_size,
			     &( identifiers[ array_index ] ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to allocate array: %" PRIu64 " of level: %" PRIu8 ".",
				 function,
				 array_index,
				 level );

				goto on_error;
			}
			remaining_records -= number_of_array_records;
		}
		/* The records of the next level are the arrays of this level
		 */
		remaining_records = level_number_of_arrays[ level ];

		if( level == 0 )
		{
			identifiers = index_identifiers;
		}
		else
		{
			identifiers = &( identifiers[ level_number_of_arrays[ level ] ] );
		}
	}
	for( level = 0;
	     level < number_of_levels;
	     level++ )
	{
		bth->level_number_of_arrays[ level ] = (int) level_number_of_arrays[ level ];
	}
	bth->leaf_identifiers            = leaf_identifiers;
	bth->number_of_leaf_identifiers  = (int) level_number_of_arrays[ 0 ];
	bth->index_identifiers           = index_identifiers;
	bth->number_of_index_identifiers = (int) number_of_index_identifiers;
	bth->number_of_levels            = number_of_levels;
	bth->number_of_records           = number_of_records;
	bth->mode                        = LIBPFF_WRITE_BTH_MODE_RESERVE;

	return( 1 );

on_error:
	if( heap_is_marked != 0 )
	{
		libpff_write_heap_rollback(
		 bth->heap,
		 &heap_mark,
		 NULL );
	}
	if( index_identifiers != NULL )
	{
		memory_free(
		 index_identifiers );
	}
	if( leaf_identifiers != NULL )
	{
		memory_free(
		 leaf_identifiers );
	}
	bth->records_per_leaf = 0;

	return( -1 );
}

/* Sets a record in the reserved arrays, also see [MS-PST] 2.3.2.3
 * The records can be set in any order, the keys of the records must
 * ascend with the record index, which is checked when the b-tree-on-heap is finalized
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_set_record(
     libpff_write_bth_t *bth,
     uint64_t record_index,
     const uint8_t *key,
     const uint8_t *value,
     libcerror_error_t **error )
{
	uint8_t *array_data     = NULL;
	static char *function   = "libpff_write_bth_set_record";
	size_t array_data_size  = 0;
	size_t record_offset    = 0;
	size_t record_size      = 0;
	uint64_t leaf_index     = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( bth->is_finalized != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - already finalized.",
		 function );

		return( -1 );
	}
	if( bth->mode != LIBPFF_WRITE_BTH_MODE_RESERVE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( record_index >= bth->number_of_records )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid record index value out of bounds.",
		 function );

		return( -1 );
	}
	if( key == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid key.",
		 function );

		return( -1 );
	}
	if( value == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value.",
		 function );

		return( -1 );
	}
	if( ( bth->leaf_identifiers == NULL )
	 || ( bth->records_per_leaf == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid b-tree-on-heap - missing leaf identifiers.",
		 function );

		return( -1 );
	}
	record_size   = (size_t) bth->key_size + bth->value_size;
	leaf_index    = record_index / bth->records_per_leaf;
	record_offset = (size_t) ( record_index % bth->records_per_leaf ) * record_size;

	if( leaf_index >= (uint64_t) bth->number_of_leaf_identifiers )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid leaf index value out of bounds.",
		 function );

		return( -1 );
	}
	if( libpff_write_heap_get_allocation(
	     bth->heap,
	     bth->leaf_identifiers[ leaf_index ],
	     &array_data,
	     &array_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve leaf array: %" PRIu64 ".",
		 function,
		 leaf_index );

		return( -1 );
	}
	if( ( record_offset + record_size ) > array_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid leaf array: %" PRIu64 " - data size value out of bounds.",
		 function,
		 leaf_index );

		return( -1 );
	}
	if( memory_copy(
	     &( array_data[ record_offset ] ),
	     key,
	     (size_t) bth->key_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy key.",
		 function );

		return( -1 );
	}
	if( memory_copy(
	     &( array_data[ record_offset + bth->key_size ] ),
	     value,
	     (size_t) bth->value_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy value.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Finalizes the reserved arrays
 * The keys of the records are checked to be in ascending order and
 * the index records are set, also see [MS-PST] 2.3.2.2
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_finalize_reserved(
     libpff_write_bth_t *bth,
     uint8_t *number_of_index_levels,
     uint32_t *root_identifier,
     libcerror_error_t **error )
{
	uint8_t last_key[ LIBPFF_WRITE_BTH_MAXIMUM_KEY_SIZE ];

	uint32_t *array_identifiers = NULL;
	uint32_t *child_identifiers = NULL;
	uint8_t *array_data         = NULL;
	uint8_t *child_data         = NULL;
	static char *function       = "libpff_write_bth_finalize_reserved";
	size_t array_data_size      = 0;
	size_t child_data_size      = 0;
	size_t data_offset          = 0;
	size_t index_record_size    = 0;
	size_t record_size          = 0;
	uint64_t record_index       = 0;
	int array_index             = 0;
	int child_index             = 0;
	int number_of_children      = 0;
	uint8_t level               = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( bth->mode != LIBPFF_WRITE_BTH_MODE_RESERVE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( number_of_index_levels == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of index levels.",
		 function );

		return( -1 );
	}
	if( root_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid root identifier.",
		 function );

		return( -1 );
	}
	if( bth->number_of_records == 0 )
	{
		*number_of_index_levels = 0;
		*root_identifier        = 0;

		return( 1 );
	}
	if( ( bth->leaf_identifiers == NULL )
	 || ( bth->number_of_leaf_identifiers <= 0 )
	 || ( bth->number_of_levels == 0 )
	 || ( bth->number_of_levels > LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid b-tree-on-heap - missing leaf identifiers.",
		 function );

		return( -1 );
	}
	if( ( bth->number_of_levels > 1 )
	 && ( bth->index_identifiers == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid b-tree-on-heap - missing index identifiers.",
		 function );

		return( -1 );
	}
	record_size       = (size_t) bth->key_size + bth->value_size;
	index_record_size = (size_t) bth->key_size + 4;

	/* Check the order of the keys
	 */
	for( array_index = 0;
	     array_index < bth->number_of_leaf_identifiers;
	     array_index++ )
	{
		if( libpff_write_heap_get_allocation(
		     bth->heap,
		     bth->leaf_identifiers[ array_index ],
		     &array_data,
		     &array_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve leaf array: %d.",
			 function,
			 array_index );

			return( -1 );
		}
		for( data_offset = 0;
		     ( data_offset + record_size ) <= array_data_size;
		     data_offset += record_size )
		{
			if( ( record_index > 0 )
			 && ( libpff_write_bth_compare_keys(
			       &( array_data[ data_offset ] ),
			       last_key,
			       bth->key_size ) <= 0 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid record: %" PRIu64 " - key not greater than the key of the previous record.",
				 function,
				 record_index );

				return( -1 );
			}
			if( memory_copy(
			     last_key,
			     &( array_data[ data_offset ] ),
			     (size_t) bth->key_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy key.",
				 function );

				return( -1 );
			}
			record_index++;
		}
	}
	if( record_index != bth->number_of_records )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid b-tree-on-heap - number of records value out of bounds.",
		 function );

		return( -1 );
	}
	/* Set the index records level by level
	 */
	child_identifiers  = bth->leaf_identifiers;
	number_of_children = bth->number_of_leaf_identifiers;
	array_identifiers  = bth->index_identifiers;

	for( level = 1;
	     level < bth->number_of_levels;
	     level++ )
	{
		child_index = 0;

		for( array_index = 0;
		     array_index < bth->level_number_of_arrays[ level ];
		     array_index++ )
		{
			if( libpff_write_heap_get_allocation(
			     bth->heap,
			     array_identifiers[ array_index ],
			     &array_data,
			     &array_data_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve index array: %d of level: %" PRIu8 ".",
				 function,
				 array_index,
				 level );

				return( -1 );
			}
			for( data_offset = 0;
			     ( data_offset + index_record_size ) <= array_data_size;
			     data_offset += index_record_size )
			{
				if( child_index >= number_of_children )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
					 "%s: invalid index array: %d of level: %" PRIu8 " - data size value out of bounds.",
					 function,
					 array_index,
					 level );

					return( -1 );
				}
				if( libpff_write_heap_get_allocation(
				     bth->heap,
				     child_identifiers[ child_index ],
				     &child_data,
				     &child_data_size,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
					 "%s: unable to retrieve array: %d of level: %d.",
					 function,
					 child_index,
					 level - 1 );

					return( -1 );
				}
				if( child_data_size < (size_t) bth->key_size )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
					 "%s: invalid array: %d of level: %d - data size value out of bounds.",
					 function,
					 child_index,
					 level - 1 );

					return( -1 );
				}
				if( memory_copy(
				     &( array_data[ data_offset ] ),
				     child_data,
				     (size_t) bth->key_size ) == NULL )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_MEMORY,
					 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
					 "%s: unable to copy key.",
					 function );

					return( -1 );
				}
				byte_stream_copy_from_uint32_little_endian(
				 &( array_data[ data_offset + bth->key_size ] ),
				 child_identifiers[ child_index ] );

				child_index++;
			}
		}
		if( child_index != number_of_children )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid b-tree-on-heap - number of arrays of level: %d value out of bounds.",
			 function,
			 level - 1 );

			return( -1 );
		}
		child_identifiers  = array_identifiers;
		number_of_children = bth->level_number_of_arrays[ level ];
		array_identifiers  = &( array_identifiers[ number_of_children ] );
	}
	if( number_of_children != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid b-tree-on-heap - number of root arrays value out of bounds.",
		 function );

		return( -1 );
	}
	*number_of_index_levels = bth->number_of_levels - 1;
	*root_identifier        = child_identifiers[ 0 ];

	return( 1 );
}

/* Finalizes the b-tree-on-heap
 * In append mode the pending arrays are allocated in the heap from the leaf
 * level upwards, in reserve mode the index records are set
 * The number of index levels (bIdxLevels) and the heap identifier of the root
 * array (hidRoot) are set in the header, a b-tree-on-heap without records
 * has no root array, also see [MS-PST] 2.3.2.1
 * The header must be in a page of the heap that is kept in memory
 * Returns 1 if successful or -1 on error
 */
int libpff_write_bth_finalize(
     libpff_write_bth_t *bth,
     libcerror_error_t **error )
{
	uint8_t *header_data           = NULL;
	static char *function          = "libpff_write_bth_finalize";
	size_t header_data_size        = 0;
	size_t record_size             = 0;
	uint32_t root_identifier       = 0;
	uint8_t level                  = 0;
	uint8_t number_of_index_levels = 0;

	if( bth == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid b-tree-on-heap.",
		 function );

		return( -1 );
	}
	if( bth->heap == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid b-tree-on-heap - missing heap.",
		 function );

		return( -1 );
	}
	if( bth->is_finalized != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid b-tree-on-heap - already finalized.",
		 function );

		return( -1 );
	}
	/* Make sure the header can be changed before an array is allocated
	 */
	if( libpff_write_heap_get_allocation(
	     bth->heap,
	     bth->header_identifier,
	     &header_data,
	     &header_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve header.",
		 function );

		return( -1 );
	}
	if( header_data_size != LIBPFF_WRITE_BTH_HEADER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid header data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( bth->mode == LIBPFF_WRITE_BTH_MODE_APPEND )
	 && ( bth->number_of_records > 0 ) )
	{
		if( ( bth->number_of_levels == 0 )
		 || ( bth->number_of_levels > LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid b-tree-on-heap - number of levels value out of bounds.",
			 function );

			return( -1 );
		}
		/* Flushing a level can add a level
		 */
		while( ( level + 1 ) < bth->number_of_levels )
		{
			if( libpff_write_bth_flush_level(
			     bth,
			     level,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to flush level: %" PRIu8 ".",
				 function,
				 level );

				return( -1 );
			}
			level++;
		}
		if( ( bth->level_data[ level ] == NULL )
		 || ( bth->level_number_of_records[ level ] == 0 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
			 "%s: invalid b-tree-on-heap - missing records of level: %" PRIu8 ".",
			 function,
			 level );

			return( -1 );
		}
		if( level == 0 )
		{
			record_size = (size_t) bth->key_size + bth->value_size;
		}
		else
		{
			record_size = (size_t) bth->key_size + 4;
		}
		if( libpff_write_heap_allocate(
		     bth->heap,
		     bth->level_data[ level ],
		     record_size * bth->level_number_of_records[ level ],
		     &root_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to allocate root array.",
			 function );

			return( -1 );
		}
		bth->level_number_of_records[ level ] = 0;

		number_of_index_levels = level;

		/* In streaming mode an allocation invalidates the data of earlier allocations
		 */
		if( libpff_write_heap_get_allocation(
		     bth->heap,
		     bth->header_identifier,
		     &header_data,
		     &header_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve header.",
			 function );

			return( -1 );
		}
	}
	else if( bth->mode == LIBPFF_WRITE_BTH_MODE_RESERVE )
	{
		if( libpff_write_bth_finalize_reserved(
		     bth,
		     &number_of_index_levels,
		     &root_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to finalize reserved arrays.",
			 function );

			return( -1 );
		}
	}
	header_data[ 3 ] = number_of_index_levels;

	byte_stream_copy_from_uint32_little_endian(
	 &( header_data[ 4 ] ),
	 root_identifier );

	bth->is_finalized = 1;

	return( 1 );
}

