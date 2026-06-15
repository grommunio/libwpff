/*
 * Library write b-tree-on-heap (BTH) functions test program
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
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcdata.h"
#include "pff_test_libcerror.h"
#include "pff_test_libfcache.h"
#include "pff_test_libfdata.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_ltp.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_record_entry.h"
#include "../libpff/libpff_record_set.h"
#include "../libpff/libpff_reference_descriptor.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_table_header.h"
#include "../libpff/libpff_write_bth.h"
#include "../libpff/libpff_write_data_tree.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_heap.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_sub_node_tree.h"

/* The kinds of the nodes of the test file
 * PROPERTY_CONTEXT: a property context, the b-tree-on-heap (2, 6) of the properties is tested
 * TABLE_CONTEXT:    a table context of the columns 0x67f20003 and 0x67f30003,
 *                   the b-tree-on-heap (4, 4) of the row index is tested
 * TABLE_8C:         a heap with client signature 0x8c, its b-tree-on-heap (8, 4) is tested
 * TABLE_8C_OTHER:   a heap with client signature 0x8c and a b-tree-on-heap (8, 4) of 3 records,
 *                   another b-tree-on-heap in the heap is tested
 */
enum PFF_TEST_WRITE_BTH_NODE_KINDS
{
	PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT	= 1,
	PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT	= 2,
	PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C		= 3,
	PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER	= 4
};

/* The size of a row of the table context and the (sub) node identifier of its row matrix
 */
#define PFF_TEST_WRITE_BTH_ROW_SIZE			9
#define PFF_TEST_WRITE_BTH_ROW_MATRIX_IDENTIFIER	0x0000003f

/* The maximum number of nodes of the test file
 */
#define PFF_TEST_WRITE_BTH_MAXIMUM_NUMBER_OF_NODES	96

#define PFF_TEST_WRITE_BTH_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_BTH_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_bth_node pff_test_write_bth_node_t;

struct pff_test_write_bth_node
{
	/* The (node) identifier
	 */
	uint32_t identifier;

	/* The kind
	 */
	uint8_t kind;

	/* The mode of the heap
	 */
	uint8_t heap_mode;

	/* The mode of the b-tree-on-heap
	 */
	uint8_t bth_mode;

	/* The key size
	 */
	uint8_t key_size;

	/* The value size
	 */
	uint8_t value_size;

	/* The number of records
	 */
	uint64_t number_of_records;

	/* The heap identifier of the header of the b-tree-on-heap
	 */
	uint32_t header_identifier;

	/* The version of the rows of a table context
	 */
	uint32_t row_version;
};

typedef struct pff_test_write_bth_shape pff_test_write_bth_shape_t;

struct pff_test_write_bth_shape
{
	/* The number of levels, the leaf level included
	 */
	uint8_t number_of_levels;

	/* The number of arrays per level
	 */
	uint64_t number_of_arrays[ 8 ];

	/* The number of records per array of a level, the last array can contain less
	 */
	uint64_t records_per_array[ 8 ];

	/* The number of arrays that were read per level
	 */
	uint64_t number_of_arrays_read[ 8 ];

	/* The number of (leaf) records that were read
	 */
	uint64_t number_of_records_read;
};

/* The directory to keep the test file in or NULL if the test file should be removed
 */
const char *pff_test_write_bth_output_directory = NULL;

/* Retrieves a pseudo random value of a record
 * Returns the value
 */
uint32_t pff_test_write_bth_get_record_value(
          uint64_t record_index )
{
	return( (uint32_t) ( ( record_index * 2654435761UL ) >> 7 ) ^ 0x5bd1e995UL );
}

/* Retrieves the key and the value of a record of the b-tree-on-heap of a node
 */
void pff_test_write_bth_get_record(
      pff_test_write_bth_node_t *node,
      uint64_t record_index,
      uint8_t *key,
      uint8_t *value )
{
	uint32_t record_value = 0;
	uint8_t value_index   = 0;

	record_value = pff_test_write_bth_get_record_value(
	                record_index );

	if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT )
	{
		/* A property of type 32-bit integer
		 */
		byte_stream_copy_from_uint16_little_endian(
		 key,
		 (uint16_t) ( record_index + 1 ) );

		value[ 0 ] = 0x03;
		value[ 1 ] = 0x00;

		byte_stream_copy_from_uint32_little_endian(
		 &( value[ 2 ] ),
		 record_value );
	}
	else if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT )
	{
		/* The row identifier and the index of the row in the row matrix,
		 * which contains the rows in reverse order
		 */
		byte_stream_copy_from_uint32_little_endian(
		 key,
		 (uint32_t) ( 0x1000 + ( 3 * record_index ) ) );

		byte_stream_copy_from_uint32_little_endian(
		 value,
		 (uint32_t) ( node->number_of_records - 1 - record_index ) );
	}
	else if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C )
	{
		byte_stream_copy_from_uint64_little_endian(
		 key,
		 ( record_index * 0x10001UL ) + 5 );

		byte_stream_copy_from_uint32_little_endian(
		 value,
		 record_value );
	}
	else
	{
		if( node->key_size == 2 )
		{
			byte_stream_copy_from_uint16_little_endian(
			 key,
			 (uint16_t) ( record_index + 1 ) );
		}
		else if( node->key_size == 4 )
		{
			byte_stream_copy_from_uint32_little_endian(
			 key,
			 (uint32_t) ( ( record_index * 257 ) + 3 ) );
		}
		else
		{
			byte_stream_copy_from_uint64_little_endian(
			 key,
			 record_index * 0x100000001ULL );

			if( node->key_size == 16 )
			{
				/* The upper bytes change every 16 records
				 */
				byte_stream_copy_from_uint64_little_endian(
				 &( key[ 8 ] ),
				 ( record_index >> 4 ) * 0x0001000000010001ULL );
			}
		}
		for( value_index = 0;
		     value_index < node->value_size;
		     value_index++ )
		{
			value[ value_index ] = (uint8_t) ( ( record_value >> ( 8 * ( value_index % 4 ) ) ) + value_index );
		}
	}
}

/* Determines the shape of the b-tree-on-heap of a node:
 * the number of levels and the number of arrays and records per array of a level
 */
void pff_test_write_bth_get_shape(
      pff_test_write_bth_node_t *node,
      pff_test_write_bth_shape_t *shape )
{
	uint64_t index_records_cut     = 0;
	uint64_t leaf_records_cut      = 0;
	uint64_t maximum_index_records = 0;
	uint64_t maximum_leaf_records  = 0;
	uint64_t number_of_arrays      = 0;
	uint64_t number_of_records     = 0;
	uint8_t level                  = 0;

	memory_set(
	 shape,
	 0,
	 sizeof( pff_test_write_bth_shape_t ) );

	maximum_leaf_records  = 3580 / ( (uint64_t) node->key_size + node->value_size );
	leaf_records_cut      = ( maximum_leaf_records * 90 ) / 100;
	maximum_index_records = 3580 / ( (uint64_t) node->key_size + 4 );
	index_records_cut     = ( maximum_index_records * 90 ) / 100;

	number_of_records = node->number_of_records;

	if( number_of_records == 0 )
	{
		return;
	}
	while( level < 8 )
	{
		/* In reserve mode an array contains up to the maximum number of records,
		 * in append mode an array is cut when another record is added
		 */
		if( ( ( node->bth_mode == LIBPFF_WRITE_BTH_MODE_RESERVE )
		  &&  ( number_of_records <= ( ( level == 0 ) ? maximum_leaf_records : maximum_index_records ) ) )
		 || ( ( node->bth_mode == LIBPFF_WRITE_BTH_MODE_APPEND )
		  &&  ( number_of_records <= ( ( level == 0 ) ? leaf_records_cut : index_records_cut ) ) ) )
		{
			shape->number_of_arrays[ level ]  = 1;
			shape->records_per_array[ level ] = number_of_records;
		}
		else
		{
			shape->records_per_array[ level ] = ( level == 0 ) ? leaf_records_cut : index_records_cut;

			number_of_arrays = number_of_records / shape->records_per_array[ level ];

			if( ( number_of_records % shape->records_per_array[ level ] ) != 0 )
			{
				number_of_arrays++;
			}
			shape->number_of_arrays[ level ] = number_of_arrays;
		}
		number_of_records = shape->number_of_arrays[ level ];

		level++;

		if( number_of_records == 1 )
		{
			break;
		}
	}
	shape->number_of_levels = level;
}

/* Adds the records to the b-tree-on-heap of a node and finalizes it
 * In reserve mode the records are set in a different order than that of the keys
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_write_records(
     libpff_write_bth_t *bth,
     pff_test_write_bth_node_t *node )
{
	uint8_t key[ 16 ];
	uint8_t value[ 32 ];

	libcerror_error_t *error   = NULL;
	uint64_t number_of_records = 0;
	uint64_t record_index      = 0;
	int result                 = 0;

	if( node->bth_mode == LIBPFF_WRITE_BTH_MODE_RESERVE )
	{
		result = libpff_write_bth_reserve(
		          bth,
		          node->number_of_records,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		/* The records with an odd index in descending order,
		 * followed by the records with an even index in ascending order
		 */
		record_index = node->number_of_records;

		while( record_index > 0 )
		{
			record_index--;

			if( ( record_index % 2 ) == 0 )
			{
				continue;
			}
			pff_test_write_bth_get_record(
			 node,
			 record_index,
			 key,
			 value );

			result = libpff_write_bth_set_record(
			          bth,
			          record_index,
			          key,
			          value,
			          &error );

			PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
			 result,
			 error );
		}
		for( record_index = 0;
		     record_index < node->number_of_records;
		     record_index += 2 )
		{
			pff_test_write_bth_get_record(
			 node,
			 record_index,
			 key,
			 value );

			result = libpff_write_bth_set_record(
			          bth,
			          record_index,
			          key,
			          value,
			          &error );

			PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	else
	{
		for( record_index = 0;
		     record_index < node->number_of_records;
		     record_index++ )
		{
			pff_test_write_bth_get_record(
			 node,
			 record_index,
			 key,
			 value );

			result = libpff_write_bth_append_record(
			          bth,
			          key,
			          value,
			          &error );

			PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	result = libpff_write_bth_get_number_of_records(
	          bth,
	          &number_of_records,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_records",
	 number_of_records,
	 node->number_of_records );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Writes the row matrix of the table context of a node
 * A row consists of the row identifier, the row version and the cell existence block,
 * the rows are stored in the reverse order of the row identifiers
 * The row matrix is stored in the heap if it fits in an allocation otherwise
 * in a data tree of blocks of 8176 bytes, which becomes a sub node
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_write_row_matrix(
     libpff_write_ndb_t *ndb,
     libpff_write_heap_t *heap,
     pff_test_write_bth_node_t *node,
     uint32_t *row_matrix_identifier,
     uint64_t *sub_nodes_identifier )
{
	uint8_t block_data[ 8176 ];

	libcerror_error_t *error                     = NULL;
	libpff_write_data_tree_t *data_tree          = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree  = NULL;
	size_t block_data_size                       = 0;
	size_t rows_per_block                        = 0;
	uint64_t data_identifier                     = 0;
	uint64_t data_size                           = 0;
	uint64_t row_index                           = 0;
	int result                                   = 0;

	*row_matrix_identifier = 0;
	*sub_nodes_identifier  = 0;

	if( node->number_of_records == 0 )
	{
		return( 1 );
	}
	rows_per_block = 8176 / PFF_TEST_WRITE_BTH_ROW_SIZE;

	memory_set(
	 block_data,
	 0,
	 8176 );

	if( ( node->number_of_records * PFF_TEST_WRITE_BTH_ROW_SIZE ) > 3580 )
	{
		result = libpff_write_data_tree_initialize(
		          &data_tree,
		          ndb,
		          NULL,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	for( row_index = 0;
	     row_index < node->number_of_records;
	     row_index++ )
	{
		byte_stream_copy_from_uint32_little_endian(
		 &( block_data[ block_data_size ] ),
		 (uint32_t) ( 0x1000 + ( 3 * ( node->number_of_records - 1 - row_index ) ) ) );

		byte_stream_copy_from_uint32_little_endian(
		 &( block_data[ block_data_size + 4 ] ),
		 node->row_version );

		block_data[ block_data_size + 8 ] = 0xc0;

		block_data_size += PFF_TEST_WRITE_BTH_ROW_SIZE;

		if( ( data_tree != NULL )
		 && ( block_data_size == ( rows_per_block * PFF_TEST_WRITE_BTH_ROW_SIZE ) )
		 && ( ( row_index + 1 ) < node->number_of_records ) )
		{
			/* A block that is followed by another one has the maximum size
			 */
			result = libpff_write_data_tree_append_block(
			          data_tree,
			          block_data,
			          8176,
			          &error );

			PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
			 result,
			 error );

			block_data_size = 0;
		}
	}
	if( data_tree == NULL )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          block_data,
		          block_data_size,
		          row_matrix_identifier,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	else
	{
		result = libpff_write_data_tree_append_block(
		          data_tree,
		          block_data,
		          (uint16_t) block_data_size,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_data_tree_finalize(
		          data_tree,
		          &data_identifier,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_data_tree_free(
		          &data_tree,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_sub_node_tree_initialize(
		          &sub_node_tree,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_sub_node_tree_append(
		          sub_node_tree,
		          PFF_TEST_WRITE_BTH_ROW_MATRIX_IDENTIFIER,
		          data_identifier,
		          0,
		          0,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_sub_node_tree_write(
		          sub_node_tree,
		          ndb,
		          NULL,
		          sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_sub_node_tree_free(
		          &sub_node_tree,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		*row_matrix_identifier = PFF_TEST_WRITE_BTH_ROW_MATRIX_IDENTIFIER;
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	return( 0 );
}

/* Writes a node with a heap that contains the b-tree-on-heap of the node
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_write_node(
     libpff_write_ndb_t *ndb,
     pff_test_write_bth_node_t *node )
{
	uint8_t table_information[ 38 ] = {
		0x7c, 0x02, 0x08, 0x00, 0x08, 0x00, 0x08, 0x00, 0x09, 0x00,
		0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00,
		0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01 };

	uint8_t key[ 8 ];
	uint8_t value[ 4 ];

	libcerror_error_t *error      = NULL;
	libpff_write_bth_t *bth       = NULL;
	libpff_write_bth_t *other_bth = NULL;
	libpff_write_heap_t *heap     = NULL;
	uint8_t *allocation_data      = NULL;
	size_t allocation_size        = 0;
	uint64_t data_identifier      = 0;
	uint64_t sub_nodes_identifier = 0;
	uint32_t heap_identifier      = 0;
	uint32_t row_matrix_identifier = 0;
	uint8_t client_signature      = 0;
	uint8_t node_type             = 0;
	uint8_t record_index          = 0;
	int result                    = 0;

	switch( node->kind )
	{
		case PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT:
			client_signature = 0xbc;
			node_type        = 0x02;
			node->key_size   = 2;
			node->value_size = 6;
			break;

		case PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT:
			client_signature = 0x7c;
			node_type        = 0x12;
			node->key_size   = 4;
			node->value_size = 4;
			break;

		case PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C:
			client_signature = 0x8c;
			node_type        = 0x01;
			node->key_size   = 8;
			node->value_size = 4;
			break;

		default:
			client_signature = 0x8c;
			node_type        = 0x01;
			break;
	}
	result = libpff_write_heap_initialize(
	          &heap,
	          ndb,
	          NULL,
	          client_signature,
	          node->heap_mode,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* The header of the b-tree-on-heap is the first allocation
	 */
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          ( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER ) ? 8 : node->key_size,
	          ( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER ) ? 4 : node->value_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_get_header_identifier(
	          bth,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00000020 );

	node->header_identifier = heap_identifier;

	if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT )
	{
		/* The table information is the user root
		 */
		result = libpff_write_heap_allocate(
		          heap,
		          table_information,
		          38,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap_identifier",
		 heap_identifier,
		 0x00000040 );
	}
	else if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER )
	{
		/* The header of the other b-tree-on-heap is the second allocation
		 */
		result = libpff_write_bth_initialize(
		          &other_bth,
		          heap,
		          node->key_size,
		          node->value_size,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_bth_get_header_identifier(
		          other_bth,
		          &( node->header_identifier ),
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "node->header_identifier",
		 node->header_identifier,
		 0x00000040 );
	}
	result = libpff_write_heap_set_user_root(
	          heap,
	          heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT )
	{
		/* The first page of a table context in a heap in streaming mode
		 * only contains the header of the row index and the table information
		 */
		if( node->heap_mode == LIBPFF_WRITE_HEAP_MODE_STREAMING )
		{
			result = libpff_write_heap_seal_first_page(
			          heap,
			          &error );

			PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
			 result,
			 error );
		}
		result = libpff_write_ndb_get_unique_value(
		          ndb,
		          &( node->row_version ),
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_bth_write_row_matrix(
		          ndb,
		          heap,
		          node,
		          &row_matrix_identifier,
		          &sub_nodes_identifier );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* Set the reference to the row matrix in the table information
		 */
		result = libpff_write_heap_get_allocation(
		          heap,
		          0x00000040,
		          &allocation_data,
		          &allocation_size,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "allocation_size",
		 allocation_size,
		 (size_t) 38 );

		byte_stream_copy_from_uint32_little_endian(
		 &( allocation_data[ 14 ] ),
		 row_matrix_identifier );
	}
	else if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER )
	{
		for( record_index = 0;
		     record_index < 3;
		     record_index++ )
		{
			byte_stream_copy_from_uint64_little_endian(
			 key,
			 (uint64_t) record_index + 1 );

			byte_stream_copy_from_uint32_little_endian(
			 value,
			 (uint32_t) record_index + 0x21 );

			result = libpff_write_bth_append_record(
			          bth,
			          key,
			          value,
			          &error );

			PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
			 result,
			 error );
		}
		result = libpff_write_bth_finalize(
		          bth,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = pff_test_write_bth_write_records(
	          ( other_bth != NULL ) ? other_bth : bth,
	          node );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( other_bth != NULL )
	{
		result = libpff_write_bth_free(
		          &other_bth,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          node_type,
	          &( node->identifier ),
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          node->identifier,
	          0,
	          data_identifier,
	          sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( other_bth != NULL )
	{
		libpff_write_bth_free(
		 &other_bth,
		 NULL );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	return( 0 );
}

/* Reads an array of records of the b-tree-on-heap of a node and the arrays it refers to
 * using the read functions of the library and compares the records
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_check_array(
     pff_test_write_ltp_file_t *file,
     libpff_table_t *table,
     pff_test_write_bth_node_t *node,
     pff_test_write_bth_shape_t *shape,
     uint32_t array_identifier,
     uint8_t level )
{
	uint8_t key[ 16 ];
	uint8_t value[ 32 ];

	libcerror_error_t *error            = NULL;
	uint8_t *array_data                 = NULL;
	size_t array_data_size              = 0;
	size_t data_offset                  = 0;
	size_t record_size                  = 0;
	uint64_t expected_number_of_records = 0;
	uint64_t first_record_index         = 0;
	uint64_t remaining_records          = 0;
	uint32_t sub_array_identifier       = 0;
	int result                          = 0;

	result = libpff_table_clone_value_data_by_reference(
	          table,
	          array_identifier,
	          file->io_handle,
	          file->file_io_handle,
	          &array_data,
	          &array_data_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "array_data",
	 array_data );

	if( level == 0 )
	{
		record_size       = (size_t) node->key_size + node->value_size;
		remaining_records = node->number_of_records;
	}
	else
	{
		record_size       = (size_t) node->key_size + 4;
		remaining_records = shape->number_of_arrays[ level - 1 ];
	}
	/* Every array but the last one of a level contains the same number of records
	 */
	remaining_records -= shape->number_of_arrays_read[ level ] * shape->records_per_array[ level ];

	expected_number_of_records = shape->records_per_array[ level ];

	if( expected_number_of_records > remaining_records )
	{
		expected_number_of_records = remaining_records;
	}
	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "array_data_size",
	 array_data_size,
	 (size_t) expected_number_of_records * record_size );

	if( ( array_data_size == 0 )
	 || ( array_data_size > 3580 ) )
	{
		fprintf(
		 stdout,
		 "%s:%d array_data_size (%" PRIzd ") out of bounds\n",
		 __FILE__,
		 __LINE__,
		 array_data_size );

		goto on_error;
	}
	shape->number_of_arrays_read[ level ] += 1;

	for( data_offset = 0;
	     data_offset < array_data_size;
	     data_offset += record_size )
	{
		if( level == 0 )
		{
			pff_test_write_bth_get_record(
			 node,
			 shape->number_of_records_read,
			 key,
			 value );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "key",
			 memory_compare(
			  &( array_data[ data_offset ] ),
			  key,
			  (size_t) node->key_size ),
			 0 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "value",
			 memory_compare(
			  &( array_data[ data_offset + node->key_size ] ),
			  value,
			  (size_t) node->value_size ),
			 0 );

			shape->number_of_records_read += 1;
		}
		else
		{
			first_record_index = shape->number_of_records_read;

			byte_stream_copy_to_uint32_little_endian(
			 &( array_data[ data_offset + node->key_size ] ),
			 sub_array_identifier );

			result = pff_test_write_bth_check_array(
			          file,
			          table,
			          node,
			          shape,
			          sub_array_identifier,
			          level - 1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			/* The key of an index record is the key of the first record it refers to
			 */
			pff_test_write_bth_get_record(
			 node,
			 first_record_index,
			 key,
			 value );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "key",
			 memory_compare(
			  &( array_data[ data_offset ] ),
			  key,
			  (size_t) node->key_size ),
			 0 );
		}
	}
	memory_free(
	 array_data );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( array_data != NULL )
	{
		memory_free(
		 array_data );
	}
	return( 0 );
}

/* Reads the b-tree-on-heap of a node using the read functions of the library
 * and compares the header, the shape and the records
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_check_records(
     pff_test_write_ltp_file_t *file,
     libpff_table_t *table,
     pff_test_write_bth_node_t *node )
{
	pff_test_write_bth_shape_t shape;

	libcdata_array_t *references_array   = NULL;
	libcerror_error_t *error             = NULL;
	libpff_table_header_t *table_header  = NULL;
	uint8_t *header_data                 = NULL;
	size_t header_data_size              = 0;
	int number_of_references             = 0;
	int result                           = 0;
	uint8_t level                        = 0;

	pff_test_write_bth_get_shape(
	 node,
	 &shape );

	/* Check the header
	 */
	result = libpff_table_clone_value_data_by_reference(
	          table,
	          node->header_identifier,
	          file->io_handle,
	          file->file_io_handle,
	          &header_data,
	          &header_data_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "header_data_size",
	 header_data_size,
	 (size_t) 8 );

	result = libpff_table_header_initialize(
	          &table_header,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_header_read_b5_data(
	          table_header,
	          header_data,
	          header_data_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	memory_free(
	 header_data );

	header_data = NULL;

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_header->record_entry_identifier_size",
	 table_header->record_entry_identifier_size,
	 node->key_size );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "table_header->record_entry_value_size",
	 table_header->record_entry_value_size,
	 node->value_size );

	if( node->number_of_records == 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_header->record_entries_level",
		 table_header->record_entries_level,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "table_header->record_entries_reference",
		 table_header->record_entries_reference,
		 0 );
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "table_header->record_entries_level",
		 table_header->record_entries_level,
		 shape.number_of_levels - 1 );

		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "table_header->record_entries_reference",
		 (int) table_header->record_entries_reference,
		 0 );
	}
	/* Read the references to the leaf arrays
	 */
	result = libcdata_array_initialize(
	          &references_array,
	          0,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_read_record_entries(
	          table,
	          references_array,
	          table_header->record_entries_level,
	          table_header->record_entry_identifier_size,
	          table_header->record_entries_reference,
	          file->io_handle,
	          file->file_io_handle,
	          0,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libcdata_array_get_number_of_entries(
	          references_array,
	          &number_of_references,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_references",
	 (uint64_t) number_of_references,
	 shape.number_of_arrays[ 0 ] );

	result = libcdata_array_free(
	          &references_array,
	          (int (*)(intptr_t **, libcerror_error_t **)) &libpff_reference_descriptor_free,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* Read the arrays
	 */
	if( node->number_of_records > 0 )
	{
		result = pff_test_write_bth_check_array(
		          file,
		          table,
		          node,
		          &shape,
		          table_header->record_entries_reference,
		          table_header->record_entries_level );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "shape.number_of_records_read",
	 shape.number_of_records_read,
	 node->number_of_records );

	for( level = 0;
	     level < 8;
	     level++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "shape.number_of_arrays_read[ level ]",
		 shape.number_of_arrays_read[ level ],
		 shape.number_of_arrays[ level ] );
	}
	result = libpff_table_header_free(
	          &table_header,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( references_array != NULL )
	{
		libcdata_array_free(
		 &references_array,
		 (int (*)(intptr_t **, libcerror_error_t **)) &libpff_reference_descriptor_free,
		 NULL );
	}
	if( table_header != NULL )
	{
		libpff_table_header_free(
		 &table_header,
		 NULL );
	}
	if( header_data != NULL )
	{
		memory_free(
		 header_data );
	}
	return( 0 );
}

/* Reads the table of a node using the read functions of the library
 * and compares the record entries and the b-tree-on-heap
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_check_node(
     pff_test_write_ltp_file_t *file,
     pff_test_write_bth_node_t *node )
{
	uint8_t key[ 16 ];
	uint8_t value[ 32 ];

	libcerror_error_t *error                     = NULL;
	libpff_internal_record_entry_t *record_entry = NULL;
	libpff_table_t *table                        = NULL;
	uint64_t record_index                        = 0;
	uint64_t value_64bit                         = 0;
	uint32_t value_32bit                         = 0;
	uint16_t value_16bit                         = 0;
	int expected_number_of_entries               = 0;
	int expected_number_of_record_sets           = 0;
	int number_of_entries                        = 0;
	int number_of_record_sets                    = 0;
	int result                                   = 0;

	memory_set(
	 key,
	 0,
	 16 );

	memory_set(
	 value,
	 0,
	 32 );

	result = pff_test_write_ltp_file_read_table(
	          file,
	          node->identifier,
	          &table,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_get_number_of_record_sets(
	          table,
	          &number_of_record_sets,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	if( number_of_record_sets > 0 )
	{
		result = libpff_table_get_number_of_entries(
		          table,
		          &number_of_entries,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT )
	{
		/* A record set per row, a record entry per column
		 */
		expected_number_of_record_sets = (int) node->number_of_records;
		expected_number_of_entries     = ( node->number_of_records > 0 ) ? 2 : 0;
	}
	else if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER )
	{
		expected_number_of_record_sets = 1;
		expected_number_of_entries     = 3;
	}
	else
	{
		/* A record entry per record
		 */
		expected_number_of_record_sets = ( node->number_of_records > 0 ) ? 1 : 0;
		expected_number_of_entries     = (int) node->number_of_records;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_record_sets",
	 number_of_record_sets,
	 expected_number_of_record_sets );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 expected_number_of_entries );

	if( node->kind != PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER )
	{
		for( record_index = 0;
		     record_index < node->number_of_records;
		     record_index++ )
		{
			pff_test_write_bth_get_record(
			 node,
			 record_index,
			 key,
			 value );

			if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT )
			{
				/* The row identifier
				 */
				result = libpff_table_get_record_entry_by_index(
				          table,
				          (int) record_index,
				          0,
				          (libpff_record_entry_t **) &record_entry,
				          &error );

				PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "record_entry->identifier.entry_type",
				 record_entry->identifier.entry_type,
				 (uint32_t) 0x67f2 );

				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "record_entry->value_data_size",
				 record_entry->value_data_size,
				 (size_t) 4 );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "record_entry->value_data",
				 memory_compare(
				  record_entry->value_data,
				  key,
				  4 ),
				 0 );

				/* The row version
				 */
				result = libpff_table_get_record_entry_by_index(
				          table,
				          (int) record_index,
				          1,
				          (libpff_record_entry_t **) &record_entry,
				          &error );

				PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "record_entry->identifier.entry_type",
				 record_entry->identifier.entry_type,
				 (uint32_t) 0x67f3 );

				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "record_entry->value_data_size",
				 record_entry->value_data_size,
				 (size_t) 4 );

				byte_stream_copy_to_uint32_little_endian(
				 record_entry->value_data,
				 value_32bit );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "value_32bit",
				 value_32bit,
				 node->row_version );
			}
			else
			{
				result = libpff_table_get_record_entry_by_index(
				          table,
				          0,
				          (int) record_index,
				          (libpff_record_entry_t **) &record_entry,
				          &error );

				PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "record_entry->value_data_size",
				 record_entry->value_data_size,
				 (size_t) 4 );

				if( node->kind == PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT )
				{
					byte_stream_copy_to_uint16_little_endian(
					 key,
					 value_16bit );

					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "record_entry->identifier.entry_type",
					 record_entry->identifier.entry_type,
					 (uint32_t) value_16bit );

					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "record_entry->identifier.value_type",
					 record_entry->identifier.value_type,
					 (uint32_t) 0x0003 );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "record_entry->value_data",
					 memory_compare(
					  record_entry->value_data,
					  &( value[ 2 ] ),
					  4 ),
					 0 );
				}
				else
				{
					byte_stream_copy_to_uint64_little_endian(
					 key,
					 value_64bit );

					PFF_TEST_ASSERT_EQUAL_UINT64(
					 "record_entry->identifier.secure4",
					 record_entry->identifier.secure4,
					 value_64bit );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "record_entry->value_data",
					 memory_compare(
					  record_entry->value_data,
					  value,
					  4 ),
					 0 );
				}
			}
		}
	}
	result = pff_test_write_bth_check_records(
	          file,
	          table,
	          node );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_table_free(
	          &table,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "node: 0x%08" PRIx32 " kind: %" PRIu8 " heap mode: %" PRIu8 " mode: %" PRIu8 " key size: %" PRIu8 " value size: %" PRIu8 " number of records: %" PRIu64 "\n",
	 node->identifier,
	 node->kind,
	 node->heap_mode,
	 node->bth_mode,
	 node->key_size,
	 node->value_size,
	 node->number_of_records );

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( table != NULL )
	{
		libpff_table_free(
		 &table,
		 NULL );
	}
	return( 0 );
}

/* Tests writing a file of nodes with a b-tree-on-heap and reading
 * the nodes using the read functions of the library
 * Every b-tree-on-heap is written in a heap in memory mode in reserve mode
 * and in append mode and in a heap in streaming mode in append mode
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_file(
     void )
{
	char filename[ 1024 ];

	pff_test_write_ltp_file_t file;
	pff_test_write_bth_node_t nodes[ PFF_TEST_WRITE_BTH_MAXIMUM_NUMBER_OF_NODES ];

	/* The kind, the key size, the value size and the number of records
	 * 447 and 448 are the limits of a single array of records of 8 bytes,
	 * 397 and 398 those of a row matrix in the heap, 298 and 299, 74 and 75,
	 * 1193 and 1194 those of a single array of records of 12, 48 and 3 bytes
	 * 402 x 402 + 1 records of 8 bytes need 2 index levels in append mode,
	 * 180000 in reserve mode
	 */
	uint64_t test_values[ 28 ][ 4 ] = {
		{ PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT, 2, 6, 0 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT, 2, 6, 1 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT, 2, 6, 447 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT, 2, 6, 448 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_PROPERTY_CONTEXT, 2, 6, 60000 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 0 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 1 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 397 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 398 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 402 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 403 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 447 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 448 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, ( 402 * 402 ) },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, ( 402 * 402 ) + 1 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_CONTEXT, 4, 4, 180000 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C, 8, 4, 0 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C, 8, 4, 1 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C, 8, 4, 298 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C, 8, 4, 299 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C, 8, 4, 5000 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 16, 32, 74 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 16, 32, 75 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 16, 32, 20000 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 2, 1, 1193 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 2, 1, 1194 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 2, 32, 65535 },
		{ PFF_TEST_WRITE_BTH_NODE_KIND_TABLE_8C_OTHER, 16, 1, 3000 } };

	libcerror_error_t *error        = NULL;
	pff_test_write_bth_node_t *node = NULL;
	int node_index                  = 0;
	int number_of_nodes             = 0;
	int print_count                 = 0;
	int result                      = 0;
	int test_index                  = 0;
	int variant_index               = 0;

	memory_set(
	 nodes,
	 0,
	 sizeof( pff_test_write_bth_node_t ) * PFF_TEST_WRITE_BTH_MAXIMUM_NUMBER_OF_NODES );

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	print_count = narrow_string_snprintf(
	               filename,
	               sizeof( filename ),
	               "%s%spff_test_write_bth.pst",
	               ( pff_test_write_bth_output_directory != NULL ) ? pff_test_write_bth_output_directory : "",
	               ( pff_test_write_bth_output_directory != NULL ) ? "/" : "" );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "print_count",
	 print_count,
	 (int) sizeof( filename ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          filename,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	for( test_index = 0;
	     test_index < 28;
	     test_index++ )
	{
		for( variant_index = 0;
		     variant_index < 3;
		     variant_index++ )
		{
			PFF_TEST_ASSERT_LESS_THAN_INT(
			 "number_of_nodes",
			 number_of_nodes,
			 PFF_TEST_WRITE_BTH_MAXIMUM_NUMBER_OF_NODES );

			node = &( nodes[ number_of_nodes++ ] );

			node->kind              = (uint8_t) test_values[ test_index ][ 0 ];
			node->key_size          = (uint8_t) test_values[ test_index ][ 1 ];
			node->value_size        = (uint8_t) test_values[ test_index ][ 2 ];
			node->number_of_records = test_values[ test_index ][ 3 ];
			node->heap_mode         = ( variant_index < 2 ) ? LIBPFF_WRITE_HEAP_MODE_MEMORY : LIBPFF_WRITE_HEAP_MODE_STREAMING;
			node->bth_mode          = ( variant_index == 0 ) ? LIBPFF_WRITE_BTH_MODE_RESERVE : LIBPFF_WRITE_BTH_MODE_APPEND;

			result = pff_test_write_bth_write_node(
			          file.ndb,
			          node );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
	result = pff_test_write_ltp_file_open_read(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		result = pff_test_write_bth_check_node(
		          &file,
		          &( nodes[ node_index ] ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* The tables of more than 65535 rows test the levels of the row index,
	 * the Inbox Repair Tool of Outlook counts the rows of a table in 16 bits
	 */
	result = pff_test_write_ltp_run_validator(
	          filename,
	          "ltp",
	          "--allow TC.ROW-COUNT" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_bth_output_directory == NULL )
	{
		remove(
		 filename );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_bth_compare_keys function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_compare_keys(
     void )
{
	uint8_t first_key[ 16 ]  = { 0xff, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 };
	uint8_t second_key[ 16 ] = { 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01 };
	int result               = 0;

	/* The keys are compared as little-endian integers: 0x00ff < 0x0100
	 */
	result = libpff_write_bth_compare_keys(
	          first_key,
	          second_key,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = libpff_write_bth_compare_keys(
	          second_key,
	          first_key,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_bth_compare_keys(
	          first_key,
	          first_key,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_bth_compare_keys(
	          first_key,
	          second_key,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	second_key[ 15 ] = 0x00;

	result = libpff_write_bth_compare_keys(
	          first_key,
	          second_key,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Only the bytes of the key size are compared
	 */
	result = libpff_write_bth_compare_keys(
	          first_key,
	          second_key,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = libpff_write_bth_compare_keys(
	          &( first_key[ 2 ] ),
	          &( second_key[ 2 ] ),
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_bth_initialize and libpff_write_bth_free functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_initialize(
     void )
{
	pff_test_write_ltp_file_t file;

	uint8_t key_sizes[ 4 ]               = { 2, 4, 8, 16 };
	uint8_t value_sizes[ 4 ]             = { 6, 4, 1, 32 };
	uint16_t maximum_leaf_records[ 4 ]   = { 447, 447, 397, 74 };
	uint16_t leaf_records_cut[ 4 ]       = { 402, 402, 357, 66 };
	uint16_t maximum_index_records[ 4 ]  = { 596, 447, 298, 179 };
	uint16_t index_records_cut[ 4 ]      = { 536, 402, 268, 161 };
	uint8_t invalid_key_sizes[ 6 ]       = { 0, 1, 3, 6, 12, 32 };

	libcerror_error_t *error  = NULL;
	libpff_write_bth_t *bth   = NULL;
	libpff_write_heap_t *heap = NULL;
	uint8_t *allocation_data  = NULL;
	size_t allocation_size    = 0;
	size64_t memory_usage     = 0;
	uint64_t number_of_records = 0;
	uint32_t heap_identifier  = 0;
	int result                = 0;
	int test_index            = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	uint16_t number_of_allocations = 0;
#endif

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test regular cases
	 */
	for( test_index = 0;
	     test_index < 4;
	     test_index++ )
	{
		result = libpff_write_bth_initialize(
		          &bth,
		          heap,
		          key_sizes[ test_index ],
		          value_sizes[ test_index ],
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "bth",
		 bth );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "bth->maximum_leaf_records",
		 bth->maximum_leaf_records,
		 maximum_leaf_records[ test_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "bth->leaf_records_cut",
		 bth->leaf_records_cut,
		 leaf_records_cut[ test_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "bth->maximum_index_records",
		 bth->maximum_index_records,
		 maximum_index_records[ test_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "bth->index_records_cut",
		 bth->index_records_cut,
		 index_records_cut[ test_index ] );

		result = libpff_write_bth_get_header_identifier(
		          bth,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap_identifier",
		 heap_identifier,
		 (uint32_t) ( ( test_index + 1 ) << 5 ) );

		/* The header describes a b-tree-on-heap without records
		 */
		result = libpff_write_heap_get_allocation(
		          heap,
		          heap_identifier,
		          &allocation_data,
		          &allocation_size,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "allocation_size",
		 allocation_size,
		 (size_t) 8 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "allocation_data[ 0 ]",
		 allocation_data[ 0 ],
		 0xb5 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "allocation_data[ 1 ]",
		 allocation_data[ 1 ],
		 key_sizes[ test_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "allocation_data[ 2 ]",
		 allocation_data[ 2 ],
		 value_sizes[ test_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "allocation_data",
		 memory_compare(
		  &( allocation_data[ 3 ] ),
		  "\x00\x00\x00\x00\x00",
		  5 ),
		 0 );

		result = libpff_write_bth_get_number_of_records(
		          bth,
		          &number_of_records,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_records",
		 number_of_records,
		 (uint64_t) 0 );

		result = libpff_write_bth_get_memory_usage(
		          bth,
		          &memory_usage,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "memory_usage",
		 (uint64_t) memory_usage,
		 (uint64_t) sizeof( libpff_write_bth_t ) );

		result = libpff_write_bth_get_header_identifier(
		          NULL,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_bth_get_header_identifier(
		          bth,
		          NULL,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_bth_get_number_of_records(
		          NULL,
		          &number_of_records,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_bth_get_number_of_records(
		          bth,
		          NULL,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_bth_get_memory_usage(
		          NULL,
		          &memory_usage,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_bth_get_memory_usage(
		          bth,
		          NULL,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_bth_free(
		          &bth,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "bth",
		 bth );
	}
	/* Test error cases
	 */
	result = libpff_write_bth_initialize(
	          NULL,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	bth = (libpff_write_bth_t *) 0x12345678UL;

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	bth = NULL;

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          NULL,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	for( test_index = 0;
	     test_index < 6;
	     test_index++ )
	{
		result = libpff_write_bth_initialize(
		          &bth,
		          heap,
		          invalid_key_sizes[ test_index ],
		          6,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );
	}
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          0,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          33,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "bth",
	 bth );

	/* No header was allocated by the calls that failed
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 4 );

	result = libpff_write_bth_free(
	          NULL,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_bth_initialize with malloc failing
	 */
	number_of_allocations = heap->first_page->number_of_allocations;

	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;

		if( bth != NULL )
		{
			libpff_write_bth_free(
			 &bth,
			 NULL );
		}
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "bth",
		 bth );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "heap->first_page->number_of_allocations",
		 heap->first_page->number_of_allocations,
		 number_of_allocations );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* The header of a b-tree-on-heap in a heap in streaming mode must be in the first page
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_seal_first_page(
	          heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "bth",
	 bth );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 1 );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          100,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 0x00010020 );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "bth",
	 bth );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->current_page->number_of_allocations",
	 heap->current_page->number_of_allocations,
	 1 );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_bth_append_record and libpff_write_bth_finalize functions
 * with a specific mode of the heap
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_append_record_with_heap_mode(
     uint8_t heap_mode )
{
	pff_test_write_ltp_file_t file;

	uint8_t key[ 4 ];
	uint8_t value[ 4 ];

	libcerror_error_t *error  = NULL;
	libpff_write_bth_t *bth   = NULL;
	libpff_write_heap_t *heap = NULL;
	uint8_t *allocation_data  = NULL;
	size_t allocation_size    = 0;
	size64_t memory_usage     = 0;
	uint32_t record_index     = 0;
	int result                = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          heap_mode,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A b-tree-on-heap without records
	 */
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          NULL,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "header",
	 memory_compare(
	  &( heap->first_page->data[ 12 ] ),
	  "\xb5\x04\x04\x00\x00\x00\x00\x00",
	  8 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 1 );

	/* Nothing can be changed after the b-tree-on-heap was finalized
	 */
	memory_set(
	 key,
	 0,
	 4 );

	memory_set(
	 value,
	 0,
	 4 );

	result = libpff_write_bth_append_record(
	          bth,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_reserve(
	          bth,
	          1,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A b-tree-on-heap of 403 records: 2 leaf arrays and an index array
	 */
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_append_record(
	          NULL,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_append_record(
	          bth,
	          NULL,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_append_record(
	          bth,
	          key,
	          NULL,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	/* The first key can be 0
	 */
	result = libpff_write_bth_append_record(
	          bth,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A key must be greater than the previous one
	 */
	result = libpff_write_bth_append_record(
	          bth,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	for( record_index = 1;
	     record_index < 403;
	     record_index++ )
	{
		/* The keys 0x000000ff, 0x000001fe, ...
		 */
		byte_stream_copy_from_uint32_little_endian(
		 key,
		 record_index * 0xff );

		byte_stream_copy_from_uint32_little_endian(
		 value,
		 record_index );

		result = libpff_write_bth_append_record(
		          bth,
		          key,
		          value,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		if( record_index == 401 )
		{
			/* No array was allocated
			 */
			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->current_page->number_of_allocations",
			 heap->current_page->number_of_allocations,
			 2 );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "bth->level_number_of_records[ 0 ]",
			 bth->level_number_of_records[ 0 ],
			 402 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "bth->number_of_levels",
			 bth->number_of_levels,
			 1 );
		}
	}
	/* The first leaf array was allocated
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->current_page->number_of_allocations",
	 heap->current_page->number_of_allocations,
	 3 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "bth->level_number_of_records[ 0 ]",
	 bth->level_number_of_records[ 0 ],
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "bth->level_number_of_records[ 1 ]",
	 bth->level_number_of_records[ 1 ],
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->number_of_levels",
	 bth->number_of_levels,
	 2 );

	result = libpff_write_bth_get_memory_usage(
	          bth,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) ( sizeof( libpff_write_bth_t ) + ( 2 * 402 * 8 ) ) );

	/* A key that is less than the previous one: 0x0001906b < 0x0001906e
	 */
	byte_stream_copy_from_uint32_little_endian(
	 key,
	 ( 402 * 0xff ) - 3 );

	result = libpff_write_bth_append_record(
	          bth,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_reserve(
	          bth,
	          1,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_set_record(
	          bth,
	          0,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "bth->number_of_records",
	 bth->number_of_records,
	 (uint64_t) 403 );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* The allocations: 2 headers, a leaf array of 402 records, a leaf array of 1 record
	 * and an index array of 2 records
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 5 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "header",
	 memory_compare(
	  &( heap->first_page->data[ 20 ] ),
	  "\xb5\x04\x04\x01\xa0\x00\x00\x00",
	  8 ),
	 0 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x000000a0,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "allocation_data",
	 memory_compare(
	  allocation_data,
	  "\x00\x00\x00\x00\x60\x00\x00\x00\x6e\x90\x01\x00\x80\x00\x00\x00",
	  16 ),
	 0 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000080,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "allocation_data",
	 memory_compare(
	  allocation_data,
	  "\x6e\x90\x01\x00\x92\x01\x00\x00",
	  8 ),
	 0 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000060,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) ( 402 * 8 ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "allocation_data",
	 memory_compare(
	  &( allocation_data[ 401 * 8 ] ),
	  "\x6f\x8f\x01\x00\x91\x01\x00\x00",
	  8 ),
	 0 );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_bth_append_record and libpff_write_bth_finalize functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_append_record(
     void )
{
	if( pff_test_write_bth_append_record_with_heap_mode(
	     LIBPFF_WRITE_HEAP_MODE_MEMORY ) != 1 )
	{
		return( 0 );
	}
	return( pff_test_write_bth_append_record_with_heap_mode(
	         LIBPFF_WRITE_HEAP_MODE_STREAMING ) );
}

/* Tests the libpff_write_bth_reserve, libpff_write_bth_set_record and
 * libpff_write_bth_finalize functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_reserve(
     void )
{
	pff_test_write_ltp_file_t file;

	uint8_t key[ 2 ];
	uint8_t value[ 6 ];

	libcerror_error_t *error  = NULL;
	libpff_write_bth_t *bth   = NULL;
	libpff_write_heap_t *heap = NULL;
	uint8_t *allocation_data  = NULL;
	size_t allocation_size    = 0;
	size64_t memory_usage     = 0;
	uint16_t record_index     = 0;
	int result                = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int test_number = 0;
#endif

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	memory_set(
	 key,
	 0,
	 2 );

	memory_set(
	 value,
	 0,
	 6 );

	/* Reserve mode is not supported for a heap in streaming mode
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_reserve(
	          bth,
	          10,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_reserve(
	          NULL,
	          10,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->mode",
	 bth->mode,
	 LIBPFF_WRITE_BTH_MODE_UNSET );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A b-tree-on-heap of 448 records: leaf arrays of 402 and 46 records and an index array
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A record cannot be set before the arrays are reserved
	 */
	result = libpff_write_bth_set_record(
	          bth,
	          0,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_bth_reserve with malloc failing
	 */
	for( test_number = 0;
	     test_number < 2;
	     test_number++ )
	{
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_bth_reserve(
		          bth,
		          448,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "pff_test_malloc_attempts_before_fail",
		 pff_test_malloc_attempts_before_fail,
		 -1 );

		PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "bth->mode",
		 bth->mode,
		 LIBPFF_WRITE_BTH_MODE_UNSET );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "heap->first_page->number_of_allocations",
		 heap->first_page->number_of_allocations,
		 1 );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = libpff_write_bth_reserve(
	          bth,
	          448,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->mode",
	 bth->mode,
	 LIBPFF_WRITE_BTH_MODE_RESERVE );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "bth->number_of_records",
	 bth->number_of_records,
	 (uint64_t) 448 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "bth->number_of_leaf_identifiers",
	 bth->number_of_leaf_identifiers,
	 2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "bth->number_of_index_identifiers",
	 bth->number_of_index_identifiers,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "bth->records_per_leaf",
	 bth->records_per_leaf,
	 402 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->number_of_levels",
	 bth->number_of_levels,
	 2 );

	/* The arrays are allocated in the order: leaf arrays, index array
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->leaf_identifiers[ 0 ]",
	 bth->leaf_identifiers[ 0 ],
	 0x00000040 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->leaf_identifiers[ 1 ]",
	 bth->leaf_identifiers[ 1 ],
	 0x00000060 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->index_identifiers[ 0 ]",
	 bth->index_identifiers[ 0 ],
	 0x00000080 );

	result = libpff_write_bth_get_memory_usage(
	          bth,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) ( sizeof( libpff_write_bth_t ) + ( 3 * 4 ) ) );

	/* The arrays can be reserved once, records cannot be appended
	 */
	result = libpff_write_bth_reserve(
	          bth,
	          448,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_append_record(
	          bth,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_set_record(
	          NULL,
	          0,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_set_record(
	          bth,
	          448,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_set_record(
	          bth,
	          0,
	          NULL,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_set_record(
	          bth,
	          0,
	          key,
	          NULL,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	/* The records in descending order of the record index, the keys 0x0e00 ...
	 */
	record_index = 448;

	while( record_index > 0 )
	{
		record_index--;

		byte_stream_copy_from_uint16_little_endian(
		 key,
		 0x0e00 + record_index );

		byte_stream_copy_from_uint16_little_endian(
		 value,
		 0x0003 );

		byte_stream_copy_from_uint32_little_endian(
		 &( value[ 2 ] ),
		 (uint32_t) record_index * 3 );

		result = libpff_write_bth_set_record(
		          bth,
		          (uint64_t) record_index,
		          key,
		          value,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* A key that is not greater than that of the previous record
	 */
	byte_stream_copy_from_uint16_little_endian(
	 key,
	 0x0e00 + 401 );

	result = libpff_write_bth_set_record(
	          bth,
	          402,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->is_finalized",
	 bth->is_finalized,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "header",
	 memory_compare(
	  &( heap->first_page->data[ 12 ] ),
	  "\xb5\x02\x06\x00\x00\x00\x00\x00",
	  8 ),
	 0 );

	byte_stream_copy_from_uint16_little_endian(
	 key,
	 0x0e00 + 402 );

	byte_stream_copy_from_uint32_little_endian(
	 &( value[ 2 ] ),
	 402 * 3 );

	result = libpff_write_bth_set_record(
	          bth,
	          402,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "header",
	 memory_compare(
	  &( heap->first_page->data[ 12 ] ),
	  "\xb5\x02\x06\x01\x80\x00\x00\x00",
	  8 ),
	 0 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000080,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) 12 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "allocation_data",
	 memory_compare(
	  allocation_data,
	  "\x00\x0e\x40\x00\x00\x00\x92\x0f\x60\x00\x00\x00",
	  12 ),
	 0 );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x00000060,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "allocation_size",
	 allocation_size,
	 (size_t) ( 46 * 8 ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "allocation_data",
	 memory_compare(
	  allocation_data,
	  "\x92\x0f\x03\x00\xb6\x04\x00\x00\x93\x0f\x03\x00\xb9\x04\x00\x00",
	  16 ),
	 0 );

	/* Nothing can be changed after the b-tree-on-heap was finalized
	 */
	result = libpff_write_bth_set_record(
	          bth,
	          0,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A b-tree-on-heap of 0 reserved records
	 */
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_reserve(
	          bth,
	          0,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_set_record(
	          bth,
	          0,
	          key,
	          value,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_get_allocation(
	          heap,
	          0x000000a0,
	          &allocation_data,
	          &allocation_size,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "header",
	 memory_compare(
	  allocation_data,
	  "\xb5\x02\x06\x00\x00\x00\x00\x00",
	  8 ),
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 5 );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
#if defined( HAVE_PFF_TEST_MEMORY )
	pff_test_malloc_attempts_before_fail = -1;
#endif
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_bth_initialize function with a heap in streaming mode
 * of which the first page cannot contain the header (BTHHEADER)
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_initialize_first_page(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error  = NULL;
	libpff_write_bth_t *bth   = NULL;
	libpff_write_heap_t *heap = NULL;
	uint64_t data_identifier  = 0;
	uint32_t heap_identifier  = 0;
	uint16_t data_size        = 0;
	int result                = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* Fill the first page: the header (HNHDR) of 12 bytes, 3 values of 8144 bytes and
	 * the page map (HNPAGEMAP) of 4 + ( 2 x 4 ) bytes, which leaves 8 bytes for
	 * another value and its 2 bytes in the page map
	 */
	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          984,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 (uint32_t) 0x00000060UL );

	data_size = heap->first_page->data_size;

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 8156 );

	/* The header of 8 bytes does not fit in the first page, which is not sealed
	 * The heap must not be changed: an allocation in streaming mode cannot be undone
	 */
	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "bth",
	 bth );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->first_page_is_sealed",
	 heap->first_page_is_sealed,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "heap->first_page->is_sealed",
	 heap->first_page->is_sealed,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 3 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->data_size",
	 heap->first_page->data_size,
	 data_size );

	if( heap->current_page != heap->first_page )
	{
		fprintf(
		 stdout,
		 "%s:%d the current page is not the first page\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}
	/* The next value is still stored in the first page
	 */
	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          6,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 (uint32_t) 0x00000080UL );

	result = libpff_write_heap_set_user_root(
	          heap,
	          heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_write(
	          heap,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* A header that exactly fits in the first page
	 */
	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          3580,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          heap,
	          NULL,
	          982,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->header_identifier",
	 bth->header_identifier,
	 (uint32_t) 0x00000080UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 1 );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_bth_reserve function with a heap that
 * reaches its maximum number of pages while the arrays are allocated
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_reserve_page_limit(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                 = NULL;
	libpff_write_bth_t *bth                  = NULL;
	libpff_write_heap_page_t *current_page   = NULL;
	libpff_write_heap_page_t *filler_page    = NULL;
	libpff_write_heap_page_t *reference_page = NULL;
	libpff_write_heap_page_t **pages         = NULL;
	libpff_write_heap_t *heap                = NULL;
	uint32_t heap_identifier                 = 0;
	uint32_t page_index                      = 0;
	int has_filler_pages                     = 0;
	int result                               = 0;
	int value_index                          = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0xbc,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          2,
	          6,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* Create the pages 0, 1 and 2, the last one contains a single value
	 */
	for( value_index = 0;
	     value_index < 5;
	     value_index++ )
	{
		result = libpff_write_heap_allocate(
		          heap,
		          NULL,
		          3580,
		          &heap_identifier,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap_identifier",
	 heap_identifier,
	 (uint32_t) 0x00020020UL );

	/* Turn the heap into one of 65535 pages without the need of 512 MiB of memory:
	 * page 2 becomes page 65534 and the pages in between refer to
	 * a single (filler) page, that has the header of a fill map page
	 */
	result = libpff_write_heap_page_initialize(
	          &filler_page,
	          8,
	          0xbc,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_page_seal(
	          filler_page,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	pages = (libpff_write_heap_page_t **) memory_reallocate(
	                                       heap->pages,
	                                       sizeof( libpff_write_heap_page_t * ) * 65536 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "pages",
	 pages );

	current_page = pages[ 2 ];

	for( page_index = 2;
	     page_index < 65534;
	     page_index++ )
	{
		pages[ page_index ] = filler_page;
	}
	pages[ 65534 ] = current_page;
	pages[ 65535 ] = NULL;

	heap->pages           = pages;
	heap->pages_capacity  = 65536;
	heap->number_of_pages = 65535;
	has_filler_pages      = 1;

	reference_page = memory_allocate_structure(
	                  libpff_write_heap_page_t );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "reference_page",
	 reference_page );

	memory_copy(
	 reference_page,
	 current_page,
	 sizeof( libpff_write_heap_page_t ) );

	/* 2010 records are stored in 5 leaf arrays of 3216 bytes and an index array:
	 * the first leaf array fits in page 65534, the second and third one
	 * in page 65535 and the fourth one cannot be allocated
	 */
	result = libpff_write_bth_reserve(
	          bth,
	          2010,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
	 result,
	 error );

	/* The b-tree-on-heap and the heap are not changed
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->mode",
	 bth->mode,
	 LIBPFF_WRITE_BTH_MODE_UNSET );

	PFF_TEST_ASSERT_IS_NULL(
	 "bth->leaf_identifiers",
	 bth->leaf_identifiers );

	PFF_TEST_ASSERT_IS_NULL(
	 "bth->index_identifiers",
	 bth->index_identifiers );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->number_of_levels",
	 bth->number_of_levels,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "bth->number_of_records",
	 bth->number_of_records,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 65535 );

	PFF_TEST_ASSERT_IS_NULL(
	 "heap->pages[ 65535 ]",
	 heap->pages[ 65535 ] );

	if( ( heap->pages[ 65534 ] != current_page )
	 || ( heap->current_page != current_page ) )
	{
		fprintf(
		 stdout,
		 "%s:%d the current page was changed\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "current_page->data_size",
	 current_page->data_size,
	 reference_page->data_size );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "current_page->number_of_allocations",
	 current_page->number_of_allocations,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "current_page->block_size",
	 current_page->block_size,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "current_page->is_sealed",
	 current_page->is_sealed,
	 0 );

	result = memory_compare(
	          current_page->data,
	          reference_page->data,
	          LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* The fill levels of the pages 65534 and 65535 are stored in the filler page
	 */
	for( page_index = 2;
	     page_index < LIBPFF_WRITE_HEAP_FILL_MAP_PAGE_HEADER_SIZE;
	     page_index++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "filler_page->data[ page_index ]",
		 filler_page->data[ page_index ],
		 0 );
	}
	/* The arrays of 804 records fit: the leaf arrays are the second value of
	 * page 65534 and the first one of page 65535
	 */
	result = libpff_write_bth_reserve(
	          bth,
	          804,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "bth->mode",
	 bth->mode,
	 LIBPFF_WRITE_BTH_MODE_RESERVE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "bth->number_of_leaf_identifiers",
	 bth->number_of_leaf_identifiers,
	 2 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->leaf_identifiers[ 0 ]",
	 bth->leaf_identifiers[ 0 ],
	 (uint32_t) 0xfffe0040UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->leaf_identifiers[ 1 ]",
	 bth->leaf_identifiers[ 1 ],
	 (uint32_t) 0xffff0020UL );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "bth->number_of_index_identifiers",
	 bth->number_of_index_identifiers,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "bth->index_identifiers[ 0 ]",
	 bth->index_identifiers[ 0 ],
	 (uint32_t) 0xffff0040UL );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "heap->number_of_pages",
	 heap->number_of_pages,
	 65536 );

	/* Clean up
	 */
	memory_free(
	 reference_page );

	reference_page = NULL;

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* Remove the references to the filler page
	 */
	heap->pages[ 2 ]      = heap->pages[ 65534 ];
	heap->pages[ 3 ]      = heap->pages[ 65535 ];
	heap->number_of_pages = 4;
	has_filler_pages      = 0;

	result = libpff_write_heap_page_free(
	          &filler_page,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( reference_page != NULL )
	{
		memory_free(
		 reference_page );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		if( has_filler_pages != 0 )
		{
			/* Remove the references to the filler page
			 */
			page_index = 2;

			if( heap->number_of_pages >= 65535 )
			{
				heap->pages[ page_index++ ] = heap->pages[ 65534 ];
			}
			if( heap->number_of_pages >= 65536 )
			{
				heap->pages[ page_index++ ] = heap->pages[ 65535 ];
			}
			heap->number_of_pages = page_index;
		}
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	if( filler_page != NULL )
	{
		libpff_write_heap_page_free(
		 &filler_page,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Creates a heap in memory mode with a b-tree-on-heap and a value
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_reserve_memory_failure_create(
     libpff_write_heap_t **heap,
     libpff_write_bth_t **bth,
     libpff_write_ndb_t *ndb )
{
	libcerror_error_t *error = NULL;
	uint32_t heap_identifier = 0;
	int result               = 0;

	result = libpff_write_heap_initialize(
	          heap,
	          ndb,
	          NULL,
	          0x7c,
	          LIBPFF_WRITE_HEAP_MODE_MEMORY,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          bth,
	          *heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_allocate(
	          *heap,
	          NULL,
	          3000,
	          &heap_identifier,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_bth_reserve function with malloc and realloc failing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_reserve_memory_failure(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                 = NULL;
	libpff_write_bth_t *bth                  = NULL;
	libpff_write_bth_t *reference_bth        = NULL;
	libpff_write_heap_page_t *reference_page = NULL;
	libpff_write_heap_t *heap                = NULL;
	libpff_write_heap_t *reference_heap      = NULL;
	uint32_t page_index                      = 0;
	int number_of_failures                   = 0;
	int result                               = 0;
	int test_number                          = 0;
	int test_type                            = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	/* 60000 records are stored in 164 leaf arrays, an index array and 75 pages
	 */
	result = pff_test_write_bth_reserve_memory_failure_create(
	          &reference_heap,
	          &reference_bth,
	          file.ndb );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_bth_reserve(
	          reference_bth,
	          60000,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	if( reference_heap->number_of_pages <= 64 )
	{
		fprintf(
		 stdout,
		 "%s:%d number of pages: %" PRIu32 " is too small\n",
		 __FILE__,
		 __LINE__,
		 reference_heap->number_of_pages );

		goto on_error;
	}
	reference_page = memory_allocate_structure(
	                  libpff_write_heap_page_t );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "reference_page",
	 reference_page );

	for( test_type = 0;
	     test_type < 2;
	     test_type++ )
	{
		result = pff_test_write_bth_reserve_memory_failure_create(
		          &heap,
		          &bth,
		          file.ndb );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		memory_copy(
		 reference_page,
		 heap->first_page,
		 sizeof( libpff_write_heap_page_t ) );

		number_of_failures = 0;

		for( test_number = 0;
		     test_number < 1000;
		     test_number++ )
		{
			if( test_type == 0 )
			{
				pff_test_malloc_attempts_before_fail = test_number;
			}
			else
			{
				pff_test_realloc_attempts_before_fail = test_number;
			}
			result = libpff_write_bth_reserve(
			          bth,
			          60000,
			          &error );

			if( ( pff_test_malloc_attempts_before_fail != -1 )
			 || ( pff_test_realloc_attempts_before_fail != -1 ) )
			{
				/* No allocation failed
				 */
				pff_test_malloc_attempts_before_fail  = -1;
				pff_test_realloc_attempts_before_fail = -1;

				break;
			}
			PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
			 result,
			 error );

			number_of_failures++;

			/* The b-tree-on-heap and the heap are not changed
			 */
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "bth->mode",
			 bth->mode,
			 LIBPFF_WRITE_BTH_MODE_UNSET );

			PFF_TEST_ASSERT_IS_NULL(
			 "bth->leaf_identifiers",
			 bth->leaf_identifiers );

			PFF_TEST_ASSERT_IS_NULL(
			 "bth->index_identifiers",
			 bth->index_identifiers );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "heap->number_of_pages",
			 heap->number_of_pages,
			 1 );

			if( heap->current_page != heap->first_page )
			{
				fprintf(
				 stdout,
				 "%s:%d the current page is not the first page\n",
				 __FILE__,
				 __LINE__ );

				goto on_error;
			}
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "heap->first_page_is_sealed",
			 heap->first_page_is_sealed,
			 0 );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->first_page->data_size",
			 heap->first_page->data_size,
			 reference_page->data_size );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->first_page->number_of_allocations",
			 heap->first_page->number_of_allocations,
			 2 );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->first_page->block_size",
			 heap->first_page->block_size,
			 0 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "heap->first_page->is_sealed",
			 heap->first_page->is_sealed,
			 0 );

			result = memory_compare(
			          heap->first_page->data,
			          reference_page->data,
			          LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		/* The identifier arrays, the pages and their allocation offsets are allocated,
		 * the pages of the heap are reallocated when page 64 is appended
		 */
		if( ( ( test_type == 0 )
		  &&  ( number_of_failures < 100 ) )
		 || ( ( test_type != 0 )
		  &&  ( number_of_failures < 1 ) ) )
		{
			fprintf(
			 stdout,
			 "%s:%d number of failures: %d is too small\n",
			 __FILE__,
			 __LINE__,
			 number_of_failures );

			goto on_error;
		}
		/* The heap is the same as one that was created without a failure
		 */
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "heap->number_of_pages",
		 heap->number_of_pages,
		 reference_heap->number_of_pages );

		for( page_index = 0;
		     page_index < heap->number_of_pages;
		     page_index++ )
		{
			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->pages[ page_index ]->data_size",
			 heap->pages[ page_index ]->data_size,
			 reference_heap->pages[ page_index ]->data_size );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->pages[ page_index ]->number_of_allocations",
			 heap->pages[ page_index ]->number_of_allocations,
			 reference_heap->pages[ page_index ]->number_of_allocations );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->pages[ page_index ]->block_size",
			 heap->pages[ page_index ]->block_size,
			 reference_heap->pages[ page_index ]->block_size );

			result = memory_compare(
			          heap->pages[ page_index ]->data,
			          reference_heap->pages[ page_index ]->data,
			          LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		result = memory_compare(
		          bth->leaf_identifiers,
		          reference_bth->leaf_identifiers,
		          sizeof( uint32_t ) * reference_bth->number_of_leaf_identifiers );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = libpff_write_bth_free(
		          &bth,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_heap_free(
		          &heap,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	memory_free(
	 reference_page );

	reference_page = NULL;

	result = libpff_write_bth_free(
	          &reference_bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &reference_heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail  = -1;
	pff_test_realloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( reference_page != NULL )
	{
		memory_free(
		 reference_page );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	if( reference_bth != NULL )
	{
		libpff_write_bth_free(
		 &reference_bth,
		 NULL );
	}
	if( reference_heap != NULL )
	{
		libpff_write_heap_free(
		 &reference_heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the libpff_write_bth_append_record function with malloc failing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_bth_append_record_memory_failure(
     void )
{
	pff_test_write_ltp_file_t file;

	uint8_t key[ 4 ];
	uint8_t value[ 4 ];

	libcerror_error_t *error  = NULL;
	libpff_write_bth_t *bth   = NULL;
	libpff_write_heap_t *heap = NULL;
	uint32_t record_index     = 0;
	int result                = 0;

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_initialize(
	          &heap,
	          file.ndb,
	          NULL,
	          0x7c,
	          LIBPFF_WRITE_HEAP_MODE_STREAMING,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_bth_initialize(
	          &bth,
	          heap,
	          4,
	          4,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	for( record_index = 0;
	     record_index < 403;
	     record_index++ )
	{
		byte_stream_copy_from_uint32_little_endian(
		 key,
		 record_index );

		byte_stream_copy_from_uint32_little_endian(
		 value,
		 record_index );

		/* The data of the leaf level is allocated for the first record,
		 * that of the first index level when the first leaf array is cut
		 */
		if( ( record_index == 0 )
		 || ( record_index == 402 ) )
		{
			pff_test_malloc_attempts_before_fail = 0;

			result = libpff_write_bth_append_record(
			          bth,
			          key,
			          value,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "pff_test_malloc_attempts_before_fail",
			 pff_test_malloc_attempts_before_fail,
			 -1 );

			PFF_TEST_WRITE_BTH_ASSERT_FAILURE(
			 result,
			 error );

			/* The b-tree-on-heap and the heap are not changed
			 */
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "bth->number_of_records",
			 bth->number_of_records,
			 (uint64_t) record_index );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "bth->level_number_of_records[ 0 ]",
			 bth->level_number_of_records[ 0 ],
			 (uint16_t) record_index );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "heap->first_page->number_of_allocations",
			 heap->first_page->number_of_allocations,
			 1 );
		}
		result = libpff_write_bth_append_record(
		          bth,
		          key,
		          value,
		          &error );

		PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "heap->first_page->number_of_allocations",
	 heap->first_page->number_of_allocations,
	 2 );

	result = libpff_write_bth_finalize(
	          bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "header",
	 memory_compare(
	  &( heap->first_page->data[ 12 ] ),
	  "\xb5\x04\x04\x01\x80\x00\x00\x00",
	  8 ),
	 0 );

	result = libpff_write_bth_free(
	          &bth,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_heap_free(
	          &heap,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_BTH_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( bth != NULL )
	{
		libpff_write_bth_free(
		 &bth,
		 NULL );
	}
	if( heap != NULL )
	{
		libpff_write_heap_free(
		 &heap,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

/* The main program
 * The test file is kept in the directory passed as first argument,
 * without argument the test file is removed
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc,
     char * const argv[] )
#endif
{
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )
#endif

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

#if !defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( argc > 1 )
	{
		pff_test_write_bth_output_directory = argv[ 1 ];
	}
#endif
	PFF_TEST_RUN(
	 "libpff_write_bth_compare_keys",
	 pff_test_write_bth_compare_keys );

	PFF_TEST_RUN(
	 "libpff_write_bth_initialize",
	 pff_test_write_bth_initialize );

	PFF_TEST_RUN(
	 "libpff_write_bth_append_record",
	 pff_test_write_bth_append_record );

	PFF_TEST_RUN(
	 "libpff_write_bth_initialize_first_page",
	 pff_test_write_bth_initialize_first_page );

	PFF_TEST_RUN(
	 "libpff_write_bth_reserve",
	 pff_test_write_bth_reserve );

	PFF_TEST_RUN(
	 "libpff_write_bth_reserve_page_limit",
	 pff_test_write_bth_reserve_page_limit );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_bth_reserve_memory_failure",
	 pff_test_write_bth_reserve_memory_failure );

	PFF_TEST_RUN(
	 "libpff_write_bth_append_record_memory_failure",
	 pff_test_write_bth_append_record_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	PFF_TEST_RUN(
	 "libpff_write_bth_file",
	 pff_test_write_bth_file );

#elif !defined( HAVE_WIDE_SYSTEM_CHARACTER )

	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

