/*
 * Library write property context functions test program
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
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_data_tree.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_property_context.h"
#include "../libpff/libpff_write_property_set.h"
#include "../libpff/libpff_write_sub_node_tree.h"
#include "../libpff/libpff_write_transaction.h"
#include "../libpff/libpff_write_value.h"

#define PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

/* The size of the buffer of the value data
 * Which is the retained value maximum size + 1
 */
#define PFF_TEST_WRITE_PROPERTY_CONTEXT_DATA_SIZE		( 1048576 + 1 )

/* The maximum number of nodes of the test file
 */
#define PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES	96

/* The number of value types and of value data sizes of the type matrix
 */
#define PFF_TEST_WRITE_PROPERTY_CONTEXT_NUMBER_OF_VALUE_TYPES	25
#define PFF_TEST_WRITE_PROPERTY_CONTEXT_NUMBER_OF_SIZES		12

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_property_context_value pff_test_write_property_context_value_t;

/* A value that is expected in a property context
 */
struct pff_test_write_property_context_value
{
	/* The entry type
	 */
	uint16_t entry_type;

	/* The value type
	 */
	uint16_t value_type;

	/* The value data size
	 */
	uint32_t value_data_size;

	/* The seed of the value data
	 */
	uint32_t seed;

	/* The (sub) node identifier of an object or 0 if the value is not an object
	 */
	uint32_t object_identifier;
};

typedef struct pff_test_write_property_context_node pff_test_write_property_context_node_t;

/* A node of the test file
 */
struct pff_test_write_property_context_node
{
	/* The (node) identifier
	 */
	uint32_t identifier;

	/* The values sorted by entry type
	 */
	pff_test_write_property_context_value_t *values;

	/* The number of values
	 */
	int number_of_values;

	/* The number of values that can be stored in the allocated memory
	 */
	int capacity;

	/* The number of sub nodes
	 */
	int number_of_sub_nodes;
};

/* The directory the test files are kept in or NULL if the test files are removed
 */
const char *pff_test_write_property_context_output_directory = NULL;

/* The buffers of the value data
 */
uint8_t *pff_test_write_property_context_data          = NULL;
uint8_t *pff_test_write_property_context_expected_data = NULL;

/* The value types of the type matrix, also see [MS-PST] 2.3.3.3:
 * the value type, the fixed size and the element size
 */
uint16_t pff_test_write_property_context_value_types[ PFF_TEST_WRITE_PROPERTY_CONTEXT_NUMBER_OF_VALUE_TYPES ][ 3 ] = {
	{ 0x0002, 2, 2 },
	{ 0x0003, 4, 4 },
	{ 0x0004, 4, 4 },
	{ 0x0005, 8, 8 },
	{ 0x0006, 8, 8 },
	{ 0x0007, 8, 8 },
	{ 0x000b, 1, 1 },
	{ 0x0014, 8, 8 },
	{ 0x001e, 0, 1 },
	{ 0x001f, 0, 2 },
	{ 0x0040, 8, 8 },
	{ 0x0048, 16, 16 },
	{ 0x0102, 0, 1 },
	{ 0x1002, 0, 2 },
	{ 0x1003, 0, 4 },
	{ 0x1004, 0, 4 },
	{ 0x1005, 0, 8 },
	{ 0x1006, 0, 8 },
	{ 0x1007, 0, 8 },
	{ 0x1014, 0, 8 },
	{ 0x101e, 0, 1 },
	{ 0x101f, 0, 1 },
	{ 0x1040, 0, 8 },
	{ 0x1048, 0, 16 },
	{ 0x1102, 0, 1 } };

/* The value data sizes of the type matrix
 * 3580 is the maximum size of a heap allocation,
 * 8176 the maximum data size of a block
 */
uint32_t pff_test_write_property_context_sizes[ PFF_TEST_WRITE_PROPERTY_CONTEXT_NUMBER_OF_SIZES ] = {
	0, 1, 2, 4, 8, 16, 3580, 3581, 8176, 8177, 100000, 1048576 };

/* The property context of [MS-PST] 3.8, the message store of the sample file
 */
uint8_t pff_test_write_property_context_data1[ 258 ] = {
	0xec, 0x00, 0xec, 0xbc, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x02, 0x06, 0x00,
	0x40, 0x00, 0x00, 0x00, 0x34, 0x0e, 0x02, 0x01, 0xa0, 0x00, 0x00, 0x00, 0x38, 0x0e, 0x03, 0x00,
	0x00, 0x00, 0x00, 0x00, 0xf9, 0x0f, 0x02, 0x01, 0x60, 0x00, 0x00, 0x00, 0x01, 0x30, 0x1f, 0x00,
	0x80, 0x00, 0x00, 0x00, 0xdf, 0x35, 0x03, 0x00, 0x89, 0x00, 0x00, 0x00, 0xe0, 0x35, 0x02, 0x01,
	0xc0, 0x00, 0x00, 0x00, 0xe3, 0x35, 0x02, 0x01, 0x00, 0x01, 0x00, 0x00, 0xe7, 0x35, 0x02, 0x01,
	0xe0, 0x00, 0x00, 0x00, 0x33, 0x66, 0x0b, 0x00, 0x01, 0x00, 0x00, 0x00, 0xfa, 0x66, 0x03, 0x00,
	0x0d, 0x00, 0x0e, 0x00, 0xff, 0x67, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x9d, 0xb5, 0x0a,
	0xdc, 0xd9, 0x94, 0x43, 0x85, 0xde, 0x90, 0xae, 0xb0, 0x7d, 0x12, 0x70, 0x55, 0x00, 0x4e, 0x00,
	0x49, 0x00, 0x43, 0x00, 0x4f, 0x00, 0x44, 0x00, 0x45, 0x00, 0x31, 0x00, 0x01, 0x00, 0x00, 0x00,
	0xf5, 0x5e, 0xf6, 0x66, 0x95, 0x69, 0xcc, 0x4c, 0x83, 0xd1, 0xd8, 0x73, 0x98, 0x99, 0x02, 0x85,
	0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x9d, 0xb5, 0x0a, 0xdc, 0xd9, 0x94, 0x43,
	0x85, 0xde, 0x90, 0xae, 0xb0, 0x7d, 0x12, 0x70, 0x22, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x22, 0x9d, 0xb5, 0x0a, 0xdc, 0xd9, 0x94, 0x43, 0x85, 0xde, 0x90, 0xae, 0xb0, 0x7d, 0x12, 0x70,
	0x42, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x9d, 0xb5, 0x0a, 0xdc, 0xd9, 0x94, 0x43,
	0x85, 0xde, 0x90, 0xae, 0xb0, 0x7d, 0x12, 0x70, 0x62, 0x80, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00,
	0x0c, 0x00, 0x14, 0x00, 0x6c, 0x00, 0x7c, 0x00, 0x8c, 0x00, 0xa4, 0x00, 0xbc, 0x00, 0xd4, 0x00,
	0xec, 0x00 };

/* Determines if the value type is a multi value of elements of variable size
 * Returns 1 if so or 0 if not
 */
int pff_test_write_property_context_is_variable_multi_value(
     uint16_t value_type )
{
	if( ( value_type == 0x101e )
	 || ( value_type == 0x101f )
	 || ( value_type == 0x1102 ) )
	{
		return( 1 );
	}
	return( 0 );
}

/* Determines if value data of a certain size is valid for the value type,
 * also see pff_test_write_property_context_fill_data
 * Returns 1 if valid or 0 if not
 */
int pff_test_write_property_context_is_valid_size(
     uint16_t value_type,
     uint16_t fixed_size,
     uint16_t element_size,
     uint32_t value_data_size )
{
	if( fixed_size != 0 )
	{
		return( ( value_data_size == fixed_size ) ? 1 : 0 );
	}
	if( pff_test_write_property_context_is_variable_multi_value(
	     value_type ) != 0 )
	{
		/* The value data consists of the number of values at least
		 */
		if( value_data_size < 4 )
		{
			return( 0 );
		}
		if( ( value_type == 0x101f )
		 && ( ( value_data_size % 2 ) != 0 ) )
		{
			return( 0 );
		}
		return( 1 );
	}
	return( ( ( value_data_size % element_size ) == 0 ) ? 1 : 0 );
}

/* Fills a buffer with the value data of a certain size and seed
 * The value data of a multi value of elements of variable size consists of:
 * no value for a size of less than 8, 1 value for a size of less than 16
 * and 3 values otherwise
 */
void pff_test_write_property_context_fill_data(
      uint8_t *data,
      uint16_t value_type,
      uint32_t value_data_size,
      uint32_t seed )
{
	uint32_t data_offset      = 0;
	uint32_t number_of_values = 0;
	uint32_t value            = 0;
	uint32_t value_index      = 0;
	uint32_t value_offset     = 0;
	uint32_t value_size       = 0;

	value = ( seed * 2654435761UL ) + value_data_size + value_type;

	for( data_offset = 0;
	     data_offset < value_data_size;
	     data_offset++ )
	{
		value = ( value * 1103515245UL ) + 12345;

		data[ data_offset ] = (uint8_t) ( value >> 16 );
	}
	if( ( value_type == 0x000b )
	 && ( value_data_size == 1 ) )
	{
		data[ 0 ] = (uint8_t) ( seed & 1 );
	}
	if( ( pff_test_write_property_context_is_variable_multi_value(
	       value_type ) != 0 )
	 && ( value_data_size >= 4 ) )
	{
		if( value_data_size < 8 )
		{
			number_of_values = 0;
		}
		else if( value_data_size < 16 )
		{
			number_of_values = 1;
		}
		else
		{
			number_of_values = 3;
		}
		byte_stream_copy_from_uint32_little_endian(
		 data,
		 number_of_values );

		value_offset = 4 + ( 4 * number_of_values );

		if( number_of_values == 3 )
		{
			value_size = ( ( value_data_size - 16 ) / 3 ) & 0xfffffffeUL;
		}

		for( value_index = 0;
		     value_index < number_of_values;
		     value_index++ )
		{
			byte_stream_copy_from_uint32_little_endian(
			 &( data[ 4 + ( 4 * value_index ) ] ),
			 value_offset );

			value_offset += value_size;
		}
	}
}

/* Retrieves the number of blocks that are not deleted
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_get_number_of_live_blocks(
     libpff_write_ndb_t *ndb,
     uint64_t *number_of_live_blocks )
{
	libcerror_error_t *error = NULL;
	off64_t file_offset      = 0;
	uint64_t entry_index     = 0;
	uint64_t identifier      = 0;
	uint16_t data_size       = 0;
	uint8_t flags            = 0;
	int result               = 0;

	*number_of_live_blocks = 0;

	for( entry_index = 0;
	     entry_index < ndb->block_index->number_of_entries;
	     entry_index++ )
	{
		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          entry_index,
		          &identifier,
		          &file_offset,
		          &data_size,
		          &flags,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		if( ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) == 0 )
		{
			*number_of_live_blocks += 1;
		}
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

/* Adds an expected value to a node, the values are kept sorted by entry type
 * A value of the same entry type is replaced
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_node_set_value(
     pff_test_write_property_context_node_t *node,
     uint16_t entry_type,
     uint16_t value_type,
     uint32_t value_data_size,
     uint32_t seed,
     uint32_t object_identifier )
{
	void *reallocation = NULL;
	int value_index    = 0;

	for( value_index = 0;
	     value_index < node->number_of_values;
	     value_index++ )
	{
		if( node->values[ value_index ].entry_type >= entry_type )
		{
			break;
		}
	}
	if( ( value_index == node->number_of_values )
	 || ( node->values[ value_index ].entry_type != entry_type ) )
	{
		if( node->number_of_values == node->capacity )
		{
			reallocation = memory_reallocate(
			                node->values,
			                sizeof( pff_test_write_property_context_value_t ) * ( node->capacity + 256 ) );

			if( reallocation == NULL )
			{
				return( 0 );
			}
			node->values    = (pff_test_write_property_context_value_t *) reallocation;
			node->capacity += 256;
		}
		if( value_index < node->number_of_values )
		{
			memmove(
			 &( node->values[ value_index + 1 ] ),
			 &( node->values[ value_index ] ),
			 sizeof( pff_test_write_property_context_value_t ) * ( node->number_of_values - value_index ) );
		}
		node->number_of_values += 1;
	}
	node->values[ value_index ].entry_type        = entry_type;
	node->values[ value_index ].value_type        = value_type;
	node->values[ value_index ].value_data_size   = value_data_size;
	node->values[ value_index ].seed              = seed;
	node->values[ value_index ].object_identifier = object_identifier;

	return( 1 );
}

/* Removes an expected value from a node
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_node_remove_value(
     pff_test_write_property_context_node_t *node,
     uint16_t entry_type )
{
	int value_index = 0;

	for( value_index = 0;
	     value_index < node->number_of_values;
	     value_index++ )
	{
		if( node->values[ value_index ].entry_type == entry_type )
		{
			break;
		}
	}
	if( value_index == node->number_of_values )
	{
		return( 0 );
	}
	node->number_of_values -= 1;

	if( value_index < node->number_of_values )
	{
		memmove(
		 &( node->values[ value_index ] ),
		 &( node->values[ value_index + 1 ] ),
		 sizeof( pff_test_write_property_context_value_t ) * ( node->number_of_values - value_index ) );
	}
	return( 1 );
}

/* Sets a value in a property set and in the expected values of a node
 * The value data is determined by the size and the seed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_set_value(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     pff_test_write_property_context_node_t *node,
     uint16_t entry_type,
     uint16_t value_type,
     uint32_t value_data_size,
     uint32_t seed )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	pff_test_write_property_context_fill_data(
	 pff_test_write_property_context_data,
	 value_type,
	 value_data_size,
	 seed );

	result = libpff_write_property_set_set_value(
	          property_set,
	          ndb,
	          entry_type,
	          value_type,
	          pff_test_write_property_context_data,
	          (size_t) value_data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_node_set_value(
	          node,
	          entry_type,
	          value_type,
	          value_data_size,
	          seed,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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

/* Writes a property set as the property context of a node
 * The blocks of the property context and of the sub nodes are written
 * with a transaction if the spill policy is immediately
 * If rollback is not 0 the node is not added and the blocks are rolled back
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_write_node(
     libpff_write_property_set_t **property_set,
     libpff_write_ndb_t *ndb,
     pff_test_write_property_context_node_t *node,
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint8_t rollback )
{
	libcerror_error_t *error                       = NULL;
	libpff_write_sub_node_tree_t *safe_sub_node_tree = NULL;
	libpff_write_transaction_t *transaction        = NULL;
	uint64_t data_identifier                       = 0;
	uint64_t sub_nodes_identifier                  = 0;
	int result                                     = 0;

	if( ( ( *property_set )->spill_policy == LIBPFF_WRITE_SPILL_IMMEDIATELY )
	 || ( rollback != 0 ) )
	{
		result = libpff_write_transaction_initialize(
		          &transaction,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	if( sub_node_tree == NULL )
	{
		result = libpff_write_sub_node_tree_initialize(
		          &safe_sub_node_tree,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		sub_node_tree = safe_sub_node_tree;
	}
	result = libpff_write_property_context_write(
	          *property_set,
	          ndb,
	          transaction,
	          sub_node_tree,
	          0,
	          &data_identifier,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	if( data_identifier == 0 )
	{
		goto on_error;
	}
	result = libpff_write_sub_node_tree_get_number_of_entries(
	          sub_node_tree,
	          &( node->number_of_sub_nodes ),
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          transaction,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	if( rollback == 0 )
	{
		result = libpff_write_ndb_allocate_node_identifier(
		          ndb,
		          LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE,
		          &( node->identifier ),
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_ndb_add_node(
		          ndb,
		          node->identifier,
		          0,
		          data_identifier,
		          sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	else
	{
		result = libpff_write_ndb_rollback(
		          ndb,
		          transaction,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_property_set_free(
	          property_set,
	          ndb,
	          rollback,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	if( safe_sub_node_tree != NULL )
	{
		result = libpff_write_sub_node_tree_free(
		          &safe_sub_node_tree,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	if( transaction != NULL )
	{
		result = libpff_write_transaction_free(
		          &transaction,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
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
	if( safe_sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &safe_sub_node_tree,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	return( 0 );
}

/* Reads the property context of a node using the read functions of the library
 * and compares the record entries with the expected values
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_check_node(
     pff_test_write_ltp_file_t *file,
     pff_test_write_property_context_node_t *node )
{
	libcerror_error_t *error                       = NULL;
	libpff_internal_record_entry_t *record_entry   = NULL;
	libpff_table_t *table                          = NULL;
	pff_test_write_property_context_value_t *value = NULL;
	uint8_t *expected_data                         = pff_test_write_property_context_expected_data;
	int number_of_entries                          = 0;
	int number_of_record_sets                      = 0;
	int result                                     = 0;
	int value_index                                = 0;

	result = pff_test_write_ltp_file_read_table(
	          file,
	          node->identifier,
	          &table,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_table_get_number_of_record_sets(
	          table,
	          &number_of_record_sets,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_record_sets",
	 number_of_record_sets,
	 ( ( node->number_of_values > 0 ) ? 1 : 0 ) );

	if( number_of_record_sets > 0 )
	{
		result = libpff_table_get_number_of_entries(
		          table,
		          &number_of_entries,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 node->number_of_values );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "table->flags & LIBPFF_TABLE_FLAG_MISSING_RECORD_ENTRY_DATA",
	 ( table->flags & LIBPFF_TABLE_FLAG_MISSING_RECORD_ENTRY_DATA ),
	 0 );

	for( value_index = 0;
	     value_index < node->number_of_values;
	     value_index++ )
	{
		value = &( node->values[ value_index ] );

		result = libpff_table_get_record_entry_by_index(
		          table,
		          0,
		          value_index,
		          (libpff_record_entry_t **) &record_entry,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "record_entry->identifier.entry_type",
		 record_entry->identifier.entry_type,
		 (uint32_t) value->entry_type );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "record_entry->identifier.value_type",
		 record_entry->identifier.value_type,
		 (uint32_t) value->value_type );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "record_entry->value_data_size",
		 record_entry->value_data_size,
		 (size_t) value->value_data_size );

		if( value->value_data_size == 0 )
		{
			continue;
		}
		if( value->object_identifier != 0 )
		{
			byte_stream_copy_from_uint32_little_endian(
			 expected_data,
			 value->object_identifier );

			byte_stream_copy_from_uint32_little_endian(
			 &( expected_data[ 4 ] ),
			 value->seed );
		}
		else
		{
			pff_test_write_property_context_fill_data(
			 expected_data,
			 value->value_type,
			 value->value_data_size,
			 value->seed );
		}
		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "record_entry->value_data",
		 record_entry->value_data );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "record_entry->value_data",
		 memory_compare( record_entry->value_data, expected_data, value->value_data_size ),
		 0 );
	}
	result = libpff_table_free(
	          &table,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	fprintf(
	 stdout,
	 "node: 0x%08" PRIx32 " number of values: %d value: %d",
	 node->identifier,
	 node->number_of_values,
	 value_index );

	if( value != NULL )
	{
		fprintf(
		 stdout,
		 " entry type: 0x%04" PRIx16 " value type: 0x%04" PRIx16 " size: %" PRIu32 "",
		 value->entry_type,
		 value->value_type,
		 value->value_data_size );
	}
	fprintf(
	 stdout,
	 "\n" );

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

/* Tests the libpff_write_property_context_sort_property_indexes function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_sort_property_indexes(
     void )
{
	int property_indexes[ 1000 ];
	uint8_t is_used[ 1000 ];
	uint8_t value_data[ 4 ] = { 0, 0, 0, 0 };

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	uint32_t value                            = 1;
	int number_of_property_indexes            = 0;
	int property_index                        = 0;
	int result                                = 0;
	int swap_index                            = 0;
	int test_number                           = 0;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	while( property_set->number_of_properties < 1000 )
	{
		value = ( value * 1103515245UL ) + 12345;

		result = libpff_write_property_set_set_value(
		          property_set,
		          NULL,
		          (uint16_t) ( ( ( value >> 8 ) & 0x7fff ) | 1 ),
		          0x0003,
		          value_data,
		          4,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* Test 0 up to 1000 shuffled indexes, 1000 indexes that are sorted (test 1001)
	 * and 1000 indexes that are sorted in reverse (test 1002)
	 */
	for( test_number = 0;
	     test_number <= 1002;
	     test_number++ )
	{
		number_of_property_indexes = ( test_number <= 1000 ) ? test_number : 1000;

		if( test_number <= 1000 )
		{
			for( property_index = 0;
			     property_index < number_of_property_indexes;
			     property_index++ )
			{
				property_indexes[ property_index ] = property_index;
			}
			for( property_index = number_of_property_indexes - 1;
			     property_index > 0;
			     property_index-- )
			{
				value = ( value * 1103515245UL ) + 12345;

				swap_index = (int) ( ( value >> 8 ) % (uint32_t) ( property_index + 1 ) );

				result                             = property_indexes[ property_index ];
				property_indexes[ property_index ] = property_indexes[ swap_index ];
				property_indexes[ swap_index ]     = result;
			}
		}
		else if( test_number == 1002 )
		{
			for( property_index = 0;
			     property_index < 500;
			     property_index++ )
			{
				result                                   = property_indexes[ property_index ];
				property_indexes[ property_index ]       = property_indexes[ 999 - property_index ];
				property_indexes[ 999 - property_index ] = result;
			}
		}
		result = libpff_write_property_context_sort_property_indexes(
		          property_set,
		          property_indexes,
		          number_of_property_indexes,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		memory_set(
		 is_used,
		 0,
		 1000 );

		for( property_index = 0;
		     property_index < number_of_property_indexes;
		     property_index++ )
		{
			if( ( property_indexes[ property_index ] < 0 )
			 || ( property_indexes[ property_index ] >= 1000 )
			 || ( is_used[ property_indexes[ property_index ] ] != 0 ) )
			{
				goto on_error;
			}
			is_used[ property_indexes[ property_index ] ] = 1;

			if( ( property_index > 0 )
			 && ( property_set->properties[ property_indexes[ property_index - 1 ] ].entry_type >= property_set->properties[ property_indexes[ property_index ] ].entry_type ) )
			{
				fprintf(
				 stdout,
				 "%s:%d test: %d index: %d is not sorted\n",
				 __FILE__,
				 __LINE__,
				 test_number,
				 property_index );

				goto on_error;
			}
		}
	}
	/* Test error cases
	 */
	result = libpff_write_property_context_sort_property_indexes(
	          NULL,
	          property_indexes,
	          1000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_context_sort_property_indexes(
	          property_set,
	          NULL,
	          1000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_context_sort_property_indexes(
	          property_set,
	          property_indexes,
	          -1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_context_sort_property_indexes(
	          property_set,
	          property_indexes,
	          1001,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	property_indexes[ 500 ] = 1000;

	result = libpff_write_property_context_sort_property_indexes(
	          property_set,
	          property_indexes,
	          1000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	property_indexes[ 500 ] = -1;

	result = libpff_write_property_context_sort_property_indexes(
	          property_set,
	          property_indexes,
	          1000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_property_context_write function with the properties
 * of the property context of [MS-PST] 3.8 and 3.10
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_write_sample(
     void )
{
	uint8_t block_data[ 258 ];

	pff_test_write_ltp_file_t file;

	/* The values of [MS-PST] 3.10: the entry type, the value type, the offset in
	 * and the size of the value data in the sample, an inline value has no offset
	 * The heap allocations are made in the order the values are set
	 */
	uint32_t test_values[ 11 ][ 4 ] = {
		{ 0x67ff, 0x0003, 0, 0x00000000UL },
		{ 0x0ff9, 0x0102, 0x6c, 16 },
		{ 0x0e38, 0x0003, 0, 0x00000000UL },
		{ 0x3001, 0x001f, 0x7c, 16 },
		{ 0x0e34, 0x0102, 0x8c, 24 },
		{ 0x6633, 0x000b, 0, 0x00000001UL },
		{ 0x35e0, 0x0102, 0xa4, 24 },
		{ 0x35df, 0x0003, 0, 0x00000089UL },
		{ 0x35e7, 0x0102, 0xbc, 24 },
		{ 0x35e3, 0x0102, 0xd4, 24 },
		{ 0x66fa, 0x0003, 0, 0x000e000dUL } };

	uint8_t value_data[ 4 ];

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	ssize_t read_count                        = 0;
	off64_t file_offset                       = 0;
	uint64_t data_identifier                  = 0;
	uint64_t identifier                       = 0;
	uint64_t number_of_live_blocks            = 0;
	uint16_t data_size                        = 0;
	uint8_t flags                             = 0;
	int result                                = 0;
	int spill_policy                          = 0;
	int test_index                            = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( spill_policy = LIBPFF_WRITE_SPILL_IMMEDIATELY;
	     spill_policy <= LIBPFF_WRITE_SPILL_AT_WRITE;
	     spill_policy++ )
	{
		result = libpff_write_property_set_initialize(
		          &property_set,
		          (uint8_t) spill_policy,
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		for( test_index = 0;
		     test_index < 11;
		     test_index++ )
		{
			if( test_values[ test_index ][ 2 ] != 0 )
			{
				result = libpff_write_property_set_set_value(
				          property_set,
				          file.ndb,
				          (uint16_t) test_values[ test_index ][ 0 ],
				          (uint16_t) test_values[ test_index ][ 1 ],
				          &( pff_test_write_property_context_data1[ test_values[ test_index ][ 2 ] ] ),
				          (size_t) test_values[ test_index ][ 3 ],
				          &error );
			}
			else
			{
				byte_stream_copy_from_uint32_little_endian(
				 value_data,
				 test_values[ test_index ][ 3 ] );

				result = libpff_write_property_set_set_value(
				          property_set,
				          file.ndb,
				          (uint16_t) test_values[ test_index ][ 0 ],
				          (uint16_t) test_values[ test_index ][ 1 ],
				          value_data,
				          ( test_values[ test_index ][ 1 ] == 0x000b ) ? 1 : 4,
				          &error );
			}
			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
		/* No transaction and no sub node tree are needed
		 */
		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          NULL,
		          NULL,
		          0,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_set_free(
		          &property_set,
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* The property context is a single block
		 */
		result = pff_test_write_property_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 (uint64_t) ( spill_policy - LIBPFF_WRITE_SPILL_IMMEDIATELY ) + 1 );

		result = libpff_write_block_index_get_entry(
		          file.ndb->block_index,
		          number_of_live_blocks - 1,
		          &identifier,
		          &file_offset,
		          &data_size,
		          &flags,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "identifier",
		 identifier,
		 data_identifier );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "data_size",
		 data_size,
		 258 );

		result = libpff_write_io_flush(
		          file.ndb->io,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		read_count = libbfio_handle_read_buffer_at_offset(
		              file.file_io_handle,
		              block_data,
		              258,
		              file_offset,
		              &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) 258 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "block_data",
		 memory_compare( block_data, pff_test_write_property_context_data1, 258 ),
		 0 );
	}
	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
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
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_property_context_write function: error cases,
 * the sub node tree and the transaction
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_write(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_property_set_t *property_set   = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	libpff_write_transaction_t *transaction     = NULL;
	uint8_t *data                               = pff_test_write_property_context_data;
	uint64_t data_identifier                    = 0;
	uint64_t number_of_live_blocks              = 0;
	uint64_t sub_nodes_identifier               = 0;
	int result                                  = 0;
	int spill_policy                            = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x5a,
	 PFF_TEST_WRITE_PROPERTY_CONTEXT_DATA_SIZE );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( spill_policy = LIBPFF_WRITE_SPILL_IMMEDIATELY;
	     spill_policy <= LIBPFF_WRITE_SPILL_AT_WRITE;
	     spill_policy++ )
	{
		result = libpff_write_property_set_initialize(
		          &property_set,
		          (uint8_t) spill_policy,
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          0x3001,
		          0x001f,
		          data,
		          16,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* Test error cases
		 */
		result = libpff_write_property_context_write(
		          NULL,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_property_context_write(
		          property_set,
		          NULL,
		          transaction,
		          sub_node_tree,
		          0,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0,
		          NULL,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		/* A property set with an open stream cannot be written
		 */
		result = libpff_write_property_set_open_stream(
		          property_set,
		          file.ndb,
		          0x1000,
		          0x0102,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_property_set_abort_stream(
		          property_set,
		          file.ndb,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* 2 values larger than a heap allocation: 2 and 3 blocks
		 */
		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          0x1001,
		          0x0102,
		          data,
		          10000,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          0x1002,
		          0x0102,
		          data,
		          3581,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          0x1003,
		          0x0102,
		          data,
		          3580,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* A sub node tree is needed for values larger than a heap allocation
		 */
		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          NULL,
		          0,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "sub_node_tree->number_of_entries",
		 sub_node_tree->number_of_entries,
		 0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "transaction->number_of_ranges",
		 transaction->number_of_ranges,
		 0 );

		result = pff_test_write_property_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 (uint64_t) ( ( spill_policy == LIBPFF_WRITE_SPILL_IMMEDIATELY ) ? 4 : 0 ) );

		/* Test regular cases
		 */
		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0,
		          &data_identifier,
		          NULL,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "sub_node_tree->number_of_entries",
		 sub_node_tree->number_of_entries,
		 2 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "sub_node_tree->entries[ 0 ].identifier & 0x1f",
		 ( sub_node_tree->entries[ 0 ].identifier & 0x1f ),
		 (uint32_t) 0x1f );

		if( ( sub_node_tree->entries[ 0 ].data_identifier == 0 )
		 || ( sub_node_tree->entries[ 1 ].data_identifier == 0 )
		 || ( sub_node_tree->entries[ 0 ].identifier == sub_node_tree->entries[ 1 ].identifier ) )
		{
			goto on_error;
		}
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_node_tree->entries[ 0 ].sub_nodes_identifier",
		 sub_node_tree->entries[ 0 ].sub_nodes_identifier,
		 (uint64_t) 0 );

		/* The property set is not changed
		 */
		PFF_TEST_ASSERT_EQUAL_INT(
		 "property_set->number_of_properties",
		 property_set->number_of_properties,
		 4 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "property_set->properties[ 1 ].flags",
		 property_set->properties[ 1 ].flags,
		 ( ( spill_policy == LIBPFF_WRITE_SPILL_IMMEDIATELY ) ? LIBPFF_WRITE_PROPERTY_FLAG_SPILLED : 0 ) );

		result = pff_test_write_property_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 (uint64_t) 5 );

		result = libpff_write_sub_node_tree_write(
		          sub_node_tree,
		          file.ndb,
		          transaction,
		          &sub_nodes_identifier,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* With the spill policy immediately the blocks of the values are part
		 * of the transactions of the properties, with the spill policy at write
		 * of the transaction of the property context
		 */
		result = libpff_write_ndb_rollback(
		          file.ndb,
		          transaction,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_property_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 (uint64_t) ( ( spill_policy == LIBPFF_WRITE_SPILL_IMMEDIATELY ) ? 4 : 0 ) );

		result = libpff_write_property_set_free(
		          &property_set,
		          file.ndb,
		          1,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_property_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 (uint64_t) 0 );

		sub_node_tree->number_of_entries = 0;
		sub_node_tree->is_sorted         = 1;
	}
	/* Test a write error: 3 values of 1 MiB exceed the buffer of the write IO
	 * The sub node tree is not changed and the property set can be freed
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x1001,
	          0x0102,
	          data,
	          1048576,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x1002,
	          0x0102,
	          data,
	          1048576,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x1003,
	          0x0102,
	          data,
	          1048576,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x0000803f,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x0000801f,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file.file_io_handle,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_context_write(
	          property_set,
	          file.ndb,
	          NULL,
	          sub_node_tree,
	          0,
	          &data_identifier,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "file.ndb->state",
	 file.ndb->state,
	 LIBPFF_WRITE_STATE_FAILED );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 2 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 3 );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_transaction_free(
	          &transaction,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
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
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the size property of the libpff_write_property_context_write function
 * The value of the size property is the size of the data of the node and
 * of the data of the sub nodes in the sub node tree, as written by Outlook
 * for the message size, it does not exceed 0x7fffffff
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_write_size(
     void )
{
	uint8_t size_data[ 4 ] = { 0, 0, 0, 0 };

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_property_set_t *property_set   = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	libpff_write_transaction_t *transaction     = NULL;
	const uint8_t *value_data                   = NULL;
	uint8_t *data                               = pff_test_write_property_context_data;
	size_t value_data_size                      = 0;
	uint64_t data_identifier                    = 0;
	uint64_t data_size                          = 0;
	uint64_t sub_nodes_data_size                = 0;
	uint32_t value_32bit                        = 0;
	uint16_t block_data_size                    = 0;
	uint16_t value_type                         = 0;
	int result                                  = 0;
	int test_index                              = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	memory_set(
	 data,
	 0x5a,
	 PFF_TEST_WRITE_PROPERTY_CONTEXT_DATA_SIZE );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test 0: the size of the heap, of a sub node that was appended before and
	 *         of the sub node of a value
	 * Test 1: of a size of 4 GiB and more the lower 32 bits are stored
	 * Test 2: without sub node tree the size is that of the heap
	 */
	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		result = libpff_write_property_set_initialize(
		          &property_set,
		          LIBPFF_WRITE_SPILL_AT_WRITE,
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          0x3001,
		          0x001f,
		          data,
		          16,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          0x0e08,
		          0x0003,
		          size_data,
		          4,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		if( test_index < 2 )
		{
			result = libpff_write_sub_node_tree_initialize(
			          &sub_node_tree,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_sub_node_tree_append(
			          sub_node_tree,
			          0x00000692UL,
			          0x00000104UL,
			          0,
			          ( test_index == 0 ) ? 164 : ( (uint64_t) 1 << 32 ) + 0x80000000UL,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_property_set_set_value(
			          property_set,
			          file.ndb,
			          0x1000,
			          0x0102,
			          data,
			          5000,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
		data_size = 0;

		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0x0e08,
		          &data_identifier,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		/* The heap consists of: the header (12), the header of the b-tree-on-heap (8),
		 * the value (16), the records (8 each) and the page map (4 + 2 per allocation + 2)
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_size",
		 data_size,
		 (uint64_t) ( ( test_index < 2 ) ? 72 : 64 ) );

		result = libpff_write_block_index_get_data_size_by_identifier(
		          file.ndb->block_index,
		          data_identifier,
		          &block_data_size,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "block_data_size",
		 (uint64_t) block_data_size,
		 data_size );

		if( test_index < 2 )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "sub_node_tree->number_of_entries",
			 sub_node_tree->number_of_entries,
			 2 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "sub_node_tree->entries[ 1 ].data_size",
			 sub_node_tree->entries[ 1 ].data_size,
			 (uint64_t) 5000 );

			result = libpff_write_sub_node_tree_get_data_size(
			          sub_node_tree,
			          &sub_nodes_data_size,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
		else
		{
			sub_nodes_data_size = 0;
		}
		result = libpff_write_property_set_get_value(
		          property_set,
		          0x0e08,
		          &value_type,
		          &value_data,
		          &value_data_size,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "value_data_size",
		 value_data_size,
		 (size_t) 4 );

		byte_stream_copy_to_uint32_little_endian(
		 value_data,
		 value_32bit );

		if( test_index == 1 )
		{
			/* The lower 32 bits of 6 GiB + 72 + 5000
			 */
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "value_32bit",
			 value_32bit,
			 (uint32_t) ( 0x80000000UL + 72 + 5000 ) );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "value_32bit",
			 (uint64_t) value_32bit,
			 data_size + sub_nodes_data_size );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "value_32bit",
			 value_32bit,
			 (uint32_t) ( ( test_index == 0 ) ? 72 + 164 + 5000 : 64 ) );
		}
		/* The size property must exist as a 32-bit integer
		 */
		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0x0e20,
		          &data_identifier,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		result = libpff_write_property_context_write(
		          property_set,
		          file.ndb,
		          transaction,
		          sub_node_tree,
		          0x3001,
		          &data_identifier,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
		 result,
		 error );

		if( sub_node_tree != NULL )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "sub_node_tree->number_of_entries",
			 sub_node_tree->number_of_entries,
			 2 );

			result = libpff_write_sub_node_tree_free(
			          &sub_node_tree,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
		result = libpff_write_property_set_free(
		          &property_set,
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = libpff_write_transaction_free(
	          &transaction,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Sets a value in a property set using a stream and in the expected values of a node
 * The value data is determined by the size and the seed and written in parts of 7000 bytes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_set_stream(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     pff_test_write_property_context_node_t *node,
     uint16_t entry_type,
     uint16_t value_type,
     uint32_t value_data_size,
     uint32_t seed )
{
	libcerror_error_t *error = NULL;
	size_t write_size        = 0;
	ssize_t write_count      = 0;
	uint32_t data_offset     = 0;
	int result               = 0;

	pff_test_write_property_context_fill_data(
	 pff_test_write_property_context_data,
	 value_type,
	 value_data_size,
	 seed );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          ndb,
	          entry_type,
	          value_type,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	while( data_offset < value_data_size )
	{
		write_size = value_data_size - data_offset;

		if( write_size > 7000 )
		{
			write_size = 7000;
		}
		write_count = libpff_write_property_set_write_stream(
		               property_set,
		               &( pff_test_write_property_context_data[ data_offset ] ),
		               write_size,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) write_size );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		data_offset += (uint32_t) write_size;
	}
	if( node == NULL )
	{
		result = libpff_write_property_set_abort_stream(
		          property_set,
		          ndb,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );
	}
	else
	{
		result = libpff_write_property_set_close_stream(
		          property_set,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_property_context_node_set_value(
		          node,
		          entry_type,
		          value_type,
		          value_data_size,
		          seed,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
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
	return( 0 );
}

/* Tests writing a file of nodes with a property context and reading
 * the nodes using the read functions of the library
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_file(
     uint8_t encryption_type )
{
	char filename[ 1024 ];

	pff_test_write_ltp_file_t file;
	pff_test_write_property_context_node_t nodes[ PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES ];

	/* The numbers of properties: 447 and 448 are the limits of
	 * a single array of records
	 */
	uint32_t test_numbers_of_properties[ 5 ] = { 0, 1, 447, 448, 5000 };

	libcerror_error_t *error                       = NULL;
	libpff_write_data_tree_t *data_tree            = NULL;
	libpff_write_property_set_t *property_set      = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree    = NULL;
	pff_test_write_property_context_node_t *node   = NULL;
	ssize_t write_count                            = 0;
	uint16_t *value_type_values                    = NULL;
	uint64_t data_identifier                       = 0;
	uint64_t data_size                             = 0;
	uint64_t expected_number_of_live_blocks        = 0;
	uint64_t number_of_live_blocks                 = 0;
	uint32_t object_identifier                     = 0;
	uint32_t property_number                       = 0;
	uint32_t value_data_size                       = 0;
	uint16_t entry_type                            = 0;
	uint16_t value_type                            = 0;
	int expected_number_of_sub_nodes               = 0;
	int node_index                                 = 0;
	int number_of_nodes                            = 0;
	int print_count                                = 0;
	int result                                     = 0;
	int size_index                                 = 0;
	int spill_policy                               = 0;
	int test_index                                 = 0;
	int value_type_index                           = 0;

	memory_set(
	 nodes,
	 0,
	 sizeof( pff_test_write_property_context_node_t ) * PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	print_count = narrow_string_snprintf(
	               filename,
	               sizeof( filename ),
	               "%s%spff_test_write_property_context.%s.pst",
	               ( pff_test_write_property_context_output_directory != NULL ) ? pff_test_write_property_context_output_directory : "",
	               ( pff_test_write_property_context_output_directory != NULL ) ? "/" : "",
	               ( encryption_type == LIBPFF_ENCRYPTION_TYPE_NONE ) ? "none" : "compressible" );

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
	          encryption_type,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* The type matrix: a node per spill policy and value type with a value
	 * of every size, a value with a size that is not valid for the value type
	 * must be rejected
	 */
	for( spill_policy = LIBPFF_WRITE_SPILL_IMMEDIATELY;
	     spill_policy <= LIBPFF_WRITE_SPILL_AT_WRITE;
	     spill_policy++ )
	{
		for( value_type_index = 0;
		     value_type_index < PFF_TEST_WRITE_PROPERTY_CONTEXT_NUMBER_OF_VALUE_TYPES;
		     value_type_index++ )
		{
			value_type_values = pff_test_write_property_context_value_types[ value_type_index ];
			value_type        = value_type_values[ 0 ];

			PFF_TEST_ASSERT_LESS_THAN_INT(
			 "number_of_nodes",
			 number_of_nodes,
			 PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

			node = &( nodes[ number_of_nodes++ ] );

			result = libpff_write_property_set_initialize(
			          &property_set,
			          (uint8_t) spill_policy,
			          NULL,
			          0,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			expected_number_of_sub_nodes = 0;

			for( size_index = 0;
			     size_index < PFF_TEST_WRITE_PROPERTY_CONTEXT_NUMBER_OF_SIZES;
			     size_index++ )
			{
				value_data_size = pff_test_write_property_context_sizes[ size_index ];

				/* The values are set in descending order of the entry type
				 */
				entry_type = (uint16_t) ( 0x1fff - size_index );

				if( pff_test_write_property_context_is_valid_size(
				     value_type,
				     value_type_values[ 1 ],
				     value_type_values[ 2 ],
				     value_data_size ) != 0 )
				{
					result = pff_test_write_property_context_set_value(
					          property_set,
					          file.ndb,
					          node,
					          entry_type,
					          value_type,
					          value_data_size,
					          (uint32_t) ( number_of_nodes * 16 ) + size_index );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					if( value_data_size > LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
					{
						expected_number_of_sub_nodes++;
					}
				}
				else
				{
					pff_test_write_property_context_fill_data(
					 pff_test_write_property_context_data,
					 value_type,
					 value_data_size,
					 0 );

					result = libpff_write_property_set_set_value(
					          property_set,
					          file.ndb,
					          entry_type,
					          value_type,
					          pff_test_write_property_context_data,
					          (size_t) value_data_size,
					          &error );

					PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
					 result,
					 error );
				}
			}
			result = pff_test_write_property_context_write_node(
			          &property_set,
			          file.ndb,
			          node,
			          NULL,
			          0 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "node->number_of_sub_nodes",
			 node->number_of_sub_nodes,
			 expected_number_of_sub_nodes );
		}
	}
	/* Nodes with a number of properties of different value types
	 * that are set in a scattered order of the entry type
	 */
	for( test_index = 0;
	     test_index < 5;
	     test_index++ )
	{
		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "number_of_nodes",
		 number_of_nodes,
		 PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

		node = &( nodes[ number_of_nodes++ ] );

		result = libpff_write_property_set_initialize(
		          &property_set,
		          (uint8_t) ( ( ( test_index % 2 ) == 0 ) ? LIBPFF_WRITE_SPILL_IMMEDIATELY : LIBPFF_WRITE_SPILL_AT_WRITE ),
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		for( property_number = 0;
		     property_number < test_numbers_of_properties[ test_index ];
		     property_number++ )
		{
			entry_type = (uint16_t) ( ( ( property_number * 7919 ) % 65534 ) + 1 );

			switch( property_number % 6 )
			{
				case 0:
					value_type      = 0x0003;
					value_data_size = 4;
					break;

				case 1:
					value_type      = 0x001f;
					value_data_size = ( property_number % 50 ) * 2;
					break;

				case 2:
					value_type      = 0x0102;
					value_data_size = property_number % 200;
					break;

				case 3:
					value_type      = 0x000b;
					value_data_size = 1;
					break;

				case 4:
					value_type      = 0x0014;
					value_data_size = 8;
					break;

				default:
					value_type      = 0x0048;
					value_data_size = 16;
					break;
			}
			result = pff_test_write_property_context_set_value(
			          property_set,
			          file.ndb,
			          node,
			          entry_type,
			          value_type,
			          value_data_size,
			          property_number );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		result = pff_test_write_property_context_write_node(
		          &property_set,
		          file.ndb,
		          node,
		          NULL,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "node->number_of_sub_nodes",
		 node->number_of_sub_nodes,
		 0 );
	}
	/* A node with values that were replaced and removed
	 */
	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "number_of_nodes",
	 number_of_nodes,
	 PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

	node = &( nodes[ number_of_nodes++ ] );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1000,
	          0x0102,
	          5000,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1001,
	          0x001f,
	          100,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1002,
	          0x0003,
	          4,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1003,
	          0x0102,
	          9000,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1004,
	          0x001e,
	          3580,
	          5 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1005,
	          0x0102,
	          20000,
	          6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1000,
	          0x0003,
	          4,
	          7 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1001,
	          0x0102,
	          8177,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1003,
	          0x001f,
	          30000,
	          9 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x1002,
	          0x0040,
	          8,
	          10 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_remove_value(
	          property_set,
	          file.ndb,
	          0x1004,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_node_remove_value(
	          node,
	          0x1004 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_remove_value(
	          property_set,
	          file.ndb,
	          0x1005,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_node_remove_value(
	          node,
	          0x1005 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_write_node(
	          &property_set,
	          file.ndb,
	          node,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "node->number_of_sub_nodes",
	 node->number_of_sub_nodes,
	 2 );

	/* A node with values that were set using a stream and with mirror properties
	 */
	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "number_of_nodes",
	 number_of_nodes,
	 PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

	node = &( nodes[ number_of_nodes++ ] );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          libpff_write_property_set_message_mirror_properties,
	          LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_set_stream(
	          property_set,
	          file.ndb,
	          node,
	          0x1000,
	          0x0102,
	          100000,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_stream(
	          property_set,
	          file.ndb,
	          node,
	          0x1001,
	          0x001f,
	          200,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_stream(
	          property_set,
	          file.ndb,
	          node,
	          0x1002,
	          0x001e,
	          0,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_stream(
	          property_set,
	          file.ndb,
	          node,
	          0x0037,
	          0x001f,
	          10000,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x0e04,
	          0x001f,
	          5000,
	          5 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x0e07,
	          0x0003,
	          4,
	          6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A stream that is aborted
	 */
	result = pff_test_write_property_context_set_stream(
	          property_set,
	          file.ndb,
	          NULL,
	          0x1003,
	          0x0102,
	          50000,
	          7 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_stream(
	          property_set,
	          file.ndb,
	          node,
	          0x1004,
	          0x0102,
	          3581,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_write_node(
	          &property_set,
	          file.ndb,
	          node,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "node->number_of_sub_nodes",
	 node->number_of_sub_nodes,
	 4 );

	/* A node with an object value, the object is the data of a sub node
	 */
	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "number_of_nodes",
	 number_of_nodes,
	 PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

	node = &( nodes[ number_of_nodes++ ] );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_data_tree_initialize(
	          &data_tree,
	          file.ndb,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	pff_test_write_property_context_fill_data(
	 pff_test_write_property_context_data,
	 0x0102,
	 20000,
	 1 );

	write_count = libpff_write_data_tree_write_buffer(
	               data_tree,
	               pff_test_write_property_context_data,
	               20000,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 20000 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_data_tree_finalize(
	          data_tree,
	          &data_identifier,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_data_tree_free(
	          &data_tree,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_ndb_allocate_node_identifier(
	          file.ndb,
	          LIBPFF_NODE_IDENTIFIER_TYPE_LOCAL_DESCRIPTOR_VALUE,
	          &object_identifier,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          object_identifier,
	          data_identifier,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x3705,
	          0x0003,
	          4,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_set_object(
	          property_set,
	          file.ndb,
	          0x3701,
	          object_identifier,
	          20000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_context_node_set_value(
	          node,
	          0x3701,
	          0x000d,
	          8,
	          20000,
	          object_identifier );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_set_value(
	          property_set,
	          file.ndb,
	          node,
	          0x3704,
	          0x001f,
	          4000,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_context_write_node(
	          &property_set,
	          file.ndb,
	          node,
	          sub_node_tree,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "node->number_of_sub_nodes",
	 node->number_of_sub_nodes,
	 2 );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	/* Property contexts that are rolled back leave no block that is not deleted
	 */
	result = pff_test_write_property_context_get_number_of_live_blocks(
	          file.ndb,
	          &expected_number_of_live_blocks );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( spill_policy = LIBPFF_WRITE_SPILL_IMMEDIATELY;
	     spill_policy <= LIBPFF_WRITE_SPILL_AT_WRITE;
	     spill_policy++ )
	{
		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "number_of_nodes",
		 number_of_nodes,
		 PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES );

		/* The node is not added and hence not counted
		 */
		node = &( nodes[ number_of_nodes ] );

		result = libpff_write_property_set_initialize(
		          &property_set,
		          (uint8_t) spill_policy,
		          NULL,
		          0,
		          &error );

		PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_property_context_set_value(
		          property_set,
		          file.ndb,
		          node,
		          0x1000,
		          0x0102,
		          100000,
		          1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_property_context_set_value(
		          property_set,
		          file.ndb,
		          node,
		          0x1001,
		          0x001f,
		          3582,
		          2 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_property_context_set_value(
		          property_set,
		          file.ndb,
		          node,
		          0x1002,
		          0x0003,
		          4,
		          3 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_property_context_set_value(
		          property_set,
		          file.ndb,
		          node,
		          0x1003,
		          0x0102,
		          3580,
		          4 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_property_context_set_stream(
		          property_set,
		          file.ndb,
		          node,
		          0x1004,
		          0x0102,
		          50000,
		          5 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_property_context_write_node(
		          &property_set,
		          file.ndb,
		          node,
		          NULL,
		          1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "node->number_of_sub_nodes",
		 node->number_of_sub_nodes,
		 3 );

		result = pff_test_write_property_context_get_number_of_live_blocks(
		          file.ndb,
		          &number_of_live_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_live_blocks",
		 number_of_live_blocks,
		 expected_number_of_live_blocks );

		node->number_of_values = 0;
	}
	/* Read the nodes
	 */
	result = pff_test_write_ltp_file_open_read(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	for( node_index = 0;
	     node_index < number_of_nodes;
	     node_index++ )
	{
		result = pff_test_write_property_context_check_node(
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

	PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_run_validator(
	          filename,
	          "ltp",
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_property_context_output_directory == NULL )
	{
		remove(
		 filename );
	}
	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES;
	     node_index++ )
	{
		if( nodes[ node_index ].values != NULL )
		{
			memory_free(
			 nodes[ node_index ].values );
		}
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
	if( data_tree != NULL )
	{
		libpff_write_data_tree_free(
		 &data_tree,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	for( node_index = 0;
	     node_index < PFF_TEST_WRITE_PROPERTY_CONTEXT_MAXIMUM_NUMBER_OF_NODES;
	     node_index++ )
	{
		if( nodes[ node_index ].values != NULL )
		{
			memory_free(
			 nodes[ node_index ].values );
		}
	}
	return( 0 );
}

/* Tests writing a file without encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_file_none(
     void )
{
	return( pff_test_write_property_context_file(
	         LIBPFF_ENCRYPTION_TYPE_NONE ) );
}

/* Tests writing a file with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_file_compressible(
     void )
{
	return( pff_test_write_property_context_file(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE ) );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the libpff_write_property_context_write function with malloc and realloc failing
 * Either the function succeeds or the sub node tree is not changed and
 * the blocks that were written are part of the transaction
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_context_write_memory_failure(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                    = NULL;
	libpff_write_property_set_t *property_set   = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	libpff_write_transaction_t *transaction     = NULL;
	uint8_t *data                               = pff_test_write_property_context_data;
	uint64_t data_identifier                    = 0;
	uint64_t number_of_live_blocks              = 0;
	uint16_t entry_type                         = 0;
	int number_of_failures                      = 0;
	int result                                  = 0;
	int test_number                             = 0;
	int test_type                               = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	/* The test types are: 0 malloc failing and 1 realloc failing
	 */
	for( test_type = 0;
	     test_type < 2;
	     test_type++ )
	{
		for( test_number = 0;
		     test_number < 128;
		     test_number++ )
		{
			result = pff_test_write_ltp_file_open_write(
			          &file,
			          NULL,
			          LIBPFF_ENCRYPTION_TYPE_NONE,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_transaction_initialize(
			          &transaction,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_sub_node_tree_initialize(
			          &sub_node_tree,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_sub_node_tree_append(
			          sub_node_tree,
			          0x0000803f,
			          0,
			          0,
			          0,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_property_set_initialize(
			          &property_set,
			          LIBPFF_WRITE_SPILL_AT_WRITE,
			          NULL,
			          0,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			/* The values need 3 pages of the heap and 2 sub nodes
			 */
			for( entry_type = 0x1000;
			     entry_type < 0x1020;
			     entry_type++ )
			{
				result = libpff_write_property_set_set_value(
				          property_set,
				          NULL,
				          entry_type,
				          0x0102,
				          data,
				          ( entry_type == 0x1008 ) ? 9000 : ( ( entry_type == 0x1010 ) ? 20000 : 600 ),
				          &error );

				PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );
			}
			if( test_type == 0 )
			{
				pff_test_malloc_attempts_before_fail = test_number;
			}
			else
			{
				pff_test_realloc_attempts_before_fail = test_number;
			}
			result = libpff_write_property_context_write(
			          property_set,
			          file.ndb,
			          transaction,
			          sub_node_tree,
			          0,
			          &data_identifier,
			          NULL,
			          &error );

			if( ( pff_test_malloc_attempts_before_fail != -1 )
			 || ( pff_test_realloc_attempts_before_fail != -1 ) )
			{
				/* The allocation that should have failed was not reached
				 */
				pff_test_malloc_attempts_before_fail  = -1;
				pff_test_realloc_attempts_before_fail = -1;

				PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "sub_node_tree->number_of_entries",
				 sub_node_tree->number_of_entries,
				 3 );

				test_number = 128;
			}
			else
			{
				PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_FAILURE(
				 result,
				 error );

				number_of_failures++;

				PFF_TEST_ASSERT_EQUAL_INT(
				 "sub_node_tree->number_of_entries",
				 sub_node_tree->number_of_entries,
				 1 );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "sub_node_tree->is_sorted",
				 sub_node_tree->is_sorted,
				 1 );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "property_set->number_of_properties",
				 property_set->number_of_properties,
				 32 );

				if( file.ndb->state == LIBPFF_WRITE_STATE_WRITING )
				{
					result = libpff_write_ndb_rollback(
					          file.ndb,
					          transaction,
					          &error );

					PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
					 result,
					 error );

					result = pff_test_write_property_context_get_number_of_live_blocks(
					          file.ndb,
					          &number_of_live_blocks );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					PFF_TEST_ASSERT_EQUAL_UINT64(
					 "number_of_live_blocks",
					 number_of_live_blocks,
					 (uint64_t) 0 );
				}
			}
			result = libpff_write_property_set_free(
			          &property_set,
			          file.ndb,
			          1,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_sub_node_tree_free(
			          &sub_node_tree,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_transaction_free(
			          &transaction,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );

			result = pff_test_write_ltp_file_close(
			          &file,
			          &error );

			PFF_TEST_WRITE_PROPERTY_CONTEXT_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	/* At least the property indexes, the value identifiers, the sub node
	 * entry indexes, the heap and the b-tree-on-heap are allocated
	 */
	if( number_of_failures < 5 )
	{
		fprintf(
		 stdout,
		 "%s:%d number of failures: %d is too small\n",
		 __FILE__,
		 __LINE__,
		 number_of_failures );

		goto on_error;
	}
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
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	if( transaction != NULL )
	{
		libpff_write_transaction_free(
		 &transaction,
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
		pff_test_write_property_context_output_directory = argv[ 1 ];
	}
#endif
	pff_test_write_property_context_data = (uint8_t *) memory_allocate(
	                                                    PFF_TEST_WRITE_PROPERTY_CONTEXT_DATA_SIZE );

	pff_test_write_property_context_expected_data = (uint8_t *) memory_allocate(
	                                                             PFF_TEST_WRITE_PROPERTY_CONTEXT_DATA_SIZE );

	if( ( pff_test_write_property_context_data == NULL )
	 || ( pff_test_write_property_context_expected_data == NULL ) )
	{
		goto on_error;
	}
	PFF_TEST_RUN(
	 "libpff_write_property_context_sort_property_indexes",
	 pff_test_write_property_context_sort_property_indexes );

	PFF_TEST_RUN(
	 "libpff_write_property_context_write_sample",
	 pff_test_write_property_context_write_sample );

	PFF_TEST_RUN(
	 "libpff_write_property_context_write",
	 pff_test_write_property_context_write );

	PFF_TEST_RUN(
	 "libpff_write_property_context_write_size",
	 pff_test_write_property_context_write_size );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_property_context_write_memory_failure",
	 pff_test_write_property_context_write_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	PFF_TEST_RUN(
	 "libpff_write_property_context_file_none",
	 pff_test_write_property_context_file_none );

	PFF_TEST_RUN(
	 "libpff_write_property_context_file_compressible",
	 pff_test_write_property_context_file_compressible );

	memory_free(
	 pff_test_write_property_context_data );

	memory_free(
	 pff_test_write_property_context_expected_data );

#elif !defined( HAVE_WIDE_SYSTEM_CHARACTER )

	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	if( pff_test_write_property_context_data != NULL )
	{
		memory_free(
		 pff_test_write_property_context_data );
	}
	if( pff_test_write_property_context_expected_data != NULL )
	{
		memory_free(
		 pff_test_write_property_context_expected_data );
	}
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

