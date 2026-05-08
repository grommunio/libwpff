/*
 * The density list definition of a Personal Folder File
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

#if !defined( _PFF_DENSITY_LIST_H )
#define _PFF_DENSITY_LIST_H

#include <common.h>
#include <types.h>

#if defined( __cplusplus )
extern "C" {
#endif

/* The density list flags
 */
#define PFF_DENSITY_LIST_FLAG_BACKFILL_COMPLETE		0x01

/* The (maximum) number of density list entries
 */
#define PFF_DENSITY_LIST_MAXIMUM_NUMBER_OF_ENTRIES	119

typedef struct pff_density_list_entry pff_density_list_entry_t;

struct pff_density_list_entry
{
	/* The allocation table number and the number of free slots
	 * Consists of 4 bytes
	 * The lower 20 bits contain the (zero-based) number of the allocation table
	 * The upper 12 bits contain the number of free (64 byte) slots in the allocation table
	 */
	uint8_t page_number_and_free_slots[ 4 ];
};

typedef struct pff_density_list_64bit pff_density_list_64bit_t;

struct pff_density_list_64bit
{
	/* The flags
	 * Consists of 1 byte
	 */
	uint8_t flags;

	/* The number of entries
	 * Consists of 1 byte
	 */
	uint8_t number_of_entries;

	/* Padding
	 * Consists of 2 bytes
	 * Contains 0x0 values
	 */
	uint8_t padding1[ 2 ];

	/* The current page
	 * Consists of 4 bytes
	 * Contains the number of the allocation table used for the next allocation
	 * if the backfill complete flag is set or the number of the allocation table
	 * to attempt for backfilling otherwise
	 */
	uint8_t current_page[ 4 ];

	/* The density list entries
	 * Consists of 476 bytes
	 * Contains 119 entries of 4 bytes, sorted by descending number of free slots
	 */
	uint8_t entries[ 476 ];

	/* Padding
	 * Consists of 12 bytes
	 * Contains 0x0 values
	 */
	uint8_t padding2[ 12 ];

	/* The type
	 * Consists of 1 byte
	 */
	uint8_t type;

	/* The type copy
	 * Consists of 1 byte
	 */
	uint8_t type_copy;

	/* The signature
	 * Consists of 2 bytes
	 */
	uint8_t signature[ 2 ];

	/* A weak CRC-32 checksum of the 496 bytes of density list data
	 * Consists of 4 bytes
	 */
	uint8_t checksum[ 4 ];

	/* The back pointer
	 * Consists of 8 bytes
	 */
	uint8_t back_pointer[ 8 ];
};

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _PFF_DENSITY_LIST_H ) */

