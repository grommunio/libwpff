/*
 * The write sub node tree functions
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

#if !defined( _LIBPFF_WRITE_SUB_NODE_TREE_H )
#define _LIBPFF_WRITE_SUB_NODE_TREE_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_ndb.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_write_sub_node_entry libpff_write_sub_node_entry_t;

struct libpff_write_sub_node_entry
{
	/* The (sub node) identifier
	 */
	uint32_t identifier;

	/* The data identifier
	 * In a branch node entry this is the identifier of the leaf node (SLBLOCK)
	 */
	uint64_t data_identifier;

	/* The sub nodes identifier
	 * Which is 0 if the sub node has no sub nodes
	 */
	uint64_t sub_nodes_identifier;

	/* The size of the data of the sub node and of the data of its sub nodes
	 * Which is not stored, the size of a message or of an embedded object
	 * is the sum of these sizes
	 */
	uint64_t data_size;
};

typedef struct libpff_write_sub_node_tree libpff_write_sub_node_tree_t;

struct libpff_write_sub_node_tree
{
	/* The entries
	 */
	libpff_write_sub_node_entry_t *entries;

	/* The number of entries
	 */
	int number_of_entries;

	/* The number of entries that can be stored in the allocated memory
	 */
	int capacity;

	/* Value to indicate the entries are sorted by identifier
	 */
	uint8_t is_sorted;
};

int libpff_write_sub_node_tree_initialize(
     libpff_write_sub_node_tree_t **sub_node_tree,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_free(
     libpff_write_sub_node_tree_t **sub_node_tree,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_get_number_of_entries(
     libpff_write_sub_node_tree_t *sub_node_tree,
     int *number_of_entries,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_get_data_size(
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint64_t *data_size,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_append(
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint32_t identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     uint64_t data_size,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_sort(
     libpff_write_sub_node_tree_t *sub_node_tree,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_write_leaf_node_data(
     uint8_t *data,
     size_t data_size,
     const libpff_write_sub_node_entry_t *entries,
     int number_of_entries,
     size_t *node_data_size,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_write_branch_node_data(
     uint8_t *data,
     size_t data_size,
     const libpff_write_sub_node_entry_t *entries,
     int number_of_entries,
     size_t *node_data_size,
     libcerror_error_t **error );

int libpff_write_sub_node_tree_write(
     libpff_write_sub_node_tree_t *sub_node_tree,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_SUB_NODE_TREE_H ) */

