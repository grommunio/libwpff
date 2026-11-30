/*
 * The write allocation maps functions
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

#if !defined( _LIBPFF_WRITE_ALLOCATION_MAPS_H )
#define _LIBPFF_WRITE_ALLOCATION_MAPS_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_block_index.h"
#include "libpff_write_definitions.h"
#include "libpff_write_index_tree.h"
#include "libpff_write_io.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_write_density_list libpff_write_density_list_t;

struct libpff_write_density_list
{
	/* The sections (allocation table numbers) of the entries
	 * The entries are sorted by descending number of free slots,
	 * entries with the same number of free slots by ascending section
	 */
	uint32_t sections[ LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES ];

	/* The number of free slots of the entries
	 */
	uint16_t number_of_free_slots[ LIBPFF_WRITE_DENSITY_LIST_MAXIMUM_ENTRIES ];

	/* The number of entries
	 */
	int number_of_entries;
};

int libpff_write_allocation_maps_mark_range(
     uint8_t *bitmap_data,
     size_t bitmap_data_size,
     uint32_t first_slot,
     uint32_t number_of_slots,
     libcerror_error_t **error );

int libpff_write_allocation_maps_get_free_values(
     const uint8_t *bitmap_data,
     size_t bitmap_data_size,
     uint32_t *number_of_free_slots,
     uint8_t *longest_free_run,
     libcerror_error_t **error );

int libpff_write_density_list_insert_entry(
     libpff_write_density_list_t *density_list,
     uint32_t section,
     uint32_t number_of_free_slots,
     libcerror_error_t **error );

int libpff_write_density_list_write_data(
     const libpff_write_density_list_t *density_list,
     uint8_t *data,
     size_t data_size,
     uint32_t number_of_sections,
     uint64_t identifier,
     uint32_t options,
     libcerror_error_t **error );

int libpff_write_allocation_maps_write_page(
     libpff_write_io_t *io,
     uint8_t *page_data,
     uint8_t page_type,
     off64_t page_offset,
     libcerror_error_t **error );

int libpff_write_allocation_maps_write_section_pages(
     libpff_write_io_t *io,
     uint8_t *page_data,
     uint8_t *free_map_data,
     uint32_t section,
     libcerror_error_t **error );

int libpff_write_allocation_maps_write(
     libpff_write_io_t *io,
     libpff_write_block_index_t *block_index,
     libpff_write_page_extents_t *page_extents,
     uint32_t number_of_sections,
     uint64_t *free_data_size,
     libpff_write_density_list_t *density_list,
     libcerror_error_t **error );

int libpff_write_allocation_maps_write_density_list(
     libpff_write_io_t *io,
     const libpff_write_density_list_t *density_list,
     uint32_t number_of_sections,
     uint64_t identifier,
     uint32_t options,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_ALLOCATION_MAPS_H ) */

