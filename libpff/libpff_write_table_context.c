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

#include <common.h>
#include <byte_stream.h>
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_mapi.h"
#include "libpff_write_block_index.h"
#include "libpff_write_bth.h"
#include "libpff_write_columns.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_heap.h"
#include "libpff_write_ndb.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_table_context.h"
#include "libpff_write_transaction.h"
#include "libpff_write_value.h"

/* The initial number of rows and the initial size of the values data
 * memory is allocated for in the staged state
 */
#define LIBPFF_WRITE_TABLE_CONTEXT_INITIAL_STAGED_ROWS			4
#define LIBPFF_WRITE_TABLE_CONTEXT_INITIAL_STAGED_VALUES_DATA_SIZE	256

/* The number of heap pages that are kept free for the arrays of the row index
 * that are stored in the heap when a row is appended and when the table
 * is written: at most one array per level each
 */
#define LIBPFF_WRITE_TABLE_CONTEXT_RESERVED_HEAP_PAGES			( ( 2 * LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ) + 2 )

/* Writes the data of the table information (TCINFO) including
 * the column definitions (TCOLDESC), also see [MS-PST] 2.3.4.1 and 2.3.4.2
 * The data size must be at least 22 + ( 8 x number of columns )
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_write_table_information_data(
     const libpff_write_column_set_t *column_set,
     uint8_t *data,
     size_t data_size,
     uint32_t row_index_identifier,
     uint32_t row_matrix_identifier,
     size_t *table_information_data_size,
     libcerror_error_t **error )
{
	const libpff_write_column_t *column = NULL;
	static char *function               = "libpff_write_table_context_write_table_information_data";
	size_t data_offset                  = 0;
	size_t safe_data_size               = 0;
	int column_index                    = 0;

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( ( column_set->columns == NULL )
	 || ( column_set->number_of_columns < 0 )
	 || ( column_set->number_of_columns > LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid column set - number of columns value out of bounds.",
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
	if( table_information_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table information data size.",
		 function );

		return( -1 );
	}
	safe_data_size = LIBPFF_WRITE_TABLE_INFORMATION_HEADER_SIZE
	               + ( LIBPFF_WRITE_COLUMN_DEFINITION_SIZE * (size_t) column_set->number_of_columns );

	if( data_size < safe_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid data size value too small.",
		 function );

		return( -1 );
	}
	data[ 0 ] = LIBPFF_WRITE_TABLE_CONTEXT_CLIENT_SIGNATURE;
	data[ 1 ] = (uint8_t) column_set->number_of_columns;

	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 2 ] ),
	 column_set->end_offsets[ 0 ] );

	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 4 ] ),
	 column_set->end_offsets[ 1 ] );

	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 6 ] ),
	 column_set->end_offsets[ 2 ] );

	byte_stream_copy_from_uint16_little_endian(
	 &( data[ 8 ] ),
	 column_set->end_offsets[ 3 ] );

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 10 ] ),
	 row_index_identifier );

	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 14 ] ),
	 row_matrix_identifier );

	/* The (deprecated) index (hidIndex) is not used
	 */
	byte_stream_copy_from_uint32_little_endian(
	 &( data[ 18 ] ),
	 0 );

	data_offset = LIBPFF_WRITE_TABLE_INFORMATION_HEADER_SIZE;

	for( column_index = 0;
	     column_index < column_set->number_of_columns;
	     column_index++ )
	{
		column = &( column_set->columns[ column_index ] );

		byte_stream_copy_from_uint32_little_endian(
		 &( data[ data_offset ] ),
		 column->tag );

		byte_stream_copy_from_uint16_little_endian(
		 &( data[ data_offset + 4 ] ),
		 column->offset );

		data[ data_offset + 6 ] = column->size;
		data[ data_offset + 7 ] = column->bit_index;

		data_offset += LIBPFF_WRITE_COLUMN_DEFINITION_SIZE;
	}
	*table_information_data_size = safe_data_size;

	return( 1 );
}

/* Creates a table context
 * Make sure the value table_context is referencing, is set to NULL
 * The NDB and the transaction are not owned by the table context,
 * the transaction can be NULL for blocks that are permanent
 * The column set is copied
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_initialize(
     libpff_write_table_context_t **table_context,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     const libpff_write_column_set_t *column_set,
     uint8_t mode,
     libcerror_error_t **error )
{
	libpff_write_table_context_t *safe_table_context = NULL;
	static char *function                            = "libpff_write_table_context_initialize";
	uint8_t cell_size                                = 0;
	int column_index                                 = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( *table_context != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid table context value already set.",
		 function );

		return( -1 );
	}
	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( ( mode != LIBPFF_WRITE_TABLE_MODE_BATCH )
	 && ( mode != LIBPFF_WRITE_TABLE_MODE_STREAMING ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported mode: %" PRIu8 ".",
		 function,
		 mode );

		return( -1 );
	}
	safe_table_context = memory_allocate_structure(
	                      libpff_write_table_context_t );

	if( safe_table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create table context.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     safe_table_context,
	     0,
	     sizeof( libpff_write_table_context_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear table context.",
		 function );

		memory_free(
		 safe_table_context );

		return( -1 );
	}
	/* Cloning the column set validates the layout of the columns
	 */
	if( libpff_write_column_set_clone(
	     &( safe_table_context->column_set ),
	     column_set,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create column set.",
		 function );

		goto on_error;
	}
	safe_table_context->row_size = safe_table_context->column_set->end_offsets[ LIBPFF_WRITE_COLUMN_SET_END_OFFSET_BITMAP ];

	safe_table_context->row_data = (uint8_t *) memory_allocate(
	                                            sizeof( uint8_t ) * safe_table_context->row_size );

	if( safe_table_context->row_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create row data.",
		 function );

		goto on_error;
	}
	safe_table_context->column_cell_indexes = (int *) memory_allocate(
	                                                   sizeof( int ) * (size_t) safe_table_context->column_set->number_of_columns );

	if( safe_table_context->column_cell_indexes == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create column cell indexes.",
		 function );

		goto on_error;
	}
	safe_table_context->column_storage_types = (uint8_t *) memory_allocate(
	                                                        sizeof( uint8_t ) * (size_t) safe_table_context->column_set->number_of_columns );

	if( safe_table_context->column_storage_types == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create column storage types.",
		 function );

		goto on_error;
	}
	for( column_index = 0;
	     column_index < safe_table_context->column_set->number_of_columns;
	     column_index++ )
	{
		if( libpff_write_value_type_get_table_cell(
		     (uint16_t) ( safe_table_context->column_set->columns[ column_index ].tag & 0x0000ffffUL ),
		     &cell_size,
		     &( safe_table_context->column_storage_types[ column_index ] ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve table cell of column: %d.",
			 function,
			 column_index );

			goto on_error;
		}
		if( safe_table_context->column_storage_types[ column_index ] != LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
		{
			safe_table_context->number_of_heap_columns += 1;
		}
	}
	if( libpff_write_sub_node_tree_initialize(
	     &( safe_table_context->sub_node_tree ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create sub node tree.",
		 function );

		goto on_error;
	}
	safe_table_context->ndb                          = ndb;
	safe_table_context->transaction                  = transaction;
	safe_table_context->mode                         = mode;
	safe_table_context->state                        = LIBPFF_WRITE_TABLE_STATE_STAGED;
	safe_table_context->rows_are_sorted              = 1;
	safe_table_context->rows_per_block               = (uint16_t) ( LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE / safe_table_context->row_size );
	safe_table_context->maximum_number_of_heap_pages = LIBPFF_WRITE_TABLE_HEAP_PAGES_SOFT_MAXIMUM;
	safe_table_context->maximum_number_of_sub_nodes  = LIBPFF_WRITE_TABLE_SUB_NODES_SOFT_MAXIMUM;
	safe_table_context->maximum_row_matrix_size      = LIBPFF_WRITE_TABLE_ROW_MATRIX_SOFT_MAXIMUM;
	safe_table_context->maximum_staged_data_size     = (size_t) MEMORY_MAXIMUM_ALLOCATION_SIZE;

	if( libpff_write_table_context_get_staged_size(
	     safe_table_context,
	     0,
	     0,
	     0,
	     &( safe_table_context->staged_size ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve staged size.",
		 function );

		goto on_error;
	}
	*table_context = safe_table_context;

	return( 1 );

on_error:
	if( safe_table_context != NULL )
	{
		libpff_write_table_context_free(
		 &safe_table_context,
		 NULL );
	}
	return( -1 );
}

/* Frees a table context
 * The blocks that were written are not affected
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_free(
     libpff_write_table_context_t **table_context,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_table_context_free";
	int result            = 1;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( *table_context != NULL )
	{
		if( ( *table_context )->row_index != NULL )
		{
			if( libpff_write_bth_free(
			     &( ( *table_context )->row_index ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free row index.",
				 function );

				result = -1;
			}
		}
		if( ( *table_context )->heap != NULL )
		{
			if( libpff_write_heap_free(
			     &( ( *table_context )->heap ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free heap.",
				 function );

				result = -1;
			}
		}
		if( ( *table_context )->row_matrix != NULL )
		{
			if( libpff_write_data_tree_free(
			     &( ( *table_context )->row_matrix ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free row matrix data tree.",
				 function );

				result = -1;
			}
		}
		if( ( *table_context )->sub_node_tree != NULL )
		{
			if( libpff_write_sub_node_tree_free(
			     &( ( *table_context )->sub_node_tree ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free sub node tree.",
				 function );

				result = -1;
			}
		}
		if( ( *table_context )->column_set != NULL )
		{
			if( libpff_write_column_set_free(
			     &( ( *table_context )->column_set ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free column set.",
				 function );

				result = -1;
			}
		}
		if( ( *table_context )->row_block != NULL )
		{
			memory_free(
			 ( *table_context )->row_block );
		}
		if( ( *table_context )->staged_values_data != NULL )
		{
			memory_free(
			 ( *table_context )->staged_values_data );
		}
		if( ( *table_context )->staged_rows != NULL )
		{
			memory_free(
			 ( *table_context )->staged_rows );
		}
		if( ( *table_context )->column_storage_types != NULL )
		{
			memory_free(
			 ( *table_context )->column_storage_types );
		}
		if( ( *table_context )->column_cell_indexes != NULL )
		{
			memory_free(
			 ( *table_context )->column_cell_indexes );
		}
		if( ( *table_context )->row_data != NULL )
		{
			memory_free(
			 ( *table_context )->row_data );
		}
		memory_free(
		 *table_context );

		*table_context = NULL;
	}
	return( result );
}

/* Sets the data size from the heap that was written and the sub nodes
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_set_data_size(
     libpff_write_table_context_t *table_context,
     libpff_write_heap_t *heap,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_table_context_set_data_size";
	uint64_t heap_data_size      = 0;
	uint64_t sub_nodes_data_size = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( libpff_write_heap_get_data_size(
	     heap,
	     &heap_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of heap.",
		 function );

		return( -1 );
	}
	if( libpff_write_sub_node_tree_get_data_size(
	     table_context->sub_node_tree,
	     &sub_nodes_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of sub nodes.",
		 function );

		return( -1 );
	}
	if( sub_nodes_data_size > ( (uint64_t) UINT64_MAX - heap_data_size ) )
	{
		table_context->data_size = (uint64_t) UINT64_MAX;
	}
	else
	{
		table_context->data_size = heap_data_size + sub_nodes_data_size;
	}
	return( 1 );
}

/* Retrieves the data size of a table context that was written
 * Which is the size of the data of its node: the heap, and of the data
 * of its sub nodes: the row matrix and the values that are not stored in the heap
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_get_data_size(
     libpff_write_table_context_t *table_context,
     uint64_t *data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_table_context_get_data_size";

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state != LIBPFF_WRITE_TABLE_STATE_WRITTEN )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data size.",
		 function );

		return( -1 );
	}
	*data_size = table_context->data_size;

	return( 1 );
}

/* Retrieves the number of rows
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_get_number_of_rows(
     libpff_write_table_context_t *table_context,
     uint64_t *number_of_rows,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_table_context_get_number_of_rows";

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( number_of_rows == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of rows.",
		 function );

		return( -1 );
	}
	*number_of_rows = table_context->number_of_rows;

	return( 1 );
}

/* Retrieves the size the heap page of the single page layout would need
 * for a number of rows and a number of values stored in the heap
 * The page consists of the heap header, the header of the row index,
 * the table information, the array of the row index, the row matrix,
 * the values, the padding and the page map, also see [MS-PST] 2.3.1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_get_staged_size(
     libpff_write_table_context_t *table_context,
     uint64_t number_of_rows,
     uint64_t number_of_values,
     uint64_t values_data_size,
     size64_t *staged_size,
     libcerror_error_t **error )
{
	static char *function          = "libpff_write_table_context_get_staged_size";
	uint64_t number_of_allocations = 0;
	uint64_t safe_staged_size      = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context - missing column set.",
		 function );

		return( -1 );
	}
	if( staged_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid staged size.",
		 function );

		return( -1 );
	}
	if( ( number_of_rows > (uint64_t) LIBPFF_WRITE_TABLE_MAXIMUM_ROWS )
	 || ( number_of_values > (uint64_t) UINT32_MAX )
	 || ( values_data_size > ( (uint64_t) UINT32_MAX * LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of rows or values value exceeds maximum.",
		 function );

		return( -1 );
	}
	safe_staged_size = LIBPFF_WRITE_HEAP_FIRST_PAGE_HEADER_SIZE
	                 + LIBPFF_WRITE_BTH_HEADER_SIZE
	                 + LIBPFF_WRITE_TABLE_INFORMATION_HEADER_SIZE
	                 + ( LIBPFF_WRITE_COLUMN_DEFINITION_SIZE * (uint64_t) table_context->column_set->number_of_columns );

	number_of_allocations = 2;

	if( number_of_rows > 0 )
	{
		safe_staged_size += number_of_rows * ( LIBPFF_WRITE_TABLE_ROW_INDEX_KEY_SIZE + LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE );
		safe_staged_size += number_of_rows * table_context->row_size;

		number_of_allocations += 2;
	}
	safe_staged_size      += values_data_size;
	number_of_allocations += number_of_values;

	/* The page map is 16-bit aligned and consists of the number of allocations,
	 * the number of freed allocations and number of allocations + 1 offsets
	 */
	safe_staged_size += safe_staged_size & 1;
	safe_staged_size += 4 + ( 2 * ( number_of_allocations + 1 ) );

	*staged_size = (size64_t) safe_staged_size;

	return( 1 );
}

/* Determines if a number of rows and a number of values stored in the heap
 * can be written using the single page layout
 * This is the case if the row matrix fits a heap allocation, the row index
 * a single array and the heap a single page
 * Returns 1 if the single page layout applies, 0 if not or -1 on error
 */
int libpff_write_table_context_has_single_page_layout(
     libpff_write_table_context_t *table_context,
     uint64_t number_of_rows,
     uint64_t number_of_values,
     uint64_t values_data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_table_context_has_single_page_layout";
	size64_t staged_size  = 0;

	if( libpff_write_table_context_get_staged_size(
	     table_context,
	     number_of_rows,
	     number_of_values,
	     values_data_size,
	     &staged_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve staged size.",
		 function );

		return( -1 );
	}
	if( ( number_of_rows > LIBPFF_WRITE_TABLE_SMALL_MAXIMUM_ROWS )
	 || ( ( number_of_rows * table_context->row_size ) > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
	 || ( ( number_of_values + 4 ) > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATIONS )
	 || ( staged_size > LIBPFF_WRITE_TABLE_SMALL_MAXIMUM_SIZE ) )
	{
		return( 0 );
	}
	return( 1 );
}

/* Makes sure another row with a number of values stored in the heap
 * can be added to the staged rows
 * The staged rows and the data of the staged values each are limited to
 * the maximum staged data size, which also limits the heap identifiers of
 * the staged values that are needed when the table is written: a row is
 * larger than the cells of its values
 * The table context is not changed if the limit would be exceeded or
 * if the memory cannot be allocated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_reserve_staged_rows(
     libpff_write_table_context_t *table_context,
     size_t number_of_values,
     size_t values_data_size,
     libcerror_error_t **error )
{
	uint8_t *reallocation    = NULL;
	static char *function    = "libpff_write_table_context_reserve_staged_rows";
	size_t capacity          = 0;
	size_t maximum_capacity  = 0;
	size_t number_of_rows    = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state != LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( table_context->row_size == 0 )
	 || ( table_context->number_of_rows >= (uint64_t) LIBPFF_WRITE_TABLE_MAXIMUM_ROWS )
	 || ( table_context->number_of_rows >= (uint64_t) ( table_context->maximum_staged_data_size / table_context->row_size ) )
	 || ( table_context->number_of_rows > (uint64_t) table_context->staged_rows_capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - number of rows value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( number_of_values > (size_t) LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS )
	 || ( values_data_size > ( (size_t) LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS * LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of values or values data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( table_context->staged_values_data_size > table_context->staged_values_data_capacity )
	 || ( table_context->staged_values_data_size > table_context->maximum_staged_data_size )
	 || ( values_data_size > ( table_context->maximum_staged_data_size - table_context->staged_values_data_size ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - staged values data size value out of bounds.",
		 function );

		return( -1 );
	}
	number_of_rows = (size_t) table_context->number_of_rows;

	if( number_of_rows == table_context->staged_rows_capacity )
	{
		if( table_context->staged_rows_capacity == 0 )
		{
			capacity = LIBPFF_WRITE_TABLE_CONTEXT_INITIAL_STAGED_ROWS;
		}
		else
		{
			capacity = table_context->staged_rows_capacity * 2;
		}
		maximum_capacity = table_context->maximum_staged_data_size / table_context->row_size;

		/* The staged rows of a table in streaming mode fit a heap allocation
		 */
		if( ( table_context->mode == LIBPFF_WRITE_TABLE_MODE_STREAMING )
		 && ( maximum_capacity > ( (size_t) LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE / table_context->row_size ) ) )
		{
			maximum_capacity = (size_t) LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE / table_context->row_size;
		}
		if( ( capacity > maximum_capacity )
		 || ( capacity <= number_of_rows ) )
		{
			capacity = maximum_capacity;
		}
		if( capacity <= number_of_rows )
		{
			capacity = number_of_rows + 1;
		}
		reallocation = (uint8_t *) memory_reallocate(
		                            table_context->staged_rows,
		                            sizeof( uint8_t ) * capacity * table_context->row_size );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize staged rows.",
			 function );

			return( -1 );
		}
		table_context->staged_rows          = reallocation;
		table_context->staged_rows_capacity = capacity;
	}
	if( values_data_size > ( table_context->staged_values_data_capacity - table_context->staged_values_data_size ) )
	{
		if( table_context->staged_values_data_capacity == 0 )
		{
			capacity = LIBPFF_WRITE_TABLE_CONTEXT_INITIAL_STAGED_VALUES_DATA_SIZE;
		}
		else if( table_context->staged_values_data_capacity > ( table_context->maximum_staged_data_size / 2 ) )
		{
			capacity = table_context->maximum_staged_data_size;
		}
		else
		{
			capacity = table_context->staged_values_data_capacity * 2;
		}
		if( capacity > table_context->maximum_staged_data_size )
		{
			capacity = table_context->maximum_staged_data_size;
		}
		/* The staged values of a table in streaming mode fit a heap page
		 */
		if( ( table_context->mode == LIBPFF_WRITE_TABLE_MODE_STREAMING )
		 && ( capacity > LIBPFF_WRITE_TABLE_SMALL_MAXIMUM_SIZE ) )
		{
			capacity = LIBPFF_WRITE_TABLE_SMALL_MAXIMUM_SIZE;
		}
		if( capacity < ( table_context->staged_values_data_size + values_data_size ) )
		{
			capacity = table_context->staged_values_data_size + values_data_size;
		}
		reallocation = (uint8_t *) memory_reallocate(
		                            table_context->staged_values_data,
		                            sizeof( uint8_t ) * capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize staged values data.",
			 function );

			return( -1 );
		}
		table_context->staged_values_data          = reallocation;
		table_context->staged_values_data_capacity = capacity;
	}
	return( 1 );
}

/* Copies a staged row
 * The values of the cells that refer to staged values are replaced by
 * the heap identifiers of these values
 * The value index is the index of the first value of the row in
 * the value identifiers, it is updated to that of the next row
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_copy_staged_row(
     libpff_write_table_context_t *table_context,
     size_t row_index,
     uint8_t *row_data,
     const uint32_t *value_identifiers,
     size_t *value_index,
     libcerror_error_t **error )
{
	const libpff_write_column_t *column = NULL;
	static char *function               = "libpff_write_table_context_copy_staged_row";
	size_t safe_value_index             = 0;
	uint32_t cell_value                 = 0;
	int column_index                    = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( ( table_context->staged_rows == NULL )
	 || ( (uint64_t) row_index >= table_context->number_of_rows ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid row index value out of bounds.",
		 function );

		return( -1 );
	}
	if( row_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid row data.",
		 function );

		return( -1 );
	}
	if( value_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value index.",
		 function );

		return( -1 );
	}
	safe_value_index = *value_index;

	if( memory_copy(
	     row_data,
	     &( table_context->staged_rows[ row_index * table_context->row_size ] ),
	     table_context->row_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy row: %" PRIzd ".",
		 function,
		 row_index );

		return( -1 );
	}
	for( column_index = 0;
	     column_index < table_context->column_set->number_of_columns;
	     column_index++ )
	{
		if( table_context->column_storage_types[ column_index ] == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
		{
			continue;
		}
		column = &( table_context->column_set->columns[ column_index ] );

		byte_stream_copy_to_uint32_little_endian(
		 &( row_data[ column->offset ] ),
		 cell_value );

		/* A cell that refers to a staged value contains the size of the value
		 * in the upper 27 bits, the lower 5 bits are not set in contrast to those
		 * of the identifier of a sub node
		 */
		if( ( cell_value == 0 )
		 || ( ( cell_value & 0x0000001fUL ) != 0 ) )
		{
			continue;
		}
		if( ( value_identifiers == NULL )
		 || ( safe_value_index >= table_context->number_of_staged_values ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid value index value out of bounds.",
			 function );

			return( -1 );
		}
		byte_stream_copy_from_uint32_little_endian(
		 &( row_data[ column->offset ] ),
		 value_identifiers[ safe_value_index ] );

		safe_value_index++;
	}
	*value_index = safe_value_index;

	return( 1 );
}

/* Appends a row in the streamed state
 * The values of the cells must have been stored
 * A full block of the row matrix is written before the row is added to it,
 * the block that contains the last row is written when the table is written
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_append_streamed_row(
     libpff_write_table_context_t *table_context,
     uint32_t row_identifier,
     const uint8_t *row_data,
     libcerror_error_t **error )
{
	uint8_t record_key[ LIBPFF_WRITE_TABLE_ROW_INDEX_KEY_SIZE ];
	uint8_t record_value[ LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE ];

	static char *function = "libpff_write_table_context_append_streamed_row";

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state != LIBPFF_WRITE_TABLE_STATE_STREAMED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( table_context->row_block == NULL )
	 || ( table_context->rows_per_block == 0 )
	 || ( table_context->rows_in_block > table_context->rows_per_block ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - rows in block value out of bounds.",
		 function );

		return( -1 );
	}
	if( table_context->number_of_streamed_rows >= (uint64_t) LIBPFF_WRITE_TABLE_MAXIMUM_ROWS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid table context - number of rows value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( row_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid row data.",
		 function );

		return( -1 );
	}
	if( table_context->rows_in_block == table_context->rows_per_block )
	{
		/* A block of the row matrix that is followed by another one
		 * has the maximum size, also see [MS-PST] 2.3.4.4
		 */
		if( libpff_write_data_tree_append_block(
		     table_context->row_matrix,
		     table_context->row_block,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to append block to row matrix.",
			 function );

			return( -1 );
		}
		if( memory_set(
		     table_context->row_block,
		     0,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear row block.",
			 function );

			return( -1 );
		}
		table_context->rows_in_block = 0;
	}
	byte_stream_copy_from_uint32_little_endian(
	 record_key,
	 row_identifier );

	byte_stream_copy_from_uint32_little_endian(
	 record_value,
	 (uint32_t) table_context->number_of_streamed_rows );

	if( libpff_write_bth_append_record(
	     table_context->row_index,
	     record_key,
	     record_value,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append record of row: 0x%08" PRIx32 " to row index.",
		 function,
		 row_identifier );

		return( -1 );
	}
	if( memory_copy(
	     &( table_context->row_block[ (size_t) table_context->rows_in_block * table_context->row_size ] ),
	     row_data,
	     table_context->row_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy row data.",
		 function );

		return( -1 );
	}
	table_context->rows_in_block           += 1;
	table_context->number_of_streamed_rows += 1;

	return( 1 );
}

/* Converts a table context in the staged state into the streamed state
 * The heap is created in streaming mode, its first page only contains the
 * header of the row index and the table information, the staged rows
 * and their values are added in the order they were appended
 * The table context is not changed if the heap cannot be created, an error
 * after that changes the state of the table context into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_convert_to_streamed(
     libpff_write_table_context_t *table_context,
     libcerror_error_t **error )
{
	uint8_t table_information_data[ LIBPFF_WRITE_TABLE_INFORMATION_MAXIMUM_SIZE ];

	const libpff_write_column_t *column   = NULL;
	libpff_write_bth_t *row_index         = NULL;
	libpff_write_data_tree_t *row_matrix  = NULL;
	libpff_write_heap_t *heap             = NULL;
	uint8_t *row_block                    = NULL;
	uint8_t *row_data                     = NULL;
	static char *function                 = "libpff_write_table_context_convert_to_streamed";
	size_t number_of_rows                 = 0;
	size_t row_number                     = 0;
	size_t table_information_data_size    = 0;
	size_t values_data_offset             = 0;
	uint32_t cell_value                   = 0;
	uint32_t header_identifier            = 0;
	uint32_t row_identifier               = 0;
	uint32_t table_information_identifier = 0;
	uint32_t value_identifier             = 0;
	int column_index                      = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state != LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( table_context->number_of_rows > (uint64_t) table_context->staged_rows_capacity )
	 || ( table_context->staged_values_data_size > table_context->staged_values_data_capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - number of rows value out of bounds.",
		 function );

		return( -1 );
	}
	number_of_rows = (size_t) table_context->number_of_rows;

	if( libpff_write_heap_initialize(
	     &heap,
	     table_context->ndb,
	     table_context->transaction,
	     LIBPFF_WRITE_TABLE_CONTEXT_CLIENT_SIGNATURE,
	     LIBPFF_WRITE_HEAP_MODE_STREAMING,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_initialize(
	     &row_index,
	     heap,
	     LIBPFF_WRITE_TABLE_ROW_INDEX_KEY_SIZE,
	     LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create row index.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_get_header_identifier(
	     row_index,
	     &header_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve header identifier of row index.",
		 function );

		goto on_error;
	}
	/* In the streamed state the row matrix always is a sub node
	 */
	if( libpff_write_table_context_write_table_information_data(
	     table_context->column_set,
	     table_information_data,
	     LIBPFF_WRITE_TABLE_INFORMATION_MAXIMUM_SIZE,
	     header_identifier,
	     LIBPFF_WRITE_TABLE_ROW_MATRIX_IDENTIFIER,
	     &table_information_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write table information data.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_allocate(
	     heap,
	     table_information_data,
	     table_information_data_size,
	     &table_information_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to allocate heap value of table information.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_set_user_root(
	     heap,
	     table_information_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set user root.",
		 function );

		goto on_error;
	}
	/* The first page of the heap is kept in memory until the table is written,
	 * no other allocations are added to it
	 */
	if( libpff_write_heap_seal_first_page(
	     heap,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to seal first page of heap.",
		 function );

		goto on_error;
	}
	row_block = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

	if( row_block == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create row block.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     row_block,
	     0,
	     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear row block.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_initialize(
	     &row_matrix,
	     table_context->ndb,
	     table_context->transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create row matrix data tree.",
		 function );

		goto on_error;
	}
	table_context->heap                         = heap;
	table_context->row_index                    = row_index;
	table_context->row_matrix                   = row_matrix;
	table_context->row_block                    = row_block;
	table_context->rows_in_block                = 0;
	table_context->number_of_streamed_rows      = 0;
	table_context->table_information_identifier = table_information_identifier;
	table_context->state                        = LIBPFF_WRITE_TABLE_STATE_STREAMED;

	heap       = NULL;
	row_index  = NULL;
	row_matrix = NULL;
	row_block  = NULL;

	/* Add the staged rows, an error from here on leaves a partial table
	 */
	for( row_number = 0;
	     row_number < number_of_rows;
	     row_number++ )
	{
		row_data = &( table_context->staged_rows[ row_number * table_context->row_size ] );

		for( column_index = 0;
		     column_index < table_context->column_set->number_of_columns;
		     column_index++ )
		{
			if( table_context->column_storage_types[ column_index ] == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
			{
				continue;
			}
			column = &( table_context->column_set->columns[ column_index ] );

			byte_stream_copy_to_uint32_little_endian(
			 &( row_data[ column->offset ] ),
			 cell_value );

			if( ( cell_value == 0 )
			 || ( ( cell_value & 0x0000001fUL ) != 0 ) )
			{
				continue;
			}
			cell_value >>= 5;

			if( (size_t) cell_value > ( table_context->staged_values_data_size - values_data_offset ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid staged value size value out of bounds.",
				 function );

				goto on_error;
			}
			if( libpff_write_heap_allocate(
			     table_context->heap,
			     &( table_context->staged_values_data[ values_data_offset ] ),
			     (size_t) cell_value,
			     &value_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate heap value of column: 0x%08" PRIx32 " of row: %" PRIzd ".",
				 function,
				 column->tag,
				 row_number );

				goto on_error;
			}
			byte_stream_copy_from_uint32_little_endian(
			 &( row_data[ column->offset ] ),
			 value_identifier );

			values_data_offset += (size_t) cell_value;
		}
		byte_stream_copy_to_uint32_little_endian(
		 row_data,
		 row_identifier );

		if( libpff_write_table_context_append_streamed_row(
		     table_context,
		     row_identifier,
		     row_data,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append row: %" PRIzd ".",
			 function,
			 row_number );

			goto on_error;
		}
	}
	if( table_context->staged_rows != NULL )
	{
		memory_free(
		 table_context->staged_rows );

		table_context->staged_rows = NULL;
	}
	if( table_context->staged_values_data != NULL )
	{
		memory_free(
		 table_context->staged_values_data );

		table_context->staged_values_data = NULL;
	}
	table_context->staged_rows_capacity        = 0;
	table_context->number_of_staged_values     = 0;
	table_context->staged_values_data_size     = 0;
	table_context->staged_values_data_capacity = 0;
	table_context->staged_size                 = 0;

	return( 1 );

on_error:
	if( table_context->state == LIBPFF_WRITE_TABLE_STATE_STREAMED )
	{
		table_context->state = LIBPFF_WRITE_TABLE_STATE_FAILED;
	}
	if( row_matrix != NULL )
	{
		libpff_write_data_tree_free(
		 &row_matrix,
		 NULL );
	}
	if( row_block != NULL )
	{
		memory_free(
		 row_block );
	}
	if( row_index != NULL )
	{
		libpff_write_bth_free(
		 &row_index,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	return( -1 );
}

/* Writes the value of a cell that is larger than a heap allocation
 * as the data of a sub node, also see [MS-PST] 2.3.4.4.2
 * The data identifier of the entry in the sub node tree is set
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_write_sub_node_value(
     libpff_write_table_context_t *table_context,
     const uint8_t *value_data,
     size_t value_data_size,
     int sub_node_entry_index,
     libcerror_error_t **error )
{
	libpff_write_data_tree_t *data_tree = NULL;
	static char *function               = "libpff_write_table_context_write_sub_node_value";
	uint64_t data_identifier            = 0;
	uint64_t data_size                  = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->sub_node_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context - missing sub node tree.",
		 function );

		return( -1 );
	}
	if( value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data.",
		 function );

		return( -1 );
	}
	if( ( value_data_size == 0 )
	 || ( value_data_size > (size_t) SSIZE_MAX ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid value data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( sub_node_entry_index < 0 )
	 || ( sub_node_entry_index >= table_context->sub_node_tree->number_of_entries ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid sub node entry index value out of bounds.",
		 function );

		return( -1 );
	}
	if( libpff_write_data_tree_initialize(
	     &data_tree,
	     table_context->ndb,
	     table_context->transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create data tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_write_buffer(
	     data_tree,
	     value_data,
	     value_data_size,
	     error ) != (ssize_t) value_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write value data to data tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_finalize(
	     data_tree,
	     &data_identifier,
	     &data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finalize data tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_data_tree_free(
	     &data_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free data tree.",
		 function );

		goto on_error;
	}
	table_context->sub_node_tree->entries[ sub_node_entry_index ].data_identifier = data_identifier;
	table_context->sub_node_tree->entries[ sub_node_entry_index ].data_size       = data_size;

	return( 1 );

on_error:
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	return( -1 );
}

/* Appends a row, also see [MS-PST] 2.3.4.4.1
 * The cells contain the value data in the on-disk encoding, a cell of
 * a variable-size value type without data is an existing zero-length value,
 * the cell of a column for which no cell is provided does not exist
 * The row identifier and the row version are not provided as cells
 * In streaming mode the row identifiers must ascend
 * A value of up to 3580 bytes that is not stored in the row is stored in
 * the heap, a larger value is written as the data of a sub node at once
 * The table context is not changed if a cell is not valid or if a maximum
 * would be exceeded, an error after part of the row was written changes
 * the state of the table context into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_append_row(
     libpff_write_table_context_t *table_context,
     uint32_t row_identifier,
     uint32_t row_version,
     const libpff_write_cell_t *cells,
     int number_of_cells,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_table_context_append_row";

	if( libpff_write_table_context_append_row_with_data_identifiers(
	     table_context,
	     row_identifier,
	     row_version,
	     cells,
	     NULL,
	     number_of_cells,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append row.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Appends a row of which cells can refer to data that was written before
 * Does the same as libpff_write_table_context_append_row for a cell without
 * data identifier, the data identifiers can be NULL
 * A cell with a data identifier other than 0 is the value of a sub node
 * that refers to the data with this identifier, which is the data of
 * a sub node of the item the row describes, instead of to a copy of it:
 * Outlook shares the data of such a value and the Inbox Repair Tool reports
 * a row with a copy of a value of 2048 bytes or more ("row doesn't match
 * sub-object")
 * The block with the data identifier is marked as shared, its reference
 * count is 3, also see [MS-PST] 2.2.2.7.7.1
 * The value data of such a cell is not used, its size is that of the data
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_append_row_with_data_identifiers(
     libpff_write_table_context_t *table_context,
     uint32_t row_identifier,
     uint32_t row_version,
     const libpff_write_cell_t *cells,
     const uint64_t *cell_data_identifiers,
     int number_of_cells,
     libcerror_error_t **error )
{
	const libpff_write_cell_t *cell       = NULL;
	const libpff_write_column_t *column   = NULL;
	libpff_write_column_set_t *column_set = NULL;
	uint8_t *row_data                     = NULL;
	static char *function                 = "libpff_write_table_context_append_row_with_data_identifiers";
	size64_t staged_size                  = 0;
	size_t heap_values_data_size          = 0;
	size_t number_of_heap_values          = 0;
	uint64_t row_matrix_size              = 0;
	uint32_t number_of_heap_pages         = 0;
	uint32_t sub_node_identifier          = 0;
	uint32_t value_identifier             = 0;
	uint8_t is_shared                     = 0;
	uint8_t storage_type                  = 0;
	uint8_t sub_node_tree_is_sorted       = 0;
	int cell_index                        = 0;
	int column_index                      = 0;
	int number_of_sub_node_values         = 0;
	int result                            = 0;
	int sub_node_entry_index              = 0;
	int sub_node_tree_number_of_entries   = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( ( table_context->state != LIBPFF_WRITE_TABLE_STATE_STAGED )
	 && ( table_context->state != LIBPFF_WRITE_TABLE_STATE_STREAMED ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( table_context->column_set == NULL )
	 || ( table_context->sub_node_tree == NULL )
	 || ( table_context->row_data == NULL )
	 || ( table_context->row_size < 8 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid table context - missing column set, sub node tree or row data.",
		 function );

		return( -1 );
	}
	column_set = table_context->column_set;
	row_data   = table_context->row_data;

	if( ( number_of_cells < 0 )
	 || ( number_of_cells > column_set->number_of_columns ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of cells value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( number_of_cells > 0 )
	 && ( cells == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid cells.",
		 function );

		return( -1 );
	}
	if( table_context->number_of_rows >= (uint64_t) LIBPFF_WRITE_TABLE_MAXIMUM_ROWS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid table context - number of rows value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( table_context->mode == LIBPFF_WRITE_TABLE_MODE_STREAMING )
	 && ( table_context->number_of_rows > 0 )
	 && ( row_identifier <= table_context->last_row_identifier ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid row identifier: 0x%08" PRIx32 " value not greater than that of the last row: 0x%08" PRIx32 ".",
		 function,
		 row_identifier,
		 table_context->last_row_identifier );

		return( -1 );
	}
	/* Create the row without the values that are not stored in the row
	 */
	if( memory_set(
	     row_data,
	     0,
	     table_context->row_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear row data.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint32_little_endian(
	 row_data,
	 row_identifier );

	byte_stream_copy_from_uint32_little_endian(
	 &( row_data[ 4 ] ),
	 row_version );

	/* The cell existence bits of the row identifier and the row version
	 * are the bits 0 and 1
	 */
	row_data[ column_set->end_offsets[ LIBPFF_WRITE_COLUMN_SET_END_OFFSET_VALUES_1BYTE ] ] = 0xc0;

	for( column_index = 0;
	     column_index < column_set->number_of_columns;
	     column_index++ )
	{
		table_context->column_cell_indexes[ column_index ] = -1;
	}
	for( cell_index = 0;
	     cell_index < number_of_cells;
	     cell_index++ )
	{
		cell = &( cells[ cell_index ] );

		result = libpff_write_column_set_get_column_index_by_tag(
		          column_set,
		          cell->tag,
		          &column_index,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve column of cell: %d.",
			 function,
			 cell_index );

			return( -1 );
		}
		else if( result == 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid cell: %d - no column with tag: 0x%08" PRIx32 ".",
			 function,
			 cell_index,
			 cell->tag );

			return( -1 );
		}
		if( ( cell->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER )
		 || ( cell->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid cell: %d - the row identifier and the row version cannot be set by a cell.",
			 function,
			 cell_index );

			return( -1 );
		}
		if( table_context->column_cell_indexes[ column_index ] != -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
			 "%s: invalid cell: %d - column with tag: 0x%08" PRIx32 " was already set by cell: %d.",
			 function,
			 cell_index,
			 cell->tag,
			 table_context->column_cell_indexes[ column_index ] );

			return( -1 );
		}
		if( ( cell_data_identifiers != NULL )
		 && ( cell_data_identifiers[ cell_index ] != 0 ) )
		{
			/* The value was validated when its data was written
			 */
			if( ( table_context->column_storage_types[ column_index ] != LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE )
			 || ( cell->data_size == 0 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid cell: %d - data identifier not supported for column with tag: 0x%08" PRIx32 ".",
				 function,
				 cell_index,
				 cell->tag );

				return( -1 );
			}
			number_of_sub_node_values += 1;

			row_data[ column_set->end_offsets[ LIBPFF_WRITE_COLUMN_SET_END_OFFSET_VALUES_1BYTE ] + ( column_set->columns[ column_index ].bit_index / 8 ) ] |= (uint8_t) ( 0x80 >> ( column_set->columns[ column_index ].bit_index % 8 ) );

			table_context->column_cell_indexes[ column_index ] = cell_index;

			continue;
		}
		if( libpff_write_value_validate(
		     (uint16_t) ( cell->tag & 0x0000ffffUL ),
		     cell->data,
		     cell->data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid cell: %d - unsupported value data of column with tag: 0x%08" PRIx32 ".",
			 function,
			 cell_index,
			 cell->tag );

			return( -1 );
		}
		column       = &( column_set->columns[ column_index ] );
		storage_type = table_context->column_storage_types[ column_index ];

		if( storage_type == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
		{
			if( ( cell->data == NULL )
			 || ( cell->data_size != (size_t) column->size ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid cell: %d - value data size does not match the cell size of column with tag: 0x%08" PRIx32 ".",
				 function,
				 cell_index,
				 cell->tag );

				return( -1 );
			}
			if( ( cell->tag & 0x0000ffffUL ) == LIBPFF_VALUE_TYPE_BOOLEAN )
			{
				row_data[ column->offset ] = ( cell->data[ 0 ] != 0 ) ? 1 : 0;
			}
			else if( memory_copy(
			          &( row_data[ column->offset ] ),
			          cell->data,
			          cell->data_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy value data of cell: %d.",
				 function,
				 cell_index );

				return( -1 );
			}
		}
		else if( cell->data_size == 0 )
		{
			if( storage_type != LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid cell: %d - missing value data of column with tag: 0x%08" PRIx32 ".",
				 function,
				 cell_index,
				 cell->tag );

				return( -1 );
			}
		}
		else if( cell->data_size <= LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
		{
			number_of_heap_values += 1;
			heap_values_data_size += cell->data_size;
		}
		else
		{
			if( storage_type != LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
				 "%s: invalid cell: %d - value data size of column with tag: 0x%08" PRIx32 " exceeds maximum.",
				 function,
				 cell_index,
				 cell->tag );

				return( -1 );
			}
			number_of_sub_node_values += 1;
		}
		row_data[ column_set->end_offsets[ LIBPFF_WRITE_COLUMN_SET_END_OFFSET_VALUES_1BYTE ] + ( column->bit_index / 8 ) ] |= (uint8_t) ( 0x80 >> ( column->bit_index % 8 ) );

		table_context->column_cell_indexes[ column_index ] = cell_index;
	}
	/* Check the maximums, the row matrix is a sub node itself
	 */
	sub_node_tree_number_of_entries = table_context->sub_node_tree->number_of_entries;
	sub_node_tree_is_sorted         = table_context->sub_node_tree->is_sorted;

	if( ( sub_node_tree_number_of_entries < 0 )
	 || ( ( sub_node_tree_number_of_entries + number_of_sub_node_values ) >= LIBPFF_WRITE_MAXIMUM_SUB_NODES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid table context - number of sub nodes value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( libpff_write_table_context_get_row_matrix_size(
	     table_context,
	     &row_matrix_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve row matrix size.",
		 function );

		return( -1 );
	}
	if( row_matrix_size > ( (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE - ( 2 * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid table context - row matrix size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( table_context->state == LIBPFF_WRITE_TABLE_STATE_STAGED )
	 && ( table_context->mode == LIBPFF_WRITE_TABLE_MODE_STREAMING ) )
	{
		result = libpff_write_table_context_has_single_page_layout(
		          table_context,
		          table_context->number_of_rows + 1,
		          (uint64_t) table_context->number_of_staged_values + number_of_heap_values,
		          (uint64_t) table_context->staged_values_data_size + heap_values_data_size,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to determine if the single page layout applies.",
			 function );

			return( -1 );
		}
		else if( result == 0 )
		{
			if( libpff_write_table_context_convert_to_streamed(
			     table_context,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to convert table context to streamed.",
				 function );

				return( -1 );
			}
		}
	}
	if( table_context->state == LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		if( libpff_write_table_context_reserve_staged_rows(
		     table_context,
		     number_of_heap_values,
		     heap_values_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
			 "%s: unable to reserve staged rows.",
			 function );

			return( -1 );
		}
	}
	else
	{
		/* Every value can require another page of the heap
		 */
		if( libpff_write_heap_get_number_of_pages(
		     table_context->heap,
		     &number_of_heap_pages,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve number of pages of heap.",
			 function );

			return( -1 );
		}
		if( ( number_of_heap_pages > LIBPFF_WRITE_HEAP_MAXIMUM_PAGES )
		 || ( ( number_of_heap_values + LIBPFF_WRITE_TABLE_CONTEXT_RESERVED_HEAP_PAGES ) > (size_t) ( LIBPFF_WRITE_HEAP_MAXIMUM_PAGES - number_of_heap_pages ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid table context - number of heap pages value exceeds maximum.",
			 function );

			return( -1 );
		}
	}
	if( number_of_sub_node_values > 0 )
	{
		/* The sub nodes are appended before their data is written, so that
		 * no memory needs to be allocated after a block was written
		 */
		for( column_index = 0;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			cell_index = table_context->column_cell_indexes[ column_index ];

			if( cell_index < 0 )
			{
				continue;
			}
			is_shared = (uint8_t) ( ( cell_data_identifiers != NULL ) && ( cell_data_identifiers[ cell_index ] != 0 ) );

			if( ( is_shared == 0 )
			 && ( cells[ cell_index ].data_size <= LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) )
			{
				continue;
			}
			column = &( column_set->columns[ column_index ] );

			if( libpff_write_ndb_allocate_node_identifier(
			     table_context->ndb,
			     LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
			     &sub_node_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate sub node identifier of column with tag: 0x%08" PRIx32 ".",
				 function,
				 column->tag );

				goto on_sub_node_error;
			}
			if( libpff_write_sub_node_tree_append(
			     table_context->sub_node_tree,
			     sub_node_identifier,
			     0,
			     0,
			     0,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to append sub node of column with tag: 0x%08" PRIx32 ".",
				 function,
				 column->tag );

				goto on_sub_node_error;
			}
			byte_stream_copy_from_uint32_little_endian(
			 &( row_data[ column->offset ] ),
			 sub_node_identifier );
		}
		sub_node_entry_index = sub_node_tree_number_of_entries;

		for( column_index = 0;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			cell_index = table_context->column_cell_indexes[ column_index ];

			if( cell_index < 0 )
			{
				continue;
			}
			is_shared = (uint8_t) ( ( cell_data_identifiers != NULL ) && ( cell_data_identifiers[ cell_index ] != 0 ) );

			if( ( is_shared == 0 )
			 && ( cells[ cell_index ].data_size <= LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE ) )
			{
				continue;
			}
			if( is_shared != 0 )
			{
				/* The sub node refers to the data of the sub node of the item
				 */
				if( libpff_write_block_index_set_shared(
				     table_context->ndb->block_index,
				     cell_data_identifiers[ cell_index ],
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
					 "%s: unable to share data of column with tag: 0x%08" PRIx32 ".",
					 function,
					 column_set->columns[ column_index ].tag );

					goto on_error;
				}
				table_context->sub_node_tree->entries[ sub_node_entry_index ].data_identifier = cell_data_identifiers[ cell_index ];
				table_context->sub_node_tree->entries[ sub_node_entry_index ].data_size       = (uint64_t) cells[ cell_index ].data_size;
			}
			else if( libpff_write_table_context_write_sub_node_value(
			          table_context,
			          cells[ cell_index ].data,
			          cells[ cell_index ].data_size,
			          sub_node_entry_index,
			          error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write sub node value of column with tag: 0x%08" PRIx32 ".",
				 function,
				 column_set->columns[ column_index ].tag );

				goto on_error;
			}
			sub_node_entry_index++;
		}
	}
	if( table_context->state == LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		/* The memory needed was reserved
		 */
		for( column_index = 0;
		     ( column_index < column_set->number_of_columns ) && ( number_of_heap_values > 0 );
		     column_index++ )
		{
			cell_index = table_context->column_cell_indexes[ column_index ];

			if( ( cell_index < 0 )
			 || ( cells[ cell_index ].data_size == 0 )
			 || ( cells[ cell_index ].data_size > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
			 || ( table_context->column_storage_types[ column_index ] == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
			 || ( ( cell_data_identifiers != NULL ) && ( cell_data_identifiers[ cell_index ] != 0 ) ) )
			{
				continue;
			}
			column = &( column_set->columns[ column_index ] );

			if( memory_copy(
			     &( table_context->staged_values_data[ table_context->staged_values_data_size ] ),
			     cells[ cell_index ].data,
			     cells[ cell_index ].data_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy value data of column with tag: 0x%08" PRIx32 ".",
				 function,
				 column->tag );

				goto on_error;
			}
			table_context->staged_values_data_size += cells[ cell_index ].data_size;
			table_context->number_of_staged_values += 1;

			/* The cell contains the size of the staged value in the upper 27 bits
			 * until the value is stored in the heap
			 */
			byte_stream_copy_from_uint32_little_endian(
			 &( row_data[ column->offset ] ),
			 (uint32_t) cells[ cell_index ].data_size << 5 );

			number_of_heap_values--;
		}
		if( memory_copy(
		     &( table_context->staged_rows[ (size_t) table_context->number_of_rows * table_context->row_size ] ),
		     row_data,
		     table_context->row_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy row data.",
			 function );

			goto on_error;
		}
		if( libpff_write_table_context_get_staged_size(
		     table_context,
		     table_context->number_of_rows + 1,
		     (uint64_t) table_context->number_of_staged_values,
		     (uint64_t) table_context->staged_values_data_size,
		     &staged_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve staged size.",
			 function );

			goto on_error;
		}
		table_context->staged_size = staged_size;
	}
	else
	{
		for( column_index = 0;
		     ( column_index < column_set->number_of_columns ) && ( number_of_heap_values > 0 );
		     column_index++ )
		{
			cell_index = table_context->column_cell_indexes[ column_index ];

			if( ( cell_index < 0 )
			 || ( cells[ cell_index ].data_size == 0 )
			 || ( cells[ cell_index ].data_size > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
			 || ( table_context->column_storage_types[ column_index ] == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
			 || ( ( cell_data_identifiers != NULL ) && ( cell_data_identifiers[ cell_index ] != 0 ) ) )
			{
				continue;
			}
			column = &( column_set->columns[ column_index ] );

			if( libpff_write_heap_allocate(
			     table_context->heap,
			     cells[ cell_index ].data,
			     cells[ cell_index ].data_size,
			     &value_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate heap value of column with tag: 0x%08" PRIx32 ".",
				 function,
				 column->tag );

				goto on_error;
			}
			byte_stream_copy_from_uint32_little_endian(
			 &( row_data[ column->offset ] ),
			 value_identifier );

			number_of_heap_values--;
		}
		if( libpff_write_table_context_append_streamed_row(
		     table_context,
		     row_identifier,
		     row_data,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append streamed row.",
			 function );

			goto on_error;
		}
	}
	if( ( table_context->number_of_rows > 0 )
	 && ( row_identifier <= table_context->last_row_identifier ) )
	{
		table_context->rows_are_sorted = 0;
	}
	table_context->last_row_identifier = row_identifier;
	table_context->number_of_rows     += 1;

	return( 1 );

on_sub_node_error:
	/* Remove the sub nodes that were appended, nothing was written
	 */
	table_context->sub_node_tree->number_of_entries = sub_node_tree_number_of_entries;
	table_context->sub_node_tree->is_sorted         = sub_node_tree_is_sorted;

	return( -1 );

on_error:
	/* Part of the row was written
	 */
	table_context->state = LIBPFF_WRITE_TABLE_STATE_FAILED;

	return( -1 );
}

/* Retrieves the size of the row matrix
 * Which consists of blocks that contain complete rows, every block
 * but the last one has the maximum size, also see [MS-PST] 2.3.4.4
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_get_row_matrix_size(
     libpff_write_table_context_t *table_context,
     uint64_t *row_matrix_size,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_table_context_get_row_matrix_size";
	uint64_t number_of_blocks    = 0;
	uint64_t number_of_last_rows = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( ( table_context->rows_per_block == 0 )
	 || ( table_context->row_size == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - rows per block value out of bounds.",
		 function );

		return( -1 );
	}
	if( row_matrix_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid row matrix size.",
		 function );

		return( -1 );
	}
	if( table_context->number_of_rows == 0 )
	{
		*row_matrix_size = 0;
	}
	else
	{
		number_of_blocks    = ( table_context->number_of_rows - 1 ) / table_context->rows_per_block;
		number_of_last_rows = table_context->number_of_rows - ( number_of_blocks * table_context->rows_per_block );

		*row_matrix_size = ( number_of_blocks * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
		                 + ( number_of_last_rows * table_context->row_size );
	}
	return( 1 );
}

/* Determines if another row should be appended
 * This is not the case if the table context was written or failed, or if
 * the number of heap pages, the number of sub nodes or the size of
 * the row matrix has reached its soft maximum, which leaves room for
 * the largest possible row and what is added when the table is written,
 * or if the largest possible row would exceed the maximum staged data size
 * The largest possible row has a sub node for every value that is stored
 * in the heap or in a sub node, of which a table can have more than
 * the soft maximum of the number of sub nodes leaves room for, hence
 * that number is taken into account as well
 * Returns 1 if a row can be appended, 0 if not or -1 on error
 */
int libpff_write_table_context_can_append_row(
     libpff_write_table_context_t *table_context,
     libcerror_error_t **error )
{
	static char *function           = "libpff_write_table_context_can_append_row";
	size_t maximum_values_data_size = 0;
	uint64_t number_of_heap_pages   = 0;
	uint64_t row_matrix_size        = 0;
	uint32_t safe_number_of_pages   = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->sub_node_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context - missing sub node tree.",
		 function );

		return( -1 );
	}
	if( ( table_context->state != LIBPFF_WRITE_TABLE_STATE_STAGED )
	 && ( table_context->state != LIBPFF_WRITE_TABLE_STATE_STREAMED ) )
	{
		return( 0 );
	}
	if( table_context->number_of_rows >= (uint64_t) LIBPFF_WRITE_TABLE_MAXIMUM_ROWS )
	{
		return( 0 );
	}
	if( table_context->state == LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		/* The limits of libpff_write_table_context_reserve_staged_rows
		 * for a row of which every value has the size of the largest
		 * heap allocation
		 */
		if( ( table_context->row_size == 0 )
		 || ( table_context->number_of_heap_columns < 0 )
		 || ( table_context->number_of_heap_columns > LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid table context - row size or number of heap columns value out of bounds.",
			 function );

			return( -1 );
		}
		maximum_values_data_size = (size_t) table_context->number_of_heap_columns * LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE;

		if( table_context->number_of_rows >= (uint64_t) ( table_context->maximum_staged_data_size / table_context->row_size ) )
		{
			return( 0 );
		}
		if( ( maximum_values_data_size > table_context->maximum_staged_data_size )
		 || ( table_context->staged_values_data_size > ( table_context->maximum_staged_data_size - maximum_values_data_size ) ) )
		{
			return( 0 );
		}
	}
	if( table_context->heap != NULL )
	{
		if( libpff_write_heap_get_number_of_pages(
		     table_context->heap,
		     &safe_number_of_pages,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve number of pages of heap.",
			 function );

			return( -1 );
		}
		number_of_heap_pages = safe_number_of_pages;
	}
	else
	{
		/* An estimate of the number of pages the heap will have, which
		 * is larger than the actual number: a page that is followed by
		 * another one is filled for more than half
		 */
		number_of_heap_pages = 1 + ( ( (uint64_t) table_context->staged_values_data_size
		                             + ( table_context->number_of_rows * ( LIBPFF_WRITE_TABLE_ROW_INDEX_KEY_SIZE + LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE ) ) )
		                           / ( LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE / 2 ) );
	}
	if( number_of_heap_pages >= (uint64_t) table_context->maximum_number_of_heap_pages )
	{
		return( 0 );
	}
	if( ( table_context->sub_node_tree->number_of_entries < 0 )
	 || ( (uint32_t) table_context->sub_node_tree->number_of_entries >= table_context->maximum_number_of_sub_nodes ) )
	{
		return( 0 );
	}
	/* A row adds at most a sub node for every heap column, the row matrix
	 * is a sub node that is added when the table is written
	 */
	if( ( table_context->number_of_heap_columns < 0 )
	 || ( table_context->number_of_heap_columns > LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - number of heap columns value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( (uint32_t) table_context->sub_node_tree->number_of_entries >= LIBPFF_WRITE_MAXIMUM_SUB_NODES )
	 || ( ( (uint32_t) table_context->number_of_heap_columns + 1 ) >= ( LIBPFF_WRITE_MAXIMUM_SUB_NODES - (uint32_t) table_context->sub_node_tree->number_of_entries ) ) )
	{
		return( 0 );
	}
	if( libpff_write_table_context_get_row_matrix_size(
	     table_context,
	     &row_matrix_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve row matrix size.",
		 function );

		return( -1 );
	}
	if( row_matrix_size >= table_context->maximum_row_matrix_size )
	{
		return( 0 );
	}
	return( 1 );
}

/* Retrieves the memory usage
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_get_memory_usage(
     libpff_write_table_context_t *table_context,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function       = "libpff_write_table_context_get_memory_usage";
	size64_t safe_memory_usage  = 0;
	size64_t value_memory_usage = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid memory usage.",
		 function );

		return( -1 );
	}
	safe_memory_usage = (size64_t) sizeof( libpff_write_table_context_t );

	if( table_context->column_set != NULL )
	{
		if( libpff_write_column_set_get_memory_usage(
		     table_context->column_set,
		     &value_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of column set.",
			 function );

			return( -1 );
		}
		safe_memory_usage += value_memory_usage;

		/* The row data, the column cell indexes and the column storage types
		 */
		safe_memory_usage += (size64_t) table_context->row_size
		                   + ( (size64_t) ( sizeof( int ) + sizeof( uint8_t ) ) * table_context->column_set->number_of_columns );
	}
	if( table_context->staged_rows != NULL )
	{
		safe_memory_usage += (size64_t) table_context->staged_rows_capacity * table_context->row_size;
	}
	if( table_context->staged_values_data != NULL )
	{
		safe_memory_usage += (size64_t) table_context->staged_values_data_capacity;
	}
	if( table_context->heap != NULL )
	{
		if( libpff_write_heap_get_memory_usage(
		     table_context->heap,
		     &value_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of heap.",
			 function );

			return( -1 );
		}
		safe_memory_usage += value_memory_usage;
	}
	if( table_context->row_index != NULL )
	{
		if( libpff_write_bth_get_memory_usage(
		     table_context->row_index,
		     &value_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of row index.",
			 function );

			return( -1 );
		}
		safe_memory_usage += value_memory_usage;
	}
	if( table_context->sub_node_tree != NULL )
	{
		safe_memory_usage += (size64_t) sizeof( libpff_write_sub_node_tree_t );

		if( table_context->sub_node_tree->entries != NULL )
		{
			safe_memory_usage += (size64_t) sizeof( libpff_write_sub_node_entry_t ) * table_context->sub_node_tree->capacity;
		}
	}
	if( table_context->row_matrix != NULL )
	{
		/* The data tree and its buffers of the identifiers of the blocks,
		 * of the identifiers of the data arrays and of a data array
		 */
		safe_memory_usage += (size64_t) sizeof( libpff_write_data_tree_t );

		if( table_context->row_matrix->leaf_data != NULL )
		{
			safe_memory_usage += LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
		}
		if( table_context->row_matrix->leaf_identifiers != NULL )
		{
			safe_memory_usage += (size64_t) sizeof( uint64_t ) * LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES;
		}
		if( table_context->row_matrix->branch_identifiers != NULL )
		{
			safe_memory_usage += (size64_t) sizeof( uint64_t ) * LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES;
		}
		if( table_context->row_matrix->array_data != NULL )
		{
			safe_memory_usage += LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
		}
	}
	if( table_context->row_block != NULL )
	{
		safe_memory_usage += LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
	}
	*memory_usage = safe_memory_usage;

	return( 1 );
}

/* Sorts the indexes of the staged rows by the row identifier of the rows
 * Which uses an in-place heap sort
 * The row indexes must be able to contain number of rows values
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_sort_row_indexes(
     libpff_write_table_context_t *table_context,
     uint32_t *row_indexes,
     libcerror_error_t **error )
{
	static char *function         = "libpff_write_table_context_sort_row_indexes";
	size_t child_index            = 0;
	size_t end_index              = 0;
	size_t number_of_rows         = 0;
	size_t parent_index           = 0;
	size_t start_index            = 0;
	uint32_t child_row_identifier = 0;
	uint32_t other_row_identifier = 0;
	uint32_t row_identifier       = 0;
	uint32_t row_index            = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( ( table_context->state != LIBPFF_WRITE_TABLE_STATE_STAGED )
	 || ( table_context->number_of_rows > (uint64_t) table_context->staged_rows_capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( row_indexes == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid row indexes.",
		 function );

		return( -1 );
	}
	number_of_rows = (size_t) table_context->number_of_rows;

	for( start_index = 0;
	     start_index < number_of_rows;
	     start_index++ )
	{
		row_indexes[ start_index ] = (uint32_t) start_index;
	}
	if( number_of_rows < 2 )
	{
		return( 1 );
	}
	start_index = number_of_rows / 2;
	end_index   = number_of_rows;

	while( end_index > 1 )
	{
		if( start_index > 0 )
		{
			start_index--;
		}
		else
		{
			end_index--;

			row_index                = row_indexes[ end_index ];
			row_indexes[ end_index ] = row_indexes[ 0 ];
			row_indexes[ 0 ]         = row_index;
		}
		/* Sift down the value at the start index
		 */
		parent_index = start_index;
		row_index    = row_indexes[ parent_index ];

		byte_stream_copy_to_uint32_little_endian(
		 &( table_context->staged_rows[ (size_t) row_index * table_context->row_size ] ),
		 row_identifier );

		while( parent_index < ( end_index / 2 ) )
		{
			child_index = ( 2 * parent_index ) + 1;

			if( child_index >= end_index )
			{
				break;
			}
			byte_stream_copy_to_uint32_little_endian(
			 &( table_context->staged_rows[ (size_t) row_indexes[ child_index ] * table_context->row_size ] ),
			 child_row_identifier );

			if( ( child_index + 1 ) < end_index )
			{
				byte_stream_copy_to_uint32_little_endian(
				 &( table_context->staged_rows[ (size_t) row_indexes[ child_index + 1 ] * table_context->row_size ] ),
				 other_row_identifier );

				if( other_row_identifier > child_row_identifier )
				{
					child_index         += 1;
					child_row_identifier = other_row_identifier;
				}
			}
			if( child_row_identifier <= row_identifier )
			{
				break;
			}
			row_indexes[ parent_index ] = row_indexes[ child_index ];

			parent_index = child_index;
		}
		row_indexes[ parent_index ] = row_index;
	}
	return( 1 );
}

/* Writes a table context in the staged state
 * If the single page layout applies the heap consists of: the header of
 * the row index, the table information, the array of the row index,
 * the row matrix and the values in the order of the rows
 * Otherwise the heap consists of: the header of the row index, the table
 * information, the arrays of the row index and the values, the row matrix
 * is written as a sub node
 * Nothing is written if two rows have the same row identifier
 * An error after a block was written changes the state of the table context
 * into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_write_staged(
     libpff_write_table_context_t *table_context,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	uint8_t table_information_data[ LIBPFF_WRITE_TABLE_INFORMATION_MAXIMUM_SIZE ];
	uint8_t record_value[ LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE ];

	const libpff_write_column_t *column   = NULL;
	libpff_write_bth_t *row_index         = NULL;
	libpff_write_data_tree_t *row_matrix  = NULL;
	libpff_write_heap_t *heap             = NULL;
	uint8_t *allocation_data              = NULL;
	uint8_t *row_block                    = NULL;
	uint8_t *row_data                     = NULL;
	uint32_t *row_indexes                 = NULL;
	uint32_t *value_identifiers           = NULL;
	static char *function                 = "libpff_write_table_context_write_staged";
	size_t allocation_size                = 0;
	size_t number_of_rows                 = 0;
	size_t row_number                     = 0;
	size_t rows_in_block                  = 0;
	size_t table_information_data_size    = 0;
	size_t value_index                    = 0;
	size_t values_data_offset             = 0;
	uint64_t row_matrix_data_size         = 0;
	uint64_t safe_data_identifier         = 0;
	uint64_t safe_sub_nodes_identifier    = 0;
	uint64_t row_matrix_data_identifier   = 0;
	uint32_t cell_value                   = 0;
	uint32_t header_identifier            = 0;
	uint32_t other_row_identifier         = 0;
	uint32_t row_identifier               = 0;
	uint32_t row_matrix_identifier        = 0;
	uint32_t table_information_identifier = 0;
	uint8_t blocks_are_written            = 0;
	uint8_t sub_node_tree_is_sorted       = 0;
	int column_index                      = 0;
	int has_single_page_layout            = 0;
	int row_matrix_entry_index            = -1;
	int sub_node_tree_number_of_entries   = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state != LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( table_context->column_set == NULL )
	 || ( table_context->sub_node_tree == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid table context - missing column set or sub node tree.",
		 function );

		return( -1 );
	}
	if( ( table_context->number_of_rows > (uint64_t) table_context->staged_rows_capacity )
	 || ( table_context->staged_values_data_size > table_context->staged_values_data_capacity )
	 || ( table_context->number_of_staged_values > ( (size_t) MEMORY_MAXIMUM_ALLOCATION_SIZE / sizeof( uint32_t ) ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - number of rows value out of bounds.",
		 function );

		return( -1 );
	}
	if( data_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data identifier.",
		 function );

		return( -1 );
	}
	if( sub_nodes_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sub nodes identifier.",
		 function );

		return( -1 );
	}
	number_of_rows = (size_t) table_context->number_of_rows;

	sub_node_tree_number_of_entries = table_context->sub_node_tree->number_of_entries;
	sub_node_tree_is_sorted         = table_context->sub_node_tree->is_sorted;

	has_single_page_layout = libpff_write_table_context_has_single_page_layout(
	                          table_context,
	                          table_context->number_of_rows,
	                          (uint64_t) table_context->number_of_staged_values,
	                          (uint64_t) table_context->staged_values_data_size,
	                          error );

	if( has_single_page_layout == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if the single page layout applies.",
		 function );

		goto on_error;
	}
	if( ( table_context->rows_are_sorted == 0 )
	 && ( number_of_rows > 1 ) )
	{
		if( number_of_rows > ( (size_t) MEMORY_MAXIMUM_ALLOCATION_SIZE / sizeof( uint32_t ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid table context - number of rows value exceeds maximum.",
			 function );

			goto on_error;
		}
		row_indexes = (uint32_t *) memory_allocate(
		                            sizeof( uint32_t ) * number_of_rows );

		if( row_indexes == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create row indexes.",
			 function );

			goto on_error;
		}
		if( libpff_write_table_context_sort_row_indexes(
		     table_context,
		     row_indexes,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to sort row indexes.",
			 function );

			goto on_error;
		}
		/* A row identifier must be unique, also see [MS-PST] 2.3.4.3.1
		 */
		for( row_number = 1;
		     row_number < number_of_rows;
		     row_number++ )
		{
			byte_stream_copy_to_uint32_little_endian(
			 &( table_context->staged_rows[ (size_t) row_indexes[ row_number - 1 ] * table_context->row_size ] ),
			 other_row_identifier );

			byte_stream_copy_to_uint32_little_endian(
			 &( table_context->staged_rows[ (size_t) row_indexes[ row_number ] * table_context->row_size ] ),
			 row_identifier );

			if( row_identifier == other_row_identifier )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
				 "%s: invalid table context - row identifier: 0x%08" PRIx32 " is used by more than one row.",
				 function,
				 row_identifier );

				goto on_error;
			}
		}
	}
	if( table_context->number_of_staged_values > 0 )
	{
		value_identifiers = (uint32_t *) memory_allocate(
		                                  sizeof( uint32_t ) * table_context->number_of_staged_values );

		if( value_identifiers == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create value identifiers.",
			 function );

			goto on_error;
		}
	}
	if( has_single_page_layout == 0 )
	{
		row_block = (uint8_t *) memory_allocate(
		                         sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

		if( row_block == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create row block.",
			 function );

			goto on_error;
		}
		if( memory_set(
		     row_block,
		     0,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear row block.",
			 function );

			goto on_error;
		}
		row_matrix_identifier = LIBPFF_WRITE_TABLE_ROW_MATRIX_IDENTIFIER;
	}
	if( libpff_write_heap_initialize(
	     &heap,
	     table_context->ndb,
	     table_context->transaction,
	     LIBPFF_WRITE_TABLE_CONTEXT_CLIENT_SIGNATURE,
	     LIBPFF_WRITE_HEAP_MODE_MEMORY,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_initialize(
	     &row_index,
	     heap,
	     LIBPFF_WRITE_TABLE_ROW_INDEX_KEY_SIZE,
	     LIBPFF_WRITE_TABLE_ROW_INDEX_VALUE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create row index.",
		 function );

		goto on_error;
	}
	if( libpff_write_bth_get_header_identifier(
	     row_index,
	     &header_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve header identifier of row index.",
		 function );

		goto on_error;
	}
	if( libpff_write_table_context_write_table_information_data(
	     table_context->column_set,
	     table_information_data,
	     LIBPFF_WRITE_TABLE_INFORMATION_MAXIMUM_SIZE,
	     header_identifier,
	     row_matrix_identifier,
	     &table_information_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write table information data.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_allocate(
	     heap,
	     table_information_data,
	     table_information_data_size,
	     &table_information_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to allocate heap value of table information.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_set_user_root(
	     heap,
	     table_information_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set user root.",
		 function );

		goto on_error;
	}
	if( number_of_rows > 0 )
	{
		if( libpff_write_bth_reserve(
		     row_index,
		     (uint64_t) number_of_rows,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to reserve records of row index.",
			 function );

			goto on_error;
		}
		if( has_single_page_layout != 0 )
		{
			/* The row matrix is stored in the heap before the values
			 */
			if( libpff_write_heap_allocate(
			     heap,
			     NULL,
			     number_of_rows * table_context->row_size,
			     &row_matrix_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate heap value of row matrix.",
				 function );

				goto on_error;
			}
			if( libpff_write_heap_get_allocation(
			     heap,
			     table_information_identifier,
			     &allocation_data,
			     &allocation_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve heap value of table information.",
				 function );

				goto on_error;
			}
			if( allocation_size != table_information_data_size )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid heap value of table information - size value out of bounds.",
				 function );

				goto on_error;
			}
			byte_stream_copy_from_uint32_little_endian(
			 &( allocation_data[ 14 ] ),
			 row_matrix_identifier );
		}
	}
	/* Store the staged values in the heap in the order of the rows
	 */
	for( row_number = 0;
	     ( row_number < number_of_rows ) && ( value_index < table_context->number_of_staged_values );
	     row_number++ )
	{
		row_data = &( table_context->staged_rows[ row_number * table_context->row_size ] );

		for( column_index = 0;
		     column_index < table_context->column_set->number_of_columns;
		     column_index++ )
		{
			if( table_context->column_storage_types[ column_index ] == LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE )
			{
				continue;
			}
			column = &( table_context->column_set->columns[ column_index ] );

			byte_stream_copy_to_uint32_little_endian(
			 &( row_data[ column->offset ] ),
			 cell_value );

			if( ( cell_value == 0 )
			 || ( ( cell_value & 0x0000001fUL ) != 0 ) )
			{
				continue;
			}
			cell_value >>= 5;

			if( ( value_index >= table_context->number_of_staged_values )
			 || ( (size_t) cell_value > ( table_context->staged_values_data_size - values_data_offset ) ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid staged value size value out of bounds.",
				 function );

				goto on_error;
			}
			if( libpff_write_heap_allocate(
			     heap,
			     &( table_context->staged_values_data[ values_data_offset ] ),
			     (size_t) cell_value,
			     &( value_identifiers[ value_index ] ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
				 "%s: unable to allocate heap value of column: 0x%08" PRIx32 " of row: %" PRIzd ".",
				 function,
				 column->tag,
				 row_number );

				goto on_error;
			}
			values_data_offset += (size_t) cell_value;

			value_index++;
		}
	}
	if( value_index != table_context->number_of_staged_values )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid table context - number of staged values value out of bounds.",
		 function );

		goto on_error;
	}
	/* Set the records of the row index in the order of the row identifiers
	 */
	for( row_number = 0;
	     row_number < number_of_rows;
	     row_number++ )
	{
		if( row_indexes != NULL )
		{
			cell_value = row_indexes[ row_number ];
		}
		else
		{
			cell_value = (uint32_t) row_number;
		}
		byte_stream_copy_from_uint32_little_endian(
		 record_value,
		 cell_value );

		/* The key is the row identifier, which is stored
		 * in the first 4 bytes of the row
		 */
		if( libpff_write_bth_set_record(
		     row_index,
		     (uint64_t) row_number,
		     &( table_context->staged_rows[ (size_t) cell_value * table_context->row_size ] ),
		     record_value,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set record: %" PRIzd " of row index.",
			 function,
			 row_number );

			goto on_error;
		}
	}
	if( libpff_write_bth_finalize(
	     row_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to finalize row index.",
		 function );

		goto on_error;
	}
	value_index = 0;

	if( has_single_page_layout != 0 )
	{
		if( number_of_rows > 0 )
		{
			if( libpff_write_heap_get_allocation(
			     heap,
			     row_matrix_identifier,
			     &allocation_data,
			     &allocation_size,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
				 "%s: unable to retrieve heap value of row matrix.",
				 function );

				goto on_error;
			}
			if( allocation_size != ( number_of_rows * table_context->row_size ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid heap value of row matrix - size value out of bounds.",
				 function );

				goto on_error;
			}
			for( row_number = 0;
			     row_number < number_of_rows;
			     row_number++ )
			{
				if( libpff_write_table_context_copy_staged_row(
				     table_context,
				     row_number,
				     &( allocation_data[ row_number * table_context->row_size ] ),
				     value_identifiers,
				     &value_index,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
					 "%s: unable to copy row: %" PRIzd ".",
					 function,
					 row_number );

					goto on_error;
				}
			}
		}
	}
	else
	{
		/* The sub node is appended and the memory of the data tree is allocated
		 * before the blocks are written, so that no memory needs to be allocated
		 * after a block was written
		 */
		if( libpff_write_sub_node_tree_append(
		     table_context->sub_node_tree,
		     LIBPFF_WRITE_TABLE_ROW_MATRIX_IDENTIFIER,
		     0,
		     0,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append sub node of row matrix.",
			 function );

			goto on_error;
		}
		row_matrix_entry_index = table_context->sub_node_tree->number_of_entries - 1;

		if( libpff_write_data_tree_initialize(
		     &row_matrix,
		     table_context->ndb,
		     table_context->transaction,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create row matrix data tree.",
			 function );

			goto on_error;
		}
		if( libpff_write_data_tree_reserve_memory(
		     row_matrix,
		     ( ( (uint64_t) number_of_rows - 1 ) / table_context->rows_per_block ) + 1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to reserve memory of row matrix data tree.",
			 function );

			goto on_error;
		}
		for( row_number = 0;
		     row_number < number_of_rows;
		     row_number++ )
		{
			if( rows_in_block == (size_t) table_context->rows_per_block )
			{
				blocks_are_written = 1;

				/* A block of the row matrix that is followed by another one
				 * has the maximum size, also see [MS-PST] 2.3.4.4
				 */
				if( libpff_write_data_tree_append_block(
				     row_matrix,
				     row_block,
				     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_IO,
					 LIBCERROR_IO_ERROR_WRITE_FAILED,
					 "%s: unable to append block to row matrix.",
					 function );

					goto on_error;
				}
				rows_in_block = 0;
			}
			if( libpff_write_table_context_copy_staged_row(
			     table_context,
			     row_number,
			     &( row_block[ rows_in_block * table_context->row_size ] ),
			     value_identifiers,
			     &value_index,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
				 "%s: unable to copy row: %" PRIzd ".",
				 function,
				 row_number );

				goto on_error;
			}
			rows_in_block++;
		}
		blocks_are_written = 1;

		if( libpff_write_data_tree_append_block(
		     row_matrix,
		     row_block,
		     (uint16_t) ( rows_in_block * table_context->row_size ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to append last block to row matrix.",
			 function );

			goto on_error;
		}
		if( libpff_write_data_tree_finalize(
		     row_matrix,
		     &row_matrix_data_identifier,
		     &row_matrix_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to finalize row matrix data tree.",
			 function );

			goto on_error;
		}
		if( libpff_write_data_tree_free(
		     &row_matrix,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free row matrix data tree.",
			 function );

			goto on_error;
		}
		table_context->sub_node_tree->entries[ row_matrix_entry_index ].data_identifier = row_matrix_data_identifier;
		table_context->sub_node_tree->entries[ row_matrix_entry_index ].data_size       = row_matrix_data_size;
	}
	blocks_are_written = 1;

	if( libpff_write_heap_write(
	     heap,
	     &safe_data_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_table_context_set_data_size(
	     table_context,
	     heap,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set data size.",
		 function );

		goto on_error;
	}
	if( table_context->sub_node_tree->number_of_entries > 0 )
	{
		if( libpff_write_sub_node_tree_write(
		     table_context->sub_node_tree,
		     table_context->ndb,
		     table_context->transaction,
		     &safe_sub_nodes_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write sub node tree.",
			 function );

			goto on_error;
		}
	}
	if( libpff_write_bth_free(
	     &row_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free row index.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_free(
	     &heap,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free heap.",
		 function );

		goto on_error;
	}
	if( row_block != NULL )
	{
		memory_free(
		 row_block );
	}
	if( value_identifiers != NULL )
	{
		memory_free(
		 value_identifiers );
	}
	if( row_indexes != NULL )
	{
		memory_free(
		 row_indexes );
	}
	table_context->state = LIBPFF_WRITE_TABLE_STATE_WRITTEN;

	*data_identifier      = safe_data_identifier;
	*sub_nodes_identifier = safe_sub_nodes_identifier;

	return( 1 );

on_error:
	if( row_matrix != NULL )
	{
		libpff_write_data_tree_free(
		 &row_matrix,
		 NULL );
	}
	if( row_index != NULL )
	{
		libpff_write_bth_free(
		 &row_index,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	if( row_block != NULL )
	{
		memory_free(
		 row_block );
	}
	if( value_identifiers != NULL )
	{
		memory_free(
		 value_identifiers );
	}
	if( row_indexes != NULL )
	{
		memory_free(
		 row_indexes );
	}
	if( blocks_are_written != 0 )
	{
		table_context->state = LIBPFF_WRITE_TABLE_STATE_FAILED;
	}
	else if( row_matrix_entry_index >= 0 )
	{
		/* Remove the sub node of the row matrix, nothing was written
		 */
		table_context->sub_node_tree->number_of_entries = sub_node_tree_number_of_entries;
		table_context->sub_node_tree->is_sorted         = sub_node_tree_is_sorted;
	}
	return( -1 );
}

/* Writes a table context in the streamed state
 * The last block of the row matrix, the data array of the row matrix,
 * the pending arrays of the row index, the pages of the heap that were not
 * written and the sub node tree are written
 * An error after a block was written changes the state of the table context
 * into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_write_streamed(
     libpff_write_table_context_t *table_context,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	uint8_t *allocation_data            = NULL;
	static char *function               = "libpff_write_table_context_write_streamed";
	size_t allocation_size              = 0;
	uint64_t row_matrix_data_identifier = 0;
	uint64_t row_matrix_data_size       = 0;
	uint64_t safe_data_identifier       = 0;
	uint64_t safe_sub_nodes_identifier  = 0;
	int row_matrix_entry_index          = 0;

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state != LIBPFF_WRITE_TABLE_STATE_STREAMED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( table_context->heap == NULL )
	 || ( table_context->row_index == NULL )
	 || ( table_context->row_matrix == NULL )
	 || ( table_context->row_block == NULL )
	 || ( table_context->sub_node_tree == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid table context - missing heap, row index, row matrix or sub node tree.",
		 function );

		return( -1 );
	}
	if( data_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data identifier.",
		 function );

		return( -1 );
	}
	if( sub_nodes_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid sub nodes identifier.",
		 function );

		return( -1 );
	}
	if( table_context->number_of_streamed_rows == 0 )
	{
		/* A table without rows has no row matrix
		 */
		if( libpff_write_heap_get_allocation(
		     table_context->heap,
		     table_context->table_information_identifier,
		     &allocation_data,
		     &allocation_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve heap value of table information.",
			 function );

			return( -1 );
		}
		if( allocation_size < LIBPFF_WRITE_TABLE_INFORMATION_HEADER_SIZE )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid heap value of table information - size value out of bounds.",
			 function );

			return( -1 );
		}
		byte_stream_copy_from_uint32_little_endian(
		 &( allocation_data[ 14 ] ),
		 0 );
	}
	else
	{
		/* The sub node is appended before the blocks are written, so that
		 * no memory needs to be allocated after a block was written
		 */
		if( libpff_write_sub_node_tree_append(
		     table_context->sub_node_tree,
		     LIBPFF_WRITE_TABLE_ROW_MATRIX_IDENTIFIER,
		     0,
		     0,
		     0,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append sub node of row matrix.",
			 function );

			return( -1 );
		}
		row_matrix_entry_index = table_context->sub_node_tree->number_of_entries - 1;

		/* The last block of the row matrix has the size of its rows
		 */
		if( libpff_write_data_tree_append_block(
		     table_context->row_matrix,
		     table_context->row_block,
		     (uint16_t) ( (size_t) table_context->rows_in_block * table_context->row_size ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to append last block to row matrix.",
			 function );

			goto on_error;
		}
		table_context->rows_in_block = 0;

		if( libpff_write_data_tree_finalize(
		     table_context->row_matrix,
		     &row_matrix_data_identifier,
		     &row_matrix_data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to finalize row matrix data tree.",
			 function );

			goto on_error;
		}
		table_context->sub_node_tree->entries[ row_matrix_entry_index ].data_identifier = row_matrix_data_identifier;
		table_context->sub_node_tree->entries[ row_matrix_entry_index ].data_size       = row_matrix_data_size;
	}
	if( libpff_write_bth_finalize(
	     table_context->row_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to finalize row index.",
		 function );

		goto on_error;
	}
	if( libpff_write_heap_write(
	     table_context->heap,
	     &safe_data_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write heap.",
		 function );

		goto on_error;
	}
	if( libpff_write_table_context_set_data_size(
	     table_context,
	     table_context->heap,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set data size.",
		 function );

		goto on_error;
	}
	if( table_context->sub_node_tree->number_of_entries > 0 )
	{
		if( libpff_write_sub_node_tree_write(
		     table_context->sub_node_tree,
		     table_context->ndb,
		     table_context->transaction,
		     &safe_sub_nodes_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write sub node tree.",
			 function );

			goto on_error;
		}
	}
	table_context->state = LIBPFF_WRITE_TABLE_STATE_WRITTEN;

	*data_identifier      = safe_data_identifier;
	*sub_nodes_identifier = safe_sub_nodes_identifier;

	return( 1 );

on_error:
	table_context->state = LIBPFF_WRITE_TABLE_STATE_FAILED;

	return( -1 );
}

/* Writes the table context
 * The data identifier is that of the block if the heap consists of 1 page
 * otherwise that of the data array (XBLOCK or XXBLOCK) of the pages
 * The sub nodes identifier is 0 if the table context has no sub nodes
 * No rows can be appended after the table context was written
 * Returns 1 if successful or -1 on error
 */
int libpff_write_table_context_write(
     libpff_write_table_context_t *table_context,
     uint64_t *data_identifier,
     uint64_t *sub_nodes_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_table_context_write";

	if( table_context == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table context.",
		 function );

		return( -1 );
	}
	if( table_context->state == LIBPFF_WRITE_TABLE_STATE_STAGED )
	{
		if( libpff_write_table_context_write_staged(
		     table_context,
		     data_identifier,
		     sub_nodes_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write staged table context.",
			 function );

			return( -1 );
		}
	}
	else if( table_context->state == LIBPFF_WRITE_TABLE_STATE_STREAMED )
	{
		if( libpff_write_table_context_write_streamed(
		     table_context,
		     data_identifier,
		     sub_nodes_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write streamed table context.",
			 function );

			return( -1 );
		}
	}
	else
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid table context - unsupported state.",
		 function );

		return( -1 );
	}
	return( 1 );
}

