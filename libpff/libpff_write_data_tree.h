/*
 * The write data tree functions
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

#if !defined( _LIBPFF_WRITE_DATA_TREE_H )
#define _LIBPFF_WRITE_DATA_TREE_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_ndb.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The data tree modes
 * UNSET:  no data was added
 * STREAM: the data is provided as a stream of bytes that is stored
 *         in (leaf) blocks of the maximum block data size
 * BLOCK:  the data is provided as the data of individual (leaf) blocks
 * LIST:   the data is provided as the identifiers of (leaf) blocks
 *         that were already written
 */
enum LIBPFF_WRITE_DATA_TREE_MODES
{
	LIBPFF_WRITE_DATA_TREE_MODE_UNSET	= 0,
	LIBPFF_WRITE_DATA_TREE_MODE_STREAM	= 1,
	LIBPFF_WRITE_DATA_TREE_MODE_BLOCK	= 2,
	LIBPFF_WRITE_DATA_TREE_MODE_LIST	= 3
};

typedef struct libpff_write_data_tree libpff_write_data_tree_t;

struct libpff_write_data_tree
{
	/* The NDB
	 * Which is not owned by the data tree
	 */
	libpff_write_ndb_t *ndb;

	/* The transaction the blocks are added to
	 * Which is not owned by the data tree, can be NULL
	 */
	libpff_write_transaction_t *transaction;

	/* The (current) leaf data
	 * Which is only used in stream mode
	 */
	uint8_t *leaf_data;

	/* The size of the (current) leaf data
	 */
	size_t leaf_data_size;

	/* The (block) identifiers of the leaves of the current data array (XBLOCK)
	 */
	uint64_t *leaf_identifiers;

	/* The number of leaf identifiers
	 */
	uint16_t number_of_leaf_identifiers;

	/* The total data size of the leaves of the current data array
	 */
	uint32_t leaf_identifiers_data_size;

	/* The (block) identifiers of the data arrays (XBLOCK) that were written
	 * Which become the entries of the data array of data arrays (XXBLOCK)
	 */
	uint64_t *branch_identifiers;

	/* The number of branch identifiers
	 */
	uint16_t number_of_branch_identifiers;

	/* The data of the data array (XBLOCK or XXBLOCK) that is being written
	 */
	uint8_t *array_data;

	/* The total data size
	 */
	uint64_t total_data_size;

	/* The mode
	 */
	uint8_t mode;

	/* Value to indicate the data tree was finalized
	 */
	uint8_t is_finalized;
};

int libpff_write_data_tree_initialize(
     libpff_write_data_tree_t **data_tree,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error );

int libpff_write_data_tree_free(
     libpff_write_data_tree_t **data_tree,
     libcerror_error_t **error );

int libpff_write_data_tree_write_array_data(
     uint8_t *data,
     size_t data_size,
     uint8_t level,
     const uint64_t *identifiers,
     uint16_t number_of_identifiers,
     uint32_t total_data_size,
     size_t *array_data_size,
     libcerror_error_t **error );

int libpff_write_data_tree_write_array(
     libpff_write_data_tree_t *data_tree,
     uint8_t level,
     const uint64_t *identifiers,
     uint16_t number_of_identifiers,
     uint32_t total_data_size,
     uint64_t *identifier,
     libcerror_error_t **error );

int libpff_write_data_tree_check_append(
     libpff_write_data_tree_t *data_tree,
     uint8_t mode,
     size64_t data_size,
     libcerror_error_t **error );

int libpff_write_data_tree_flush_leaf_identifiers(
     libpff_write_data_tree_t *data_tree,
     libcerror_error_t **error );

int libpff_write_data_tree_reserve_memory(
     libpff_write_data_tree_t *data_tree,
     uint64_t number_of_leaves,
     libcerror_error_t **error );

int libpff_write_data_tree_reserve_leaf(
     libpff_write_data_tree_t *data_tree,
     libcerror_error_t **error );

ssize_t libpff_write_data_tree_write_buffer(
         libpff_write_data_tree_t *data_tree,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error );

int libpff_write_data_tree_append_block(
     libpff_write_data_tree_t *data_tree,
     const uint8_t *data,
     uint16_t data_size,
     libcerror_error_t **error );

int libpff_write_data_tree_append_block_identifier(
     libpff_write_data_tree_t *data_tree,
     uint64_t identifier,
     uint16_t data_size,
     libcerror_error_t **error );

int libpff_write_data_tree_finalize(
     libpff_write_data_tree_t *data_tree,
     uint64_t *data_identifier,
     uint64_t *data_size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_DATA_TREE_H ) */

