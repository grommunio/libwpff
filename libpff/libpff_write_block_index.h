/*
 * The write block index functions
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

#if !defined( _LIBPFF_WRITE_BLOCK_INDEX_H )
#define _LIBPFF_WRITE_BLOCK_INDEX_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The block index entry flags
 * INTERNAL: the block is a data array (XBLOCK, XXBLOCK) or
 *           a sub nodes (SLBLOCK, SIBLOCK) block
 * DELETED:  the block was rolled back, it is not part of the offsets index (BBT)
 *           and its file space is unallocated
 * SHARED:   the block has a second reference, its reference count is 3
 *           instead of 2, also see [MS-PST] 2.2.2.7.7.1
 */
enum LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAGS
{
	LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL	= 0x01,
	LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED	= 0x02,
	LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED	= 0x04
};

typedef struct libpff_write_block_index libpff_write_block_index_t;

struct libpff_write_block_index
{
	/* The chunks
	 * Every chunk consists of LIBPFF_WRITE_BLOCK_INDEX_CHUNK_ENTRIES entries
	 * An entry is a 64-bit value that consists of:
	 * bits  0 - 15: the data size
	 * bit  16     : the internal flag
	 * bit  17     : the deleted flag
	 * bit  18     : the shared flag
	 * bits 19 - 21: reserved (0)
	 * bits 22 - 63: the file offset divided by 64
	 * The block identifier (BID) of an entry follows from its index
	 */
	uint64_t **chunks;

	/* The number of chunks
	 */
	int number_of_chunks;

	/* The number of entries
	 */
	uint64_t number_of_entries;

	/* The number of deleted entries
	 */
	uint64_t number_of_deleted_entries;

	/* The size of the file space of the deleted blocks
	 */
	uint64_t deleted_size;
};

int libpff_write_block_index_initialize(
     libpff_write_block_index_t **block_index,
     libcerror_error_t **error );

int libpff_write_block_index_free(
     libpff_write_block_index_t **block_index,
     libcerror_error_t **error );

int libpff_write_block_index_append(
     libpff_write_block_index_t *block_index,
     off64_t file_offset,
     uint16_t data_size,
     uint8_t is_internal,
     uint64_t *identifier,
     libcerror_error_t **error );

int libpff_write_block_index_mark_deleted(
     libpff_write_block_index_t *block_index,
     uint64_t first_entry_index,
     uint64_t number_of_entries,
     libcerror_error_t **error );

int libpff_write_block_index_remove_last_deleted_entries(
     libpff_write_block_index_t *block_index,
     uint64_t *number_of_removed_entries,
     off64_t *file_offset,
     libcerror_error_t **error );

int libpff_write_block_index_set_shared(
     libpff_write_block_index_t *block_index,
     uint64_t identifier,
     libcerror_error_t **error );

int libpff_write_block_index_get_entry(
     libpff_write_block_index_t *block_index,
     uint64_t entry_index,
     uint64_t *identifier,
     off64_t *file_offset,
     uint16_t *data_size,
     uint8_t *flags,
     libcerror_error_t **error );

int libpff_write_block_index_get_data_size_by_identifier(
     libpff_write_block_index_t *block_index,
     uint64_t identifier,
     uint16_t *data_size,
     libcerror_error_t **error );

int libpff_write_block_index_get_memory_usage(
     libpff_write_block_index_t *block_index,
     size64_t *memory_usage,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_BLOCK_INDEX_H ) */

