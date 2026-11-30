/*
 * File header write functions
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

#if !defined( _LIBPFF_WRITE_FILE_HEADER_H )
#define _LIBPFF_WRITE_FILE_HEADER_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_write_file_header libpff_write_file_header_t;

struct libpff_write_file_header
{
	/* The next page identifier (bidNextP)
	 */
	uint64_t next_page_identifier;

	/* The unique value (dwUnique)
	 */
	uint32_t unique_value;

	/* The node identifier counters (rgnid)
	 * Contains the last used node index per node identifier type
	 */
	uint32_t node_identifier_counters[ 32 ];

	/* The file size (ibFileEof)
	 */
	uint64_t file_size;

	/* The offset of the last (data) allocation table (ibAMapLast)
	 */
	uint64_t last_allocation_table_offset;

	/* The size of the free data in all (data) allocation tables (cbAMapFree)
	 */
	uint64_t free_data_size;

	/* The identifier of the root page of the descriptors index (BREFNBT)
	 */
	uint64_t descriptors_index_root_identifier;

	/* The offset of the root page of the descriptors index (BREFNBT)
	 */
	uint64_t descriptors_index_root_offset;

	/* The identifier of the root page of the offsets index (BREFBBT)
	 */
	uint64_t offsets_index_root_identifier;

	/* The offset of the root page of the offsets index (BREFBBT)
	 */
	uint64_t offsets_index_root_offset;

	/* The encryption type (bCryptMethod)
	 */
	uint8_t encryption_type;

	/* The next block identifier (bidNextB)
	 */
	uint64_t next_block_identifier;
};

int libpff_write_file_header_write_data(
     const libpff_write_file_header_t *file_header,
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_FILE_HEADER_H ) */

