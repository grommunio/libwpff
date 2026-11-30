/*
 * The write node database (NDB) layer functions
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

#if !defined( _LIBPFF_WRITE_NDB_H )
#define _LIBPFF_WRITE_NDB_H

#include <common.h>
#include <types.h>

#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_write_allocator.h"
#include "libpff_write_block_index.h"
#include "libpff_write_io.h"
#include "libpff_write_node_index.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_write_ndb libpff_write_ndb_t;

struct libpff_write_ndb
{
	/* The write IO
	 */
	libpff_write_io_t *io;

	/* The allocator
	 */
	libpff_write_allocator_t *allocator;

	/* The block index
	 * Which becomes the offsets index (BBT)
	 */
	libpff_write_block_index_t *block_index;

	/* The node index
	 * Which becomes the descriptors index (NBT)
	 */
	libpff_write_node_index_t *node_index;

	/* The encryption type
	 */
	uint8_t encryption_type;

	/* The node identifier counters
	 * A counter contains the last index used for a node (identifier) type
	 */
	uint32_t node_identifier_counters[ 32 ];

	/* The next page (block) identifier
	 */
	uint64_t next_page_identifier;

	/* The next unique value
	 */
	uint32_t next_unique_value;

	/* The block buffer
	 * Which is used to create the stored form of a block
	 */
	uint8_t *block_buffer;

	/* The state
	 */
	uint8_t state;

	/* The (internal) write options
	 */
	uint32_t options;
};

int libpff_write_ndb_initialize(
     libpff_write_ndb_t **ndb,
     libbfio_handle_t *file_io_handle,
     uint8_t encryption_type,
     uint32_t options,
     libcerror_error_t **error );

int libpff_write_ndb_free(
     libpff_write_ndb_t **ndb,
     libcerror_error_t **error );

int libpff_write_ndb_write_block(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     const uint8_t *data,
     uint16_t data_size,
     uint8_t is_internal,
     uint64_t *identifier,
     libcerror_error_t **error );

int libpff_write_ndb_rollback(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error );

int libpff_write_ndb_add_node(
     libpff_write_ndb_t *ndb,
     uint32_t identifier,
     uint32_t parent_identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     libcerror_error_t **error );

int libpff_write_ndb_allocate_node_identifier(
     libpff_write_ndb_t *ndb,
     uint8_t node_type,
     uint32_t *identifier,
     libcerror_error_t **error );

int libpff_write_ndb_allocate_folder_identifier(
     libpff_write_ndb_t *ndb,
     uint32_t *identifier,
     libcerror_error_t **error );

int libpff_write_ndb_get_unique_value(
     libpff_write_ndb_t *ndb,
     uint32_t *unique_value,
     libcerror_error_t **error );

int libpff_write_ndb_get_memory_usage(
     libpff_write_ndb_t *ndb,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_ndb_get_estimated_final_size(
     libpff_write_ndb_t *ndb,
     size64_t *size,
     libcerror_error_t **error );

int libpff_write_ndb_finalize(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_NDB_H ) */

