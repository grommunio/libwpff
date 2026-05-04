/*
 * Write index tree functions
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
#include "libpff_write_allocator.h"
#include "libpff_write_definitions.h"
#include "libpff_write_index_tree.h"
#include "libpff_write_io.h"
#include "libpff_write_trailer.h"

#include "pff_index_node.h"

/* The initial number of page extents memory is allocated for
 */
#define LIBPFF_WRITE_PAGE_EXTENTS_INITIAL_CAPACITY	16

/* The maximum number of page extents
 */
#define LIBPFF_WRITE_PAGE_EXTENTS_MAXIMUM_NUMBER_OF_EXTENTS \
	( (int) ( INT_MAX / 2 ) )

/* Creates page extents
 * Make sure the value page_extents is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_page_extents_initialize(
     libpff_write_page_extents_t **page_extents,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_page_extents_initialize";

	if( page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page extents.",
		 function );

		return( -1 );
	}
	if( *page_extents != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid page extents value already set.",
		 function );

		return( -1 );
	}
	*page_extents = memory_allocate_structure(
	                 libpff_write_page_extents_t );

	if( *page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create page extents.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *page_extents,
	     0,
	     sizeof( libpff_write_page_extents_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear page extents.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *page_extents != NULL )
	{
		memory_free(
		 *page_extents );

		*page_extents = NULL;
	}
	return( -1 );
}

/* Frees page extents
 * Returns 1 if successful or -1 on error
 */
int libpff_write_page_extents_free(
     libpff_write_page_extents_t **page_extents,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_page_extents_free";

	if( page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page extents.",
		 function );

		return( -1 );
	}
	if( *page_extents != NULL )
	{
		if( ( *page_extents )->extents != NULL )
		{
			memory_free(
			 ( *page_extents )->extents );
		}
		memory_free(
		 *page_extents );

		*page_extents = NULL;
	}
	return( 1 );
}

/* Appends a page to the page extents
 * The last extent is extended if the page directly follows it,
 * otherwise a new extent is added
 * The page must be stored after the pages that were appended before
 * On error the page extents are left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_page_extents_append_page(
     libpff_write_page_extents_t *page_extents,
     off64_t page_offset,
     libcerror_error_t **error )
{
	uint64_t *reallocation = NULL;
	static char *function  = "libpff_write_page_extents_append_page";
	uint64_t last_offset   = 0;
	int new_capacity       = 0;

	if( page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page extents.",
		 function );

		return( -1 );
	}
	if( ( page_offset < (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET )
	 || ( ( page_offset % LIBPFF_WRITE_PAGE_SIZE ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page offset value out of bounds.",
		 function );

		return( -1 );
	}
	if( page_extents->number_of_extents > 0 )
	{
		last_offset = page_extents->extents[ ( 2 * page_extents->number_of_extents ) - 2 ]
		            + ( page_extents->extents[ ( 2 * page_extents->number_of_extents ) - 1 ] * LIBPFF_WRITE_PAGE_SIZE );

		if( (uint64_t) page_offset < last_offset )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid page offset value out of bounds - page overlaps with or precedes the last extent.",
			 function );

			return( -1 );
		}
		if( (uint64_t) page_offset == last_offset )
		{
			page_extents->extents[ ( 2 * page_extents->number_of_extents ) - 1 ] += 1;

			return( 1 );
		}
	}
	if( page_extents->number_of_extents >= page_extents->capacity )
	{
		if( page_extents->number_of_extents >= LIBPFF_WRITE_PAGE_EXTENTS_MAXIMUM_NUMBER_OF_EXTENTS )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid number of extents value exceeds maximum.",
			 function );

			return( -1 );
		}
		if( page_extents->capacity == 0 )
		{
			new_capacity = LIBPFF_WRITE_PAGE_EXTENTS_INITIAL_CAPACITY;
		}
		else if( page_extents->capacity > ( LIBPFF_WRITE_PAGE_EXTENTS_MAXIMUM_NUMBER_OF_EXTENTS / 2 ) )
		{
			new_capacity = LIBPFF_WRITE_PAGE_EXTENTS_MAXIMUM_NUMBER_OF_EXTENTS;
		}
		else
		{
			new_capacity = page_extents->capacity * 2;
		}
		if( (size_t) new_capacity > ( (size_t) SSIZE_MAX / ( 2 * sizeof( uint64_t ) ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid capacity value exceeds maximum.",
			 function );

			return( -1 );
		}
		reallocation = (uint64_t *) memory_reallocate(
		                             page_extents->extents,
		                             sizeof( uint64_t ) * 2 * (size_t) new_capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize extents.",
			 function );

			return( -1 );
		}
		page_extents->extents  = reallocation;
		page_extents->capacity = new_capacity;
	}
	page_extents->extents[ 2 * page_extents->number_of_extents ]         = (uint64_t) page_offset;
	page_extents->extents[ ( 2 * page_extents->number_of_extents ) + 1 ] = 1;

	page_extents->number_of_extents += 1;

	return( 1 );
}

/* Retrieves the number of extents
 * Returns 1 if successful or -1 on error
 */
int libpff_write_page_extents_get_number_of_extents(
     libpff_write_page_extents_t *page_extents,
     int *number_of_extents,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_page_extents_get_number_of_extents";

	if( page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page extents.",
		 function );

		return( -1 );
	}
	if( number_of_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of extents.",
		 function );

		return( -1 );
	}
	*number_of_extents = page_extents->number_of_extents;

	return( 1 );
}

/* Retrieves a specific extent
 * Returns 1 if successful or -1 on error
 */
int libpff_write_page_extents_get_extent(
     libpff_write_page_extents_t *page_extents,
     int extent_index,
     off64_t *page_offset,
     uint64_t *number_of_pages,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_page_extents_get_extent";

	if( page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page extents.",
		 function );

		return( -1 );
	}
	if( ( extent_index < 0 )
	 || ( extent_index >= page_extents->number_of_extents ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid extent index value out of bounds.",
		 function );

		return( -1 );
	}
	if( page_offset == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page offset.",
		 function );

		return( -1 );
	}
	if( number_of_pages == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of pages.",
		 function );

		return( -1 );
	}
	*page_offset     = (off64_t) page_extents->extents[ 2 * extent_index ];
	*number_of_pages = page_extents->extents[ ( 2 * extent_index ) + 1 ];

	return( 1 );
}

/* Creates an index tree
 * Make sure the value index_tree is referencing, is set to NULL
 * The index type is that of the descriptors index (NBT) or the offsets index (BBT)
 * The pages are filled up to their maximum number of entries if use full pages is set
 * The write IO, the allocator, the next page identifier and the page extents
 * are not owned by the index tree
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_initialize(
     libpff_write_index_tree_t **index_tree,
     uint8_t index_type,
     uint8_t use_full_pages,
     libpff_write_io_t *io,
     libpff_write_allocator_t *allocator,
     uint64_t *next_page_identifier,
     libpff_write_page_extents_t *page_extents,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_index_tree_initialize";

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( *index_tree != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid index tree value already set.",
		 function );

		return( -1 );
	}
	if( ( index_type != LIBPFF_INDEX_TYPE_DESCRIPTOR )
	 && ( index_type != LIBPFF_INDEX_TYPE_OFFSET ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported index type: 0x%02" PRIx8 ".",
		 function,
		 index_type );

		return( -1 );
	}
	if( ( use_full_pages != 0 )
	 && ( use_full_pages != 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported use full pages value: %" PRIu8 ".",
		 function,
		 use_full_pages );

		return( -1 );
	}
	if( io == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write IO.",
		 function );

		return( -1 );
	}
	if( allocator == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid allocator.",
		 function );

		return( -1 );
	}
	if( next_page_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid next page identifier.",
		 function );

		return( -1 );
	}
	if( page_extents == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page extents.",
		 function );

		return( -1 );
	}
	*index_tree = memory_allocate_structure(
	               libpff_write_index_tree_t );

	if( *index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create index tree.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *index_tree,
	     0,
	     sizeof( libpff_write_index_tree_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear index tree.",
		 function );

		goto on_error;
	}
	( *index_tree )->index_type = index_type;

	if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		( *index_tree )->leaf_entry_size = LIBPFF_WRITE_INDEX_TREE_DESCRIPTOR_ENTRY_SIZE;
		( *index_tree )->leaf_fill       = LIBPFF_WRITE_DESCRIPTORS_INDEX_LEAF_FILL;
	}
	else
	{
		( *index_tree )->leaf_entry_size = LIBPFF_WRITE_INDEX_TREE_OFFSET_ENTRY_SIZE;
		( *index_tree )->leaf_fill       = LIBPFF_WRITE_OFFSETS_INDEX_LEAF_FILL;
	}
	( *index_tree )->branch_fill = LIBPFF_WRITE_INDEX_BRANCH_FILL;

	if( use_full_pages != 0 )
	{
		if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
		{
			( *index_tree )->leaf_fill = LIBPFF_WRITE_INDEX_TREE_DESCRIPTOR_MAXIMUM_ENTRIES;
		}
		else
		{
			( *index_tree )->leaf_fill = LIBPFF_WRITE_INDEX_TREE_OFFSET_MAXIMUM_ENTRIES;
		}
		( *index_tree )->branch_fill = LIBPFF_WRITE_INDEX_TREE_BRANCH_MAXIMUM_ENTRIES;
	}
	( *index_tree )->io                   = io;
	( *index_tree )->allocator            = allocator;
	( *index_tree )->next_page_identifier = next_page_identifier;
	( *index_tree )->page_extents         = page_extents;

	return( 1 );

on_error:
	if( *index_tree != NULL )
	{
		memory_free(
		 *index_tree );

		*index_tree = NULL;
	}
	return( -1 );
}

/* Frees an index tree
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_free(
     libpff_write_index_tree_t **index_tree,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_index_tree_free";

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( *index_tree != NULL )
	{
		/* The write IO, allocator, next page identifier and page extents references
		 * are freed elsewhere
		 */
		memory_free(
		 *index_tree );

		*index_tree = NULL;
	}
	return( 1 );
}

/* Writes the footer and the trailer of an index page
 * The page data buffer must contain the entries at offset 0 and
 * 0-byte values in the remainder of the entries space
 * Also see [MS-PST] 2.2.2.7.7.1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_write_page_data(
     uint8_t *page_data,
     size_t page_data_size,
     uint8_t index_type,
     uint8_t level,
     uint8_t number_of_entries,
     uint64_t file_offset,
     uint64_t identifier,
     libcerror_error_t **error )
{
	pff_index_node_64bit_footer_t *footer = NULL;
	static char *function                 = "libpff_write_index_tree_write_page_data";
	uint8_t entry_size                    = 0;
	uint8_t maximum_number_of_entries     = 0;

	if( page_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page data.",
		 function );

		return( -1 );
	}
	if( page_data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid page data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( page_data_size < LIBPFF_WRITE_PAGE_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid page data size value too small.",
		 function );

		return( -1 );
	}
	if( ( index_type != LIBPFF_INDEX_TYPE_DESCRIPTOR )
	 && ( index_type != LIBPFF_INDEX_TYPE_OFFSET ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported index type: 0x%02" PRIx8 ".",
		 function,
		 index_type );

		return( -1 );
	}
	if( level >= LIBPFF_WRITE_INDEX_MAXIMUM_LEVELS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid level value out of bounds.",
		 function );

		return( -1 );
	}
	if( level > 0 )
	{
		entry_size                = LIBPFF_WRITE_INDEX_TREE_BRANCH_ENTRY_SIZE;
		maximum_number_of_entries = LIBPFF_WRITE_INDEX_TREE_BRANCH_MAXIMUM_ENTRIES;
	}
	else if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		entry_size                = LIBPFF_WRITE_INDEX_TREE_DESCRIPTOR_ENTRY_SIZE;
		maximum_number_of_entries = LIBPFF_WRITE_INDEX_TREE_DESCRIPTOR_MAXIMUM_ENTRIES;
	}
	else
	{
		entry_size                = LIBPFF_WRITE_INDEX_TREE_OFFSET_ENTRY_SIZE;
		maximum_number_of_entries = LIBPFF_WRITE_INDEX_TREE_OFFSET_MAXIMUM_ENTRIES;
	}
	if( number_of_entries > maximum_number_of_entries )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	footer = (pff_index_node_64bit_footer_t *) &( page_data[ LIBPFF_WRITE_PAGE_SIZE - sizeof( pff_index_node_64bit_footer_t ) ] );

	footer->number_of_entries         = number_of_entries;
	footer->maximum_number_of_entries = maximum_number_of_entries;
	footer->entry_size                = entry_size;
	footer->level                     = level;

	byte_stream_copy_from_uint32_little_endian(
	 footer->padding1,
	 0 );

	if( libpff_write_trailer_write_page_data(
	     page_data,
	     page_data_size,
	     index_type,
	     file_offset,
	     identifier,
	     1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write page trailer.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Writes the page that is being filled of a specific level
 * The page is allocated, gets the next page identifier and is appended to the file,
 * after which the page that is being filled is empty
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_write_page(
     libpff_write_index_tree_t *index_tree,
     uint8_t level,
     uint64_t *page_identifier,
     off64_t *page_offset,
     libcerror_error_t **error )
{
	libpff_write_index_tree_level_t *tree_level = NULL;
	static char *function                       = "libpff_write_index_tree_write_page";
	off64_t safe_page_offset                    = 0;
	uint64_t safe_page_identifier               = 0;

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( level >= LIBPFF_WRITE_INDEX_MAXIMUM_LEVELS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid level value out of bounds.",
		 function );

		return( -1 );
	}
	if( page_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page identifier.",
		 function );

		return( -1 );
	}
	if( page_offset == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page offset.",
		 function );

		return( -1 );
	}
	tree_level = &( index_tree->levels[ level ] );

	if( libpff_write_allocator_allocate(
	     index_tree->allocator,
	     LIBPFF_WRITE_PAGE_SIZE,
	     LIBPFF_WRITE_PAGE_SIZE,
	     &safe_page_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to allocate page.",
		 function );

		return( -1 );
	}
	/* The end of the file is kept equal to the cursor of the allocator
	 */
	if( safe_page_offset < index_tree->io->size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page offset value out of bounds.",
		 function );

		return( -1 );
	}
	if( safe_page_offset > index_tree->io->size )
	{
		if( libpff_write_io_append_zero_bytes(
		     index_tree->io,
		     (size64_t) ( safe_page_offset - index_tree->io->size ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to append 0-byte values.",
			 function );

			return( -1 );
		}
	}
	safe_page_identifier = *( index_tree->next_page_identifier );

	if( libpff_write_index_tree_write_page_data(
	     tree_level->page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     index_tree->index_type,
	     level,
	     tree_level->number_of_entries,
	     (uint64_t) safe_page_offset,
	     safe_page_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write page footer and trailer.",
		 function );

		return( -1 );
	}
	if( libpff_write_io_append(
	     index_tree->io,
	     tree_level->page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to append page: %" PRIu64 " at offset: %" PRIi64 " (0x%08" PRIx64 ").",
		 function,
		 safe_page_identifier,
		 safe_page_offset,
		 safe_page_offset );

		return( -1 );
	}
	if( libpff_write_page_extents_append_page(
	     index_tree->page_extents,
	     safe_page_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append page to page extents.",
		 function );

		return( -1 );
	}
	*( index_tree->next_page_identifier ) += 1;

	if( memory_set(
	     tree_level->page_data,
	     0,
	     LIBPFF_WRITE_PAGE_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear page data.",
		 function );

		return( -1 );
	}
	tree_level->number_of_entries = 0;
	tree_level->number_of_pages  += 1;

	*page_identifier = safe_page_identifier;
	*page_offset     = safe_page_offset;

	return( 1 );
}

/* Flushes a specific level
 * The page that is being filled is written and a branch entry that refers to it
 * is added to the next level, which is flushed first if its page is filled
 * Also see [MS-PST] 2.2.2.7.7.2
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_flush_level(
     libpff_write_index_tree_t *index_tree,
     uint8_t level,
     libcerror_error_t **error )
{
	pff_index_node_branch_entry_64bit_t *branch_entry = NULL;
	libpff_write_index_tree_level_t *parent_level     = NULL;
	static char *function                             = "libpff_write_index_tree_flush_level";
	off64_t page_offset                               = 0;
	uint64_t key                                      = 0;
	uint64_t page_identifier                          = 0;

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( level >= ( LIBPFF_WRITE_INDEX_MAXIMUM_LEVELS - 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of levels value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( index_tree->levels[ level ].number_of_entries == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid level: %" PRIu8 " - missing entries.",
		 function,
		 level );

		return( -1 );
	}
	/* The key of a page is that of its first entry,
	 * in every type of entry the key is stored in the first 8 bytes
	 */
	byte_stream_copy_to_uint64_little_endian(
	 index_tree->levels[ level ].page_data,
	 key );

	if( libpff_write_index_tree_write_page(
	     index_tree,
	     level,
	     &page_identifier,
	     &page_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write page of level: %" PRIu8 ".",
		 function,
		 level );

		return( -1 );
	}
	parent_level = &( index_tree->levels[ level + 1 ] );

	if( parent_level->number_of_entries >= index_tree->branch_fill )
	{
		if( libpff_write_index_tree_flush_level(
		     index_tree,
		     (uint8_t) ( level + 1 ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to flush level: %" PRIu8 ".",
			 function,
			 level + 1 );

			return( -1 );
		}
	}
	branch_entry = (pff_index_node_branch_entry_64bit_t *) &( parent_level->page_data[ (size_t) parent_level->number_of_entries * LIBPFF_WRITE_INDEX_TREE_BRANCH_ENTRY_SIZE ] );

	byte_stream_copy_from_uint64_little_endian(
	 branch_entry->identifier,
	 key );

	byte_stream_copy_from_uint64_little_endian(
	 branch_entry->back_pointer,
	 page_identifier );

	byte_stream_copy_from_uint64_little_endian(
	 branch_entry->file_offset,
	 (uint64_t) page_offset );

	parent_level->number_of_entries += 1;

	return( 1 );
}

/* Appends a leaf entry
 * The leaf page is flushed first if it is filled
 * The key must be greater than that of the leaf entry that was appended before
 * The entry data returned contains 0-byte values except for the key
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_append_leaf_entry(
     libpff_write_index_tree_t *index_tree,
     uint64_t key,
     uint8_t **entry_data,
     libcerror_error_t **error )
{
	libpff_write_index_tree_level_t *leaf_level = NULL;
	static char *function                       = "libpff_write_index_tree_append_leaf_entry";

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( index_tree->is_finished != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid index tree - already finished.",
		 function );

		return( -1 );
	}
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
	if( ( index_tree->number_of_entries > 0 )
	 && ( key <= index_tree->last_key ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid key: %" PRIu64 " (0x%08" PRIx64 ") value out of bounds - not greater than the last key.",
		 function,
		 key,
		 key );

		return( -1 );
	}
	leaf_level = &( index_tree->levels[ 0 ] );

	if( leaf_level->number_of_entries >= index_tree->leaf_fill )
	{
		if( libpff_write_index_tree_flush_level(
		     index_tree,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to flush leaf level.",
			 function );

			return( -1 );
		}
	}
	*entry_data = &( leaf_level->page_data[ (size_t) leaf_level->number_of_entries * index_tree->leaf_entry_size ] );

	byte_stream_copy_from_uint64_little_endian(
	 *entry_data,
	 key );

	leaf_level->number_of_entries += 1;

	index_tree->number_of_entries += 1;
	index_tree->last_key           = key;

	return( 1 );
}

/* Appends a descriptor (NBTENTRY) to a descriptors index tree
 * The descriptors must be appended in ascending order of identifier
 * Also see [MS-PST] 2.2.2.7.7.4
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_append_descriptor(
     libpff_write_index_tree_t *index_tree,
     uint32_t identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     uint32_t parent_identifier,
     libcerror_error_t **error )
{
	pff_index_node_descriptor_entry_64bit_t *descriptor_entry = NULL;
	uint8_t *entry_data                                       = NULL;
	static char *function                                     = "libpff_write_index_tree_append_descriptor";

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( index_tree->index_type != LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid index tree - unsupported index type.",
		 function );

		return( -1 );
	}
	if( libpff_write_index_tree_append_leaf_entry(
	     index_tree,
	     (uint64_t) identifier,
	     &entry_data,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append leaf entry: %" PRIu32 " (0x%08" PRIx32 ").",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	descriptor_entry = (pff_index_node_descriptor_entry_64bit_t *) entry_data;

	byte_stream_copy_from_uint64_little_endian(
	 descriptor_entry->data_identifier,
	 data_identifier );

	byte_stream_copy_from_uint64_little_endian(
	 descriptor_entry->local_descriptors_identifier,
	 sub_nodes_identifier );

	byte_stream_copy_from_uint32_little_endian(
	 descriptor_entry->parent_identifier,
	 parent_identifier );

	/* The padding
	 */
	byte_stream_copy_from_uint32_little_endian(
	 descriptor_entry->unknown1,
	 0 );

	return( 1 );
}

/* Appends an offset (BBTENTRY) to an offsets index tree
 * The offsets must be appended in ascending order of identifier
 * Also see [MS-PST] 2.2.2.7.7.3
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_append_offset(
     libpff_write_index_tree_t *index_tree,
     uint64_t identifier,
     off64_t file_offset,
     uint16_t data_size,
     uint16_t reference_count,
     libcerror_error_t **error )
{
	pff_index_node_offset_entry_64bit_t *offset_entry = NULL;
	uint8_t *entry_data                               = NULL;
	static char *function                             = "libpff_write_index_tree_append_offset";

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( index_tree->index_type != LIBPFF_INDEX_TYPE_OFFSET )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid index tree - unsupported index type.",
		 function );

		return( -1 );
	}
	if( file_offset < (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET )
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
	if( libpff_write_index_tree_append_leaf_entry(
	     index_tree,
	     identifier,
	     &entry_data,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append leaf entry: %" PRIu64 " (0x%08" PRIx64 ").",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	offset_entry = (pff_index_node_offset_entry_64bit_t *) entry_data;

	byte_stream_copy_from_uint64_little_endian(
	 offset_entry->file_offset,
	 (uint64_t) file_offset );

	byte_stream_copy_from_uint16_little_endian(
	 offset_entry->data_size,
	 data_size );

	byte_stream_copy_from_uint16_little_endian(
	 offset_entry->reference_count,
	 reference_count );

	/* The padding
	 */
	byte_stream_copy_from_uint32_little_endian(
	 offset_entry->data_allocation_table_file_offset,
	 0 );

	return( 1 );
}

/* Finishes the index tree
 * The pages that are being filled are written bottom-up, the page of the highest level
 * is the root page, an index tree without entries consists of an empty leaf page
 * Returns 1 if successful or -1 on error
 */
int libpff_write_index_tree_finish(
     libpff_write_index_tree_t *index_tree,
     uint64_t *root_identifier,
     off64_t *root_offset,
     uint8_t *root_level,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_index_tree_finish";
	uint8_t level         = 0;

	if( index_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index tree.",
		 function );

		return( -1 );
	}
	if( index_tree->is_finished != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid index tree - already finished.",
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
	if( root_offset == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid root offset.",
		 function );

		return( -1 );
	}
	if( root_level == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid root level.",
		 function );

		return( -1 );
	}
	/* A level is only flushed directly before an entry is added to it,
	 * hence a level of which pages were written has a page that is being filled
	 * and the first level of which no pages were written is the root level
	 */
	index_tree->is_finished = 1;

	while( index_tree->levels[ level ].number_of_pages > 0 )
	{
		if( libpff_write_index_tree_flush_level(
		     index_tree,
		     level,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to flush level: %" PRIu8 ".",
			 function,
			 level );

			return( -1 );
		}
		level++;
	}
	if( libpff_write_index_tree_write_page(
	     index_tree,
	     level,
	     root_identifier,
	     root_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write root page of level: %" PRIu8 ".",
		 function,
		 level );

		return( -1 );
	}
	*root_level = level;

	return( 1 );
}

