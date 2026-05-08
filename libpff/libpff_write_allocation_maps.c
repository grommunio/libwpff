/*
 * Write allocation maps functions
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
#include "libpff_write_allocation_maps.h"
#include "libpff_write_allocator.h"
#include "libpff_write_block_index.h"
#include "libpff_write_definitions.h"
#include "libpff_write_index_tree.h"
#include "libpff_write_io.h"
#include "libpff_write_trailer.h"

#include "pff_density_list.h"

/* Marks a range of slots as allocated in the bitmap of a (data) allocation table
 * The most significant bit of a byte represents the first of its 8 slots
 * A slot in the range that is already marked is considered an error
 * Also see [MS-PST] 2.2.2.7.2
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocation_maps_mark_range(
     uint8_t *bitmap_data,
     size_t bitmap_data_size,
     uint32_t first_slot,
     uint32_t number_of_slots,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_allocation_maps_mark_range";
	uint32_t last_slot    = 0;
	uint32_t slot         = 0;
	uint8_t bit_mask      = 0;

	if( bitmap_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid bitmap data.",
		 function );

		return( -1 );
	}
	if( bitmap_data_size != LIBPFF_WRITE_PAGE_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid bitmap data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( first_slot >= LIBPFF_WRITE_SLOTS_PER_SECTION )
	 || ( number_of_slots == 0 )
	 || ( number_of_slots > ( LIBPFF_WRITE_SLOTS_PER_SECTION - first_slot ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid range of slots value out of bounds.",
		 function );

		return( -1 );
	}
	last_slot = first_slot + number_of_slots;

	/* Check the range first so that the bitmap is left unchanged on error
	 */
	for( slot = first_slot;
	     slot < last_slot;
	     slot++ )
	{
		bit_mask = (uint8_t) ( 0x80 >> ( slot % 8 ) );

		if( ( bitmap_data[ slot / 8 ] & bit_mask ) != 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
			 "%s: invalid slot: %" PRIu32 " - already allocated.",
			 function,
			 slot );

			return( -1 );
		}
	}
	for( slot = first_slot;
	     slot < last_slot;
	     slot++ )
	{
		bitmap_data[ slot / 8 ] |= (uint8_t) ( 0x80 >> ( slot % 8 ) );
	}
	return( 1 );
}

/* Determines the number of free slots and the longest run of free slots
 * of the bitmap of a (data) allocation table
 * The longest run is limited to 255, the maximum that can be stored in a (data) free map
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocation_maps_get_free_values(
     const uint8_t *bitmap_data,
     size_t bitmap_data_size,
     uint32_t *number_of_free_slots,
     uint8_t *longest_free_run,
     libcerror_error_t **error )
{
	static char *function              = "libpff_write_allocation_maps_get_free_values";
	size_t bitmap_data_offset          = 0;
	uint32_t free_run                  = 0;
	uint32_t safe_longest_free_run     = 0;
	uint32_t safe_number_of_free_slots = 0;
	uint8_t bit_mask                   = 0;
	uint8_t byte_value                 = 0;

	if( bitmap_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid bitmap data.",
		 function );

		return( -1 );
	}
	if( bitmap_data_size != LIBPFF_WRITE_PAGE_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid bitmap data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( number_of_free_slots == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of free slots.",
		 function );

		return( -1 );
	}
	if( longest_free_run == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid longest free run.",
		 function );

		return( -1 );
	}
	for( bitmap_data_offset = 0;
	     bitmap_data_offset < bitmap_data_size;
	     bitmap_data_offset++ )
	{
		byte_value = bitmap_data[ bitmap_data_offset ];

		if( byte_value == 0x00 )
		{
			safe_number_of_free_slots += 8;
			free_run                  += 8;
		}
		else if( byte_value == 0xff )
		{
			if( free_run > safe_longest_free_run )
			{
				safe_longest_free_run = free_run;
			}
			free_run = 0;
		}
		else
		{
			for( bit_mask = 0x80;
			     bit_mask != 0;
			     bit_mask >>= 1 )
			{
				if( ( byte_value & bit_mask ) == 0 )
				{
					safe_number_of_free_slots += 1;
					free_run                  += 1;
				}
				else
				{
					if( free_run > safe_longest_free_run )
					{
						safe_longest_free_run = free_run;
					}
					free_run = 0;
				}
			}
		}
	}
	if( free_run > safe_longest_free_run )
	{
		safe_longest_free_run = free_run;
	}
	if( safe_longest_free_run > 255 )
	{
		safe_longest_free_run = 255;
	}
	*number_of_free_slots = safe_number_of_free_slots;
	*longest_free_run     = (uint8_t) safe_longest_free_run;

	return( 1 );
}

/* Inserts an entry into the density list
 * The entries are sorted by descending number of free slots, entries with
 * the same number of free slots by ascending section, of which the first
 * LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES are kept
 * Also see [MS-PST] 2.2.2.7.4
 * Returns 1 if successful or -1 on error
 */
int libpff_write_density_list_insert_entry(
     libpff_write_density_list_t *density_list,
     uint32_t section,
     uint32_t number_of_free_slots,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_density_list_insert_entry";
	int entry_index       = 0;
	int insert_index      = 0;

	if( density_list == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid density list.",
		 function );

		return( -1 );
	}
	if( ( density_list->number_of_entries < 0 )
	 || ( density_list->number_of_entries > LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid density list - number of entries value out of bounds.",
		 function );

		return( -1 );
	}
	/* The section is stored in 20 bits and the number of free slots in 12 bits
	 */
	if( section > LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_SECTION )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid section value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( number_of_free_slots == 0 )
	 || ( number_of_free_slots > LIBPFF_WRITE_SLOTS_PER_SECTION ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of free slots value out of bounds.",
		 function );

		return( -1 );
	}
	for( insert_index = 0;
	     insert_index < density_list->number_of_entries;
	     insert_index++ )
	{
		if( ( (uint32_t) density_list->number_of_free_slots[ insert_index ] < number_of_free_slots )
		 || ( ( (uint32_t) density_list->number_of_free_slots[ insert_index ] == number_of_free_slots )
		  &&  ( density_list->sections[ insert_index ] > section ) ) )
		{
			break;
		}
	}
	if( insert_index >= LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES )
	{
		return( 1 );
	}
	if( density_list->number_of_entries < LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES )
	{
		density_list->number_of_entries += 1;
	}
	for( entry_index = density_list->number_of_entries - 1;
	     entry_index > insert_index;
	     entry_index-- )
	{
		density_list->sections[ entry_index ]             = density_list->sections[ entry_index - 1 ];
		density_list->number_of_free_slots[ entry_index ] = density_list->number_of_free_slots[ entry_index - 1 ];
	}
	density_list->sections[ insert_index ]             = section;
	density_list->number_of_free_slots[ insert_index ] = (uint16_t) number_of_free_slots;

	return( 1 );
}

/* Writes the density list (page)
 * A file of a single section has a density list without flags and entries,
 * otherwise the backfill complete flag is set and the current page is the last section,
 * the one that contains the end of the data
 * The identifier is the next page (block) identifier
 * Also see [MS-PST] 2.2.2.7.4
 * Returns 1 if successful or -1 on error
 */
int libpff_write_density_list_write_data(
     const libpff_write_density_list_t *density_list,
     uint8_t *data,
     size_t data_size,
     uint32_t number_of_sections,
     uint64_t identifier,
     uint32_t options,
     libcerror_error_t **error )
{
	pff_density_list_64bit_t *density_list_page = NULL;
	static char *function                       = "libpff_write_density_list_write_data";
	uint32_t value_32bit                        = 0;
	int entry_index                             = 0;

	if( density_list == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid density list.",
		 function );

		return( -1 );
	}
	if( ( density_list->number_of_entries < 0 )
	 || ( density_list->number_of_entries > LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid density list - number of entries value out of bounds.",
		 function );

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
	if( data_size < sizeof( pff_density_list_64bit_t ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid data size value too small.",
		 function );

		return( -1 );
	}
	if( number_of_sections == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of sections value out of bounds.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     data,
	     0,
	     sizeof( pff_density_list_64bit_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear data.",
		 function );

		return( -1 );
	}
	density_list_page = (pff_density_list_64bit_t *) data;

	if( ( number_of_sections > 1 )
	 && ( ( options & LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY ) == 0 ) )
	{
		density_list_page->flags             = PFF_DENSITY_LIST_FLAG_BACKFILL_COMPLETE;
		density_list_page->number_of_entries = (uint8_t) density_list->number_of_entries;

		byte_stream_copy_from_uint32_little_endian(
		 density_list_page->current_page,
		 number_of_sections - 1 );

		for( entry_index = 0;
		     entry_index < density_list->number_of_entries;
		     entry_index++ )
		{
			if( ( density_list->sections[ entry_index ] > LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_SECTION )
			 || ( density_list->sections[ entry_index ] >= ( number_of_sections - 1 ) )
			 || ( density_list->number_of_free_slots[ entry_index ] == 0 )
			 || ( density_list->number_of_free_slots[ entry_index ] > LIBPFF_WRITE_SLOTS_PER_SECTION ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid density list - entry: %d value out of bounds.",
				 function,
				 entry_index );

				return( -1 );
			}
			value_32bit = density_list->sections[ entry_index ]
			            | ( (uint32_t) density_list->number_of_free_slots[ entry_index ] << 20 );

			byte_stream_copy_from_uint32_little_endian(
			 &( density_list_page->entries[ entry_index * 4 ] ),
			 value_32bit );
		}
	}
	if( libpff_write_trailer_write_page_data(
	     data,
	     data_size,
	     LIBPFF_PAGE_TYPE_DENSITY_LIST,
	     LIBPFF_WRITE_DENSITY_LIST_OFFSET,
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

/* Writes an allocation table or free map page
 * The page data buffer must contain the 496 bytes of page data at offset 0
 * The identifier of these pages is their file offset and their signature is 0
 * Also see [MS-PST] 2.2.2.7.1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocation_maps_write_page(
     libpff_write_io_t *io,
     uint8_t *page_data,
     uint8_t page_type,
     off64_t page_offset,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_allocation_maps_write_page";

	if( libpff_write_trailer_write_page_data(
	     page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     page_type,
	     (uint64_t) page_offset,
	     (uint64_t) page_offset,
	     0,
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
	if( libpff_write_io_write_at_offset(
	     io,
	     page_offset,
	     page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write page of type: 0x%02" PRIx8 " at offset: %" PRIi64 " (0x%08" PRIx64 ").",
		 function,
		 page_type,
		 page_offset,
		 page_offset );

		return( -1 );
	}
	return( 1 );
}

/* Writes the allocation maps at the start of a section: the (data) allocation table
 * (AMap) and, if the section has one, the page allocation table (PMap),
 * the (data) free map (FMap) and the page free map (FPMap)
 * The page data buffer must contain the 496 bytes of the (data) allocation table
 * at offset 0, its contents is overwritten
 * The free map data buffer must contain the 496 bytes of the (data) free map
 * at offset 0 or be NULL if the section does not start a (data) free map
 * The pages are written in ascending order of file offset
 * Also see [MS-PST] 2.2.2.7.2, 2.2.2.7.3, 2.2.2.7.5 and 2.2.2.7.6
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocation_maps_write_section_pages(
     libpff_write_io_t *io,
     uint8_t *page_data,
     uint8_t *free_map_data,
     uint32_t section,
     libcerror_error_t **error )
{
	static char *function  = "libpff_write_allocation_maps_write_section_pages";
	off64_t section_offset = 0;
	uint8_t has_free_map   = 0;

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
	if( ( section >= LIBPFF_WRITE_FREE_MAP_FIRST_SECTION )
	 && ( ( ( section - LIBPFF_WRITE_FREE_MAP_FIRST_SECTION ) % LIBPFF_WRITE_FREE_MAP_INTERVAL ) == 0 ) )
	{
		has_free_map = 1;
	}
	if( ( has_free_map != 0 )
	 && ( free_map_data == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid free map data.",
		 function );

		return( -1 );
	}
	if( ( has_free_map == 0 )
	 && ( free_map_data != NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid section value out of bounds - section has no free map.",
		 function );

		return( -1 );
	}
	section_offset = (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (off64_t) section * LIBPFF_WRITE_SECTION_SIZE );

	/* The (data) allocation table (AMap)
	 */
	if( libpff_write_allocation_maps_write_page(
	     io,
	     page_data,
	     LIBPFF_ALLOCATION_TABLE_TYPE_DATA,
	     section_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write allocation table of section: %" PRIu32 ".",
		 function,
		 section );

		return( -1 );
	}
	/* The page allocation table (PMap) is deprecated,
	 * it is written to indicate there are no free pages
	 */
	if( ( section % LIBPFF_WRITE_PAGE_MAP_INTERVAL ) == 0 )
	{
		if( memory_set(
		     page_data,
		     0xff,
		     LIBPFF_WRITE_PAGE_DATA_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to set page data.",
			 function );

			return( -1 );
		}
		if( libpff_write_allocation_maps_write_page(
		     io,
		     page_data,
		     LIBPFF_ALLOCATION_TABLE_TYPE_PAGE,
		     section_offset + LIBPFF_WRITE_PAGE_SIZE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write page allocation table of section: %" PRIu32 ".",
			 function,
			 section );

			return( -1 );
		}
	}
	/* The (data) free map (FMap)
	 * Note that LIBPFF_FREE_MAP_TYPE_PAGE (0x82) is the page type of
	 * the (data) free map (ptypeFMap) and LIBPFF_FREE_MAP_TYPE_DATA (0x85)
	 * that of the page free map (ptypeFPMap), see [MS-PST] 2.2.2.7.1
	 */
	if( has_free_map != 0 )
	{
		if( libpff_write_allocation_maps_write_page(
		     io,
		     free_map_data,
		     LIBPFF_FREE_MAP_TYPE_PAGE,
		     section_offset + ( 2 * LIBPFF_WRITE_PAGE_SIZE ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write free map of section: %" PRIu32 ".",
			 function,
			 section );

			return( -1 );
		}
	}
	/* The page free map (FPMap) is deprecated,
	 * it is written to indicate there are no free pages
	 * The page that follows it is reserved, it is part of the pages
	 * at the start of the section and remains filled with 0-byte values
	 * A section never has both a (data) free map and a page free map
	 */
	if( ( section >= LIBPFF_WRITE_FREE_PAGE_MAP_FIRST_SECTION )
	 && ( ( ( section - LIBPFF_WRITE_FREE_PAGE_MAP_FIRST_SECTION ) % LIBPFF_WRITE_FREE_PAGE_MAP_INTERVAL ) == 0 ) )
	{
		if( memory_set(
		     page_data,
		     0xff,
		     LIBPFF_WRITE_PAGE_DATA_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to set page data.",
			 function );

			return( -1 );
		}
		if( libpff_write_allocation_maps_write_page(
		     io,
		     page_data,
		     LIBPFF_FREE_MAP_TYPE_DATA,
		     section_offset + ( 2 * LIBPFF_WRITE_PAGE_SIZE ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write page free map of section: %" PRIu32 ".",
			 function,
			 section );

			return( -1 );
		}
	}
	return( 1 );
}

/* Writes the allocation maps: the (data) allocation tables (AMap), the page allocation
 * tables (PMap), the (data) free maps (FMap) and the page free maps (FPMap)
 * The maps are derived from the blocks in the block index that were not deleted
 * and the pages in the page extents
 * The file must have been padded up to the end of the last section
 * The density list is filled with the sections, except for the last one,
 * that have the most free slots
 * The pages are written in ascending order of file offset
 * Also see [MS-PST] 2.2.2.7.2, 2.2.2.7.3, 2.2.2.7.5 and 2.2.2.7.6
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocation_maps_write(
     libpff_write_io_t *io,
     libpff_write_block_index_t *block_index,
     libpff_write_page_extents_t *page_extents,
     uint32_t number_of_sections,
     uint64_t *free_data_size,
     libpff_write_density_list_t *density_list,
     libcerror_error_t **error )
{
	uint8_t free_map_data[ LIBPFF_WRITE_PAGE_SIZE ];
	uint8_t page_data[ LIBPFF_WRITE_PAGE_SIZE ];

	uint8_t *group_data              = NULL;
	static char *function            = "libpff_write_allocation_maps_write";
	off64_t block_offset             = 0;
	off64_t extent_offset            = 0;
	off64_t page_offset              = 0;
	off64_t section_end_offset       = 0;
	off64_t section_offset           = 0;
	uint64_t block_identifier        = 0;
	uint64_t entry_index             = 0;
	uint64_t extent_number_of_pages  = 0;
	uint64_t extent_page_index       = 0;
	uint64_t number_of_free_slots    = 0;
	uint32_t block_size              = 0;
	uint32_t group_index             = 0;
	uint32_t group_section_index     = 0;
	uint32_t prefix_size             = 0;
	uint32_t section                 = 0;
	uint32_t section_free_slots      = 0;
	uint16_t block_data_size         = 0;
	uint8_t block_flags              = 0;
	uint8_t longest_free_run         = 0;
	int extent_index                 = 0;
	int number_of_extents            = 0;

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
	if( number_of_sections == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of sections value out of bounds.",
		 function );

		return( -1 );
	}
	if( free_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid free data size.",
		 function );

		return( -1 );
	}
	if( density_list == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid density list.",
		 function );

		return( -1 );
	}
	if( (uint64_t) io->size != ( (uint64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (uint64_t) number_of_sections * LIBPFF_WRITE_SECTION_SIZE ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of sections value out of bounds - file size does not match.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     density_list,
	     0,
	     sizeof( libpff_write_density_list_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear density list.",
		 function );

		return( -1 );
	}
	number_of_extents = page_extents->number_of_extents;

	if( number_of_sections > LIBPFF_WRITE_FREE_MAP_FIRST_SECTION )
	{
		group_data = (uint8_t *) memory_allocate(
		                          sizeof( uint8_t ) * LIBPFF_WRITE_FREE_MAP_INTERVAL * LIBPFF_WRITE_PAGE_DATA_SIZE );

		if( group_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create group data.",
			 function );

			goto on_error;
		}
	}

	for( section = 0;
	     section < number_of_sections;
	     section++ )
	{
		section_offset     = (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (off64_t) section * LIBPFF_WRITE_SECTION_SIZE );
		section_end_offset = section_offset + LIBPFF_WRITE_SECTION_SIZE;

		if( memory_set(
		     page_data,
		     0,
		     LIBPFF_WRITE_PAGE_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear page data.",
			 function );

			goto on_error;
		}
		/* The pages at the start of the section, which includes
		 * the (data) allocation table itself
		 */
		if( libpff_write_allocator_get_section_prefix_size(
		     section,
		     &prefix_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve prefix size of section: %" PRIu32 ".",
			 function,
			 section );

			goto on_error;
		}
		if( libpff_write_allocation_maps_mark_range(
		     page_data,
		     LIBPFF_WRITE_PAGE_DATA_SIZE,
		     0,
		     prefix_size / LIBPFF_WRITE_SLOT_SIZE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to mark prefix of section: %" PRIu32 ".",
			 function,
			 section );

			goto on_error;
		}
		/* The blocks
		 */
		while( entry_index < block_index->number_of_entries )
		{
			if( libpff_write_block_index_get_entry(
			     block_index,
			     entry_index,
			     &block_identifier,
			     &block_offset,
			     &block_data_size,
			     &block_flags,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve block index entry: %" PRIu64 ".",
				 function,
				 entry_index );

				goto on_error;
			}
			if( ( block_flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) != 0 )
			{
				entry_index++;

				continue;
			}
			if( block_offset >= section_end_offset )
			{
				break;
			}
			block_size  = (uint32_t) block_data_size + LIBPFF_WRITE_BLOCK_TRAILER_SIZE + LIBPFF_WRITE_SLOT_SIZE - 1;
			block_size -= block_size % LIBPFF_WRITE_SLOT_SIZE;

			if( ( block_offset < section_offset )
			 || ( (off64_t) block_size > ( section_end_offset - block_offset ) ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid block: %" PRIu64 " (0x%08" PRIx64 ") - offset: %" PRIi64 " (0x%08" PRIx64 ") value out of bounds.",
				 function,
				 block_identifier,
				 block_identifier,
				 block_offset,
				 block_offset );

				goto on_error;
			}
			if( libpff_write_allocation_maps_mark_range(
			     page_data,
			     LIBPFF_WRITE_PAGE_DATA_SIZE,
			     (uint32_t) ( ( block_offset - section_offset ) / LIBPFF_WRITE_SLOT_SIZE ),
			     block_size / LIBPFF_WRITE_SLOT_SIZE,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to mark block: %" PRIu64 " (0x%08" PRIx64 ") at offset: %" PRIi64 " (0x%08" PRIx64 ").",
				 function,
				 block_identifier,
				 block_identifier,
				 block_offset,
				 block_offset );

				goto on_error;
			}
			entry_index++;
		}
		/* The index pages
		 */
		while( extent_index < number_of_extents )
		{
			if( libpff_write_page_extents_get_extent(
			     page_extents,
			     extent_index,
			     &extent_offset,
			     &extent_number_of_pages,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve page extent: %d.",
				 function,
				 extent_index );

				goto on_error;
			}
			if( extent_page_index >= extent_number_of_pages )
			{
				extent_index     += 1;
				extent_page_index = 0;

				continue;
			}
			page_offset = extent_offset + (off64_t) ( extent_page_index * LIBPFF_WRITE_PAGE_SIZE );

			if( page_offset >= section_end_offset )
			{
				break;
			}
			if( ( page_offset < section_offset )
			 || ( (off64_t) LIBPFF_WRITE_PAGE_SIZE > ( section_end_offset - page_offset ) ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid page offset: %" PRIi64 " (0x%08" PRIx64 ") value out of bounds.",
				 function,
				 page_offset,
				 page_offset );

				goto on_error;
			}
			if( libpff_write_allocation_maps_mark_range(
			     page_data,
			     LIBPFF_WRITE_PAGE_DATA_SIZE,
			     (uint32_t) ( ( page_offset - section_offset ) / LIBPFF_WRITE_SLOT_SIZE ),
			     LIBPFF_WRITE_PAGE_SIZE / LIBPFF_WRITE_SLOT_SIZE,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to mark page at offset: %" PRIi64 " (0x%08" PRIx64 ").",
				 function,
				 page_offset,
				 page_offset );

				goto on_error;
			}
			extent_page_index++;
		}
		if( libpff_write_allocation_maps_get_free_values(
		     page_data,
		     LIBPFF_WRITE_PAGE_DATA_SIZE,
		     &section_free_slots,
		     &longest_free_run,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to determine free values of section: %" PRIu32 ".",
			 function,
			 section );

			goto on_error;
		}
		number_of_free_slots += section_free_slots;

		if( section < LIBPFF_WRITE_FREE_MAP_FIRST_SECTION )
		{
			if( libpff_write_allocation_maps_write_section_pages(
			     io,
			     page_data,
			     NULL,
			     section,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write pages of section: %" PRIu32 ".",
				 function,
				 section );

				goto on_error;
			}
		}
		else
		{
			/* The (data) free map (FMap) contains a byte for each of the 496 sections
			 * that start with the one it is stored in, the first 128 sections
			 * are covered by the file header
			 * The (data) allocation tables of these sections are kept until
			 * the (data) free map is complete, so that the pages are written
			 * in ascending order of file offset
			 */
			group_index = ( section - LIBPFF_WRITE_FREE_MAP_FIRST_SECTION ) % LIBPFF_WRITE_FREE_MAP_INTERVAL;

			if( group_index == 0 )
			{
				if( memory_set(
				     free_map_data,
				     0,
				     LIBPFF_WRITE_PAGE_SIZE ) == NULL )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_MEMORY,
					 LIBCERROR_MEMORY_ERROR_SET_FAILED,
					 "%s: unable to clear free map data.",
					 function );

					goto on_error;
				}
			}
			free_map_data[ group_index ] = longest_free_run;

			if( memory_copy(
			     &( group_data[ (size_t) group_index * LIBPFF_WRITE_PAGE_DATA_SIZE ] ),
			     page_data,
			     LIBPFF_WRITE_PAGE_DATA_SIZE ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy page data.",
				 function );

				goto on_error;
			}
			if( ( group_index == ( LIBPFF_WRITE_FREE_MAP_INTERVAL - 1 ) )
			 || ( section == ( number_of_sections - 1 ) ) )
			{
				for( group_section_index = 0;
				     group_section_index <= group_index;
				     group_section_index++ )
				{
					if( memory_copy(
					     page_data,
					     &( group_data[ (size_t) group_section_index * LIBPFF_WRITE_PAGE_DATA_SIZE ] ),
					     LIBPFF_WRITE_PAGE_DATA_SIZE ) == NULL )
					{
						libcerror_error_set(
						 error,
						 LIBCERROR_ERROR_DOMAIN_MEMORY,
						 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
						 "%s: unable to copy page data.",
						 function );

						goto on_error;
					}
					if( libpff_write_allocation_maps_write_section_pages(
					     io,
					     page_data,
					     ( group_section_index == 0 ) ? free_map_data : NULL,
					     ( section - group_index ) + group_section_index,
					     error ) != 1 )
					{
						libcerror_error_set(
						 error,
						 LIBCERROR_ERROR_DOMAIN_IO,
						 LIBCERROR_IO_ERROR_WRITE_FAILED,
						 "%s: unable to write pages of section: %" PRIu32 ".",
						 function,
						 ( section - group_index ) + group_section_index );

						goto on_error;
					}
				}
			}
		}
		/* The last section is the current page of the density list
		 */
		if( ( section < ( number_of_sections - 1 ) )
		 && ( section <= LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_SECTION )
		 && ( section_free_slots > 0 ) )
		{
			if( libpff_write_density_list_insert_entry(
			     density_list,
			     section,
			     section_free_slots,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to insert section: %" PRIu32 " into density list.",
				 function,
				 section );

				goto on_error;
			}
		}
	}
	/* All the blocks and pages must have been part of a section
	 */
	while( entry_index < block_index->number_of_entries )
	{
		if( libpff_write_block_index_get_entry(
		     block_index,
		     entry_index,
		     &block_identifier,
		     &block_offset,
		     &block_data_size,
		     &block_flags,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve block index entry: %" PRIu64 ".",
			 function,
			 entry_index );

			goto on_error;
		}
		if( ( block_flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) == 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid block: %" PRIu64 " (0x%08" PRIx64 ") - offset: %" PRIi64 " (0x%08" PRIx64 ") value out of bounds.",
			 function,
			 block_identifier,
			 block_identifier,
			 block_offset,
			 block_offset );

			goto on_error;
		}
		entry_index++;
	}
	while( extent_index < number_of_extents )
	{
		if( libpff_write_page_extents_get_extent(
		     page_extents,
		     extent_index,
		     &extent_offset,
		     &extent_number_of_pages,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve page extent: %d.",
			 function,
			 extent_index );

			goto on_error;
		}
		if( extent_page_index < extent_number_of_pages )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid page extent: %d - offset: %" PRIi64 " (0x%08" PRIx64 ") value out of bounds.",
			 function,
			 extent_index,
			 extent_offset,
			 extent_offset );

			goto on_error;
		}
		extent_index     += 1;
		extent_page_index = 0;
	}
	if( group_data != NULL )
	{
		memory_free(
		 group_data );

		group_data = NULL;
	}
	*free_data_size = number_of_free_slots * LIBPFF_WRITE_SLOT_SIZE;

	return( 1 );

on_error:
	if( group_data != NULL )
	{
		memory_free(
		 group_data );
	}
	return( -1 );
}

/* Writes the density list (page) to the file
 * Returns 1 if successful or -1 on error
 */
int libpff_write_allocation_maps_write_density_list(
     libpff_write_io_t *io,
     const libpff_write_density_list_t *density_list,
     uint32_t number_of_sections,
     uint64_t identifier,
     uint32_t options,
     libcerror_error_t **error )
{
	uint8_t page_data[ LIBPFF_WRITE_PAGE_SIZE ];

	static char *function = "libpff_write_allocation_maps_write_density_list";

	if( libpff_write_density_list_write_data(
	     density_list,
	     page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     number_of_sections,
	     identifier,
	     options,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write density list data.",
		 function );

		return( -1 );
	}
	if( libpff_write_io_write_at_offset(
	     io,
	     LIBPFF_WRITE_DENSITY_LIST_OFFSET,
	     page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write density list.",
		 function );

		return( -1 );
	}
	return( 1 );
}

