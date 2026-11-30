/*
 * Write block index functions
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
#include <memory.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_block_index.h"
#include "libpff_write_definitions.h"

/* The layout of a block index entry
 */
#define LIBPFF_WRITE_BLOCK_INDEX_ENTRY_INTERNAL_BIT \
	( (uint64_t) 1 << 16 )

#define LIBPFF_WRITE_BLOCK_INDEX_ENTRY_DELETED_BIT \
	( (uint64_t) 1 << 17 )

#define LIBPFF_WRITE_BLOCK_INDEX_ENTRY_SHARED_BIT \
	( (uint64_t) 1 << 18 )

#define LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FILE_OFFSET_SHIFT	22

/* The exclusive upper bound of the file offset that can be stored in an entry
 */
#define LIBPFF_WRITE_BLOCK_INDEX_MAXIMUM_FILE_OFFSET \
	( (uint64_t) 1 << 48 )

/* Determines the size of the file space of a block,
 * which is the data size and the size of the block trailer rounded up to a multiple of 64
 */
#define libpff_write_block_index_get_block_size( data_size ) \
	( ( ( (uint64_t) ( data_size ) + LIBPFF_WRITE_BLOCK_TRAILER_SIZE + LIBPFF_WRITE_SLOT_SIZE - 1 ) / LIBPFF_WRITE_SLOT_SIZE ) * LIBPFF_WRITE_SLOT_SIZE )

/* Creates a block index
 * Make sure the value block_index is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_initialize(
     libpff_write_block_index_t **block_index,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_block_index_initialize";

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( *block_index != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid block index value already set.",
		 function );

		return( -1 );
	}
	*block_index = memory_allocate_structure(
	                libpff_write_block_index_t );

	if( *block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create block index.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *block_index,
	     0,
	     sizeof( libpff_write_block_index_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear block index.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *block_index != NULL )
	{
		memory_free(
		 *block_index );

		*block_index = NULL;
	}
	return( -1 );
}

/* Frees a block index
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_free(
     libpff_write_block_index_t **block_index,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_block_index_free";
	int chunk_index       = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( *block_index != NULL )
	{
		if( ( *block_index )->chunks != NULL )
		{
			for( chunk_index = 0;
			     chunk_index < ( *block_index )->number_of_chunks;
			     chunk_index++ )
			{
				if( ( *block_index )->chunks[ chunk_index ] != NULL )
				{
					memory_free(
					 ( *block_index )->chunks[ chunk_index ] );
				}
			}
			memory_free(
			 ( *block_index )->chunks );
		}
		memory_free(
		 *block_index );

		*block_index = NULL;
	}
	return( 1 );
}

/* Appends an entry to the block index
 * The entries must be appended in the order of the file offsets of the blocks
 * The block identifier (BID) of the entry is its (1-based) index shifted left 2 bits,
 * with bit 1 set for an internal block
 * On error the block index is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_append(
     libpff_write_block_index_t *block_index,
     off64_t file_offset,
     uint16_t data_size,
     uint8_t is_internal,
     uint64_t *identifier,
     libcerror_error_t **error )
{
	uint64_t **reallocation      = NULL;
	uint64_t *chunk              = NULL;
	static char *function        = "libpff_write_block_index_append";
	uint64_t chunk_entry_index   = 0;
	uint64_t entry               = 0;
	uint64_t previous_end_offset = 0;
	uint64_t previous_entry      = 0;
	uint64_t safe_identifier     = 0;
	int chunk_index              = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( block_index->number_of_entries > ( (uint64_t) block_index->number_of_chunks * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid block index - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( file_offset < 0 )
	 || ( ( file_offset % LIBPFF_WRITE_SLOT_SIZE ) != 0 )
	 || ( (uint64_t) file_offset >= LIBPFF_WRITE_BLOCK_INDEX_MAXIMUM_FILE_OFFSET ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid file offset value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( data_size == 0 )
	 || ( data_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( is_internal != 0 )
	 && ( is_internal != 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported is internal value: %" PRIu8 ".",
		 function,
		 is_internal );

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
	chunk_index       = (int) ( block_index->number_of_entries / LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES );
	chunk_entry_index = block_index->number_of_entries % LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES;

	/* The order of the entries must be that of the blocks in the file
	 */
	if( block_index->number_of_entries > 0 )
	{
		if( chunk_entry_index > 0 )
		{
			previous_entry = block_index->chunks[ chunk_index ][ chunk_entry_index - 1 ];
		}
		else
		{
			previous_entry = block_index->chunks[ chunk_index - 1 ][ LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES - 1 ];
		}
		previous_end_offset = ( previous_entry >> LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FILE_OFFSET_SHIFT ) * LIBPFF_WRITE_SLOT_SIZE;

		previous_end_offset += libpff_write_block_index_get_block_size(
		                        previous_entry & 0xffffUL );

		if( (uint64_t) file_offset < previous_end_offset )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid file offset value out of bounds - block overlaps with previous block.",
			 function );

			return( -1 );
		}
	}
	if( chunk_index >= block_index->number_of_chunks )
	{
		if( block_index->number_of_chunks >= (int) ( INT_MAX - 1 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid number of chunks value exceeds maximum.",
			 function );

			return( -1 );
		}
		chunk = (uint64_t *) memory_allocate(
		                      sizeof( uint64_t ) * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES );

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
		reallocation = (uint64_t **) memory_reallocate(
		                              block_index->chunks,
		                              sizeof( uint64_t * ) * ( (size_t) block_index->number_of_chunks + 1 ) );

		if( reallocation == NULL )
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
		block_index->chunks = reallocation;

		block_index->chunks[ block_index->number_of_chunks ] = chunk;

		block_index->number_of_chunks += 1;
	}
	entry = ( ( (uint64_t) file_offset / LIBPFF_WRITE_SLOT_SIZE ) << LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FILE_OFFSET_SHIFT )
	      | (uint64_t) data_size;

	safe_identifier = ( block_index->number_of_entries + 1 ) << 2;

	if( is_internal != 0 )
	{
		entry           |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_INTERNAL_BIT;
		safe_identifier |= 0x02;
	}
	block_index->chunks[ chunk_index ][ chunk_entry_index ] = entry;

	block_index->number_of_entries += 1;

	*identifier = safe_identifier;

	return( 1 );
}

/* Marks a range of entries as deleted
 * Entries that were already marked are ignored
 * On error the block index is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_mark_deleted(
     libpff_write_block_index_t *block_index,
     uint64_t first_entry_index,
     uint64_t number_of_entries,
     libcerror_error_t **error )
{
	uint64_t *entry       = NULL;
	static char *function = "libpff_write_block_index_mark_deleted";
	uint64_t entry_index  = 0;
	uint64_t last_index   = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( block_index->number_of_entries > ( (uint64_t) block_index->number_of_chunks * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid block index - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( first_entry_index > block_index->number_of_entries )
	 || ( number_of_entries > ( block_index->number_of_entries - first_entry_index ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid first entry index and number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	last_index = first_entry_index + number_of_entries;

	for( entry_index = first_entry_index;
	     entry_index < last_index;
	     entry_index++ )
	{
		entry = &( block_index->chunks[ entry_index / LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ][ entry_index % LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ] );

		if( ( *entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_DELETED_BIT ) != 0 )
		{
			continue;
		}
		*entry |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_DELETED_BIT;

		block_index->number_of_deleted_entries += 1;

		block_index->deleted_size += libpff_write_block_index_get_block_size(
		                              *entry & 0xffffUL );
	}
	return( 1 );
}

/* Removes the entries at the end of the block index that were marked
 * as deleted: the identifiers and the file space of their blocks are
 * used again
 * The file offset is that of the first entry that was removed,
 * it is not set if no entry was removed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_remove_last_deleted_entries(
     libpff_write_block_index_t *block_index,
     uint64_t *number_of_removed_entries,
     off64_t *file_offset,
     libcerror_error_t **error )
{
	static char *function                   = "libpff_write_block_index_remove_last_deleted_entries";
	uint64_t entry                          = 0;
	uint64_t entry_index                    = 0;
	uint64_t safe_number_of_removed_entries = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( block_index->number_of_entries > ( (uint64_t) block_index->number_of_chunks * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid block index - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( number_of_removed_entries == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of removed entries.",
		 function );

		return( -1 );
	}
	if( file_offset == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file offset.",
		 function );

		return( -1 );
	}
	while( block_index->number_of_entries > 0 )
	{
		entry_index = block_index->number_of_entries - 1;

		entry = block_index->chunks[ entry_index / LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ][ entry_index % LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ];

		if( ( entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_DELETED_BIT ) == 0 )
		{
			break;
		}
		block_index->number_of_entries         -= 1;
		block_index->number_of_deleted_entries -= 1;

		block_index->deleted_size -= libpff_write_block_index_get_block_size(
		                              entry & 0xffffUL );

		*file_offset = (off64_t) ( ( entry >> LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FILE_OFFSET_SHIFT ) * LIBPFF_WRITE_SLOT_SIZE );

		safe_number_of_removed_entries++;
	}
	*number_of_removed_entries = safe_number_of_removed_entries;

	return( 1 );
}

/* Marks the block with a specific identifier as shared: the block has
 * a second reference, such as that of the sub node of a table that contains
 * the same data as the sub node of an item, also see [MS-PST] 2.2.2.7.7.1
 * The identifier must be that of a block in the index that was not deleted
 * and that is not shared, a block cannot have more than 2 references
 * On error the block index is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_set_shared(
     libpff_write_block_index_t *block_index,
     uint64_t identifier,
     libcerror_error_t **error )
{
	uint64_t *entry       = NULL;
	static char *function = "libpff_write_block_index_set_shared";
	uint64_t entry_index  = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( block_index->number_of_entries > ( (uint64_t) block_index->number_of_chunks * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid block index - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( ( identifier >> 2 ) == 0 )
	 || ( ( identifier >> 2 ) > block_index->number_of_entries )
	 || ( ( identifier & 0x01 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid identifier: %" PRIu64 " (0x%08" PRIx64 ") value out of bounds.",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	entry_index = ( identifier >> 2 ) - 1;

	entry = &( block_index->chunks[ entry_index / LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ][ entry_index % LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ] );

	/* The identifier includes the internal flag
	 */
	if( ( ( identifier & 0x02 ) != 0 ) != ( ( *entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_INTERNAL_BIT ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: mismatch in identifier: %" PRIu64 " (0x%08" PRIx64 ") and that of the block.",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	if( ( *entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_DELETED_BIT ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid identifier: %" PRIu64 " (0x%08" PRIx64 ") - block was deleted.",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	if( ( *entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_SHARED_BIT ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid identifier: %" PRIu64 " (0x%08" PRIx64 ") - block is already shared.",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	*entry |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_SHARED_BIT;

	return( 1 );
}

/* Retrieves a specific entry
 * The identifier, file offset, data size and flags are optional and can be NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_get_entry(
     libpff_write_block_index_t *block_index,
     uint64_t entry_index,
     uint64_t *identifier,
     off64_t *file_offset,
     uint16_t *data_size,
     uint8_t *flags,
     libcerror_error_t **error )
{
	static char *function    = "libpff_write_block_index_get_entry";
	uint64_t entry           = 0;
	uint64_t safe_identifier = 0;
	uint8_t safe_flags       = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( block_index->number_of_entries > ( (uint64_t) block_index->number_of_chunks * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid block index - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	if( entry_index >= block_index->number_of_entries )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid entry index value out of bounds.",
		 function );

		return( -1 );
	}
	entry = block_index->chunks[ entry_index / LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ][ entry_index % LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ];

	safe_identifier = ( entry_index + 1 ) << 2;

	if( ( entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_INTERNAL_BIT ) != 0 )
	{
		safe_identifier |= 0x02;
		safe_flags      |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL;
	}
	if( ( entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_DELETED_BIT ) != 0 )
	{
		safe_flags |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED;
	}
	if( ( entry & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_SHARED_BIT ) != 0 )
	{
		safe_flags |= LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED;
	}
	if( identifier != NULL )
	{
		*identifier = safe_identifier;
	}
	if( file_offset != NULL )
	{
		*file_offset = (off64_t) ( ( entry >> LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FILE_OFFSET_SHIFT ) * LIBPFF_WRITE_SLOT_SIZE );
	}
	if( data_size != NULL )
	{
		*data_size = (uint16_t) ( entry & 0xffffUL );
	}
	if( flags != NULL )
	{
		*flags = safe_flags;
	}
	return( 1 );
}

/* Retrieves the data size of the block with a specific identifier
 * The identifier must be that of a block in the index that was not deleted
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_get_data_size_by_identifier(
     libpff_write_block_index_t *block_index,
     uint64_t identifier,
     uint16_t *data_size,
     libcerror_error_t **error )
{
	static char *function     = "libpff_write_block_index_get_data_size_by_identifier";
	uint64_t entry_identifier = 0;
	uint16_t safe_data_size   = 0;
	uint8_t flags             = 0;

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
		 function );

		return( -1 );
	}
	if( ( ( identifier >> 2 ) == 0 )
	 || ( ( identifier >> 2 ) > block_index->number_of_entries ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid identifier: %" PRIu64 " (0x%08" PRIx64 ") value out of bounds.",
		 function,
		 identifier,
		 identifier );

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
	if( libpff_write_block_index_get_entry(
	     block_index,
	     ( identifier >> 2 ) - 1,
	     &entry_identifier,
	     NULL,
	     &safe_data_size,
	     &flags,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve entry: %" PRIu64 ".",
		 function,
		 ( identifier >> 2 ) - 1 );

		return( -1 );
	}
	/* The comparison includes the internal flag and the reserved bit 0
	 */
	if( identifier != entry_identifier )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: mismatch in identifier: %" PRIu64 " (0x%08" PRIx64 ") and that of the block: %" PRIu64 " (0x%08" PRIx64 ").",
		 function,
		 identifier,
		 identifier,
		 entry_identifier,
		 entry_identifier );

		return( -1 );
	}
	if( ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid identifier: %" PRIu64 " (0x%08" PRIx64 ") - block was deleted.",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	*data_size = safe_data_size;

	return( 1 );
}

/* Retrieves the amount of memory used by the block index
 * Returns 1 if successful or -1 on error
 */
int libpff_write_block_index_get_memory_usage(
     libpff_write_block_index_t *block_index,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_block_index_get_memory_usage";

	if( block_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block index.",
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
	*memory_usage = (size64_t) sizeof( libpff_write_block_index_t )
	              + ( (size64_t) block_index->number_of_chunks
	                * ( sizeof( uint64_t * ) + ( sizeof( uint64_t ) * LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES ) ) );

	return( 1 );
}

