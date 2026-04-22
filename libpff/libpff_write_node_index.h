/*
 * The write node index functions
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

#if !defined( _LIBPFF_WRITE_NODE_INDEX_H )
#define _LIBPFF_WRITE_NODE_INDEX_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The size of a node index entry, which consists of:
 * the node identifier (NID)                     4 bytes
 * the parent node identifier                    4 bytes
 * the data block identifier (BID)               6 bytes
 * the sub nodes block identifier (BID)          6 bytes
 * The values are stored in little-endian
 */
#define LIBPFF_WRITE_NODE_INDEX_ENTRY_SIZE		20

/* The exclusive upper bound of a block identifier that can be stored in an entry
 */
#define LIBPFF_WRITE_NODE_INDEX_MAXIMUM_BLOCK_IDENTIFIER \
	( (uint64_t) 1 << 48 )

/* The runs
 */
enum LIBPFF_WRITE_NODE_INDEX_RUNS
{
	LIBPFF_WRITE_NODE_INDEX_RUN_MESSAGE		= 0,
	LIBPFF_WRITE_NODE_INDEX_RUN_ASSOCIATED		= 1,
	LIBPFF_WRITE_NODE_INDEX_NUMBER_OF_RUNS		= 2
};

typedef struct libpff_write_node_index libpff_write_node_index_t;

struct libpff_write_node_index
{
	/* The chunks of the runs
	 * A run contains the entries of a single node (identifier) type in strict ascending order:
	 * run 0 that of (normal) messages (0x04) and run 1 that of associated messages (0x08)
	 * Every chunk consists of LIBPFF_WRITE_NODE_INDEX_CHUNK_ENTRIES entries
	 */
	uint8_t **run_chunks[ 2 ];

	/* The number of chunks of the runs
	 */
	int run_number_of_chunks[ 2 ];

	/* The number of entries of the runs
	 */
	uint64_t run_number_of_entries[ 2 ];

	/* The last (node) identifier of the runs
	 */
	uint32_t run_last_identifier[ 2 ];

	/* The entries of the other node (identifier) types
	 */
	uint8_t *other_entries;

	/* The number of other entries
	 */
	uint64_t other_number_of_entries;

	/* The number of other entries that can be stored in the allocated memory
	 */
	uint64_t other_capacity;

	/* Value to indicate the other entries are in strict ascending order
	 */
	uint8_t other_is_sorted;
};

typedef struct libpff_write_node_index_iterator libpff_write_node_index_iterator_t;

struct libpff_write_node_index_iterator
{
	/* The index of the next entry of the runs
	 */
	uint64_t run_entry_index[ 2 ];

	/* The index of the next other entry
	 */
	uint64_t other_entry_index;
};

int libpff_write_node_index_initialize(
     libpff_write_node_index_t **node_index,
     libcerror_error_t **error );

int libpff_write_node_index_free(
     libpff_write_node_index_t **node_index,
     libcerror_error_t **error );

int libpff_write_node_index_entry_set_values(
     uint8_t *entry_data,
     uint32_t identifier,
     uint32_t parent_identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     libcerror_error_t **error );

int libpff_write_node_index_entry_get_values(
     const uint8_t *entry_data,
     uint32_t *identifier,
     uint32_t *parent_identifier,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

int libpff_write_node_index_append(
     libpff_write_node_index_t *node_index,
     uint32_t identifier,
     uint32_t parent_identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     libcerror_error_t **error );

int libpff_write_node_index_sort(
     libpff_write_node_index_t *node_index,
     libcerror_error_t **error );

int libpff_write_node_index_get_number_of_entries(
     libpff_write_node_index_t *node_index,
     uint64_t *number_of_entries,
     libcerror_error_t **error );

int libpff_write_node_index_get_memory_usage(
     libpff_write_node_index_t *node_index,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_node_index_iterator_initialize(
     libpff_write_node_index_iterator_t *iterator,
     libcerror_error_t **error );

int libpff_write_node_index_get_next_entry(
     libpff_write_node_index_t *node_index,
     libpff_write_node_index_iterator_t *iterator,
     uint32_t *identifier,
     uint32_t *parent_identifier,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_NODE_INDEX_H ) */

