/*
 * The write heap (heap-on-node) functions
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
#include "libpff_write_block_index.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_heap.h"
#include "libpff_write_ndb.h"
#include "libpff_write_transaction.h"

/* The number of allocation offsets a page is created with
 */
#define LIBPFF_WRITE_HEAP_PAGE_INITIAL_ALLOCATION_OFFSETS	16

/* The number of pages the pages array is grown with in memory mode
 * and the page identifiers array in streaming mode
 */
#define LIBPFF_WRITE_HEAP_PAGES_INCREMENT_MEMORY		64
#define LIBPFF_WRITE_HEAP_PAGES_INCREMENT_STREAMING		128

/* Retrieves the size of the header of a page, also see [MS-PST] 2.3.1.6.2
 * The first page has a HNHDR, the pages 8, 136, 264, ... a HNBITMAPHDR
 * and the other pages a HNPAGEHDR
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_page_header_size(
     uint32_t page_index,
     uint16_t *page_header_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_get_page_header_size";

	if( page_index >= (uint32_t) LIBPFF_WRITE_HEAP_MAXIMUM_PAGES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid page index value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( page_header_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page header size.",
		 function );

		return( -1 );
	}
	if( page_index == 0 )
	{
		*page_header_size = LIBPFF_WRITE_HEAP_FIRST_PAGE_HEADER_SIZE;
	}
	else if( ( page_index >= LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE )
	      && ( ( ( page_index - LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE ) % LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL ) == 0 ) )
	{
		*page_header_size = LIBPFF_WRITE_HEAP_FILL_MAP_PAGE_HEADER_SIZE;
	}
	else
	{
		*page_header_size = LIBPFF_WRITE_HEAP_PAGE_HEADER_SIZE;
	}
	return( 1 );
}

/* Retrieves the fill level of a page, also see [MS-PST] 2.3.1.2
 * The block size is the size of the page including its page map,
 * the fill level is determined from the remaining space in a block
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_fill_level(
     uint16_t block_size,
     uint8_t *fill_level,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_get_fill_level";
	uint16_t free_size    = 0;

	if( block_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid block size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( fill_level == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid fill level.",
		 function );

		return( -1 );
	}
	free_size = LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE - block_size;

	if( free_size >= 3584 )
	{
		*fill_level = 0x00;
	}
	else if( free_size >= 2560 )
	{
		*fill_level = 0x01;
	}
	else if( free_size >= 2048 )
	{
		*fill_level = 0x02;
	}
	else if( free_size >= 1792 )
	{
		*fill_level = 0x03;
	}
	else if( free_size >= 1536 )
	{
		*fill_level = 0x04;
	}
	else if( free_size >= 1280 )
	{
		*fill_level = 0x05;
	}
	else if( free_size >= 1024 )
	{
		*fill_level = 0x06;
	}
	else if( free_size >= 768 )
	{
		*fill_level = 0x07;
	}
	else if( free_size >= 512 )
	{
		*fill_level = 0x08;
	}
	else if( free_size >= 256 )
	{
		*fill_level = 0x09;
	}
	else if( free_size >= 128 )
	{
		*fill_level = 0x0a;
	}
	else if( free_size >= 64 )
	{
		*fill_level = 0x0b;
	}
	else if( free_size >= 32 )
	{
		*fill_level = 0x0c;
	}
	else if( free_size >= 16 )
	{
		*fill_level = 0x0d;
	}
	else if( free_size >= 8 )
	{
		*fill_level = 0x0e;
	}
	else
	{
		*fill_level = 0x0f;
	}
	return( 1 );
}

/* Creates a page
 * Make sure the value page is referencing, is set to NULL
 * The page contains its header, the first page the signature and
 * the client signature, also see [MS-PST] 2.3.1.2
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_page_initialize(
     libpff_write_heap_page_t **page,
     uint32_t page_index,
     uint8_t client_signature,
     libcerror_error_t **error )
{
	static char *function     = "libpff_write_heap_page_initialize";
	uint16_t page_header_size = 0;

	if( page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page.",
		 function );

		return( -1 );
	}
	if( *page != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid page value already set.",
		 function );

		return( -1 );
	}
	if( libpff_write_heap_get_page_header_size(
	     page_index,
	     &page_header_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve header size of page: %" PRIu32 ".",
		 function,
		 page_index );

		return( -1 );
	}
	*page = memory_allocate_structure(
	         libpff_write_heap_page_t );

	if( *page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create page.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *page,
	     0,
	     sizeof( libpff_write_heap_page_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear page.",
		 function );

		goto on_error;
	}
	( *page )->allocation_offsets = (uint16_t *) memory_allocate(
	                                              sizeof( uint16_t ) * LIBPFF_WRITE_HEAP_PAGE_INITIAL_ALLOCATION_OFFSETS );

	if( ( *page )->allocation_offsets == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create allocation offsets.",
		 function );

		goto on_error;
	}
	( *page )->allocation_offsets_capacity = LIBPFF_WRITE_HEAP_PAGE_INITIAL_ALLOCATION_OFFSETS;
	( *page )->allocation_offsets[ 0 ]     = page_header_size;
	( *page )->data_size                   = page_header_size;

	if( page_index == 0 )
	{
		( *page )->data[ 2 ] = LIBPFF_WRITE_HEAP_SIGNATURE;
		( *page )->data[ 3 ] = client_signature;
	}
	return( 1 );

on_error:
	if( *page != NULL )
	{
		memory_free(
		 *page );

		*page = NULL;
	}
	return( -1 );
}

/* Frees a page
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_page_free(
     libpff_write_heap_page_t **page,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_page_free";

	if( page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page.",
		 function );

		return( -1 );
	}
	if( *page != NULL )
	{
		if( ( *page )->allocation_offsets != NULL )
		{
			memory_free(
			 ( *page )->allocation_offsets );
		}
		memory_free(
		 *page );

		*page = NULL;
	}
	return( 1 );
}

/* Seals a page, also see [MS-PST] 2.3.1.5
 * The page map (HNPAGEMAP) is written behind the allocations on
 * a 2-byte boundary and its offset is set in the header
 * The data of the allocations of a sealed page can still be changed
 * Sealing a page that is sealed has no effect
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_page_seal(
     libpff_write_heap_page_t *page,
     libcerror_error_t **error )
{
	static char *function     = "libpff_write_heap_page_seal";
	size_t block_size         = 0;
	size_t data_offset        = 0;
	uint16_t allocation_index = 0;

	if( page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page.",
		 function );

		return( -1 );
	}
	if( page->is_sealed != 0 )
	{
		return( 1 );
	}
	if( page->allocation_offsets == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid page - missing allocation offsets.",
		 function );

		return( -1 );
	}
	if( ( page->number_of_allocations > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS )
	 || ( page->number_of_allocations >= page->allocation_offsets_capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page - number of allocations value out of bounds.",
		 function );

		return( -1 );
	}
	/* The page map starts on a 2-byte boundary
	 */
	data_offset = ( (size_t) page->data_size + 1 ) & ~( (size_t) 1 );

	block_size = data_offset + 4 + ( 2 * ( (size_t) page->number_of_allocations + 1 ) );

	if( block_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page - data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( data_offset != (size_t) page->data_size )
	{
		page->data[ page->data_size ] = 0;
	}
	byte_stream_copy_from_uint16_little_endian(
	 page->data,
	 (uint16_t) data_offset );

	byte_stream_copy_from_uint16_little_endian(
	 &( page->data[ data_offset ] ),
	 page->number_of_allocations );

	data_offset += 2;

	/* The number of freed allocations
	 */
	page->data[ data_offset++ ] = 0;
	page->data[ data_offset++ ] = 0;

	for( allocation_index = 0;
	     allocation_index <= page->number_of_allocations;
	     allocation_index++ )
	{
		byte_stream_copy_from_uint16_little_endian(
		 &( page->data[ data_offset ] ),
		 page->allocation_offsets[ allocation_index ] );

		data_offset += 2;
	}
	page->block_size = (uint16_t) block_size;
	page->is_sealed  = 1;

	return( 1 );
}

/* Determines if an allocation of a certain size can be added to a page
 * Which is the case if the page is not sealed, does not contain the maximum
 * number of allocations and if the allocations, the padding and
 * the page map (HNPAGEMAP) still fit in a block, also see [MS-PST] 2.3.1.5
 * Returns 1 if the allocation can be added, 0 if not or -1 on error
 */
int libpff_write_heap_page_has_space(
     libpff_write_heap_page_t *page,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_page_has_space";
	size_t required_size  = 0;

	if( page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page.",
		 function );

		return( -1 );
	}
	if( ( data_size == 0 )
	 || ( data_size > (size_t) LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( page->is_sealed != 0 )
	 || ( page->number_of_allocations >= LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS ) )
	{
		return( 0 );
	}
	/* The size of the page as a block if the allocation is added:
	 * the allocations, the padding and the page map
	 */
	required_size = ( ( (size_t) page->data_size + data_size + 1 ) & ~( (size_t) 1 ) )
	              + 4 + ( 2 * ( (size_t) page->number_of_allocations + 2 ) );

	if( required_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
	{
		return( 0 );
	}
	return( 1 );
}

/* Creates a heap
 * Make sure the value heap is referencing, is set to NULL
 * The NDB and the transaction are not owned by the heap,
 * the transaction can be NULL for blocks that are permanent
 * The heap is created with an empty first page
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_initialize(
     libpff_write_heap_t **heap,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     uint8_t client_signature,
     uint8_t mode,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_initialize";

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
	if( *heap != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid heap value already set.",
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
	/* The client signatures defined by [MS-PST] 2.3.1.2
	 */
	if( ( client_signature != 0x6c )
	 && ( client_signature != 0x7c )
	 && ( client_signature != 0x8c )
	 && ( client_signature != 0x9c )
	 && ( client_signature != 0xa5 )
	 && ( client_signature != 0xac )
	 && ( client_signature != 0xb5 )
	 && ( client_signature != 0xbc )
	 && ( client_signature != 0xcc ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported client signature: 0x%02" PRIx8 ".",
		 function,
		 client_signature );

		return( -1 );
	}
	if( ( mode != LIBPFF_WRITE_HEAP_MODE_MEMORY )
	 && ( mode != LIBPFF_WRITE_HEAP_MODE_STREAMING ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported mode: %" PRIu8 ".",
		 function,
		 mode );

		return( -1 );
	}
	*heap = memory_allocate_structure(
	         libpff_write_heap_t );

	if( *heap == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create heap.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *heap,
	     0,
	     sizeof( libpff_write_heap_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear heap.",
		 function );

		goto on_error;
	}
	( *heap )->ndb              = ndb;
	( *heap )->transaction      = transaction;
	( *heap )->client_signature = client_signature;
	( *heap )->mode             = mode;

	if( libpff_write_heap_append_page(
	     *heap,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create first page.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *heap != NULL )
	{
		if( ( *heap )->pages != NULL )
		{
			memory_free(
			 ( *heap )->pages );
		}
		if( ( *heap )->page_identifiers != NULL )
		{
			memory_free(
			 ( *heap )->page_identifiers );
		}
		memory_free(
		 *heap );

		*heap = NULL;
	}
	return( -1 );
}

/* Frees a heap
 * The blocks that were written are not affected
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_free(
     libpff_write_heap_t **heap,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_free";
	uint32_t page_index   = 0;
	int result            = 1;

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
	if( *heap != NULL )
	{
		/* The ndb and transaction references are freed elsewhere
		 */
		if( ( *heap )->pages != NULL )
		{
			/* In memory mode the first and the current page are part of the pages
			 */
			for( page_index = 0;
			     page_index < ( *heap )->number_of_pages;
			     page_index++ )
			{
				if( libpff_write_heap_page_free(
				     &( ( *heap )->pages[ page_index ] ),
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
					 "%s: unable to free page: %" PRIu32 ".",
					 function,
					 page_index );

					result = -1;
				}
			}
			memory_free(
			 ( *heap )->pages );
		}
		else
		{
			if( ( ( *heap )->current_page == ( *heap )->first_page )
			 || ( ( *heap )->current_page == ( *heap )->fill_map_page ) )
			{
				( *heap )->current_page = NULL;
			}
			if( libpff_write_heap_page_free(
			     &( ( *heap )->current_page ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free current page.",
				 function );

				result = -1;
			}
			if( libpff_write_heap_page_free(
			     &( ( *heap )->fill_map_page ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free fill map page.",
				 function );

				result = -1;
			}
			if( libpff_write_heap_page_free(
			     &( ( *heap )->first_page ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free first page.",
				 function );

				result = -1;
			}
		}
		if( ( *heap )->page_identifiers != NULL )
		{
			memory_free(
			 ( *heap )->page_identifiers );
		}
		memory_free(
		 *heap );

		*heap = NULL;
	}
	return( result );
}

/* Retrieves a page that is kept in memory
 * In memory mode these are all the pages until the heap is written,
 * in streaming mode the first page, the current fill map page and the current page
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_page(
     libpff_write_heap_t *heap,
     uint32_t page_index,
     libpff_write_heap_page_t **page,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *safe_page = NULL;
	static char *function               = "libpff_write_heap_get_page";
	uint32_t fill_map_page_index        = 0;
	uint32_t last_page_index            = 0;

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
	if( page_index >= heap->number_of_pages )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page index value out of bounds.",
		 function );

		return( -1 );
	}
	if( page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page.",
		 function );

		return( -1 );
	}
	if( heap->mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		if( heap->pages != NULL )
		{
			safe_page = heap->pages[ page_index ];
		}
	}
	else
	{
		last_page_index = heap->number_of_pages - 1;

		if( page_index == 0 )
		{
			safe_page = heap->first_page;
		}
		else if( page_index == last_page_index )
		{
			safe_page = heap->current_page;
		}
		else if( last_page_index >= LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE )
		{
			fill_map_page_index = last_page_index - ( ( last_page_index - LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE ) % LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL );

			if( page_index == fill_map_page_index )
			{
				safe_page = heap->fill_map_page;
			}
		}
	}
	if( safe_page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: page: %" PRIu32 " is not kept in memory.",
		 function,
		 page_index );

		return( -1 );
	}
	*page = safe_page;

	return( 1 );
}

/* Sets the fill level of a page, also see [MS-PST] 2.3.1.2 and 2.3.1.4
 * The fill levels of the pages 0 up to 7 are stored in the header of the first page,
 * those of the other pages in the header of the fill map page that precedes them
 * The fill level of a page is stored in 4 bits, that of an even page in the lower bits
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_set_fill_level(
     libpff_write_heap_t *heap,
     uint32_t page_index,
     uint8_t fill_level,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *header_page = NULL;
	static char *function                 = "libpff_write_heap_set_fill_level";
	size_t data_offset                    = 0;
	uint32_t header_page_index            = 0;
	uint32_t value_index                  = 0;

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
	if( page_index >= heap->number_of_pages )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page index value out of bounds.",
		 function );

		return( -1 );
	}
	if( fill_level > 0x0f )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid fill level value out of bounds.",
		 function );

		return( -1 );
	}
	if( page_index < LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE )
	{
		header_page_index = 0;
		value_index       = page_index;
		data_offset       = 8;
	}
	else
	{
		value_index       = ( page_index - LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE ) % LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL;
		header_page_index = page_index - value_index;
		data_offset       = 2;
	}
	if( libpff_write_heap_get_page(
	     heap,
	     header_page_index,
	     &header_page,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve page: %" PRIu32 ".",
		 function,
		 header_page_index );

		return( -1 );
	}
	data_offset += value_index / 2;

	if( ( value_index % 2 ) == 0 )
	{
		header_page->data[ data_offset ] = ( header_page->data[ data_offset ] & 0xf0 ) | fill_level;
	}
	else
	{
		header_page->data[ data_offset ] = ( header_page->data[ data_offset ] & 0x0f ) | (uint8_t) ( fill_level << 4 );
	}
	return( 1 );
}

/* Seals a page that is kept in memory and sets its fill level
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_seal_page(
     libpff_write_heap_t *heap,
     uint32_t page_index,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page = NULL;
	static char *function          = "libpff_write_heap_seal_page";
	uint8_t fill_level             = 0;

	if( libpff_write_heap_get_page(
	     heap,
	     page_index,
	     &page,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve page: %" PRIu32 ".",
		 function,
		 page_index );

		return( -1 );
	}
	if( libpff_write_heap_page_seal(
	     page,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to seal page: %" PRIu32 ".",
		 function,
		 page_index );

		return( -1 );
	}
	if( libpff_write_heap_get_fill_level(
	     page->block_size,
	     &fill_level,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve fill level of page: %" PRIu32 ".",
		 function,
		 page_index );

		return( -1 );
	}
	if( libpff_write_heap_set_fill_level(
	     heap,
	     page_index,
	     fill_level,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set fill level of page: %" PRIu32 ".",
		 function,
		 page_index );

		return( -1 );
	}
	if( page_index == 0 )
	{
		heap->first_page_is_sealed = 1;
	}
	return( 1 );
}

/* Writes a sealed page as a (data) block
 * The block of the last page of the heap ends with its page map (HNPAGEMAP),
 * the block of every other page is filled with 0-byte values up to
 * the maximum data size of a block, as written by Outlook
 * A data array (XBLOCK) whose blocks are not full, except for the last one,
 * is rejected by the Inbox Repair Tool ("Middle page not full")
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_write_page(
     libpff_write_heap_t *heap,
     libpff_write_heap_page_t *page,
     uint8_t is_last_page,
     uint64_t *identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_write_page";
	uint16_t block_size   = 0;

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
	if( page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page.",
		 function );

		return( -1 );
	}
	if( ( page->is_sealed == 0 )
	 || ( page->block_size == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid page - not sealed.",
		 function );

		return( -1 );
	}
	if( page->block_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid page - block size value out of bounds.",
		 function );

		return( -1 );
	}
	block_size = page->block_size;

	if( ( is_last_page == 0 )
	 && ( block_size < LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) )
	{
		if( memory_set(
		     &( page->data[ block_size ] ),
		     0,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE - (size_t) block_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear data behind page map.",
			 function );

			return( -1 );
		}
		block_size = LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
	}
	if( libpff_write_ndb_write_block(
	     heap->ndb,
	     heap->transaction,
	     page->data,
	     block_size,
	     0,
	     identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write block.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Writes the pages of a heap in streaming mode that are sealed and
 * no longer needed in memory and frees them
 * The current page is written unless it is the first page or the current
 * fill map page, the current fill map page is written if the current page
 * is the last one it describes
 * If flush all is not 0 the current fill map page and the first page
 * are written as well, in that order, the page with the highest index
 * is then written as the last page of the heap
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_flush_pages(
     libpff_write_heap_t *heap,
     uint8_t flush_all,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_heap_flush_pages";
	uint64_t identifier          = 0;
	uint32_t fill_map_page_index = 0;
	uint32_t last_page_index     = 0;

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
	if( heap->mode != LIBPFF_WRITE_HEAP_MODE_STREAMING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( ( heap->page_identifiers == NULL )
	 || ( heap->number_of_pages == 0 )
	 || ( heap->number_of_pages > heap->pages_capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing page identifiers.",
		 function );

		return( -1 );
	}
	last_page_index = heap->number_of_pages - 1;

	if( ( heap->current_page != NULL )
	 && ( heap->current_page != heap->first_page )
	 && ( heap->current_page != heap->fill_map_page )
	 && ( heap->current_page->is_sealed != 0 ) )
	{
		if( libpff_write_heap_write_page(
		     heap,
		     heap->current_page,
		     (uint8_t) ( flush_all != 0 ),
		     &identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write page: %" PRIu32 ".",
			 function,
			 last_page_index );

			return( -1 );
		}
		heap->page_identifiers[ last_page_index ] = identifier;

		libpff_write_heap_page_free(
		 &( heap->current_page ),
		 NULL );
	}
	if( ( heap->fill_map_page != NULL )
	 && ( heap->fill_map_page->is_sealed != 0 )
	 && ( last_page_index >= LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE ) )
	{
		fill_map_page_index = last_page_index - ( ( last_page_index - LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE ) % LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL );

		if( ( flush_all != 0 )
		 || ( ( last_page_index - fill_map_page_index ) == ( LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL - 1 ) ) )
		{
			if( libpff_write_heap_write_page(
			     heap,
			     heap->fill_map_page,
			     (uint8_t) ( ( flush_all != 0 ) && ( fill_map_page_index == last_page_index ) ),
			     &identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write fill map page: %" PRIu32 ".",
				 function,
				 fill_map_page_index );

				return( -1 );
			}
			heap->page_identifiers[ fill_map_page_index ] = identifier;

			if( heap->current_page == heap->fill_map_page )
			{
				heap->current_page = NULL;
			}
			libpff_write_heap_page_free(
			 &( heap->fill_map_page ),
			 NULL );
		}
	}
	if( ( flush_all != 0 )
	 && ( heap->first_page != NULL )
	 && ( heap->first_page->is_sealed != 0 ) )
	{
		if( libpff_write_heap_write_page(
		     heap,
		     heap->first_page,
		     (uint8_t) ( last_page_index == 0 ),
		     &identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write first page.",
			 function );

			return( -1 );
		}
		heap->page_identifiers[ 0 ] = identifier;

		if( heap->current_page == heap->first_page )
		{
			heap->current_page = NULL;
		}
		libpff_write_heap_page_free(
		 &( heap->first_page ),
		 NULL );
	}
	return( 1 );
}

/* Appends a page, which becomes the current page
 * The current page is sealed, in streaming mode it is written unless it is
 * the first page or the current fill map page
 * The heap is not changed if the maximum number of pages is reached or
 * if memory cannot be allocated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_append_page(
     libpff_write_heap_t *heap,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page = NULL;
	static char *function          = "libpff_write_heap_append_page";
	void *reallocation             = NULL;
	uint32_t pages_capacity        = 0;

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
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( heap->number_of_pages >= (uint32_t) LIBPFF_WRITE_HEAP_MAXIMUM_PAGES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid heap - number of pages value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( heap->number_of_pages >= heap->pages_capacity )
	{
		if( heap->mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
		{
			pages_capacity = heap->pages_capacity + LIBPFF_WRITE_HEAP_PAGES_INCREMENT_MEMORY;

			reallocation = memory_reallocate(
			                heap->pages,
			                sizeof( libpff_write_heap_page_t * ) * pages_capacity );

			if( reallocation == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
				 "%s: unable to resize pages.",
				 function );

				return( -1 );
			}
			heap->pages = (libpff_write_heap_page_t **) reallocation;
		}
		else
		{
			pages_capacity = heap->pages_capacity + LIBPFF_WRITE_HEAP_PAGES_INCREMENT_STREAMING;

			reallocation = memory_reallocate(
			                heap->page_identifiers,
			                sizeof( uint64_t ) * pages_capacity );

			if( reallocation == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
				 "%s: unable to resize page identifiers.",
				 function );

				return( -1 );
			}
			heap->page_identifiers = (uint64_t *) reallocation;
		}
		heap->pages_capacity = pages_capacity;
	}
	if( libpff_write_heap_page_initialize(
	     &page,
	     heap->number_of_pages,
	     heap->client_signature,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create page: %" PRIu32 ".",
		 function,
		 heap->number_of_pages );

		goto on_error;
	}
	if( heap->number_of_pages > 0 )
	{
		if( ( heap->current_page != NULL )
		 && ( heap->current_page->is_sealed == 0 ) )
		{
			if( libpff_write_heap_seal_page(
			     heap,
			     heap->number_of_pages - 1,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to seal page: %" PRIu32 ".",
				 function,
				 heap->number_of_pages - 1 );

				goto on_error;
			}
		}
		if( heap->mode == LIBPFF_WRITE_HEAP_MODE_STREAMING )
		{
			if( libpff_write_heap_flush_pages(
			     heap,
			     0,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write pages.",
				 function );

				goto on_error;
			}
		}
	}
	if( heap->mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		heap->pages[ heap->number_of_pages ] = page;
	}
	else
	{
		heap->page_identifiers[ heap->number_of_pages ] = 0;

		if( ( heap->number_of_pages >= LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE )
		 && ( ( ( heap->number_of_pages - LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE ) % LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL ) == 0 ) )
		{
			heap->fill_map_page = page;
		}
	}
	if( heap->number_of_pages == 0 )
	{
		heap->first_page = page;
	}
	heap->current_page     = page;
	heap->number_of_pages += 1;

	return( 1 );

on_error:
	if( page != NULL )
	{
		libpff_write_heap_page_free(
		 &page,
		 NULL );
	}
	return( -1 );
}

/* Allocates a heap value, also see [MS-PST] 2.3.1.1 and 2.6.2.1.2
 * The data size must be in the range 1 to 3580, if no data is provided
 * the allocation consists of 0-byte values
 * The allocation is added to the current page, if it does not fit
 * a page is appended
 * The heap identifier (HID) consists of the page index in the upper 16 bits
 * and the 1-based number of the allocation in its page in the bits 5 to 15
 * The heap is not changed if a maximum would be exceeded or
 * if memory cannot be allocated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_allocate(
     libpff_write_heap_t *heap,
     const uint8_t *data,
     size_t data_size,
     uint32_t *heap_identifier,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page       = NULL;
	static char *function                = "libpff_write_heap_allocate";
	void *reallocation                   = NULL;
	uint16_t allocation_offsets_capacity = 0;
	int result                           = 0;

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
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( heap->current_page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing current page.",
		 function );

		return( -1 );
	}
	if( ( data_size == 0 )
	 || ( data_size > (size_t) LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data size value out of bounds.",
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
	page = heap->current_page;

	result = libpff_write_heap_page_has_space(
	          page,
	          data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if the current page has space.",
		 function );

		return( -1 );
	}
	else if( result == 0 )
	{
		if( libpff_write_heap_append_page(
		     heap,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append page.",
			 function );

			return( -1 );
		}
		page = heap->current_page;
	}
	if( ( page == NULL )
	 || ( page->allocation_offsets == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing current page.",
		 function );

		return( -1 );
	}
	if( ( (size_t) page->number_of_allocations + 2 ) > (size_t) page->allocation_offsets_capacity )
	{
		if( page->allocation_offsets_capacity > ( ( LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS + 1 ) / 2 ) )
		{
			allocation_offsets_capacity = LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS + 1;
		}
		else
		{
			allocation_offsets_capacity = page->allocation_offsets_capacity * 2;
		}
		reallocation = memory_reallocate(
		                page->allocation_offsets,
		                sizeof( uint16_t ) * allocation_offsets_capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize allocation offsets.",
			 function );

			return( -1 );
		}
		page->allocation_offsets          = (uint16_t *) reallocation;
		page->allocation_offsets_capacity = allocation_offsets_capacity;
	}
	if( data != NULL )
	{
		if( memory_copy(
		     &( page->data[ page->data_size ] ),
		     data,
		     data_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy data.",
			 function );

			return( -1 );
		}
	}
	else
	{
		if( memory_set(
		     &( page->data[ page->data_size ] ),
		     0,
		     data_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear data.",
			 function );

			return( -1 );
		}
	}
	page->data_size             += (uint16_t) data_size;
	page->number_of_allocations += 1;

	page->allocation_offsets[ page->number_of_allocations ] = page->data_size;

	*heap_identifier = ( ( heap->number_of_pages - 1 ) << 16 ) | ( (uint32_t) page->number_of_allocations << 5 );

	return( 1 );
}

/* Retrieves the mark of a heap in memory mode
 * Which describes the current allocations and can be used
 * to remove the allocations that are made afterwards
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_mark(
     libpff_write_heap_t *heap,
     libpff_write_heap_mark_t *mark,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_get_mark";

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
	if( heap->mode != LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( ( heap->number_of_pages == 0 )
	 || ( heap->current_page == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing current page.",
		 function );

		return( -1 );
	}
	if( mark == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid mark.",
		 function );

		return( -1 );
	}
	mark->number_of_pages       = heap->number_of_pages;
	mark->data_size             = heap->current_page->data_size;
	mark->number_of_allocations = heap->current_page->number_of_allocations;
	mark->is_sealed             = heap->current_page->is_sealed;

	return( 1 );
}

/* Removes the allocations of a heap in memory mode that were made after
 * the mark was retrieved, also see [MS-PST] 2.3.1.2, 2.3.1.4 and 2.3.1.5
 * The pages that were appended are removed, the last page of the mark
 * becomes the current page again and is unsealed if it was not sealed
 * The heap identifiers of the removed allocations become invalid,
 * the allocations that were made before the mark was retrieved are not affected
 * The mark must be the most recent one, it remains valid
 * The heap is not changed if the mark does not match the heap
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_rollback(
     libpff_write_heap_t *heap,
     const libpff_write_heap_mark_t *mark,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page = NULL;
	static char *function          = "libpff_write_heap_rollback";
	size_t page_data_size          = 0;
	uint32_t page_index            = 0;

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
	if( heap->mode != LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( heap->pages == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing pages.",
		 function );

		return( -1 );
	}
	if( mark == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid mark.",
		 function );

		return( -1 );
	}
	if( ( mark->number_of_pages == 0 )
	 || ( mark->number_of_pages > heap->number_of_pages ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid mark - number of pages value out of bounds.",
		 function );

		return( -1 );
	}
	page = heap->pages[ mark->number_of_pages - 1 ];

	if( ( page == NULL )
	 || ( page->allocation_offsets == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing page: %" PRIu32 ".",
		 function,
		 mark->number_of_pages - 1 );

		return( -1 );
	}
	/* A page that was sealed cannot have changed, one that
	 * was not sealed must still contain the allocations of the mark
	 */
	if( ( mark->number_of_allocations > page->number_of_allocations )
	 || ( page->allocation_offsets[ mark->number_of_allocations ] != mark->data_size )
	 || ( ( mark->is_sealed != 0 )
	  &&  ( ( page->is_sealed == 0 )
	   ||   ( mark->number_of_allocations != page->number_of_allocations ) ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid mark - mismatch with page: %" PRIu32 ".",
		 function,
		 mark->number_of_pages - 1 );

		return( -1 );
	}
	/* Reset the fill levels of the pages that are removed, some of them
	 * are stored in pages that remain
	 */
	for( page_index = mark->number_of_pages;
	     page_index < heap->number_of_pages;
	     page_index++ )
	{
		if( libpff_write_heap_set_fill_level(
		     heap,
		     page_index,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set fill level of page: %" PRIu32 ".",
			 function,
			 page_index );

			return( -1 );
		}
	}
	if( mark->is_sealed == 0 )
	{
		if( libpff_write_heap_set_fill_level(
		     heap,
		     mark->number_of_pages - 1,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set fill level of page: %" PRIu32 ".",
			 function,
			 mark->number_of_pages - 1 );

			return( -1 );
		}
	}
	while( heap->number_of_pages > mark->number_of_pages )
	{
		heap->number_of_pages -= 1;

		libpff_write_heap_page_free(
		 &( heap->pages[ heap->number_of_pages ] ),
		 NULL );
	}
	if( mark->is_sealed == 0 )
	{
		/* Remove the allocations and the page map (HNPAGEMAP)
		 */
		page_data_size = (size_t) page->data_size;

		if( page->is_sealed != 0 )
		{
			page_data_size = (size_t) page->block_size;

			/* The offset of the page map
			 */
			page->data[ 0 ] = 0;
			page->data[ 1 ] = 0;
		}
		if( page_data_size > (size_t) mark->data_size )
		{
			memory_set(
			 &( page->data[ mark->data_size ] ),
			 0,
			 page_data_size - (size_t) mark->data_size );
		}
		page->data_size             = mark->data_size;
		page->number_of_allocations = mark->number_of_allocations;
		page->block_size            = 0;
		page->is_sealed             = 0;

		if( mark->number_of_pages == 1 )
		{
			heap->first_page_is_sealed = 0;
		}
	}
	heap->current_page = page;

	return( 1 );
}

/* Retrieves the data of an allocation in a page that is kept in memory
 * In memory mode these are all the pages until the heap is written,
 * in streaming mode the first page, the current fill map page and the current page
 * The data can be changed, it remains valid until the next allocation
 * in streaming mode or until the heap is written or freed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_allocation(
     libpff_write_heap_t *heap,
     uint32_t heap_identifier,
     uint8_t **data,
     size_t *data_size,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page = NULL;
	static char *function          = "libpff_write_heap_get_allocation";
	uint32_t allocation_number     = 0;
	uint32_t page_index            = 0;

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
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( ( heap_identifier & 0x0000001fUL ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported heap identifier: 0x%08" PRIx32 ".",
		 function,
		 heap_identifier );

		return( -1 );
	}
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
	page_index        = heap_identifier >> 16;
	allocation_number = ( heap_identifier & 0x0000ffe0UL ) >> 5;

	if( page_index >= heap->number_of_pages )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid heap identifier: 0x%08" PRIx32 " - page index value out of bounds.",
		 function,
		 heap_identifier );

		return( -1 );
	}
	if( libpff_write_heap_get_page(
	     heap,
	     page_index,
	     &page,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve page: %" PRIu32 ".",
		 function,
		 page_index );

		return( -1 );
	}
	if( ( allocation_number == 0 )
	 || ( allocation_number > (uint32_t) page->number_of_allocations )
	 || ( page->allocation_offsets == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid heap identifier: 0x%08" PRIx32 " - allocation number value out of bounds.",
		 function,
		 heap_identifier );

		return( -1 );
	}
	*data      = &( page->data[ page->allocation_offsets[ allocation_number - 1 ] ] );
	*data_size = (size_t) page->allocation_offsets[ allocation_number ] - (size_t) page->allocation_offsets[ allocation_number - 1 ];

	return( 1 );
}

/* Sets the user root (hidUserRoot), also see [MS-PST] 2.3.1.2
 * Which is the heap identifier of the b-tree-on-heap header of
 * a property context or of the table information of a table context
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_set_user_root(
     libpff_write_heap_t *heap,
     uint32_t heap_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_set_user_root";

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
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( heap->first_page == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing first page.",
		 function );

		return( -1 );
	}
	if( ( heap_identifier == 0 )
	 || ( ( heap_identifier & 0x0000001fUL ) != 0 )
	 || ( ( heap_identifier & 0x0000ffe0UL ) == 0 )
	 || ( ( heap_identifier >> 16 ) >= heap->number_of_pages ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported heap identifier: 0x%08" PRIx32 ".",
		 function,
		 heap_identifier );

		return( -1 );
	}
	heap->user_root = heap_identifier;

	byte_stream_copy_from_uint32_little_endian(
	 &( heap->first_page->data[ 4 ] ),
	 heap_identifier );

	return( 1 );
}

/* Seals the first page
 * After which allocations are added to the second and later pages,
 * the data of the allocations in the first page can still be changed
 * Sealing a first page that is sealed has no effect
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_seal_first_page(
     libpff_write_heap_t *heap,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_seal_first_page";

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
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( heap->first_page_is_sealed == 0 )
	{
		if( libpff_write_heap_seal_page(
		     heap,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to seal first page.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Retrieves the number of pages
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_number_of_pages(
     libpff_write_heap_t *heap,
     uint32_t *number_of_pages,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_heap_get_number_of_pages";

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
	*number_of_pages = heap->number_of_pages;

	return( 1 );
}

/* Retrieves the size of the data of the heap
 * Which is the size of the data of the node the heap is stored in: every page
 * but the last one is a block of the maximum data size, the last page ends
 * with its page map (HNPAGEMAP)
 * Before the heap is written the size is that of the heap if it would be
 * written now, which is only supported in memory mode
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_data_size(
     libpff_write_heap_t *heap,
     uint64_t *data_size,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page = NULL;
	static char *function          = "libpff_write_heap_get_data_size";
	uint64_t safe_data_size        = 0;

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
	if( heap->is_written != 0 )
	{
		*data_size = heap->data_size;

		return( 1 );
	}
	if( heap->mode != LIBPFF_WRITE_HEAP_MODE_MEMORY )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - unsupported mode.",
		 function );

		return( -1 );
	}
	if( ( heap->number_of_pages == 0 )
	 || ( heap->current_page == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing pages.",
		 function );

		return( -1 );
	}
	page = heap->current_page;

	if( page->is_sealed != 0 )
	{
		safe_data_size = page->block_size;
	}
	else
	{
		/* The page map starts on a 2-byte boundary, also see [MS-PST] 2.3.1.5
		 */
		safe_data_size  = ( (uint64_t) page->data_size + 1 ) & ~( (uint64_t) 1 );
		safe_data_size += 4 + ( 2 * ( (uint64_t) page->number_of_allocations + 1 ) );
	}
	safe_data_size += (uint64_t) ( heap->number_of_pages - 1 ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;

	*data_size = safe_data_size;

	return( 1 );
}

/* Retrieves the memory usage
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_get_memory_usage(
     libpff_write_heap_t *heap,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	libpff_write_heap_page_t *page = NULL;
	static char *function          = "libpff_write_heap_get_memory_usage";
	size64_t safe_memory_usage     = 0;
	uint32_t page_index            = 0;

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
	safe_memory_usage = (size64_t) sizeof( libpff_write_heap_t );

	if( heap->pages != NULL )
	{
		safe_memory_usage += (size64_t) sizeof( libpff_write_heap_page_t * ) * heap->pages_capacity;

		for( page_index = 0;
		     page_index < heap->number_of_pages;
		     page_index++ )
		{
			page = heap->pages[ page_index ];

			if( page != NULL )
			{
				safe_memory_usage += (size64_t) sizeof( libpff_write_heap_page_t )
				                   + ( (size64_t) sizeof( uint16_t ) * page->allocation_offsets_capacity );
			}
		}
	}
	else
	{
		if( heap->page_identifiers != NULL )
		{
			safe_memory_usage += (size64_t) sizeof( uint64_t ) * heap->pages_capacity;
		}
		if( heap->first_page != NULL )
		{
			safe_memory_usage += (size64_t) sizeof( libpff_write_heap_page_t )
			                   + ( (size64_t) sizeof( uint16_t ) * heap->first_page->allocation_offsets_capacity );
		}
		if( ( heap->fill_map_page != NULL )
		 && ( heap->fill_map_page != heap->first_page ) )
		{
			safe_memory_usage += (size64_t) sizeof( libpff_write_heap_page_t )
			                   + ( (size64_t) sizeof( uint16_t ) * heap->fill_map_page->allocation_offsets_capacity );
		}
		if( ( heap->current_page != NULL )
		 && ( heap->current_page != heap->first_page )
		 && ( heap->current_page != heap->fill_map_page ) )
		{
			safe_memory_usage += (size64_t) sizeof( libpff_write_heap_page_t )
			                   + ( (size64_t) sizeof( uint16_t ) * heap->current_page->allocation_offsets_capacity );
		}
	}
	*memory_usage = safe_memory_usage;

	return( 1 );
}

/* Writes the heap
 * The current page is sealed and the pages that were not written are written,
 * in memory mode these are all pages in the order of the page index,
 * in streaming mode the current page, the current fill map page and the first page
 * The data identifier is that of the block if the heap consists of 1 page
 * otherwise that of the data array (XBLOCK or XXBLOCK) of the pages
 * No allocation can be added or changed after the heap was written
 * Returns 1 if successful or -1 on error
 */
int libpff_write_heap_write(
     libpff_write_heap_t *heap,
     uint64_t *data_identifier,
     libcerror_error_t **error )
{
	libpff_write_data_tree_t *data_tree = NULL;
	libpff_write_heap_page_t *page      = NULL;
	static char *function               = "libpff_write_heap_write";
	uint64_t data_size                  = 0;
	uint64_t identifier                 = 0;
	uint64_t safe_data_identifier       = 0;
	uint32_t page_index                 = 0;
	uint16_t block_size                 = 0;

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
	if( heap->ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing NDB.",
		 function );

		return( -1 );
	}
	if( heap->is_written != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid heap - already written.",
		 function );

		return( -1 );
	}
	if( heap->number_of_pages == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid heap - missing pages.",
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
	/* Allocate the memory of the data tree before a block is written
	 */
	if( libpff_write_data_tree_initialize(
	     &data_tree,
	     heap->ndb,
	     heap->transaction,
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
	if( libpff_write_data_tree_reserve_memory(
	     data_tree,
	     (uint64_t) heap->number_of_pages,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to reserve memory of data tree.",
		 function );

		goto on_error;
	}
	if( ( heap->current_page != NULL )
	 && ( heap->current_page->is_sealed == 0 ) )
	{
		if( libpff_write_heap_seal_page(
		     heap,
		     heap->number_of_pages - 1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to seal page: %" PRIu32 ".",
			 function,
			 heap->number_of_pages - 1 );

			goto on_error;
		}
	}
	if( heap->mode == LIBPFF_WRITE_HEAP_MODE_STREAMING )
	{
		if( libpff_write_heap_flush_pages(
		     heap,
		     1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write pages.",
			 function );

			goto on_error;
		}
	}
	for( page_index = 0;
	     page_index < heap->number_of_pages;
	     page_index++ )
	{
		if( heap->mode == LIBPFF_WRITE_HEAP_MODE_MEMORY )
		{
			if( libpff_write_heap_get_page(
			     heap,
			     page_index,
			     &page,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve page: %" PRIu32 ".",
				 function,
				 page_index );

				goto on_error;
			}
			if( libpff_write_heap_write_page(
			     heap,
			     page,
			     (uint8_t) ( page_index == ( heap->number_of_pages - 1 ) ),
			     &identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write page: %" PRIu32 ".",
				 function,
				 page_index );

				goto on_error;
			}
			block_size = page->block_size;

			if( page_index != ( heap->number_of_pages - 1 ) )
			{
				block_size = LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
			}
		}
		else
		{
			identifier = heap->page_identifiers[ page_index ];

			if( identifier == 0 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
				 "%s: missing identifier of page: %" PRIu32 ".",
				 function,
				 page_index );

				goto on_error;
			}
			if( libpff_write_block_index_get_data_size_by_identifier(
			     heap->ndb->block_index,
			     identifier,
			     &block_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve data size of page: %" PRIu32 ".",
				 function,
				 page_index );

				goto on_error;
			}
		}
		if( libpff_write_data_tree_append_block_identifier(
		     data_tree,
		     identifier,
		     block_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append page: %" PRIu32 " to data tree.",
			 function,
			 page_index );

			goto on_error;
		}
	}
	if( libpff_write_data_tree_finalize(
	     data_tree,
	     &safe_data_identifier,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write data tree.",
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
	heap->data_size  = data_size;
	heap->is_written = 1;

	*data_identifier = safe_data_identifier;

	return( 1 );

on_error:
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	return( -1 );
}

