/*
 * Write table context functions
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

#if !defined( _LIBPFF_WRITE_TABLE_CONTEXT_H )
#define _LIBPFF_WRITE_TABLE_CONTEXT_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_bth.h"
#include "libpff_write_columns.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_heap.h"
#include "libpff_write_ndb.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

#define LIBPFF_WRITE_TABLE_CONTEXT_CLIENT_SIGNATURE		0x7c

/* The size of the table information (TCINFO) without the column
 * definitions and its maximum size, also see [MS-PST] 2.3.4.1
 */
#define LIBPFF_WRITE_TABLE_INFORMATION_HEADER_SIZE		22
#define LIBPFF_WRITE_TABLE_INFORMATION_MAXIMUM_SIZE \
	( LIBPFF_WRITE_TABLE_INFORMATION_HEADER_SIZE + ( LIBPFF_WRITE_COLUMN_DEFINITION_SIZE * LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )

/* The row index is a b-tree-on-heap that maps a row identifier (dwRowID)
 * to a row index (dwRowIndex), also see [MS-PST] 2.3.4.3
 */
#define LIBPFF_WRITE_TABLE_ROW_INDEX_KEY_SIZE			4
#define LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE			4

/* The maximum number of rows of a table with a single page layout
 * Which is the number of row index records that fit a single array
 */
#define LIBPFF_WRITE_TABLE_SMALL_MAXIMUM_ROWS			447

/* The maximum number of rows
 * A row index (dwRowIndex) is a 32-bit value
 */
#define LIBPFF_WRITE_TABLE_MAXIMUM_ROWS				0xffffffffUL

/* The table modes
 * BATCH:     the rows are kept in memory until the table is written,
 *            the rows can be appended in any order
 * STREAMING: the rows are kept in memory while the table fits
 *            a single heap page, after that the rows and the values
 *            of the cells are written when they are appended,
 *            the row identifiers must ascend
 */
enum LIBPFF_WRITE_TABLE_MODES
{
	LIBPFF_WRITE_TABLE_MODE_BATCH				= 1,
	LIBPFF_WRITE_TABLE_MODE_STREAMING			= 2
};

/* The table states
 * STAGED:   the rows are kept in memory
 * STREAMED: the rows are written when they are appended
 * WRITTEN:  the table was written
 * FAILED:   an error occurred after part of a row was written,
 *           the table cannot be written
 */
enum LIBPFF_WRITE_TABLE_STATES
{
	LIBPFF_WRITE_TABLE_STATE_STAGED				= 1,
	LIBPFF_WRITE_TABLE_STATE_STREAMED			= 2,
	LIBPFF_WRITE_TABLE_STATE_WRITTEN			= 3,
	LIBPFF_WRITE_TABLE_STATE_FAILED				= 4
};

typedef struct libpff_write_cell libpff_write_cell_t;

/* A cell of a row
 */
struct libpff_write_cell
{
	/* The tag of the column
	 */
	uint32_t tag;

	/* The value data in the on-disk encoding
	 * Which can be NULL if the value data has no size
	 */
	const uint8_t *data;

	/* The size of the value data
	 * A cell without value data is an existing zero-length value
	 */
	size_t data_size;
};

typedef struct libpff_write_table_context libpff_write_table_context_t;

struct libpff_write_table_context
{
	/* The NDB
	 * Which is not owned by the table context
	 */
	libpff_write_ndb_t *ndb;

	/* The transaction the blocks are added to
	 * Which is not owned by the table context, can be NULL
	 */
	libpff_write_transaction_t *transaction;

	/* The column set
	 * Which is a copy that is owned by the table context
	 */
	libpff_write_column_set_t *column_set;

	/* The mode
	 */
	uint8_t mode;

	/* The state
	 */
	uint8_t state;

	/* Value to indicate the rows were appended in the order of
	 * their row identifiers
	 */
	uint8_t rows_are_sorted;

	/* The size of a row
	 */
	uint16_t row_size;

	/* The number of rows
	 */
	uint64_t number_of_rows;

	/* The row identifier of the last row that was appended
	 */
	uint32_t last_row_identifier;

	/* The data of the row that is being appended
	 */
	uint8_t *row_data;

	/* The index of the cell per column of the row that is being appended
	 */
	int *column_cell_indexes;

	/* The storage type of the cells per column
	 */
	uint8_t *column_storage_types;

	/* The staged rows
	 * Which contains number of rows x row size bytes in the staged state
	 */
	uint8_t *staged_rows;

	/* The number of rows that can be stored in the staged rows
	 */
	size_t staged_rows_capacity;

	/* The number of staged values
	 * Which are the values of the cells of the staged rows that are
	 * stored in the heap when the table is written or converted
	 * While a row is staged such a cell contains the size of its value
	 * in the upper 27 bits
	 */
	size_t number_of_staged_values;

	/* The data of the staged values
	 * Which contains the values in the order of the rows and per row
	 * in the order of the column tags
	 */
	uint8_t *staged_values_data;

	/* The size of the data of the staged values
	 */
	size_t staged_values_data_size;

	/* The size of the memory allocated for the data of the staged values
	 */
	size_t staged_values_data_capacity;

	/* The size the heap page of the single page layout would need
	 * for the staged rows
	 */
	size64_t staged_size;

	/* The heap
	 * Which is only set in the streamed state
	 */
	libpff_write_heap_t *heap;

	/* The row index
	 * Which is only set in the streamed state
	 */
	libpff_write_bth_t *row_index;

	/* The sub node tree
	 * Which contains the values of the cells that are larger than
	 * a heap allocation and the row matrix if it is not stored in the heap
	 */
	libpff_write_sub_node_tree_t *sub_node_tree;

	/* The data tree of the row matrix
	 * Which is only set in the streamed state
	 */
	libpff_write_data_tree_t *row_matrix;

	/* The current block of the row matrix
	 * Which is only set in the streamed state
	 */
	uint8_t *row_block;

	/* The number of rows in the current block of the row matrix
	 */
	uint16_t rows_in_block;

	/* The number of rows that fit a block of the row matrix
	 */
	uint16_t rows_per_block;

	/* The number of rows that were appended in the streamed state
	 */
	uint64_t number_of_streamed_rows;

	/* The heap identifier of the table information (TCINFO)
	 * Which is only set in the streamed state
	 */
	uint32_t table_information_identifier;

	/* The number of heap pages, the number of sub nodes and the size
	 * of the row matrix from which on no more rows should be appended
	 */
	uint32_t maximum_number_of_heap_pages;
	uint32_t maximum_number_of_sub_nodes;
	uint64_t maximum_row_matrix_size;

	/* The number of columns of which the values are stored in the heap
	 * or in a sub node
	 */
	int number_of_heap_columns;

	/* The maximum size of the staged rows and of the data of
	 * the staged values
	 * Which limits the memory used by a table in batch mode, a table
	 * in streaming mode is converted long before
	 */
	size_t maximum_staged_data_size;

	/* The size of the data of the node and of the data of its sub nodes
	 * Which is set when the table context is written
	 */
	uint64_t data_size;
};

int libpff_write_table_context_write_table_information_data(
     const libpff_write_column_set_t *column_set,
     uint8_t *data,
     size_t data_size,
     uint32_t row_index_identifier,
     uint32_t row_matrix_identifier,
     size_t *table_information_data_size,
     libcerror_error_t **error );

int libpff_write_table_context_initialize(
     libpff_write_table_context_t **table_context,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     const libpff_write_column_set_t *column_set,
     uint8_t mode,
     libcerror_error_t **error );

int libpff_write_table_context_free(
     libpff_write_table_context_t **table_context,
     libcerror_error_t **error );

int libpff_write_table_context_set_data_size(
     libpff_write_table_context_t *table_context,
     libpff_write_heap_t *heap,
     libcerror_error_t **error );

int libpff_write_table_context_get_data_size(
     libpff_write_table_context_t *table_context,
     uint64_t *data_size,
     libcerror_error_t **error );

int libpff_write_table_context_get_number_of_rows(
     libpff_write_table_context_t *table_context,
     uint64_t *number_of_rows,
     libcerror_error_t **error );

int libpff_write_table_context_get_staged_size(
     libpff_write_table_context_t *table_context,
     uint64_t number_of_rows,
     uint64_t number_of_values,
     uint64_t values_data_size,
     size64_t *staged_size,
     libcerror_error_t **error );

int libpff_write_table_context_has_single_page_layout(
     libpff_write_table_context_t *table_context,
     uint64_t number_of_rows,
     uint64_t number_of_values,
     uint64_t values_data_size,
     libcerror_error_t **error );

int libpff_write_table_context_reserve_staged_rows(
     libpff_write_table_context_t *table_context,
     size_t number_of_values,
     size_t values_data_size,
     libcerror_error_t **error );

int libpff_write_table_context_copy_staged_row(
     libpff_write_table_context_t *table_context,
     size_t row_index,
     uint8_t *row_data,
     const uint32_t *value_identifiers,
     size_t *value_index,
     libcerror_error_t **error );

int libpff_write_table_context_append_streamed_row(
     libpff_write_table_context_t *table_context,
     uint32_t row_identifier,
     const uint8_t *row_data,
     libcerror_error_t **error );

int libpff_write_table_context_convert_to_streamed(
     libpff_write_table_context_t *table_context,
     libcerror_error_t **error );

int libpff_write_table_context_write_sub_node_value(
     libpff_write_table_context_t *table_context,
     const uint8_t *value_data,
     size_t value_data_size,
     int sub_node_entry_index,
     libcerror_error_t **error );

int libpff_write_table_context_append_row(
     libpff_write_table_context_t *table_context,
     uint32_t row_identifier,
     uint32_t row_version,
     const libpff_write_cell_t *cells,
     int number_of_cells,
     libcerror_error_t **error );

int libpff_write_table_context_append_row_with_data_identifiers(
     libpff_write_table_context_t *table_context,
     uint32_t row_identifier,
     uint32_t row_version,
     const libpff_write_cell_t *cells,
     const uint64_t *cell_data_identifiers,
     int number_of_cells,
     libcerror_error_t **error );

int libpff_write_table_context_get_row_matrix_size(
     libpff_write_table_context_t *table_context,
     uint64_t *row_matrix_size,
     libcerror_error_t **error );

int libpff_write_table_context_can_append_row(
     libpff_write_table_context_t *table_context,
     libcerror_error_t **error );

int libpff_write_table_context_get_memory_usage(
     libpff_write_table_context_t *table_context,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_table_context_sort_row_indexes(
     libpff_write_table_context_t *table_context,
     uint32_t *row_indexes,
     libcerror_error_t **error );

int libpff_write_table_context_write_staged(
     libpff_write_table_context_t *table_context,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

int libpff_write_table_context_write_streamed(
     libpff_write_table_context_t *table_context,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

int libpff_write_table_context_write(
     libpff_write_table_context_t *table_context,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_TABLE_CONTEXT_H ) */

