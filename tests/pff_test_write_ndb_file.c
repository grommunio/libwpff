/*
 * Library write node database (NDB) layer file test program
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
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_data_block.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_descriptors_index.h"
#include "../libpff/libpff_file_header.h"
#include "../libpff/libpff_index_value.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_local_descriptor_value.h"
#include "../libpff/libpff_local_descriptors.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_data_tree.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_sub_node_tree.h"
#include "../libpff/libpff_write_transaction.h"
#include "../libpff/pff_density_list.h"
#include "../libpff/pff_file_header.h"

/* The number of (top-level) nodes of the test file
 * Every second node is rolled back
 */
#define PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES			2000

/* The nodes with the largest data, a sub nodes tree with a branch node and
 * their rolled back counterparts
 */
#define PFF_TEST_WRITE_NDB_FILE_LARGE_NODE			1000
#define PFF_TEST_WRITE_NDB_FILE_LARGE_NODE_DATA_SIZE		20971520UL
#define PFF_TEST_WRITE_NDB_FILE_LARGE_ROLLED_BACK_NODE		501
#define PFF_TEST_WRITE_NDB_FILE_LARGE_ROLLED_BACK_DATA_SIZE	9000000UL
#define PFF_TEST_WRITE_NDB_FILE_BRANCH_NODE			600
#define PFF_TEST_WRITE_NDB_FILE_BRANCH_ROLLED_BACK_NODE		605

/* The descriptor identifier used to read data
 * The read functions do not test if the data of a descriptor
 * of this type needs to be decrypted
 */
#define PFF_TEST_WRITE_NDB_FILE_DESCRIPTOR_IDENTIFIER		0x0000041fUL

#define PFF_TEST_WRITE_NDB_FILE_BUFFER_SIZE			65536

#define PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_ndb_file_node pff_test_write_ndb_file_node_t;

struct pff_test_write_ndb_file_node
{
	/* The (node) identifier
	 */
	uint32_t identifier;

	/* The parent (node) identifier
	 */
	uint32_t parent_identifier;

	/* The data (block) identifier
	 */
	uint64_t data_identifier;

	/* The sub nodes (block) identifier
	 */
	uint64_t sub_nodes_identifier;

	/* The data size
	 */
	uint64_t data_size;

	/* The (node) identifiers of the sub nodes
	 */
	uint32_t *sub_node_identifiers;

	/* The number of sub nodes
	 */
	int number_of_sub_nodes;

	/* The (node) identifiers of the sub nodes of the first sub node
	 */
	uint32_t nested_identifiers[ 2 ];

	/* The number of sub nodes of the first sub node
	 */
	int number_of_nested_sub_nodes;

	/* Value to indicate the node was added, not rolled back
	 */
	uint8_t is_committed;
};

/* The data sizes of the nodes
 */
uint32_t pff_test_write_ndb_file_data_sizes[ 17 ] = {
	1, 2, 47, 48, 49, 100, 1000, 3000, 8176, 8177, 8200, 16352, 16353, 20000, 70000, 0, 5000 };

/* The directory to keep the test files in or NULL if the test files should be removed
 */
const char *pff_test_write_ndb_file_output_directory = NULL;

/* Updates a FNV-1a 64-bit hash with data
 * Returns the updated hash
 */
uint64_t pff_test_write_ndb_file_hash_update(
          uint64_t hash,
          const uint8_t *data,
          size_t data_size )
{
	size_t data_offset = 0;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		hash ^= data[ data_offset ];
		hash *= 0x00000100000001b3ULL;
	}
	return( hash );
}

/* Fills a buffer with the test data found at a specific offset of the data (stream)
 * identified by the seed
 */
void pff_test_write_ndb_file_fill_data(
      uint8_t *data,
      size_t data_size,
      uint64_t seed,
      uint64_t stream_offset )
{
	size_t data_offset = 0;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		data[ data_offset ] = (uint8_t) ( ( seed * 131 ) + ( stream_offset * 31 ) + ( stream_offset >> 7 ) + ( ( stream_offset >> 13 ) * 5 ) + 1 );

		stream_offset++;
	}
}

/* Determines the hash of the test data identified by the seed
 * Returns the hash
 */
uint64_t pff_test_write_ndb_file_get_data_hash(
          uint64_t seed,
          uint64_t data_size )
{
	uint8_t buffer[ 4096 ];

	uint64_t data_hash   = 0xcbf29ce484222325ULL;
	uint64_t data_offset = 0;
	size_t read_size     = 0;

	while( data_offset < data_size )
	{
		read_size = sizeof( buffer );

		if( (uint64_t) read_size > ( data_size - data_offset ) )
		{
			read_size = (size_t) ( data_size - data_offset );
		}
		pff_test_write_ndb_file_fill_data(
		 buffer,
		 read_size,
		 seed,
		 data_offset );

		data_hash = pff_test_write_ndb_file_hash_update(
		             data_hash,
		             buffer,
		             read_size );

		data_offset += read_size;
	}
	return( data_hash );
}

/* Determines the data size of a specific node
 * Returns the data size
 */
uint64_t pff_test_write_ndb_file_get_node_data_size(
          int node_index )
{
	if( node_index == PFF_TEST_WRITE_NDB_FILE_LARGE_NODE )
	{
		return( PFF_TEST_WRITE_NDB_FILE_LARGE_NODE_DATA_SIZE );
	}
	if( node_index == PFF_TEST_WRITE_NDB_FILE_LARGE_ROLLED_BACK_NODE )
	{
		return( PFF_TEST_WRITE_NDB_FILE_LARGE_ROLLED_BACK_DATA_SIZE );
	}
	return( (uint64_t) pff_test_write_ndb_file_data_sizes[ node_index % 17 ] );
}

/* Determines the number of sub nodes of a specific node
 * Returns the number of sub nodes
 */
int pff_test_write_ndb_file_get_number_of_sub_nodes(
     int node_index )
{
	if( node_index == PFF_TEST_WRITE_NDB_FILE_BRANCH_NODE )
	{
		return( 400 );
	}
	if( node_index == PFF_TEST_WRITE_NDB_FILE_BRANCH_ROLLED_BACK_NODE )
	{
		return( 345 );
	}
	if( ( node_index % 5 ) != 0 )
	{
		return( 0 );
	}
	return( 1 + ( node_index % 7 ) );
}

/* Determines the data size of a specific sub node
 * Returns the data size
 */
uint64_t pff_test_write_ndb_file_get_sub_node_data_size(
          int node_index,
          int sub_node_index )
{
	if( ( sub_node_index == 0 )
	 && ( ( node_index % 10 ) == 0 ) )
	{
		return( 20000 );
	}
	return( (uint64_t) 1 + ( ( ( node_index * 131 ) + ( sub_node_index * 977 ) ) % 9000 ) );
}

/* Determines the seed of the data of a specific sub node
 * Returns the seed
 */
uint64_t pff_test_write_ndb_file_get_sub_node_seed(
          uint32_t node_identifier,
          uint32_t sub_node_identifier )
{
	return( ( (uint64_t) node_identifier * 1000003 ) + sub_node_identifier );
}

/* Writes the test data identified by the seed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_write_data(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     uint64_t seed,
     uint64_t data_size,
     uint64_t *data_identifier )
{
	uint8_t buffer[ 4096 ];

	libcerror_error_t *error             = NULL;
	libpff_write_data_tree_t *data_tree  = NULL;
	uint64_t data_offset                 = 0;
	uint64_t written_data_size           = 0;
	size_t write_size                    = 0;
	ssize_t write_count                  = 0;
	int result                           = 0;

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          ndb,
	          transaction,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	while( data_offset < data_size )
	{
		write_size = sizeof( buffer );

		if( (uint64_t) write_size > ( data_size - data_offset ) )
		{
			write_size = (size_t) ( data_size - data_offset );
		}
		pff_test_write_ndb_file_fill_data(
		 buffer,
		 write_size,
		 seed,
		 data_offset );

		write_count = libpff_write_data_tree_write_buffer(
		               data_tree,
		               buffer,
		               write_size,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) write_size );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		data_offset += write_size;
	}
	result = libpff_write_data_tree_finalize(
	          data_tree,
	          data_identifier,
	          &written_data_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "written_data_size",
	 written_data_size,
	 data_size );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	return( 0 );
}

/* Writes the sub nodes of a specific node
 * The first sub node of every tenth node has 2 sub nodes of its own
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_write_sub_nodes(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     pff_test_write_ndb_file_node_t *node,
     int node_index )
{
	libcerror_error_t *error                              = NULL;
	libpff_write_sub_node_tree_t *nested_sub_node_tree    = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree           = NULL;
	uint64_t data_identifier                              = 0;
	uint64_t nested_sub_nodes_identifier                  = 0;
	int nested_index                                      = 0;
	int result                                            = 0;
	int sub_node_index                                    = 0;

	node->number_of_sub_nodes = pff_test_write_ndb_file_get_number_of_sub_nodes(
	                             node_index );

	if( node->number_of_sub_nodes == 0 )
	{
		return( 1 );
	}
	node->sub_node_identifiers = (uint32_t *) memory_allocate(
	                                           sizeof( uint32_t ) * node->number_of_sub_nodes );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "node->sub_node_identifiers",
	 node->sub_node_identifiers );

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	for( sub_node_index = 0;
	     sub_node_index < node->number_of_sub_nodes;
	     sub_node_index++ )
	{
		/* The identifiers of sub nodes are allocated using the counters of the file header
		 */
		result = libpff_write_ndb_allocate_node_identifier(
		          ndb,
		          (uint8_t) ( ( ( sub_node_index % 3 ) == 0 ) ? LIBPFF_NODE_IDENTIFIER_TYPE_ATTACHMENT : LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE ),
		          &( node->sub_node_identifiers[ sub_node_index ] ),
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		nested_sub_nodes_identifier = 0;

		if( ( sub_node_index == 0 )
		 && ( ( node_index % 10 ) == 0 ) )
		{
			result = libpff_write_sub_node_tree_initialize(
			          &nested_sub_node_tree,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			for( nested_index = 0;
			     nested_index < 2;
			     nested_index++ )
			{
				result = libpff_write_ndb_allocate_node_identifier(
				          ndb,
				          LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
				          &( node->nested_identifiers[ nested_index ] ),
				          &error );

				PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
				 result,
				 error );

				result = pff_test_write_ndb_file_write_data(
				          ndb,
				          transaction,
				          pff_test_write_ndb_file_get_sub_node_seed(
				           node->sub_node_identifiers[ 0 ],
				           node->nested_identifiers[ nested_index ] ),
				          ( nested_index == 0 ) ? 100 : 8177,
				          &data_identifier );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				result = libpff_write_sub_node_tree_append(
				          nested_sub_node_tree,
				          node->nested_identifiers[ nested_index ],
				          data_identifier,
				          0,
				          0,
				          &error );

				PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
				 result,
				 error );
			}
			result = libpff_write_sub_node_tree_write(
			          nested_sub_node_tree,
			          ndb,
			          transaction,
			          &nested_sub_nodes_identifier,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_sub_node_tree_free(
			          &nested_sub_node_tree,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			node->number_of_nested_sub_nodes = 2;
		}
		result = pff_test_write_ndb_file_write_data(
		          ndb,
		          transaction,
		          pff_test_write_ndb_file_get_sub_node_seed(
		           node->identifier,
		           node->sub_node_identifiers[ sub_node_index ] ),
		          pff_test_write_ndb_file_get_sub_node_data_size(
		           node_index,
		           sub_node_index ),
		          &data_identifier );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_sub_node_tree_append(
		          sub_node_tree,
		          node->sub_node_identifiers[ sub_node_index ],
		          data_identifier,
		          nested_sub_nodes_identifier,
		          0,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          transaction,
	          &( node->sub_nodes_identifier ),
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( nested_sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &nested_sub_node_tree,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	return( 0 );
}

/* Writes the nodes
 * The nodes are written in pairs of which the blocks are interleaved,
 * the first node of a pair is added and the second one is rolled back
 * Finally 2 nodes with a low identifier are added
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_write_nodes(
     libpff_write_ndb_t *ndb,
     pff_test_write_ndb_file_node_t *nodes,
     int number_of_nodes )
{
	uint8_t buffer[ 4096 ];

	libpff_write_data_tree_t *data_trees[ 2 ]      = { NULL, NULL };
	libpff_write_transaction_t *transactions[ 2 ]  = { NULL, NULL };
	uint64_t data_offsets[ 2 ]                     = { 0, 0 };
	uint32_t fixed_identifiers[ 2 ]                = { 0x00000122UL, 0x00000061UL };

	libcerror_error_t *error                       = NULL;
	pff_test_write_ndb_file_node_t *node           = NULL;
	uint64_t written_data_size                     = 0;
	size_t write_size                              = 0;
	ssize_t write_count                            = 0;
	uint32_t parent_identifier                     = 0;
	uint32_t unique_value                          = 0;
	int node_index                                 = 0;
	int pair_index                                 = 0;
	int result                                     = 0;

	for( node_index = 0;
	     node_index < ( number_of_nodes - 2 );
	     node_index += 2 )
	{
		for( pair_index = 0;
		     pair_index < 2;
		     pair_index++ )
		{
			node = &( nodes[ node_index + pair_index ] );

			node->data_size         = pff_test_write_ndb_file_get_node_data_size(
			                           node_index + pair_index );
			node->parent_identifier = parent_identifier;

			switch( ( node_index / 2 ) % 4 )
			{
				case 0:
					result = libpff_write_ndb_allocate_node_identifier(
					          ndb,
					          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
					          &( node->identifier ),
					          &error );
					break;

				case 1:
					result = libpff_write_ndb_allocate_node_identifier(
					          ndb,
					          LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT,
					          &( node->identifier ),
					          &error );
					break;

				case 2:
					result = libpff_write_ndb_allocate_folder_identifier(
					          ndb,
					          &( node->identifier ),
					          &error );
					break;

				default:
					result = libpff_write_ndb_allocate_node_identifier(
					          ndb,
					          LIBPFF_NODE_IDENTIFIER_TYPE_SEARCH_FOLDER,
					          &( node->identifier ),
					          &error );
					break;
			}
			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_transaction_initialize(
			          &( transactions[ pair_index ] ),
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_data_tree_initialize(
			          &( data_trees[ pair_index ] ),
			          ndb,
			          transactions[ pair_index ],
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			data_offsets[ pair_index ] = 0;
		}
		/* Write the data of both nodes in turns
		 */
		while( ( data_offsets[ 0 ] < nodes[ node_index ].data_size )
		    || ( data_offsets[ 1 ] < nodes[ node_index + 1 ].data_size ) )
		{
			for( pair_index = 0;
			     pair_index < 2;
			     pair_index++ )
			{
				node = &( nodes[ node_index + pair_index ] );

				if( data_offsets[ pair_index ] >= node->data_size )
				{
					continue;
				}
				write_size = sizeof( buffer );

				if( (uint64_t) write_size > ( node->data_size - data_offsets[ pair_index ] ) )
				{
					write_size = (size_t) ( node->data_size - data_offsets[ pair_index ] );
				}
				pff_test_write_ndb_file_fill_data(
				 buffer,
				 write_size,
				 (uint64_t) node->identifier,
				 data_offsets[ pair_index ] );

				write_count = libpff_write_data_tree_write_buffer(
				               data_trees[ pair_index ],
				               buffer,
				               write_size,
				               &error );

				PFF_TEST_ASSERT_EQUAL_SSIZE(
				 "write_count",
				 write_count,
				 (ssize_t) write_size );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				data_offsets[ pair_index ] += write_size;
			}
		}
		for( pair_index = 0;
		     pair_index < 2;
		     pair_index++ )
		{
			node = &( nodes[ node_index + pair_index ] );

			result = libpff_write_data_tree_finalize(
			          data_trees[ pair_index ],
			          &( node->data_identifier ),
			          &written_data_size,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "written_data_size",
			 written_data_size,
			 node->data_size );

			result = libpff_write_data_tree_free(
			          &( data_trees[ pair_index ] ),
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			result = pff_test_write_ndb_file_write_sub_nodes(
			          ndb,
			          transactions[ pair_index ],
			          node,
			          node_index + pair_index );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		/* The first node is added, its blocks are permanent
		 */
		node = &( nodes[ node_index ] );

		result = libpff_write_ndb_get_unique_value(
		          ndb,
		          &unique_value,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "unique_value",
		 unique_value,
		 (uint32_t) ( ( node_index / 2 ) + 1 ) );

		result = libpff_write_ndb_add_node(
		          ndb,
		          node->identifier,
		          node->parent_identifier,
		          node->data_identifier,
		          node->sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		node->is_committed = 1;

		if( ( node->identifier & 0x1f ) == LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER )
		{
			parent_identifier = node->identifier;
		}
		/* The second node is rolled back
		 */
		result = libpff_write_ndb_rollback(
		          ndb,
		          transactions[ 1 ],
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		for( pair_index = 0;
		     pair_index < 2;
		     pair_index++ )
		{
			result = libpff_write_transaction_free(
			          &( transactions[ pair_index ] ),
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	/* The nodes with a low identifier require the node index to be sorted
	 */
	for( pair_index = 0;
	     pair_index < 2;
	     pair_index++ )
	{
		node = &( nodes[ node_index ] );

		node->identifier = fixed_identifiers[ pair_index ];
		node->data_size  = (uint64_t) 300 + pair_index;

		result = pff_test_write_ndb_file_write_data(
		          ndb,
		          NULL,
		          (uint64_t) node->identifier,
		          node->data_size,
		          &( node->data_identifier ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_ndb_add_node(
		          ndb,
		          node->identifier,
		          node->parent_identifier,
		          node->data_identifier,
		          0,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		node->is_committed = 1;

		node_index++;
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	for( pair_index = 0;
	     pair_index < 2;
	     pair_index++ )
	{
		if( data_trees[ pair_index ] != NULL )
		{
			libpff_write_data_tree_free(
			 &( data_trees[ pair_index ] ),
			 NULL );
		}
		if( transactions[ pair_index ] != NULL )
		{
			libpff_write_transaction_free(
			 &( transactions[ pair_index ] ),
			 NULL );
		}
	}
	return( 0 );
}

/* Reads the data of a data identifier using the read functions of the library
 * and compares it with the test data identified by the seed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_check_data(
     libpff_io_handle_t *io_handle,
     libbfio_handle_t *file_io_handle,
     libpff_offsets_index_t *offsets_index,
     uint64_t data_identifier,
     uint64_t seed,
     uint64_t expected_data_size )
{
	libcerror_error_t *error                 = NULL;
	libfcache_cache_t *descriptor_data_cache = NULL;
	libfdata_list_t *descriptor_data_list    = NULL;
	libpff_data_block_t *data_block          = NULL;
	libpff_table_t *table                    = NULL;
	uint64_t data_hash                       = 0xcbf29ce484222325ULL;
	uint64_t data_size                       = 0;
	int element_index                        = 0;
	int number_of_elements                   = 0;
	int result                               = 0;

	if( expected_data_size == 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_identifier",
		 data_identifier,
		 (uint64_t) 0 );

		return( 1 );
	}
	result = libpff_table_initialize(
	          &table,
	          PFF_TEST_WRITE_NDB_FILE_DESCRIPTOR_IDENTIFIER,
	          data_identifier,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_read_descriptor_data_list(
	          table,
	          io_handle,
	          file_io_handle,
	          offsets_index,
	          PFF_TEST_WRITE_NDB_FILE_DESCRIPTOR_IDENTIFIER,
	          data_identifier,
	          0,
	          0,
	          &descriptor_data_list,
	          &descriptor_data_cache,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libfdata_list_get_number_of_elements(
	          descriptor_data_list,
	          &number_of_elements,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	for( element_index = 0;
	     element_index < number_of_elements;
	     element_index++ )
	{
		result = libfdata_list_get_element_value_by_index(
		          descriptor_data_list,
		          (intptr_t *) file_io_handle,
		          (libfdata_cache_t *) descriptor_data_cache,
		          element_index,
		          (intptr_t **) &data_block,
		          0,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block",
		 data_block );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block->data",
		 data_block->data );

		data_hash = pff_test_write_ndb_file_hash_update(
		             data_hash,
		             data_block->data,
		             (size_t) data_block->uncompressed_data_size );

		data_size += data_block->uncompressed_data_size;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 expected_data_size );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_hash",
	 data_hash,
	 pff_test_write_ndb_file_get_data_hash(
	  seed,
	  expected_data_size ) );

	result = libfcache_cache_free(
	          &descriptor_data_cache,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libfdata_list_free(
	          &descriptor_data_list,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_free(
	          &table,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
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
	if( descriptor_data_cache != NULL )
	{
		libfcache_cache_free(
		 &descriptor_data_cache,
		 NULL );
	}
	if( descriptor_data_list != NULL )
	{
		libfdata_list_free(
		 &descriptor_data_list,
		 NULL );
	}
	if( table != NULL )
	{
		libpff_table_free(
		 &table,
		 NULL );
	}
	return( 0 );
}

/* Checks the sub nodes of a node using the read functions of the library
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_check_sub_nodes(
     libpff_io_handle_t *io_handle,
     libbfio_handle_t *file_io_handle,
     libpff_offsets_index_t *offsets_index,
     pff_test_write_ndb_file_node_t *node,
     int node_index )
{
	libcerror_error_t *error                                = NULL;
	libpff_local_descriptor_value_t *local_descriptor_value = NULL;
	libpff_local_descriptors_t *local_descriptors           = NULL;
	libpff_local_descriptors_t *nested_local_descriptors    = NULL;
	uint64_t data_identifier                                = 0;
	uint64_t nested_sub_nodes_identifier                    = 0;
	int nested_index                                        = 0;
	int result                                              = 0;
	int sub_node_index                                      = 0;

	if( node->number_of_sub_nodes == 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "node->sub_nodes_identifier",
		 node->sub_nodes_identifier,
		 (uint64_t) 0 );

		return( 1 );
	}
	result = libpff_local_descriptors_initialize(
	          &local_descriptors,
	          io_handle,
	          offsets_index,
	          PFF_TEST_WRITE_NDB_FILE_DESCRIPTOR_IDENTIFIER,
	          node->sub_nodes_identifier,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	for( sub_node_index = 0;
	     sub_node_index < node->number_of_sub_nodes;
	     sub_node_index++ )
	{
		result = libpff_local_descriptors_get_value_by_identifier(
		          local_descriptors,
		          io_handle,
		          file_io_handle,
		          (uint64_t) node->sub_node_identifiers[ sub_node_index ],
		          &local_descriptor_value,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "local_descriptor_value",
		 local_descriptor_value );

		data_identifier             = local_descriptor_value->data_identifier;
		nested_sub_nodes_identifier = local_descriptor_value->local_descriptors_identifier;

		result = libpff_local_descriptor_value_free(
		          &local_descriptor_value,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_ndb_file_check_data(
		          io_handle,
		          file_io_handle,
		          offsets_index,
		          data_identifier,
		          pff_test_write_ndb_file_get_sub_node_seed(
		           node->identifier,
		           node->sub_node_identifiers[ sub_node_index ] ),
		          pff_test_write_ndb_file_get_sub_node_data_size(
		           node_index,
		           sub_node_index ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( ( sub_node_index != 0 )
		 || ( node->number_of_nested_sub_nodes == 0 ) )
		{
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "nested_sub_nodes_identifier",
			 nested_sub_nodes_identifier,
			 (uint64_t) 0 );

			continue;
		}
		result = libpff_local_descriptors_initialize(
		          &nested_local_descriptors,
		          io_handle,
		          offsets_index,
		          PFF_TEST_WRITE_NDB_FILE_DESCRIPTOR_IDENTIFIER,
		          nested_sub_nodes_identifier,
		          0,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		for( nested_index = 0;
		     nested_index < node->number_of_nested_sub_nodes;
		     nested_index++ )
		{
			result = libpff_local_descriptors_get_value_by_identifier(
			          nested_local_descriptors,
			          io_handle,
			          file_io_handle,
			          (uint64_t) node->nested_identifiers[ nested_index ],
			          &local_descriptor_value,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "local_descriptor_value",
			 local_descriptor_value );

			data_identifier = local_descriptor_value->data_identifier;

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "local_descriptor_value->local_descriptors_identifier",
			 local_descriptor_value->local_descriptors_identifier,
			 (uint64_t) 0 );

			result = libpff_local_descriptor_value_free(
			          &local_descriptor_value,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			result = pff_test_write_ndb_file_check_data(
			          io_handle,
			          file_io_handle,
			          offsets_index,
			          data_identifier,
			          pff_test_write_ndb_file_get_sub_node_seed(
			           node->sub_node_identifiers[ 0 ],
			           node->nested_identifiers[ nested_index ] ),
			          ( nested_index == 0 ) ? 100 : 8177 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		result = libpff_local_descriptors_free(
		          &nested_local_descriptors,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_local_descriptors_free(
	          &local_descriptors,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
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
	if( local_descriptor_value != NULL )
	{
		libpff_local_descriptor_value_free(
		 &local_descriptor_value,
		 NULL );
	}
	if( nested_local_descriptors != NULL )
	{
		libpff_local_descriptors_free(
		 &nested_local_descriptors,
		 NULL );
	}
	if( local_descriptors != NULL )
	{
		libpff_local_descriptors_free(
		 &local_descriptors,
		 NULL );
	}
	return( 0 );
}

/* Checks the values of the file header of a finalized file against those of the NDB
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_check_file_header(
     libbfio_handle_t *file_io_handle,
     libpff_write_ndb_t *ndb )
{
	uint8_t file_header_data[ 564 ];

	pff_file_header_data_64bit_t *file_header_data_64bit = NULL;
	libcerror_error_t *error                             = NULL;
	ssize_t read_count                                   = 0;
	uint64_t value_64bit                                 = 0;
	uint32_t value_32bit                                 = 0;
	int node_type                                        = 0;

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              file_header_data,
	              564,
	              0,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 564 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	file_header_data_64bit = (pff_file_header_data_64bit_t *) &( file_header_data[ sizeof( pff_file_header_t ) ] );

	/* The next page identifier (bidNextP), the last one was used for the root page
	 * of the offsets index
	 */
	byte_stream_copy_to_uint64_little_endian(
	 file_header_data_64bit->next_index_back_pointer,
	 value_64bit );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "next_index_back_pointer",
	 value_64bit,
	 ndb->next_page_identifier );

	byte_stream_copy_to_uint64_little_endian(
	 file_header_data_64bit->offsets_index_back_pointer,
	 value_64bit );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "offsets_index_back_pointer",
	 value_64bit,
	 ndb->next_page_identifier - 1 );

	/* The next block identifier (bidNextB)
	 */
	byte_stream_copy_to_uint64_little_endian(
	 file_header_data_64bit->next_index_pointer,
	 value_64bit );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "next_index_pointer",
	 value_64bit,
	 ( ndb->block_index->number_of_entries + 1 ) << 2 );

	/* The next unique value (dwUnique)
	 */
	byte_stream_copy_to_uint32_little_endian(
	 file_header_data_64bit->seed_value,
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "seed_value",
	 value_32bit,
	 ndb->next_unique_value );

	/* The node identifier counters (rgnid)
	 */
	for( node_type = 0;
	     node_type < 32;
	     node_type++ )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( file_header_data_64bit->descriptors_index_high_water_marks[ node_type * 4 ] ),
		 value_32bit );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "descriptors_index_high_water_mark",
		 value_32bit,
		 ndb->node_identifier_counters[ node_type ] );
	}
	byte_stream_copy_to_uint64_little_endian(
	 file_header_data_64bit->file_size,
	 value_64bit );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_size",
	 value_64bit,
	 (uint64_t) ndb->io->size );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "( file_size - 0x4400 ) % 0x3e000",
	 ( value_64bit - 0x4400 ) % 0x3e000,
	 (uint64_t) 0 );

	byte_stream_copy_to_uint64_little_endian(
	 file_header_data_64bit->last_data_allocation_table_offset,
	 value_64bit );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "last_data_allocation_table_offset",
	 value_64bit,
	 (uint64_t) ndb->io->size - 0x3e000 );

	byte_stream_copy_to_uint64_little_endian(
	 file_header_data_64bit->total_available_page_size,
	 value_64bit );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "total_available_page_size",
	 value_64bit,
	 (uint64_t) 0 );

	/* The allocation tables are valid
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "allocation_table_validation_type",
	 file_header_data_64bit->allocation_table_validation_type,
	 0x02 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "encryption_type",
	 file_header_data_64bit->encryption_type,
	 ndb->encryption_type );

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

/* Checks a finalized file using the read functions of the library:
 * the file header, the allocation tables and every node
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_check_file(
     libbfio_handle_t *file_io_handle,
     uint8_t encryption_type,
     size64_t expected_file_size,
     pff_test_write_ndb_file_node_t *nodes,
     int number_of_nodes )
{
	uint8_t file_header_data[ 564 ];

	libcdata_range_list_t *unallocated_block_list    = NULL;
	libcerror_error_t *error                         = NULL;
	libpff_descriptors_index_t *descriptors_index    = NULL;
	libpff_file_header_t *file_header                = NULL;
	libpff_index_value_t *index_value                = NULL;
	libpff_io_handle_t *io_handle                    = NULL;
	libpff_offsets_index_t *offsets_index            = NULL;
	pff_test_write_ndb_file_node_t *node             = NULL;
	intptr_t *range_value                            = NULL;
	ssize_t read_count                               = 0;
	uint64_t free_data_size                          = 0;
	uint64_t range_size                              = 0;
	uint64_t range_start                             = 0;
	uint64_t unallocated_size                        = 0;
	int node_index                                   = 0;
	int number_of_ranges                             = 0;
	int range_index                                  = 0;
	int result                                       = 0;

	/* Check the file header
	 */
	result = libpff_file_header_initialize(
	          &file_header,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_file_header_read_file_io_handle(
	          file_header,
	          file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "file_header->file_type",
	 file_header->file_type,
	 LIBPFF_FILE_TYPE_64BIT );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "file_header->encryption_type",
	 file_header->encryption_type,
	 encryption_type );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_header->file_size",
	 (uint64_t) file_header->file_size,
	 (uint64_t) expected_file_size );

	result = libpff_io_handle_initialize(
	          &io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	io_handle->file_type       = file_header->file_type;
	io_handle->encryption_type = file_header->encryption_type;
	io_handle->file_size       = file_header->file_size;

	result = libpff_descriptors_index_initialize(
	          &descriptors_index,
	          file_header->descriptors_index_root_node_offset,
	          file_header->descriptors_index_root_node_back_pointer,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_offsets_index_initialize(
	          &offsets_index,
	          file_header->offsets_index_root_node_offset,
	          file_header->offsets_index_root_node_back_pointer,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_file_header_free(
	          &file_header,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Check the (data) allocation tables: the size of the unallocated blocks
	 * must match the size of the free data in the file header
	 */
	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              file_header_data,
	              564,
	              0,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 564 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	byte_stream_copy_to_uint64_little_endian(
	 ( (pff_file_header_data_64bit_t *) &( file_header_data[ sizeof( pff_file_header_t ) ] ) )->total_available_data_size,
	 free_data_size );

	result = libcdata_range_list_initialize(
	          &unallocated_block_list,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_io_handle_read_unallocated_data_blocks(
	          io_handle,
	          file_io_handle,
	          unallocated_block_list,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libcdata_range_list_get_number_of_elements(
	          unallocated_block_list,
	          &number_of_ranges,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	for( range_index = 0;
	     range_index < number_of_ranges;
	     range_index++ )
	{
		result = libcdata_range_list_get_range_by_index(
		          unallocated_block_list,
		          range_index,
		          &range_start,
		          &range_size,
		          &range_value,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		unallocated_size += range_size;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "unallocated_size",
	 unallocated_size,
	 free_data_size );

	result = libcdata_range_list_free(
	          &unallocated_block_list,
	          NULL,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Check the nodes
	 */
	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		node = &( nodes[ node_index ] );

		result = libpff_descriptors_index_get_index_value_by_identifier(
		          descriptors_index,
		          io_handle,
		          file_io_handle,
		          node->identifier,
		          0,
		          &index_value,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 (int) node->is_committed );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( node->is_committed == 0 )
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "index_value",
			 index_value );

			continue;
		}
		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "index_value",
		 index_value );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "index_value->identifier",
		 index_value->identifier,
		 (uint64_t) node->identifier );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "index_value->data_identifier",
		 index_value->data_identifier,
		 node->data_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "index_value->local_descriptors_identifier",
		 index_value->local_descriptors_identifier,
		 node->sub_nodes_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "index_value->parent_identifier",
		 index_value->parent_identifier,
		 node->parent_identifier );

		result = libpff_index_value_free(
		          &index_value,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_ndb_file_check_data(
		          io_handle,
		          file_io_handle,
		          offsets_index,
		          node->data_identifier,
		          (uint64_t) node->identifier,
		          node->data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_ndb_file_check_sub_nodes(
		          io_handle,
		          file_io_handle,
		          offsets_index,
		          node,
		          node_index );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = libpff_offsets_index_free(
	          &offsets_index,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_descriptors_index_free(
	          &descriptors_index,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_io_handle_free(
	          &io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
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
	if( index_value != NULL )
	{
		libpff_index_value_free(
		 &index_value,
		 NULL );
	}
	if( unallocated_block_list != NULL )
	{
		libcdata_range_list_free(
		 &unallocated_block_list,
		 NULL,
		 NULL );
	}
	if( offsets_index != NULL )
	{
		libpff_offsets_index_free(
		 &offsets_index,
		 NULL );
	}
	if( descriptors_index != NULL )
	{
		libpff_descriptors_index_free(
		 &descriptors_index,
		 NULL );
	}
	if( io_handle != NULL )
	{
		libpff_io_handle_free(
		 &io_handle,
		 NULL );
	}
	if( file_header != NULL )
	{
		libpff_file_header_free(
		 &file_header,
		 NULL );
	}
	return( 0 );
}

/* Runs the validator on a file if the environment variable PFF_TEST_PSTCHECK
 * contains the path of pstcheck.py and python3 is available,
 * otherwise the validation is skipped, an error of the validator itself
 * is a failure
 * Returns 1 if successful or skipped, 0 if not
 */
int pff_test_write_ndb_file_run_validator(
     const char *filename )
{
#if defined( HAVE_STDLIB_H ) && !defined( WINAPI )
	char command[ 2048 ];

	const char *validator_path = NULL;
	int exit_status            = 0;
	int print_count            = 0;

	validator_path = getenv(
	                  "PFF_TEST_PSTCHECK" );

	if( ( validator_path == NULL )
	 || ( validator_path[ 0 ] == 0 ) )
	{
		return( 1 );
	}
	/* The output of the validator is only of interest if the validation fails
	 */
	print_count = narrow_string_snprintf(
	               command,
	               sizeof( command ),
	               "python3 '%s' --level ndb '%s' >/dev/null 2>&1",
	               validator_path,
	               filename );

	if( ( print_count < 0 )
	 || ( (size_t) print_count >= sizeof( command ) ) )
	{
		fprintf(
		 stdout,
		 "Unable to create validator command.\n" );

		return( 0 );
	}
	/* The validation is skipped if python3 cannot be executed
	 * Every exit status of the validator other than 0 is a failure, which
	 * includes 124: a level that is not available, and 126: an error of
	 * the validator itself
	 */
	exit_status = system(
	               "python3 -c pass >/dev/null 2>&1" );

	if( exit_status != 0 )
	{
		fprintf(
		 stdout,
		 "Validation of: %s skipped (python3 is not available).\n",
		 filename );

		return( 1 );
	}
	exit_status = system(
	               command );

	if( exit_status == -1 )
	{
		fprintf(
		 stdout,
		 "Validation of: %s failed (unable to run validator).\n",
		 filename );

		return( 0 );
	}
	exit_status = ( exit_status >> 8 ) & 0xff;

	if( exit_status != 0 )
	{
		fprintf(
		 stdout,
		 "Validation of: %s failed (exit status: %d).\n",
		 filename,
		 exit_status );

		fflush(
		 stdout );

		/* Run the validator again to show the violations
		 */
		command[ print_count - 16 ] = 0;

		if( system(
		     command ) == -1 )
		{
			fprintf(
			 stdout,
			 "Unable to run validator.\n" );
		}
		return( 0 );
	}
#else
	PFF_TEST_UNREFERENCED_PARAMETER( filename )

#endif /* defined( HAVE_STDLIB_H ) && !defined( WINAPI ) */

	return( 1 );
}

/* Tests writing a file of raw nodes with a specific encryption type
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_with_encryption_type(
     uint8_t encryption_type,
     const char *encryption_type_name )
{
	char filename[ 1024 ];

	libbfio_handle_t *file_io_handle       = NULL;
	libcerror_error_t *error               = NULL;
	libpff_write_ndb_t *ndb                = NULL;
	pff_test_write_ndb_file_node_t *nodes  = NULL;
	size64_t estimated_file_size           = 0;
	size64_t file_size                     = 0;
	int node_index                         = 0;
	int print_count                        = 0;
	int result                             = 0;

	print_count = narrow_string_snprintf(
	               filename,
	               sizeof( filename ),
	               "%s%spff_test_write_ndb_file.%s.pst",
	               ( pff_test_write_ndb_file_output_directory != NULL ) ? pff_test_write_ndb_file_output_directory : "",
	               ( pff_test_write_ndb_file_output_directory != NULL ) ? "/" : "",
	               encryption_type_name );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "print_count",
	 print_count,
	 (int) sizeof( filename ) );

	nodes = (pff_test_write_ndb_file_node_t *) memory_allocate(
	                                            sizeof( pff_test_write_ndb_file_node_t ) * PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "nodes",
	 nodes );

	memory_set(
	 nodes,
	 0,
	 sizeof( pff_test_write_ndb_file_node_t ) * PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES );

	result = libbfio_file_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_file_set_name(
	          file_io_handle,
	          filename,
	          narrow_string_length(
	           filename ),
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          encryption_type,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ndb_file_write_nodes(
	          ndb,
	          nodes,
	          PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_ndb_get_estimated_final_size(
	          ndb,
	          &estimated_file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_finalize(
	          ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FINALIZED );

	file_size = (size64_t) ndb->io->size;

	/* The allocator points at the end of the last section
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_size % LIBPFF_WRITE_SECTION_SIZE",
	 (uint64_t) ( ( file_size - LIBPFF_WRITE_FIRST_SECTION_OFFSET ) % LIBPFF_WRITE_SECTION_SIZE ),
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->allocator->cursor",
	 (int64_t) ndb->allocator->cursor,
	 (int64_t) file_size );

	result = pff_test_write_ndb_file_check_file_header(
	          file_io_handle,
	          ndb );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The estimated final size is an upper bound
	 */
	if( estimated_file_size < file_size )
	{
		fprintf(
		 stdout,
		 "%s:%d estimated_file_size (%" PRIu64 ") < %" PRIu64 "\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) estimated_file_size,
		 (uint64_t) file_size );

		goto on_error;
	}
	if( ( estimated_file_size - file_size ) > ( 2 * LIBPFF_WRITE_SECTION_SIZE ) )
	{
		fprintf(
		 stdout,
		 "%s:%d estimated_file_size (%" PRIu64 ") exceeds %" PRIu64 " by more than 2 sections\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) estimated_file_size,
		 (uint64_t) file_size );

		goto on_error;
	}
	result = libpff_write_ndb_get_estimated_final_size(
	          ndb,
	          &estimated_file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "estimated_file_size",
	 (uint64_t) estimated_file_size,
	 (uint64_t) file_size );

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ndb_file_check_file(
	          file_io_handle,
	          encryption_type,
	          file_size,
	          nodes,
	          PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ndb_file_run_validator(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_ndb_file_output_directory == NULL )
	{
		remove(
		 filename );
	}
	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES;
	     node_index++ )
	{
		if( nodes[ node_index ].sub_node_identifiers != NULL )
		{
			memory_free(
			 nodes[ node_index ].sub_node_identifiers );
		}
	}
	memory_free(
	 nodes );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( nodes != NULL )
	{
		for( node_index = 0;
		     node_index < PFF_TEST_WRITE_NDB_FILE_NUMBER_OF_NODES;
		     node_index++ )
		{
			if( nodes[ node_index ].sub_node_identifiers != NULL )
			{
				memory_free(
				 nodes[ node_index ].sub_node_identifiers );
			}
		}
		memory_free(
		 nodes );
	}
	return( 0 );
}

/* Tests writing a file of raw nodes without encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_none(
     void )
{
	return( pff_test_write_ndb_file_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE,
	         "none" ) );
}

/* Tests writing a file of raw nodes with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_compressible(
     void )
{
	return( pff_test_write_ndb_file_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	         "compressible" ) );
}

/* Tests the libpff_write_ndb_finalize function on a NDB without nodes and blocks
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_finalize_empty(
     void )
{
	uint8_t page_data[ 512 ];
	uint8_t zero_data[ 512 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	size64_t file_size               = 0;
	ssize_t read_count               = 0;
	uint64_t data_identifier         = 0;
	uint32_t node_identifier         = 0;
	uint32_t unique_value            = 0;
	int result                       = 0;

	memory_set(
	 zero_data,
	 0,
	 512 );

	result = pff_test_write_sparse_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_finalize(
	          ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FINALIZED );

	/* An empty leaf page of the descriptors index and one of the offsets index were written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->next_page_identifier",
	 ndb->next_page_identifier,
	 (uint64_t) 3 );

	result = libbfio_handle_get_size(
	          file_io_handle,
	          &file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_size",
	 (uint64_t) file_size,
	 (uint64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + LIBPFF_WRITE_SECTION_SIZE );

	/* The allocator points at the end of the last section
	 */
	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->allocator->cursor",
	 (int64_t) ndb->allocator->cursor,
	 (int64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + LIBPFF_WRITE_SECTION_SIZE );

	result = pff_test_write_ndb_file_check_file_header(
	          file_io_handle,
	          ndb );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The density list of a file of a single section has no flags and entries
	 */
	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              page_data,
	              512,
	              LIBPFF_WRITE_DENSITY_LIST_OFFSET,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          page_data,
	          zero_data,
	          496 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "density_list->type",
	 ( (pff_density_list_64bit_t *) page_data )->type,
	 0x86 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "density_list->type_copy",
	 ( (pff_density_list_64bit_t *) page_data )->type_copy,
	 0x86 );

	byte_stream_copy_to_uint64_little_endian(
	 ( (pff_density_list_64bit_t *) page_data )->back_pointer,
	 data_identifier );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "density_list->back_pointer",
	 data_identifier,
	 (uint64_t) 3 );

	/* Test the functions that are not supported after the NDB was finalized
	 */
	result = libpff_write_ndb_finalize(
	          ndb,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FINALIZED );

	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          zero_data,
	          100,
	          0,
	          &data_identifier,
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

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000021UL,
	          0,
	          0,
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

	result = libpff_write_ndb_allocate_node_identifier(
	          ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
	          &node_identifier,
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

	result = libpff_write_ndb_get_unique_value(
	          ndb,
	          &unique_value,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FINALIZED );

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	/* The file does not contain nodes
	 */
	result = pff_test_write_ndb_file_check_file(
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          file_size,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Creates a NDB on a file IO handle that stores the data that was written in memory
 * and adds a number of small nodes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_finalize_open(
     libbfio_handle_t **file_io_handle,
     libpff_write_ndb_t **ndb,
     int number_of_nodes )
{
	uint8_t data[ 200 ];

	libcerror_error_t *error = NULL;
	uint64_t data_identifier = 0;
	uint32_t node_identifier = 0;
	int node_index           = 0;
	int result               = 0;

	result = pff_test_write_sparse_io_initialize(
	          file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          *file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_initialize(
	          ndb,
	          *file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		result = libpff_write_ndb_allocate_node_identifier(
		          *ndb,
		          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
		          &node_identifier,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		pff_test_write_ndb_file_fill_data(
		 data,
		 200,
		 (uint64_t) node_identifier,
		 0 );

		result = libpff_write_ndb_write_block(
		          *ndb,
		          NULL,
		          data,
		          200,
		          0,
		          &data_identifier,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_ndb_add_node(
		          *ndb,
		          node_identifier,
		          0,
		          data_identifier,
		          0,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_finalize function error cases
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_finalize_error_cases(
     void )
{
	uint8_t data[ 4 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	ssize_t read_count               = 0;
	int result                       = 0;

	/* Test error cases
	 */
	result = libpff_write_ndb_finalize(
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

	/* Test libpff_write_ndb_finalize with a NDB that failed earlier
	 */
	result = pff_test_write_ndb_finalize_open(
	          &file_io_handle,
	          &ndb,
	          10 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	result = libpff_write_ndb_finalize(
	          ndb,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	ndb->state = LIBPFF_WRITE_STATE_WRITING;

	/* Test libpff_write_ndb_finalize with a node identifier that is used twice
	 */
	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000061UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_add_node(
	          ndb,
	          0x00000122UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_finalize(
	          ndb,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	/* The file has no file header
	 */
	result = libpff_write_io_flush(
	          ndb->io,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              data,
	              4,
	              0,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 4 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 0 ]",
	 data[ 0 ],
	 0 );

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_ndb_finalize function with write failures
 * The finalize is repeated with a write failing after an increasing number of writes
 * until it succeeds, a failed finalize must leave a file without file header
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_finalize_write_failure(
     void )
{
	uint8_t data[ 4 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	size64_t file_size               = 0;
	ssize_t read_count               = 0;
	int maximum_number_of_writes     = 0;
	int number_of_failures           = 0;
	int result                       = 0;

	for( maximum_number_of_writes = 0;
	     maximum_number_of_writes < 64;
	     maximum_number_of_writes++ )
	{
		result = pff_test_write_ndb_finalize_open(
		          &file_io_handle,
		          &ndb,
		          700 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_sparse_io_set_maximum_number_of_writes(
		          file_io_handle,
		          maximum_number_of_writes,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_ndb_finalize(
		          ndb,
		          &error );

		if( result == 1 )
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "ndb->state",
			 ndb->state,
			 LIBPFF_WRITE_STATE_FINALIZED );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "ndb->state",
			 ndb->state,
			 LIBPFF_WRITE_STATE_FAILED );

			number_of_failures++;
		}
		result = pff_test_write_sparse_io_set_maximum_number_of_writes(
		          file_io_handle,
		          -1,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		result = libbfio_handle_get_size(
		          file_io_handle,
		          &file_size,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		data[ 0 ] = 0;

		if( file_size >= 4 )
		{
			read_count = libbfio_handle_read_buffer_at_offset(
			              file_io_handle,
			              data,
			              4,
			              0,
			              &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 4 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		/* Only a finalized file has the file signature
		 */
		result = ( ndb->state == LIBPFF_WRITE_STATE_FINALIZED );

		if( result != 0 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "data[ 0 ]",
			 data[ 0 ],
			 (uint8_t) '!' );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "data[ 0 ]",
			 data[ 0 ],
			 0 );
		}

		libpff_write_ndb_free(
		 &ndb,
		 NULL );

		libbfio_handle_close(
		 file_io_handle,
		 NULL );

		libbfio_handle_free(
		 &file_io_handle,
		 NULL );

		if( result != 0 )
		{
			break;
		}
	}
	/* The NDB, the allocation table, the page allocation table, the density list and
	 * the file header are written separately
	 */
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 4 );

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "maximum_number_of_writes",
	 maximum_number_of_writes,
	 64 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the libpff_write_ndb_finalize function with memory allocations failing
 * The finalize is repeated with malloc or realloc failing after an increasing number of
 * attempts until it succeeds, a failed finalize must leave a NDB that failed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_finalize_memory_failure(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	int *attempts_before_fail        = NULL;
	int number_of_attempts           = 0;
	int number_of_failures           = 0;
	int result                       = 0;
	int test_index                   = 0;

	for( test_index = 0;
	     test_index < 2;
	     test_index++ )
	{
		if( test_index == 0 )
		{
			attempts_before_fail = &pff_test_malloc_attempts_before_fail;
		}
		else
		{
			attempts_before_fail = &pff_test_realloc_attempts_before_fail;
		}
		number_of_failures = 0;

		for( number_of_attempts = 0;
		     number_of_attempts < 64;
		     number_of_attempts++ )
		{
			result = pff_test_write_ndb_finalize_open(
			          &file_io_handle,
			          &ndb,
			          700 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			*attempts_before_fail = number_of_attempts;

			result = libpff_write_ndb_finalize(
			          ndb,
			          &error );

			if( *attempts_before_fail != -1 )
			{
				/* The allocation that should fail was not reached
				 */
				*attempts_before_fail = -1;

				PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "ndb->state",
				 ndb->state,
				 LIBPFF_WRITE_STATE_FINALIZED );
			}
			else
			{
				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 -1 );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "ndb->state",
				 ndb->state,
				 LIBPFF_WRITE_STATE_FAILED );

				number_of_failures++;
			}
			result = ( ndb->state == LIBPFF_WRITE_STATE_FINALIZED );

			libpff_write_ndb_free(
			 &ndb,
			 NULL );

			libbfio_handle_close(
			 file_io_handle,
			 NULL );

			libbfio_handle_free(
			 &file_io_handle,
			 NULL );

			if( result != 0 )
			{
				break;
			}
		}
		/* The page extents and the index trees are allocated and
		 * the extents of the page extents are reallocated
		 */
		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "number_of_failures",
		 number_of_failures,
		 ( test_index == 0 ) ? 2 : 0 );

		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "number_of_attempts",
		 number_of_attempts,
		 64 );
	}
	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail  = -1;
	pff_test_realloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

/* Writes a file with a number of blocks of the maximum size, followed by a number of
 * nodes that each have a number of blocks of a specific data size, and checks if
 * the estimated final size before finalize is an upper bound of the file size that
 * exceeds it by at most 2 sections
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_file_check_estimated_final_size(
     int number_of_leading_blocks,
     int number_of_nodes,
     int number_of_blocks_per_node,
     uint16_t block_data_size,
     uint32_t options )
{
	uint8_t data[ LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	size64_t estimated_file_size     = 0;
	size64_t file_size               = 0;
	uint64_t block_identifier        = 0;
	uint64_t data_identifier         = 0;
	uint32_t node_identifier         = 0;
	int block_index                  = 0;
	int node_index                   = 0;
	int result                       = 0;

	result = pff_test_write_sparse_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_initialize(
	          &ndb,
	          file_io_handle,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          options,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	memory_set(
	 data,
	 0x5a,
	 LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

	for( block_index = 0;
	     block_index < number_of_leading_blocks;
	     block_index++ )
	{
		result = libpff_write_ndb_write_block(
		          ndb,
		          NULL,
		          data,
		          LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
		          0,
		          &block_identifier,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		result = libpff_write_ndb_allocate_node_identifier(
		          ndb,
		          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
		          &node_identifier,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );

		data_identifier = 0;

		for( block_index = 0;
		     block_index < number_of_blocks_per_node;
		     block_index++ )
		{
			result = libpff_write_ndb_write_block(
			          ndb,
			          NULL,
			          data,
			          block_data_size,
			          0,
			          &block_identifier,
			          &error );

			PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
			 result,
			 error );

			if( block_index == 0 )
			{
				data_identifier = block_identifier;
			}
		}
		result = libpff_write_ndb_add_node(
		          ndb,
		          node_identifier,
		          0,
		          data_identifier,
		          0,
		          &error );

		PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_ndb_get_estimated_final_size(
	          ndb,
	          &estimated_file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_finalize(
	          ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_get_size(
	          file_io_handle,
	          &file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->io->size",
	 (uint64_t) ndb->io->size,
	 (uint64_t) file_size );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "file_size % LIBPFF_WRITE_SECTION_SIZE",
	 (uint64_t) ( ( file_size - LIBPFF_WRITE_FIRST_SECTION_OFFSET ) % LIBPFF_WRITE_SECTION_SIZE ),
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "ndb->allocator->cursor",
	 (int64_t) ndb->allocator->cursor,
	 (int64_t) file_size );

	if( estimated_file_size < file_size )
	{
		fprintf(
		 stdout,
		 "%s:%d estimated_file_size (%" PRIu64 ") < %" PRIu64 "\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) estimated_file_size,
		 (uint64_t) file_size );

		goto on_error;
	}
	if( ( estimated_file_size - file_size ) > ( 2 * LIBPFF_WRITE_SECTION_SIZE ) )
	{
		fprintf(
		 stdout,
		 "%s:%d estimated_file_size (%" PRIu64 ") exceeds %" PRIu64 " by more than 2 sections\n",
		 __FILE__,
		 __LINE__,
		 (uint64_t) estimated_file_size,
		 (uint64_t) file_size );

		goto on_error;
	}
	/* The estimated final size of a finalized file is its size
	 */
	result = libpff_write_ndb_get_estimated_final_size(
	          ndb,
	          &estimated_file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "estimated_file_size",
	 (uint64_t) estimated_file_size,
	 (uint64_t) file_size );

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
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
	fprintf(
	 stdout,
	 "leading blocks: %d, nodes: %d, blocks per node: %d, block data size: %" PRIu16 ", options: 0x%08" PRIx32 "\n",
	 number_of_leading_blocks,
	 number_of_nodes,
	 number_of_blocks_per_node,
	 block_data_size,
	 options );

	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests that the size retrieved by libpff_write_ndb_get_estimated_final_size is
 * an upper bound of the size of the file after finalize
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_get_estimated_final_size_upper_bound(
     void )
{
	/* The number of nodes, the number of blocks per node and the block data size
	 * The numbers of nodes are those around a change of the number of pages or
	 * levels of the indexes, which have 14 or 18 entries per leaf page and
	 * 18 entries per branch page, or 15 and 20 if the pages are filled
	 */
	int test_values[ 30 ][ 3 ] = {
		{ 0, 0, 0 },
		{ 1, 0, 0 },
		{ 1, 1, 1 },
		{ 13, 1, 1 },
		{ 14, 1, 1 },
		{ 15, 1, 1 },
		{ 16, 1, 1 },
		{ 17, 1, 48 },
		{ 18, 1, 48 },
		{ 19, 1, 48 },
		{ 20, 1, 48 },
		{ 21, 1, 48 },
		{ 252, 1, 1 },
		{ 253, 1, 1 },
		{ 300, 1, 1 },
		{ 301, 1, 1 },
		{ 324, 1, 1 },
		{ 325, 1, 1 },
		{ 400, 1, 1 },
		{ 401, 1, 1 },
		{ 4536, 1, 1 },
		{ 4537, 1, 1 },
		{ 5832, 1, 1 },
		{ 5833, 1, 1 },
		{ 60000, 0, 0 },
		{ 60000, 1, 1 },
		{ 20000, 3, 48 },
		{ 2000, 7, 1 },
		{ 1500, 1, 8176 },
		{ 700, 2, 8176 } };

	uint32_t options     = 0;
	int number_of_nodes  = 0;
	int options_index    = 0;
	int result           = 0;
	int test_index       = 0;

	for( options_index = 0;
	     options_index < 2;
	     options_index++ )
	{
		options = ( options_index == 0 ) ? 0 : LIBPFF_WRITE_OPTION_INDEX_FULL_PAGES;

		for( test_index = 0;
		     test_index < 30;
		     test_index++ )
		{
			result = pff_test_write_ndb_file_check_estimated_final_size(
			          0,
			          test_values[ test_index ][ 0 ],
			          test_values[ test_index ][ 1 ],
			          (uint16_t) test_values[ test_index ][ 2 ],
			          options );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		/* 30 blocks of the maximum size leave 14 pages in the first section,
		 * every node moves the start of the index pages 64 bytes towards and
		 * finally across the end of the section
		 */
		for( number_of_nodes = 0;
		     number_of_nodes <= 128;
		     number_of_nodes++ )
		{
			result = pff_test_write_ndb_file_check_estimated_final_size(
			          30,
			          number_of_nodes,
			          1,
			          48,
			          options );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		/* The same for the end of the second section, which has room for
		 * 3960 blocks of 64 bytes
		 */
		for( number_of_nodes = 3960;
		     number_of_nodes <= 4080;
		     number_of_nodes++ )
		{
			result = pff_test_write_ndb_file_check_estimated_final_size(
			          30,
			          number_of_nodes,
			          1,
			          48,
			          options );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		/* With blocks of 64 bytes a section is filled by about 1900 nodes
		 * and their index pages, for which the indexes need about 450 branch pages
		 * and pages at the start of sections, hence for some of these numbers
		 * of nodes the estimate is only met because of these pages
		 */
		for( number_of_nodes = 60000;
		     number_of_nodes <= 62000;
		     number_of_nodes += 100 )
		{
			result = pff_test_write_ndb_file_check_estimated_final_size(
			          0,
			          number_of_nodes,
			          1,
			          1,
			          options );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_ndb_get_estimated_final_size function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_ndb_get_estimated_final_size(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_write_ndb_t *ndb          = NULL;
	size64_t estimated_file_size     = 0;
	int result                       = 0;

	result = pff_test_write_ndb_finalize_open(
	          &file_io_handle,
	          &ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test regular cases
	 */
	result = libpff_write_ndb_get_estimated_final_size(
	          ndb,
	          &estimated_file_size,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "estimated_file_size",
	 (uint64_t) estimated_file_size,
	 (uint64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + LIBPFF_WRITE_SECTION_SIZE );

	/* Test error cases
	 */
	result = libpff_write_ndb_get_estimated_final_size(
	          NULL,
	          &estimated_file_size,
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

	result = libpff_write_ndb_get_estimated_final_size(
	          ndb,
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

	result = libpff_write_ndb_free(
	          &ndb,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_NDB_FILE_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ndb != NULL )
	{
		libpff_write_ndb_free(
		 &ndb,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

/* The main program
 * The test files are kept in the directory passed as first argument,
 * without argument the test files are removed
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
		pff_test_write_ndb_file_output_directory = argv[ 1 ];
	}
#endif
	PFF_TEST_RUN(
	 "libpff_write_ndb_get_estimated_final_size",
	 pff_test_write_ndb_get_estimated_final_size );

	PFF_TEST_RUN(
	 "libpff_write_ndb_get_estimated_final_size_upper_bound",
	 pff_test_write_ndb_get_estimated_final_size_upper_bound );

	PFF_TEST_RUN(
	 "libpff_write_ndb_finalize_empty",
	 pff_test_write_ndb_finalize_empty );

	PFF_TEST_RUN(
	 "libpff_write_ndb_finalize_error_cases",
	 pff_test_write_ndb_finalize_error_cases );

	PFF_TEST_RUN(
	 "libpff_write_ndb_finalize_write_failure",
	 pff_test_write_ndb_finalize_write_failure );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_ndb_finalize_memory_failure",
	 pff_test_write_ndb_finalize_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	PFF_TEST_RUN(
	 "libpff_write_ndb_file_none",
	 pff_test_write_ndb_file_none );

	PFF_TEST_RUN(
	 "libpff_write_ndb_file_compressible",
	 pff_test_write_ndb_file_compressible );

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

