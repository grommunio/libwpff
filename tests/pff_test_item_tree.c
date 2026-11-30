/*
 * Library item_tree type test program
 *
 * Copyright (C) 2008-2026, Joachim Metz <joachim.metz@gmail.com>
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
#include <file_stream.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcdata.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_descriptors_index.h"
#include "../libpff/libpff_index_value.h"
#include "../libpff/libpff_item_descriptor.h"
#include "../libpff/libpff_item_tree.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Tests the libpff_item_tree_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_initialize(
     void )
{
	libcerror_error_t *error        = NULL;
	libpff_item_tree_t *item_tree   = NULL;
	int result                      = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests = 1;
	int number_of_memset_fail_tests = 1;
	int test_number                 = 0;
#endif

	/* Test regular cases
	 */
	result = libpff_item_tree_initialize(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "item_tree",
	 item_tree );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_tree_free(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "item_tree",
	 item_tree );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_item_tree_initialize(
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	item_tree = (libpff_item_tree_t *) 0x12345678UL;

	result = libpff_item_tree_initialize(
	          &item_tree,
	          &error );

	item_tree = NULL;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

#if defined( HAVE_PFF_TEST_MEMORY )

	for( test_number = 0;
	     test_number < number_of_malloc_fail_tests;
	     test_number++ )
	{
		/* Test libpff_item_tree_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_item_tree_initialize(
		          &item_tree,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( item_tree != NULL )
			{
				libpff_item_tree_free(
				 &item_tree,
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
			 "item_tree",
			 item_tree );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
	for( test_number = 0;
	     test_number < number_of_memset_fail_tests;
	     test_number++ )
	{
		/* Test libpff_item_tree_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_item_tree_initialize(
		          &item_tree,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( item_tree != NULL )
			{
				libpff_item_tree_free(
				 &item_tree,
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
			 "item_tree",
			 item_tree );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( item_tree != NULL )
	{
		libpff_item_tree_free(
		 &item_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_item_tree_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_item_tree_free(
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_item_tree_node_free_recovered function
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_node_free_recovered(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_item_tree_node_free_recovered(
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_item_tree_get_tree_node_by_identifier function
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_get_tree_node_by_identifier(
     void )
{
	libcdata_tree_node_t *item_tree_node        = NULL;
	libcdata_tree_node_t *result_item_tree_node = NULL;
	libcerror_error_t *error                    = NULL;
	int result                                  = 0;

	/* Test error cases
	 */
	result = libpff_item_tree_get_tree_node_by_identifier(
	          NULL,
	          0,
	          &result_item_tree_node,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_item_tree_get_tree_node_by_identifier(
	          item_tree_node,
	          0,
	          NULL,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_item_tree_get_sub_node_by_identifier function
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_get_sub_node_by_identifier(
     void )
{
	libcdata_tree_node_t *item_tree_node = NULL;
	libcdata_tree_node_t *sub_node       = NULL;
	libcerror_error_t *error             = NULL;
	int result                           = 0;

	/* Test error cases
	 */
	result = libpff_item_tree_get_sub_node_by_identifier(
	          NULL,
	          0,
	          &sub_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_item_tree_get_sub_node_by_identifier(
	          item_tree_node,
	          0,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* The number of tree nodes of the node table test
 * Which requires the node table to be resized several times
 */
#define PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES	5000

/* Tests the libpff_item_tree_node_table_insert_node and
 * libpff_item_tree_node_table_get_node functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_node_table(
     void )
{
	libcdata_tree_node_t **item_tree_nodes    = NULL;
	libcdata_tree_node_t *item_tree_node      = NULL;
	libcerror_error_t *error                  = NULL;
	libpff_item_descriptor_t *item_descriptor = NULL;
	libpff_item_tree_t *item_tree             = NULL;
	uint32_t item_identifier                  = 0;
	int node_index                            = 0;
	int result                                = 0;

	/* Initialize test
	 */
	result = libpff_item_tree_initialize(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	item_tree_nodes = (libcdata_tree_node_t **) malloc(
	                                             sizeof( libcdata_tree_node_t * ) * PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "item_tree_nodes",
	 item_tree_nodes );

	for( node_index = 0;
	     node_index < PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES;
	     node_index++ )
	{
		item_tree_nodes[ node_index ] = NULL;
	}
	/* Test error cases
	 */
	result = libpff_item_tree_node_table_get_node(
	          item_tree,
	          0,
	          &item_tree_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_item_tree_node_table_insert_node(
	          item_tree,
	          0,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test regular cases
	 * The identifiers of the items of a file are multiples of 32 plus the item type
	 */
	for( node_index = 0;
	     node_index < PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES;
	     node_index++ )
	{
		item_identifier = ( (uint32_t) ( node_index / 2 ) << 5 ) | ( ( ( node_index % 2 ) == 0 ) ? 0x02 : 0x04 );

		result = libpff_item_descriptor_initialize(
		          &item_descriptor,
		          item_identifier,
		          0,
		          0,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcdata_tree_node_initialize(
		          &( item_tree_nodes[ node_index ] ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcdata_tree_node_set_value(
		          item_tree_nodes[ node_index ],
		          (intptr_t *) item_descriptor,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		item_descriptor = NULL;

		result = libpff_item_tree_node_table_insert_node(
		          item_tree,
		          item_identifier,
		          item_tree_nodes[ node_index ],
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_tree->number_of_table_nodes",
	 item_tree->number_of_table_nodes,
	 (uint32_t) PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES );

	/* The node table is at most half full
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_tree->node_table_size",
	 item_tree->node_table_size,
	 (uint32_t) 16384 );

	for( node_index = 0;
	     node_index < PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES;
	     node_index++ )
	{
		item_identifier = ( (uint32_t) ( node_index / 2 ) << 5 ) | ( ( ( node_index % 2 ) == 0 ) ? 0x02 : 0x04 );
		item_tree_node  = NULL;

		result = libpff_item_tree_node_table_get_node(
		          item_tree,
		          item_identifier,
		          &item_tree_node,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( item_tree_node != item_tree_nodes[ node_index ] )
		{
			fprintf(
			 stdout,
			 "%s:%d item_tree_node mismatch\n",
			 __FILE__,
			 __LINE__ );

			goto on_error;
		}

		/* An item that is not in the node table
		 */
		item_tree_node = NULL;

		result = libpff_item_tree_node_table_get_node(
		          item_tree,
		          item_identifier | 0x01,
		          &item_tree_node,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "item_tree_node",
		 item_tree_node );
	}
	/* A tree node that is in the node table is not inserted again
	 */
	result = libpff_item_tree_node_table_insert_node(
	          item_tree,
	          0x02,
	          item_tree_nodes[ 0 ],
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_tree->number_of_table_nodes",
	 item_tree->number_of_table_nodes,
	 (uint32_t) PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES );

	item_tree_node = NULL;

	result = libpff_item_tree_node_table_get_node(
	          item_tree,
	          0x02,
	          &item_tree_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( item_tree_node != item_tree_nodes[ 0 ] )
	{
		fprintf(
		 stdout,
		 "%s:%d item_tree_node mismatch\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}

	/* Test error cases
	 */
	result = libpff_item_tree_node_table_get_node(
	          NULL,
	          0x02,
	          &item_tree_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_item_tree_node_table_get_node(
	          item_tree,
	          0x02,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_item_tree_node_table_insert_node(
	          NULL,
	          0x02,
	          item_tree_nodes[ 0 ],
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Another tree node of an identifier the node table contains makes
	 * the identifier ambiguous: the node table is given up
	 */
	result = libpff_item_tree_node_table_insert_node(
	          item_tree,
	          0x02,
	          item_tree_nodes[ 1 ],
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "item_tree->node_table",
	 item_tree->node_table );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_tree->node_table_size",
	 item_tree->node_table_size,
	 (uint32_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_tree->number_of_table_nodes",
	 item_tree->number_of_table_nodes,
	 (uint32_t) 0 );

	/* Clean up
	 * The tree nodes are not part of the item tree
	 */
	result = libpff_item_tree_free(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( node_index = 0;
	     node_index < PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES;
	     node_index++ )
	{
		result = libcdata_tree_node_free(
		          &( item_tree_nodes[ node_index ] ),
		          (int (*)(intptr_t **, libcerror_error_t **)) &libpff_item_descriptor_free,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	free(
	 item_tree_nodes );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( item_descriptor != NULL )
	{
		libpff_item_descriptor_free(
		 &item_descriptor,
		 NULL );
	}
	if( item_tree != NULL )
	{
		libpff_item_tree_free(
		 &item_tree,
		 NULL );
	}
	if( item_tree_nodes != NULL )
	{
		for( node_index = 0;
		     node_index < PFF_TEST_ITEM_TREE_NUMBER_OF_TABLE_NODES;
		     node_index++ )
		{
			if( item_tree_nodes[ node_index ] != NULL )
			{
				libcdata_tree_node_free(
				 &( item_tree_nodes[ node_index ] ),
				 (int (*)(intptr_t **, libcerror_error_t **)) &libpff_item_descriptor_free,
				 NULL );
			}
		}
		free(
		 item_tree_nodes );
	}
	return( 0 );
}

/* Creates an item tree with a root node for testing
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_create_test_tree(
     libpff_item_tree_t **item_tree,
     int use_node_table )
{
	libcerror_error_t *error                  = NULL;
	libpff_item_descriptor_t *item_descriptor = NULL;
	int result                                = 0;

	result = libpff_item_tree_initialize(
	          item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_initialize(
	          &( ( *item_tree )->root_node ),
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_descriptor_initialize(
	          &item_descriptor,
	          0,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_set_value(
	          ( *item_tree )->root_node,
	          (intptr_t *) item_descriptor,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	item_descriptor = NULL;

	if( use_node_table != 0 )
	{
		result = libpff_item_tree_node_table_insert_node(
		          *item_tree,
		          0,
		          ( *item_tree )->root_node,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "( *item_tree )->node_table",
		 ( *item_tree )->node_table );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( item_descriptor != NULL )
	{
		libpff_item_descriptor_free(
		 &item_descriptor,
		 NULL );
	}
	if( *item_tree != NULL )
	{
		libpff_item_tree_free(
		 item_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests the depth limit of the item tree, with and without the node table
 * An item tree is traversed and freed recursively, hence a chain of descriptors
 * deeper than the maximum recursion depth must be refused when the item tree is created
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_maximum_depth(
     int use_node_table )
{
	libcdata_list_t *orphan_node_list             = NULL;
	libcdata_tree_node_t *parent_node             = NULL;
	libcdata_tree_node_t *root_folder_node        = NULL;
	libcerror_error_t *error                      = NULL;
	libpff_descriptors_index_t *descriptors_index = NULL;
	libpff_index_value_t *index_value             = NULL;
	libpff_item_tree_t *item_tree                 = NULL;
	uint32_t item_identifier                      = 0;
	int number_of_orphan_nodes                    = 0;
	int result                                    = 0;

	/* Initialize test
	 */
	result = pff_test_item_tree_create_test_tree(
	          &item_tree,
	          use_node_table );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_descriptors_index_initialize(
	          &descriptors_index,
	          0,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_value_initialize(
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_list_initialize(
	          &orphan_node_list,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test a chain of descriptors, every one the child of the previous one
	 * The root node has depth 0, a parent at the maximum recursion depth is the last one accepted
	 */
	for( item_identifier = 1;
	     item_identifier <= (uint32_t) LIBPFF_MAXIMUM_ITEM_TREE_RECURSION_DEPTH + 1;
	     item_identifier++ )
	{
		index_value->identifier        = item_identifier;
		index_value->parent_identifier = item_identifier - 1;

		result = libpff_item_tree_create_leaf_node_from_descriptor_index_value(
		          item_tree,
		          NULL,
		          NULL,
		          descriptors_index,
		          index_value,
		          orphan_node_list,
		          &root_folder_node,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* The node table must not have been given up
	 */
	if( use_node_table != 0 )
	{
		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "item_tree->node_table",
		 item_tree->node_table );
	}
	else
	{
		PFF_TEST_ASSERT_IS_NULL(
		 "item_tree->node_table",
		 item_tree->node_table );
	}
	/* Test the descriptor at depth: maximum recursion depth + 2, which must be refused
	 */
	index_value->identifier        = item_identifier;
	index_value->parent_identifier = item_identifier - 1;

	result = libpff_item_tree_create_leaf_node_from_descriptor_index_value(
	          item_tree,
	          NULL,
	          NULL,
	          descriptors_index,
	          index_value,
	          orphan_node_list,
	          &root_folder_node,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Test libpff_item_tree_get_parent_node at and below the maximum recursion depth
	 */
	parent_node = NULL;

	result = libpff_item_tree_get_parent_node(
	          item_tree,
	          (uint32_t) LIBPFF_MAXIMUM_ITEM_TREE_RECURSION_DEPTH,
	          &parent_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "parent_node",
	 parent_node );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	parent_node = NULL;

	result = libpff_item_tree_get_parent_node(
	          item_tree,
	          (uint32_t) LIBPFF_MAXIMUM_ITEM_TREE_RECURSION_DEPTH + 1,
	          &parent_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "parent_node",
	 parent_node );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* A descriptor directly below the root node is still accepted
	 */
	index_value->identifier        = 0x8000;
	index_value->parent_identifier = 0;

	result = libpff_item_tree_create_leaf_node_from_descriptor_index_value(
	          item_tree,
	          NULL,
	          NULL,
	          descriptors_index,
	          index_value,
	          orphan_node_list,
	          &root_folder_node,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_list_get_number_of_elements(
	          orphan_node_list,
	          &number_of_orphan_nodes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_orphan_nodes",
	 number_of_orphan_nodes,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "root_folder_node",
	 root_folder_node );

	/* Test error cases
	 */
	result = libpff_item_tree_get_parent_node(
	          NULL,
	          1,
	          &parent_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_item_tree_get_parent_node(
	          item_tree,
	          1,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* Clean up
	 */
	result = libcdata_list_free(
	          &orphan_node_list,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_value_free(
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_descriptors_index_free(
	          &descriptors_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_tree_free(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( orphan_node_list != NULL )
	{
		libcdata_list_free(
		 &orphan_node_list,
		 NULL,
		 NULL );
	}
	if( index_value != NULL )
	{
		libpff_index_value_free(
		 &index_value,
		 NULL );
	}
	if( descriptors_index != NULL )
	{
		libpff_descriptors_index_free(
		 &descriptors_index,
		 NULL );
	}
	if( item_tree != NULL )
	{
		libpff_item_tree_free(
		 &item_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests an item tree of a descriptor index that contains a descriptor
 * identifier more than once, which only a corrupted file does
 * The sub items of such an identifier must be added to the first of its
 * tree nodes in the order of the item tree, with and without the node table
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_duplicate_identifier(
     int use_node_table )
{
	libcdata_list_t *orphan_node_list             = NULL;
	libcdata_tree_node_t *folder_node             = NULL;
	libcdata_tree_node_t *parent_node             = NULL;
	libcdata_tree_node_t *root_folder_node        = NULL;
	libcdata_tree_node_t *stray_node              = NULL;
	libcdata_tree_node_t *sub_node                = NULL;
	libcerror_error_t *error                      = NULL;
	libpff_descriptors_index_t *descriptors_index = NULL;
	libpff_index_value_t *index_value             = NULL;
	libpff_item_descriptor_t *item_descriptor     = NULL;
	libpff_item_tree_t *item_tree                 = NULL;
	int descriptor_index                          = 0;
	int number_of_sub_nodes                       = 0;
	int result                                    = 0;

	/* The descriptors in the order they are provided: a folder, a stray
	 * descriptor that has the identifier of a sub folder and is stored
	 * before it, the sub folder and a message in the sub folder
	 */
	uint32_t descriptors[ 4 ][ 2 ] = {
		{ 0x00000100UL, 0x00000000UL },
		{ 0x00008222UL, 0x00000000UL },
		{ 0x00008222UL, 0x00000100UL },
		{ 0x00200044UL, 0x00008222UL } };

	/* Initialize test
	 */
	result = pff_test_item_tree_create_test_tree(
	          &item_tree,
	          use_node_table );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_descriptors_index_initialize(
	          &descriptors_index,
	          0,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_value_initialize(
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_list_initialize(
	          &orphan_node_list,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( descriptor_index = 0;
	     descriptor_index < 4;
	     descriptor_index++ )
	{
		index_value->identifier        = descriptors[ descriptor_index ][ 0 ];
		index_value->parent_identifier = descriptors[ descriptor_index ][ 1 ];

		result = libpff_item_tree_create_leaf_node_from_descriptor_index_value(
		          item_tree,
		          NULL,
		          NULL,
		          descriptors_index,
		          index_value,
		          orphan_node_list,
		          &root_folder_node,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* The node table must have been given up
	 */
	PFF_TEST_ASSERT_IS_NULL(
	 "item_tree->node_table",
	 item_tree->node_table );

	/* The folder is the first and the stray descriptor the second sub node of the root node
	 */
	result = libcdata_tree_node_get_number_of_sub_nodes(
	          item_tree->root_node,
	          &number_of_sub_nodes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_nodes",
	 number_of_sub_nodes,
	 2 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_sub_node_by_index(
	          item_tree->root_node,
	          0,
	          &parent_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "parent_node",
	 parent_node );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_sub_node_by_index(
	          item_tree->root_node,
	          1,
	          &stray_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "stray_node",
	 stray_node );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_value(
	          stray_node,
	          (intptr_t **) &item_descriptor,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "item_descriptor",
	 item_descriptor );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_descriptor->descriptor_identifier",
	 item_descriptor->descriptor_identifier,
	 (uint32_t) 0x00008222UL );

	/* The message is the sub node of the sub folder, not of the stray descriptor
	 */
	result = libcdata_tree_node_get_number_of_sub_nodes(
	          stray_node,
	          &number_of_sub_nodes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_nodes",
	 number_of_sub_nodes,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_sub_node_by_index(
	          parent_node,
	          0,
	          &folder_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_node",
	 folder_node );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_number_of_sub_nodes(
	          folder_node,
	          &number_of_sub_nodes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_nodes",
	 number_of_sub_nodes,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_sub_node_by_index(
	          folder_node,
	          0,
	          &sub_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "sub_node",
	 sub_node );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	item_descriptor = NULL;

	result = libcdata_tree_node_get_value(
	          sub_node,
	          (intptr_t **) &item_descriptor,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "item_descriptor",
	 item_descriptor );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "item_descriptor->descriptor_identifier",
	 item_descriptor->descriptor_identifier,
	 (uint32_t) 0x00200044UL );

	/* The parent node of a sub item is the same with and without the node table
	 */
	sub_node = NULL;

	result = libpff_item_tree_get_parent_node(
	          item_tree,
	          0x00008222UL,
	          &sub_node,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( sub_node != folder_node )
	{
		fprintf(
		 stdout,
		 "%s:%d parent node mismatch\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}
	PFF_TEST_ASSERT_IS_NULL(
	 "root_folder_node",
	 root_folder_node );

	/* Clean up
	 */
	result = libcdata_list_free(
	          &orphan_node_list,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_value_free(
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_descriptors_index_free(
	          &descriptors_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_tree_free(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( orphan_node_list != NULL )
	{
		libcdata_list_free(
		 &orphan_node_list,
		 NULL,
		 NULL );
	}
	if( index_value != NULL )
	{
		libpff_index_value_free(
		 &index_value,
		 NULL );
	}
	if( descriptors_index != NULL )
	{
		libpff_descriptors_index_free(
		 &descriptors_index,
		 NULL );
	}
	if( item_tree != NULL )
	{
		libpff_item_tree_free(
		 &item_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests a descriptor identifier that is not unique with the node table
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_duplicate_identifier_with_node_table(
     void )
{
	return( pff_test_item_tree_duplicate_identifier(
	         1 ) );
}

/* Tests a descriptor identifier that is not unique without the node table
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_duplicate_identifier_without_node_table(
     void )
{
	return( pff_test_item_tree_duplicate_identifier(
	         0 ) );
}

/* Tests the depth limit of the item tree with the node table
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_maximum_depth_with_node_table(
     void )
{
	return( pff_test_item_tree_maximum_depth(
	         1 ) );
}

/* Tests the depth limit of the item tree without the node table
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_maximum_depth_without_node_table(
     void )
{
	return( pff_test_item_tree_maximum_depth(
	         0 ) );
}

/* The number of descriptors of the node table fallback test
 * and the maximum number of slots of the node table in this test
 */
#define PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS	3000
#define PFF_TEST_ITEM_TREE_FALLBACK_MAXIMUM_NODE_TABLE_SIZE	2048

/* Tests the creation of an item tree where the node table is given up,
 * because it would exceed its maximum size, and the item tree is searched instead
 * Returns 1 if successful or 0 if not
 */
int pff_test_item_tree_node_table_fallback(
     void )
{
	libcdata_list_t *orphan_node_list             = NULL;
	libcdata_tree_node_t *item_tree_node          = NULL;
	libcdata_tree_node_t *parent_node             = NULL;
	libcdata_tree_node_t *root_folder_node        = NULL;
	libcerror_error_t *error                      = NULL;
	libpff_descriptors_index_t *descriptors_index = NULL;
	libpff_index_value_t *index_value             = NULL;
	libpff_item_descriptor_t *item_descriptor     = NULL;
	libpff_item_tree_t *item_tree                 = NULL;
	uint32_t item_identifier                      = 0;
	uint32_t node_table_size                      = 0;
	int number_of_orphan_nodes                    = 0;
	int number_of_sub_nodes                       = 0;
	int result                                    = 0;

	/* Initialize test
	 */
	result = pff_test_item_tree_create_test_tree(
	          &item_tree,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "item_tree->maximum_node_table_size",
	 (int) item_tree->maximum_node_table_size,
	 0 );

	item_tree->maximum_node_table_size = PFF_TEST_ITEM_TREE_FALLBACK_MAXIMUM_NODE_TABLE_SIZE;

	result = libpff_descriptors_index_initialize(
	          &descriptors_index,
	          0,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_value_initialize(
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_list_initialize(
	          &orphan_node_list,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The parent of descriptor n is descriptor n / 2
	 * The node table is at most half full: with the root node it holds
	 * maximum size / 2 tree nodes when it is given up
	 */
	for( item_identifier = 1;
	     item_identifier <= PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS;
	     item_identifier++ )
	{
		index_value->identifier        = item_identifier;
		index_value->parent_identifier = item_identifier / 2;

		result = libpff_item_tree_create_leaf_node_from_descriptor_index_value(
		          item_tree,
		          NULL,
		          NULL,
		          descriptors_index,
		          index_value,
		          orphan_node_list,
		          &root_folder_node,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( item_identifier < ( PFF_TEST_ITEM_TREE_FALLBACK_MAXIMUM_NODE_TABLE_SIZE / 2 ) )
		{
			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "item_tree->node_table",
			 item_tree->node_table );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "item_tree->number_of_table_nodes",
			 item_tree->number_of_table_nodes,
			 item_identifier + 1 );

			if( item_tree->node_table_size > node_table_size )
			{
				node_table_size = item_tree->node_table_size;
			}
		}
		else
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "item_tree->node_table",
			 item_tree->node_table );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "item_tree->node_table_size",
			 item_tree->node_table_size,
			 (uint32_t) 0 );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "item_tree->number_of_table_nodes",
			 item_tree->number_of_table_nodes,
			 (uint32_t) 0 );
		}
	}
	/* The node table has been resized up to its maximum size before it was given up
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "node_table_size",
	 node_table_size,
	 (uint32_t) PFF_TEST_ITEM_TREE_FALLBACK_MAXIMUM_NODE_TABLE_SIZE );

	result = libcdata_list_get_number_of_elements(
	          orphan_node_list,
	          &number_of_orphan_nodes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_orphan_nodes",
	 number_of_orphan_nodes,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Every descriptor is in the item tree, below its parent
	 */
	for( item_identifier = 1;
	     item_identifier <= PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS;
	     item_identifier++ )
	{
		item_tree_node = NULL;

		result = libpff_item_tree_get_tree_node_by_identifier(
		          item_tree->root_node,
		          item_identifier,
		          &item_tree_node,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "item_tree_node",
		 item_tree_node );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcdata_tree_node_get_parent_node(
		          item_tree_node,
		          &parent_node,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "parent_node",
		 parent_node );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libcdata_tree_node_get_value(
		          parent_node,
		          (intptr_t **) &item_descriptor,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "item_descriptor",
		 item_descriptor );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "item_descriptor->descriptor_identifier",
		 item_descriptor->descriptor_identifier,
		 item_identifier / 2 );

		result = libcdata_tree_node_get_number_of_sub_nodes(
		          item_tree_node,
		          &number_of_sub_nodes,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( ( ( item_identifier * 2 ) + 1 ) <= PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_sub_nodes",
			 number_of_sub_nodes,
			 2 );
		}
		else if( ( item_identifier * 2 ) <= PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_sub_nodes",
			 number_of_sub_nodes,
			 1 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_sub_nodes",
			 number_of_sub_nodes,
			 0 );
		}
	}
	item_descriptor = NULL;

	/* A descriptor that already is in the item tree is not added again
	 */
	index_value->identifier        = PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS;
	index_value->parent_identifier = PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS / 2;

	result = libpff_item_tree_create_leaf_node_from_descriptor_index_value(
	          item_tree,
	          NULL,
	          NULL,
	          descriptors_index,
	          index_value,
	          orphan_node_list,
	          &root_folder_node,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	item_tree_node = NULL;

	result = libpff_item_tree_get_tree_node_by_identifier(
	          item_tree->root_node,
	          PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS / 2,
	          &item_tree_node,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libcdata_tree_node_get_number_of_sub_nodes(
	          item_tree_node,
	          &number_of_sub_nodes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_nodes",
	 number_of_sub_nodes,
	 ( PFF_TEST_ITEM_TREE_FALLBACK_NUMBER_OF_DESCRIPTORS % 2 ) + 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = libcdata_list_free(
	          &orphan_node_list,
	          NULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_value_free(
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_descriptors_index_free(
	          &descriptors_index,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_tree_free(
	          &item_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( orphan_node_list != NULL )
	{
		libcdata_list_free(
		 &orphan_node_list,
		 NULL,
		 NULL );
	}
	if( index_value != NULL )
	{
		libpff_index_value_free(
		 &index_value,
		 NULL );
	}
	if( descriptors_index != NULL )
	{
		libpff_descriptors_index_free(
		 &descriptors_index,
		 NULL );
	}
	if( item_tree != NULL )
	{
		libpff_item_tree_free(
		 &item_tree,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#endif
{
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

	PFF_TEST_RUN(
	 "libpff_item_tree_initialize",
	 pff_test_item_tree_initialize );

	PFF_TEST_RUN(
	 "libpff_item_tree_free",
	 pff_test_item_tree_free );

	PFF_TEST_RUN(
	 "libpff_item_tree_node_free_recovered",
	 pff_test_item_tree_node_free_recovered );

	PFF_TEST_RUN(
	 "libpff_item_tree_get_tree_node_by_identifier",
	 pff_test_item_tree_get_tree_node_by_identifier );

	PFF_TEST_RUN(
	 "libpff_item_tree_get_sub_node_by_identifier",
	 pff_test_item_tree_get_sub_node_by_identifier );

	PFF_TEST_RUN(
	 "libpff_item_tree_node_table",
	 pff_test_item_tree_node_table );

	PFF_TEST_RUN(
	 "libpff_item_tree_get_parent_node with node table",
	 pff_test_item_tree_maximum_depth_with_node_table );

	PFF_TEST_RUN(
	 "libpff_item_tree_get_parent_node without node table",
	 pff_test_item_tree_maximum_depth_without_node_table );

	PFF_TEST_RUN(
	 "libpff_item_tree_get_parent_node of duplicate identifier with node table",
	 pff_test_item_tree_duplicate_identifier_with_node_table );

	PFF_TEST_RUN(
	 "libpff_item_tree_get_parent_node of duplicate identifier without node table",
	 pff_test_item_tree_duplicate_identifier_without_node_table );

	PFF_TEST_RUN(
	 "libpff_item_tree_node_table_fallback",
	 pff_test_item_tree_node_table_fallback );

	/* TODO: add tests for libpff_item_tree_append_identifier */

	/* TODO: add tests for libpff_item_tree_create */

	/* TODO: add tests for libpff_item_tree_create_node_from_descriptor_index_node */

	/* TODO: add tests for libpff_item_tree_create_leaf_node_from_descriptor_index_value */

	/* TODO: add tests for libpff_item_tree_get_node_by_identifier */

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

