/*
 * Write allocator functions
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
#include "libpff_write_allocator.h"
#include "libpff_write_definitions.h"

/* Creates an allocator
 * Make sure the value allocator is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocator_initialize(
     libpff_write_allocator_t **allocator,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_allocator_initialize";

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
	if( *allocator != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid allocator value already set.",
		 function );

		return( -1 );
	}
	*allocator = memory_allocate_structure(
	              libpff_write_allocator_t );

	if( *allocator == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create allocator.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *allocator,
	     0,
	     sizeof( libpff_write_allocator_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear allocator.",
		 function );

		goto on_error;
	}
	/* The file header, the density list and the unused space in between
	 * precede the first section
	 */
	( *allocator )->cursor = LIBPFF_WRITE_FIRST_SECTION_OFFSET;

	return( 1 );

on_error:
	if( *allocator != NULL )
	{
		memory_free(
		 *allocator );

		*allocator = NULL;
	}
	return( -1 );
}

/* Frees an allocator
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocator_free(
     libpff_write_allocator_t **allocator,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_allocator_free";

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
	if( *allocator != NULL )
	{
		memory_free(
		 *allocator );

		*allocator = NULL;
	}
	return( 1 );
}

/* Retrieves the size of the prefix of a section
 * The prefix consists of the pages at the start of a section that describe
 * the allocation of the file: every section starts with a (data) allocation
 * table (AMap), every 8th section continues with a page allocation table (PMap),
 * which in turn is followed by either a (data) free map (FMap) or a page free map
 * (FPMap) and a reserved page, at their respective intervals
 * Also see [MS-PST] 2.2.2.7.2 up to 2.2.2.7.6
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocator_get_section_prefix_size(
     uint32_t section_index,
     uint32_t *prefix_size,
     libcerror_error_t **error )
{
	static char *function     = "libpff_write_allocator_get_section_prefix_size";
	uint32_t safe_prefix_size = 0;

	if( prefix_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid prefix size.",
		 function );

		return( -1 );
	}
	safe_prefix_size = LIBPFF_WRITE_PAGE_SIZE;

	if( ( section_index % LIBPFF_WRITE_PAGE_MAP_INTERVAL ) == 0 )
	{
		safe_prefix_size += LIBPFF_WRITE_PAGE_SIZE;

		/* The intervals of the free maps are multiples of that of the page allocation table
		 * and the page free map sections are no (data) free map sections
		 */
		if( ( section_index >= LIBPFF_WRITE_FREE_PAGE_MAP_FIRST_SECTION )
		 && ( ( ( section_index - LIBPFF_WRITE_FREE_PAGE_MAP_FIRST_SECTION ) % LIBPFF_WRITE_FREE_PAGE_MAP_INTERVAL ) == 0 ) )
		{
			safe_prefix_size += 2 * LIBPFF_WRITE_PAGE_SIZE;
		}
		else if( ( section_index >= LIBPFF_WRITE_FREE_MAP_FIRST_SECTION )
		      && ( ( ( section_index - LIBPFF_WRITE_FREE_MAP_FIRST_SECTION ) % LIBPFF_WRITE_FREE_MAP_INTERVAL ) == 0 ) )
		{
			safe_prefix_size += LIBPFF_WRITE_PAGE_SIZE;
		}
	}
	*prefix_size = safe_prefix_size;

	return( 1 );
}

/* Allocates a range of the file
 * The supported combinations of size and alignment are: a multiple of 64 up to 8192
 * with an alignment of 64 for a block and 512 with an alignment of 512 for a page
 * The range does not cross a section boundary and does not overlap with a section prefix
 * The space in between the cursor and the range is not recorded, it remains unallocated
 * On error the allocator is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocator_allocate(
     libpff_write_allocator_t *allocator,
     uint32_t size,
     uint32_t alignment,
     off64_t *offset,
     libcerror_error_t **error )
{
	static char *function   = "libpff_write_allocator_allocate";
	uint64_t safe_offset    = 0;
	uint64_t section_index  = 0;
	uint64_t section_offset = 0;
	uint32_t prefix_size    = 0;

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
	if( ( allocator->cursor < (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET )
	 || ( (uint64_t) allocator->cursor > LIBPFF_WRITE_ALLOCATOR_MAXIMUM_FILE_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid allocator - cursor value out of bounds.",
		 function );

		return( -1 );
	}
	if( alignment == LIBPFF_WRITE_SLOT_SIZE )
	{
		if( ( size == 0 )
		 || ( size > LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE )
		 || ( ( size % LIBPFF_WRITE_SLOT_SIZE ) != 0 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid size value out of bounds.",
			 function );

			return( -1 );
		}
	}
	else if( alignment == LIBPFF_WRITE_PAGE_SIZE )
	{
		if( size != LIBPFF_WRITE_PAGE_SIZE )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid size value out of bounds.",
			 function );

			return( -1 );
		}
	}
	else
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported alignment: %" PRIu32 ".",
		 function,
		 alignment );

		return( -1 );
	}
	if( offset == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid offset.",
		 function );

		return( -1 );
	}
	safe_offset  = (uint64_t) allocator->cursor + alignment - 1;
	safe_offset -= safe_offset % alignment;

	section_index  = ( safe_offset - LIBPFF_WRITE_FIRST_SECTION_OFFSET ) / LIBPFF_WRITE_SECTION_SIZE;
	section_offset = LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( section_index * LIBPFF_WRITE_SECTION_SIZE );

	/* The maximum file size limits the section index to less than 2^31
	 */
	if( libpff_write_allocator_get_section_prefix_size(
	     (uint32_t) section_index,
	     &prefix_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve prefix size of section: %" PRIu64 ".",
		 function,
		 section_index );

		return( -1 );
	}
	if( safe_offset < ( section_offset + prefix_size ) )
	{
		safe_offset = section_offset + prefix_size;
	}
	if( ( safe_offset + size ) > ( section_offset + LIBPFF_WRITE_SECTION_SIZE ) )
	{
		section_index  += 1;
		section_offset += LIBPFF_WRITE_SECTION_SIZE;

		if( libpff_write_allocator_get_section_prefix_size(
		     (uint32_t) section_index,
		     &prefix_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve prefix size of section: %" PRIu64 ".",
			 function,
			 section_index );

			return( -1 );
		}
		safe_offset = section_offset + prefix_size;
	}
	if( ( safe_offset + size ) > LIBPFF_WRITE_ALLOCATOR_MAXIMUM_FILE_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid offset value exceeds maximum file size.",
		 function );

		return( -1 );
	}
	allocator->cursor = (off64_t) ( safe_offset + size );

	*offset = (off64_t) safe_offset;

	return( 1 );
}

