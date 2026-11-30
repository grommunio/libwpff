/*
 * Library write sub node tree functions test program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_offsets_index.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_local_descriptor_value.h"
#include "../libpff/libpff_local_descriptors.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_sub_node_tree.h"
#include "../libpff/libpff_write_trailer.h"
#include "../libpff/libpff_write_transaction.h"

/* The sub node leaf node (SLBLOCK) of [MS-PST] 3.7
 * Which is stored at offset 0x594d80 and has the (block) identifier 0x1386
 */
uint8_t pff_test_write_sub_node_tree_leaf_node_data1[ 64 ] = {
	0x02, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x80, 0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x20, 0x00, 0x5f, 0x5e, 0x50, 0x5e, 0xd4, 0xd9, 0x86, 0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/* The descriptor identifier used to read the sub nodes
 */
#define PFF_TEST_WRITE_SUB_NODE_TREE_DESCRIPTOR_IDENTIFIER	0x00200024UL

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Determines the identifier of a specific test sub node
 */
uint32_t pff_test_write_sub_node_tree_get_identifier(
          int entry_index )
{
	return( ( ( (uint32_t) entry_index + 1 ) << 6 ) | 0x0000001fUL );
}

/* Determines the data identifier of a specific test sub node
 */
uint64_t pff_test_write_sub_node_tree_get_data_identifier(
          int entry_index )
{
	return( 0x0000000100000000ULL + ( ( (uint64_t) entry_index + 1 ) << 2 ) );
}

/* Determines the sub nodes identifier of a specific test sub node
 */
uint64_t pff_test_write_sub_node_tree_get_sub_nodes_identifier(
          int entry_index )
{
	if( ( entry_index % 3 ) == 0 )
	{
		return( 0 );
	}
	return( ( ( (uint64_t) entry_index + 7 ) << 2 ) | 2 );
}

/* Creates a file IO handle that stores the data that was written in memory,
 * an IO handle and a NDB
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_open(
     libbfio_handle_t **file_io_handle,
     libpff_io_handle_t **io_handle,
     libpff_write_ndb_t **ndb,
     uint8_t encryption_type )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = pff_test_write_sparse_io_initialize(
	          file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "*file_io_handle",
	 *file_io_handle );

	result = libbfio_handle_open(
	          *file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_io_handle_initialize(
	          io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "*io_handle",
	 *io_handle );

	( *io_handle )->file_type       = LIBPFF_FILE_TYPE_64BIT;
	( *io_handle )->encryption_type = encryption_type;

	result = libpff_write_ndb_initialize(
	          ndb,
	          *file_io_handle,
	          encryption_type,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "*ndb",
	 *ndb );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Frees the NDB, the offsets index, the IO handle and the file IO handle
 * Values that are NULL are ignored
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_close(
     libbfio_handle_t **file_io_handle,
     libpff_io_handle_t **io_handle,
     libpff_write_ndb_t **ndb,
     libpff_offsets_index_t **offsets_index )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	if( *offsets_index != NULL )
	{
		result = libpff_offsets_index_free(
		          offsets_index,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( *ndb != NULL )
	{
		result = libpff_write_ndb_free(
		          ndb,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( *io_handle != NULL )
	{
		result = libpff_io_handle_free(
		          io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( *file_io_handle != NULL )
	{
		result = libbfio_handle_close(
		          *file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_handle_free(
		          file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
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

/* Tests the libpff_write_sub_node_tree_initialize function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_initialize(
     void )
{
	libcerror_error_t *error                    = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	int result                                  = 0;

#if defined( HAVE_PFF_TEST_MEMORY )
	int number_of_malloc_fail_tests             = 1;
	int number_of_memset_fail_tests             = 1;
	int test_number                             = 0;
#endif

	/* Test regular cases
	 */
	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "sub_node_tree",
	 sub_node_tree );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 1 );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_node_tree",
	 sub_node_tree );

	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_initialize(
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

	sub_node_tree = (libpff_write_sub_node_tree_t *) 0x12345678UL;

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	sub_node_tree = NULL;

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
		/* Test libpff_write_sub_node_tree_initialize with malloc failing
		 */
		pff_test_malloc_attempts_before_fail = test_number;

		result = libpff_write_sub_node_tree_initialize(
		          &sub_node_tree,
		          &error );

		if( pff_test_malloc_attempts_before_fail != -1 )
		{
			pff_test_malloc_attempts_before_fail = -1;

			if( sub_node_tree != NULL )
			{
				libpff_write_sub_node_tree_free(
				 &sub_node_tree,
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
			 "sub_node_tree",
			 sub_node_tree );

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
		/* Test libpff_write_sub_node_tree_initialize with memset failing
		 */
		pff_test_memset_attempts_before_fail = test_number;

		result = libpff_write_sub_node_tree_initialize(
		          &sub_node_tree,
		          &error );

		if( pff_test_memset_attempts_before_fail != -1 )
		{
			pff_test_memset_attempts_before_fail = -1;

			if( sub_node_tree != NULL )
			{
				libpff_write_sub_node_tree_free(
				 &sub_node_tree,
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
			 "sub_node_tree",
			 sub_node_tree );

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
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_free function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_free(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_free(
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

/* Tests the libpff_write_sub_node_tree_get_data_size function
 * The data size is the sum of the data sizes the sub nodes were appended with,
 * it follows the entries when they are sorted or removed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_get_data_size(
     void )
{
	libcerror_error_t *error                    = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	uint64_t data_size                          = 1;
	int result                                  = 0;

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_get_data_size(
	          sub_node_tree,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) 0 );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008025UL,
	          0x00000104UL,
	          0x00000206UL,
	          5158,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00000692UL,
	          0x00000108UL,
	          0,
	          164,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x0000803fUL,
	          0x0000010cUL,
	          0,
	          (uint64_t) 0x100000000ULL,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_node_tree->entries[ 1 ].data_size",
	 sub_node_tree->entries[ 1 ].data_size,
	 (uint64_t) 164 );

	result = libpff_write_sub_node_tree_get_data_size(
	          sub_node_tree,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) 0x100000000ULL + 5158 + 164 );

	/* The data size of an entry stays with the entry when the entries are sorted
	 */
	result = libpff_write_sub_node_tree_sort(
	          sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "sub_node_tree->entries[ 0 ].identifier",
	 sub_node_tree->entries[ 0 ].identifier,
	 (uint32_t) 0x00000692UL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_node_tree->entries[ 0 ].data_size",
	 sub_node_tree->entries[ 0 ].data_size,
	 (uint64_t) 164 );

	/* An entry that is removed no longer counts
	 */
	sub_node_tree->number_of_entries = 2;

	result = libpff_write_sub_node_tree_get_data_size(
	          sub_node_tree,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) 5158 + 164 );

	/* The sum does not overflow
	 */
	sub_node_tree->entries[ 0 ].data_size = (uint64_t) UINT64_MAX - 10;

	result = libpff_write_sub_node_tree_get_data_size(
	          sub_node_tree,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 data_size,
	 (uint64_t) UINT64_MAX );

	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_get_data_size(
	          NULL,
	          &data_size,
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

	result = libpff_write_sub_node_tree_get_data_size(
	          sub_node_tree,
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
	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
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
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_append function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_append(
     void )
{
	libcerror_error_t *error                    = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	int entry_index                             = 0;
	int number_of_entries                       = 0;
	int result                                  = 0;

	/* Initialize test
	 */
	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008025UL,
	          0x00000104UL,
	          0x00000206UL,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "sub_node_tree->entries",
	 sub_node_tree->entries );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "sub_node_tree->entries[ 0 ].identifier",
	 sub_node_tree->entries[ 0 ].identifier,
	 (uint32_t) 0x00008025UL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_node_tree->entries[ 0 ].data_identifier",
	 sub_node_tree->entries[ 0 ].data_identifier,
	 (uint64_t) 0x00000104UL );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_node_tree->entries[ 0 ].sub_nodes_identifier",
	 sub_node_tree->entries[ 0 ].sub_nodes_identifier,
	 (uint64_t) 0x00000206UL );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 1 );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008045UL,
	          0x00000108UL,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 1 );

	/* An identifier that is not in ascending order
	 */
	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00000671UL,
	          0x0000010cUL,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 0 );

	result = libpff_write_sub_node_tree_get_number_of_entries(
	          sub_node_tree,
	          &number_of_entries,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 3 );

	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_append(
	          NULL,
	          0x00008065UL,
	          0x00000110UL,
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

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0,
	          0x00000110UL,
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

	result = libpff_write_sub_node_tree_get_number_of_entries(
	          NULL,
	          &number_of_entries,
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

	result = libpff_write_sub_node_tree_get_number_of_entries(
	          sub_node_tree,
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

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 3 );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the maximum number of sub nodes
	 */
	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( entry_index = 0;
	     entry_index < 173400;
	     entry_index++ )
	{
		result = libpff_write_sub_node_tree_append(
		          sub_node_tree,
		          pff_test_write_sub_node_tree_get_identifier(
		           entry_index ),
		          pff_test_write_sub_node_tree_get_data_identifier(
		           entry_index ),
		          0,
		          0,
		          &error );

		if( result != 1 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 173400 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->capacity",
	 sub_node_tree->capacity,
	 173400 );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          pff_test_write_sub_node_tree_get_identifier( 173400 ),
	          0x00000110UL,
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

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 173400 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 1 );

	/* Clean up
	 */
	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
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
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_sort function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_sort(
     void )
{
	libcerror_error_t *error                    = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	int entry_index                             = 0;
	int number_of_entries                       = 0;
	int number_of_entries_index                 = 0;
	int result                                  = 0;
	int value_index                             = 0;

	int numbers_of_entries[ 8 ]                 = {
		1, 2, 3, 4, 5, 16, 341, 5000 };

	/* Test regular cases
	 */
	for( number_of_entries_index = 0;
	     number_of_entries_index < 8;
	     number_of_entries_index++ )
	{
		number_of_entries = numbers_of_entries[ number_of_entries_index ];

		result = libpff_write_sub_node_tree_initialize(
		          &sub_node_tree,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* The entries are appended in a scrambled order, 7919 is a prime
		 * that is not a factor of the number of entries
		 */
		for( entry_index = 0;
		     entry_index < number_of_entries;
		     entry_index++ )
		{
			value_index = (int) ( ( (uint32_t) entry_index * 7919 ) % (uint32_t) number_of_entries );

			result = libpff_write_sub_node_tree_append(
			          sub_node_tree,
			          pff_test_write_sub_node_tree_get_identifier( value_index ),
			          pff_test_write_sub_node_tree_get_data_identifier( value_index ),
			          pff_test_write_sub_node_tree_get_sub_nodes_identifier( value_index ),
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
		result = libpff_write_sub_node_tree_sort(
		          sub_node_tree,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "sub_node_tree->is_sorted",
		 sub_node_tree->is_sorted,
		 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "sub_node_tree->number_of_entries",
		 sub_node_tree->number_of_entries,
		 number_of_entries );

		for( entry_index = 0;
		     entry_index < number_of_entries;
		     entry_index++ )
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "sub_node_tree->entries[ entry_index ].identifier",
			 sub_node_tree->entries[ entry_index ].identifier,
			 pff_test_write_sub_node_tree_get_identifier( entry_index ) );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "sub_node_tree->entries[ entry_index ].data_identifier",
			 sub_node_tree->entries[ entry_index ].data_identifier,
			 pff_test_write_sub_node_tree_get_data_identifier( entry_index ) );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "sub_node_tree->entries[ entry_index ].sub_nodes_identifier",
			 sub_node_tree->entries[ entry_index ].sub_nodes_identifier,
			 pff_test_write_sub_node_tree_get_sub_nodes_identifier( entry_index ) );
		}
		/* Sorting entries that are sorted changes nothing
		 */
		result = libpff_write_sub_node_tree_sort(
		          sub_node_tree,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_sub_node_tree_free(
		          &sub_node_tree,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test a sub node tree without entries
	 */
	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_sort(
	          sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_sort(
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

	/* An identifier that is used by more than one entry
	 */
	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008045UL,
	          0x00000104UL,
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

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008025UL,
	          0x00000108UL,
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

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008065UL,
	          0x0000010cUL,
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

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008045UL,
	          0x00000110UL,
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

	result = libpff_write_sub_node_tree_sort(
	          sub_node_tree,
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
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 0 );

	result = libpff_write_sub_node_tree_sort(
	          sub_node_tree,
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

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The same identifier appended twice in a row
	 */
	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008025UL,
	          0x00000104UL,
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

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008025UL,
	          0x00000108UL,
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

	result = libpff_write_sub_node_tree_sort(
	          sub_node_tree,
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
	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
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
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_write_leaf_node_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_write_leaf_node_data(
     void )
{
	uint8_t block_data[ 8192 ];

	libpff_write_sub_node_entry_t *entries = NULL;
	libcerror_error_t *error               = NULL;
	size_t block_size                      = 0;
	size_t data_offset                     = 0;
	size_t node_data_size                  = 0;
	uint64_t value_64bit                   = 0;
	int entry_index                        = 0;
	int result                             = 0;

	/* Initialize test
	 */
	entries = (libpff_write_sub_node_entry_t *) memory_allocate(
	                                             sizeof( libpff_write_sub_node_entry_t ) * 341 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "entries",
	 entries );

	/* Test regular cases: the leaf node (SLBLOCK) of [MS-PST] 3.7 is reproduced from its values
	 */
	entries[ 0 ].identifier           = 0x0000817fUL;
	entries[ 0 ].data_identifier      = 0x00001380UL;
	entries[ 0 ].sub_nodes_identifier = 0;

	memory_set(
	 block_data,
	 0xa5,
	 8192 );

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          entries,
	          1,
	          &node_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "node_data_size",
	 node_data_size,
	 (size_t) 32 );

	result = memory_compare(
	          block_data,
	          pff_test_write_sub_node_tree_leaf_node_data1,
	          32 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Nothing is written after the leaf node
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 32 ]",
	 block_data[ 32 ],
	 0xa5 );

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          (uint16_t) node_data_size,
	          0x00594d80UL,
	          0x00001386UL,
	          &block_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "block_size",
	 block_size,
	 (size_t) 64 );

	result = memory_compare(
	          block_data,
	          pff_test_write_sub_node_tree_leaf_node_data1,
	          64 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* A leaf node with the maximum number of entries
	 */
	for( entry_index = 0;
	     entry_index < 341;
	     entry_index++ )
	{
		entries[ entry_index ].identifier           = pff_test_write_sub_node_tree_get_identifier(
		                                               entry_index );
		entries[ entry_index ].data_identifier      = pff_test_write_sub_node_tree_get_data_identifier(
		                                               entry_index );
		entries[ entry_index ].sub_nodes_identifier = pff_test_write_sub_node_tree_get_sub_nodes_identifier(
		                                               entry_index );
	}
	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          entries,
	          340,
	          &node_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "node_data_size",
	 node_data_size,
	 (size_t) 8168 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 0 ]",
	 block_data[ 0 ],
	 0x02 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 1 ]",
	 block_data[ 1 ],
	 0x00 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 2 ]",
	 block_data[ 2 ],
	 0x54 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 3 ]",
	 block_data[ 3 ],
	 0x01 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 4 ]",
	 block_data[ 4 ],
	 0x00 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 5 ]",
	 block_data[ 5 ],
	 0x00 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 6 ]",
	 block_data[ 6 ],
	 0x00 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 7 ]",
	 block_data[ 7 ],
	 0x00 );

	data_offset = 8;

	for( entry_index = 0;
	     entry_index < 340;
	     entry_index++ )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ data_offset ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 (uint64_t) pff_test_write_sub_node_tree_get_identifier( entry_index ) );

		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ data_offset + 8 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 pff_test_write_sub_node_tree_get_data_identifier( entry_index ) );

		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ data_offset + 16 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 pff_test_write_sub_node_tree_get_sub_nodes_identifier( entry_index ) );

		data_offset += 24;
	}
	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          NULL,
	          8176,
	          entries,
	          1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          (size_t) SSIZE_MAX + 1,
	          entries,
	          1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          NULL,
	          1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          entries,
	          0,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          entries,
	          -1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8192,
	          entries,
	          341,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          entries,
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

	/* The data size is too small
	 */
	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          55,
	          entries,
	          2,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          56,
	          entries,
	          2,
	          &node_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "node_data_size",
	 node_data_size,
	 (size_t) 56 );

	/* The entries are not sorted
	 */
	entries[ 1 ].identifier = entries[ 0 ].identifier;

	result = libpff_write_sub_node_tree_write_leaf_node_data(
	          block_data,
	          8176,
	          entries,
	          3,
	          &node_data_size,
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
	memory_free(
	 entries );

	entries = NULL;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( entries != NULL )
	{
		memory_free(
		 entries );
	}
	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_write_branch_node_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_write_branch_node_data(
     void )
{
	uint8_t block_data[ 8192 ];

	uint8_t expected_node_data[ 40 ]       = {
		0x02, 0x01, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x25, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x06, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x3f, 0xaa, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x0a, 0x01, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00 };

	libpff_write_sub_node_entry_t *entries = NULL;
	libcerror_error_t *error               = NULL;
	size_t data_offset                     = 0;
	size_t node_data_size                  = 0;
	uint64_t value_64bit                   = 0;
	int entry_index                        = 0;
	int result                             = 0;

	/* Initialize test
	 */
	entries = (libpff_write_sub_node_entry_t *) memory_allocate(
	                                             sizeof( libpff_write_sub_node_entry_t ) * 511 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "entries",
	 entries );

	/* Test regular cases
	 */
	entries[ 0 ].identifier           = 0x00008025UL;
	entries[ 0 ].data_identifier      = 0x00000106UL;
	entries[ 0 ].sub_nodes_identifier = 0;
	entries[ 1 ].identifier           = 0x0001aa3fUL;
	entries[ 1 ].data_identifier      = 0x000000010000010aULL;
	entries[ 1 ].sub_nodes_identifier = 0;

	memory_set(
	 block_data,
	 0xa5,
	 8192 );

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8176,
	          entries,
	          2,
	          &node_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "node_data_size",
	 node_data_size,
	 (size_t) 40 );

	result = memory_compare(
	          block_data,
	          expected_node_data,
	          40 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 40 ]",
	 block_data[ 40 ],
	 0xa5 );

	/* A branch node with the maximum number of entries
	 */
	for( entry_index = 0;
	     entry_index < 511;
	     entry_index++ )
	{
		entries[ entry_index ].identifier           = pff_test_write_sub_node_tree_get_identifier(
		                                               entry_index );
		entries[ entry_index ].data_identifier      = pff_test_write_sub_node_tree_get_data_identifier(
		                                               entry_index );
		entries[ entry_index ].sub_nodes_identifier = 0;
	}
	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8176,
	          entries,
	          510,
	          &node_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "node_data_size",
	 node_data_size,
	 (size_t) 8168 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 0 ]",
	 block_data[ 0 ],
	 0x02 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 1 ]",
	 block_data[ 1 ],
	 0x01 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 2 ]",
	 block_data[ 2 ],
	 0xfe );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 3 ]",
	 block_data[ 3 ],
	 0x01 );

	data_offset = 8;

	for( entry_index = 0;
	     entry_index < 510;
	     entry_index++ )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ data_offset ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 (uint64_t) pff_test_write_sub_node_tree_get_identifier( entry_index ) );

		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ data_offset + 8 ] ),
		 value_64bit );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "value_64bit",
		 value_64bit,
		 pff_test_write_sub_node_tree_get_data_identifier( entry_index ) );

		data_offset += 16;
	}
	/* Test error cases
	 */
	result = libpff_write_sub_node_tree_write_branch_node_data(
	          NULL,
	          8176,
	          entries,
	          1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          (size_t) SSIZE_MAX + 1,
	          entries,
	          1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8176,
	          NULL,
	          1,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8176,
	          entries,
	          0,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8192,
	          entries,
	          511,
	          &node_data_size,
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

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8176,
	          entries,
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

	/* The data size is too small
	 */
	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          39,
	          entries,
	          2,
	          &node_data_size,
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

	/* The entries are not sorted
	 */
	entries[ 2 ].identifier = entries[ 0 ].identifier;

	result = libpff_write_sub_node_tree_write_branch_node_data(
	          block_data,
	          8176,
	          entries,
	          3,
	          &node_data_size,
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
	memory_free(
	 entries );

	entries = NULL;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( entries != NULL )
	{
		memory_free(
		 entries );
	}
	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_write function
 * with a specific encryption type and number of entries
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_write_with_number_of_entries(
     uint8_t encryption_type,
     int number_of_entries )
{
	libbfio_handle_t *file_io_handle            = NULL;
	libcerror_error_t *error                    = NULL;
	libpff_io_handle_t *io_handle               = NULL;
	libpff_offsets_index_t *offsets_index       = NULL;
	libpff_write_ndb_t *ndb                     = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	libpff_local_descriptor_value_t *local_descriptor_value = NULL;
	libpff_local_descriptors_t *local_descriptors = NULL;
	uint64_t expected_number_of_blocks          = 0;
	uint64_t sub_nodes_identifier               = 0;
	int entry_index                             = 0;
	int result                                  = 0;
	int value_index                             = 0;

	/* Initialize test
	 */
	result = pff_test_write_sub_node_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          encryption_type );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The entries are appended in a scrambled order, 7919 is a prime
	 * that is not a factor of the number of entries
	 */
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		value_index = (int) ( ( (uint64_t) entry_index * 7919 ) % (uint64_t) number_of_entries );

		result = libpff_write_sub_node_tree_append(
		          sub_node_tree,
		          pff_test_write_sub_node_tree_get_identifier(
		           value_index ),
		          pff_test_write_sub_node_tree_get_data_identifier(
		           value_index ),
		          pff_test_write_sub_node_tree_get_sub_nodes_identifier(
		           value_index ),
		          0,
		          &error );

		if( result != 1 )
		{
			break;
		}
	}
	if( number_of_entries > 0 )
	{
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	sub_nodes_identifier = 1;

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          NULL,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "sub_node_tree->number_of_entries",
	 sub_node_tree->number_of_entries,
	 number_of_entries );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "sub_node_tree->is_sorted",
	 sub_node_tree->is_sorted,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	/* Up to 340 entries are stored in a leaf node (SLBLOCK), more entries
	 * in leaf nodes of 340 entries and a branch node (SIBLOCK)
	 */
	if( number_of_entries == 0 )
	{
		expected_number_of_blocks = 0;
	}
	else if( number_of_entries <= 340 )
	{
		expected_number_of_blocks = 1;
	}
	else
	{
		expected_number_of_blocks = ( ( (uint64_t) number_of_entries + 339 ) / 340 ) + 1;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) expected_number_of_blocks );

	if( number_of_entries == 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 (uint64_t) 0 );
	}
	else
	{
		/* The root node is the last block that was written
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "sub_nodes_identifier",
		 sub_nodes_identifier,
		 (uint64_t) ( ( expected_number_of_blocks << 2 ) + 2 ) );

		/* Read the sub nodes using the read functions
		 */
		result = pff_test_write_offsets_index_create(
		          &offsets_index,
		          io_handle,
		          ndb,
		          file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_local_descriptors_initialize(
		          &local_descriptors,
		          io_handle,
		          offsets_index,
		          PFF_TEST_WRITE_SUB_NODE_TREE_DESCRIPTOR_IDENTIFIER,
		          sub_nodes_identifier,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		for( entry_index = 0;
		     entry_index < number_of_entries;
		     entry_index++ )
		{
			/* For a large number of entries only the first 2 and last 2 entries
			 * of every leaf node and a sample of the other entries are read
			 */
			if( ( number_of_entries > 5000 )
			 && ( ( entry_index % 340 ) >= 2 )
			 && ( ( entry_index % 340 ) < 338 )
			 && ( ( entry_index % 61 ) != 0 )
			 && ( entry_index < ( number_of_entries - 2 ) ) )
			{
				continue;
			}
			result = libpff_local_descriptors_get_value_by_identifier(
			          local_descriptors,
			          io_handle,
			          file_io_handle,
			          (uint64_t) pff_test_write_sub_node_tree_get_identifier( entry_index ),
			          &local_descriptor_value,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "local_descriptor_value",
			 local_descriptor_value );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "local_descriptor_value->identifier",
			 local_descriptor_value->identifier,
			 (uint64_t) pff_test_write_sub_node_tree_get_identifier( entry_index ) );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "local_descriptor_value->data_identifier",
			 local_descriptor_value->data_identifier,
			 pff_test_write_sub_node_tree_get_data_identifier( entry_index ) );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "local_descriptor_value->local_descriptors_identifier",
			 local_descriptor_value->local_descriptors_identifier,
			 pff_test_write_sub_node_tree_get_sub_nodes_identifier( entry_index ) );

			result = libpff_local_descriptor_value_free(
			          &local_descriptor_value,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			/* An identifier that follows an existing one does not exist
			 */
			result = libpff_local_descriptors_get_value_by_identifier(
			          local_descriptors,
			          io_handle,
			          file_io_handle,
			          (uint64_t) pff_test_write_sub_node_tree_get_identifier( entry_index ) + 1,
			          &local_descriptor_value,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			PFF_TEST_ASSERT_IS_NULL(
			 "local_descriptor_value",
			 local_descriptor_value );
		}
		/* An identifier before the first one does not exist
		 */
		result = libpff_local_descriptors_get_value_by_identifier(
		          local_descriptors,
		          io_handle,
		          file_io_handle,
		          0x00000021UL,
		          &local_descriptor_value,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "local_descriptor_value",
		 local_descriptor_value );

		result = libpff_local_descriptors_free(
		          &local_descriptors,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Clean up
	 */
	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sub_node_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( local_descriptor_value != NULL )
	{
		libpff_local_descriptor_value_free(
		 &local_descriptor_value,
		 NULL );
	}
	if( local_descriptors != NULL )
	{
		libpff_local_descriptors_free(
		 &local_descriptors,
		 NULL );
	}
	if( sub_node_tree != NULL )
	{
		libpff_write_sub_node_tree_free(
		 &sub_node_tree,
		 NULL );
	}
	pff_test_write_sub_node_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

	return( 0 );
}

/* Tests the libpff_write_sub_node_tree_write function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_write(
     void )
{
	int numbers_of_entries[ 10 ] = {
		0, 1, 2, 339, 340, 341, 680, 681, 5000, 173400 };

	int number_of_entries_index  = 0;
	int result                   = 0;

	for( number_of_entries_index = 0;
	     number_of_entries_index < 10;
	     number_of_entries_index++ )
	{
		result = pff_test_write_sub_node_tree_write_with_number_of_entries(
		          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
		          numbers_of_entries[ number_of_entries_index ] );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

	}
	result = pff_test_write_sub_node_tree_write_with_number_of_entries(
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          340 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_sub_node_tree_write_with_number_of_entries(
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          1021 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the error cases of the libpff_write_sub_node_tree_write function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_sub_node_tree_write_error_cases(
     void )
{
	libbfio_handle_t *file_io_handle            = NULL;
	libcerror_error_t *error                    = NULL;
	libpff_io_handle_t *io_handle               = NULL;
	libpff_offsets_index_t *offsets_index       = NULL;
	libpff_write_ndb_t *ndb                     = NULL;
	libpff_write_sub_node_tree_t *sub_node_tree = NULL;
	libpff_write_transaction_t *transaction     = NULL;
	off64_t file_offset                         = 0;
	uint64_t first_entry_index                  = 0;
	uint64_t identifier                         = 0;
	uint64_t number_of_entries                  = 0;
	uint64_t sub_nodes_identifier               = 0;
	uint16_t data_size                          = 0;
	uint8_t flags                               = 0;
	int entry_index                             = 0;
	int number_of_ranges                        = 0;
	int number_of_writes                        = 0;
	int result                                  = 0;

	/* Initialize test
	 */
	result = pff_test_write_sub_node_tree_open(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008045UL,
	          0x00000104UL,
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

	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008025UL,
	          0x00000108UL,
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

	/* Test invalid arguments
	 */
	result = libpff_write_sub_node_tree_write(
	          NULL,
	          ndb,
	          NULL,
	          &sub_nodes_identifier,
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

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          NULL,
	          NULL,
	          &sub_nodes_identifier,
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

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          NULL,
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

	/* Test an identifier that is used by more than one entry, nothing is written
	 */
	result = libpff_write_sub_node_tree_append(
	          sub_node_tree,
	          0x00008045UL,
	          0x0000010cUL,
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

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          NULL,
	          &sub_nodes_identifier,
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

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_entries",
	 ndb->block_index->number_of_entries,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "ndb->state",
	 ndb->state,
	 LIBPFF_WRITE_STATE_WRITING );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test with a transaction: 341 entries are stored in 2 leaf nodes and a branch node
	 */
	result = libpff_write_transaction_initialize(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( entry_index = 0;
	     entry_index < 341;
	     entry_index++ )
	{
		result = libpff_write_sub_node_tree_append(
		          sub_node_tree,
		          pff_test_write_sub_node_tree_get_identifier( entry_index ),
		          pff_test_write_sub_node_tree_get_data_identifier( entry_index ),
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
	}
	result = libpff_write_ndb_write_block(
	          ndb,
	          NULL,
	          (uint8_t *) "data",
	          4,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          transaction,
	          &sub_nodes_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "sub_nodes_identifier",
	 sub_nodes_identifier,
	 (uint64_t) ( ( 4 << 2 ) + 2 ) );

	result = libpff_write_transaction_get_number_of_ranges(
	          transaction,
	          &number_of_ranges,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_ranges",
	 number_of_ranges,
	 1 );

	result = libpff_write_transaction_get_range(
	          transaction,
	          0,
	          &first_entry_index,
	          &number_of_entries,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "first_entry_index",
	 first_entry_index,
	 (uint64_t) 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_entries",
	 number_of_entries,
	 (uint64_t) 3 );

	/* The blocks are internal: 2 leaf nodes of 8 + ( 340 x 24 ) and 8 + 24 bytes
	 * and a branch node of 8 + ( 2 x 16 ) bytes
	 */
	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          1,
	          &identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) 0x0000000a );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 8168 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL );

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          2,
	          &identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) 0x0000000e );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 32 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL );

	result = libpff_write_block_index_get_entry(
	          ndb->block_index,
	          3,
	          &identifier,
	          &file_offset,
	          &data_size,
	          &flags,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "identifier",
	 identifier,
	 (uint64_t) 0x00000012 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "data_size",
	 data_size,
	 40 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "flags",
	 flags,
	 LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_INTERNAL );

	/* The blocks of the sub node tree are deleted by a rollback
	 */
	result = libpff_write_ndb_rollback(
	          ndb,
	          transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The blocks are at the end of the file: they are removed from the block index
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "ndb->block_index->number_of_deleted_entries",
	 ndb->block_index->number_of_deleted_entries,
	 (uint64_t) 0 );

	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_transaction_free(
	          &transaction,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test with a file IO handle that fails, the NDB can no longer be used
	 */
	result = libpff_write_sub_node_tree_initialize(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( entry_index = 0;
	     entry_index < 173400;
	     entry_index++ )
	{
		result = libpff_write_sub_node_tree_append(
		          sub_node_tree,
		          pff_test_write_sub_node_tree_get_identifier(
		           entry_index ),
		          pff_test_write_sub_node_tree_get_data_identifier(
		           entry_index ),
		          0,
		          0,
		          &error );

		if( result != 1 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sparse_io_get_number_of_writes(
	          file_io_handle,
	          &number_of_writes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_sparse_io_set_maximum_number_of_writes(
	          file_io_handle,
	          number_of_writes,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          NULL,
	          &sub_nodes_identifier,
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

	result = libpff_write_sub_node_tree_write(
	          sub_node_tree,
	          ndb,
	          NULL,
	          &sub_nodes_identifier,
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
	result = libpff_write_sub_node_tree_free(
	          &sub_node_tree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	libpff_write_ndb_free(
	 &ndb,
	 NULL );

	result = pff_test_write_sub_node_tree_close(
	          &file_io_handle,
	          &io_handle,
	          &ndb,
	          &offsets_index );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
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
	pff_test_write_sub_node_tree_close(
	 &file_io_handle,
	 &io_handle,
	 &ndb,
	 &offsets_index );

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
	 "libpff_write_sub_node_tree_initialize",
	 pff_test_write_sub_node_tree_initialize );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_free",
	 pff_test_write_sub_node_tree_free );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_get_data_size",
	 pff_test_write_sub_node_tree_get_data_size );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_append",
	 pff_test_write_sub_node_tree_append );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_sort",
	 pff_test_write_sub_node_tree_sort );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_write_leaf_node_data",
	 pff_test_write_sub_node_tree_write_leaf_node_data );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_write_branch_node_data",
	 pff_test_write_sub_node_tree_write_branch_node_data );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_write",
	 pff_test_write_sub_node_tree_write );

	PFF_TEST_RUN(
	 "libpff_write_sub_node_tree_write_error_cases",
	 pff_test_write_sub_node_tree_write_error_cases );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

