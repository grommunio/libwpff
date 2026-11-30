/*
 * Library write index tree functions test program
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
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_index.h"
#include "../libpff/libpff_index_node.h"
#include "../libpff/libpff_index_value.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_write_allocator.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_index_tree.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_trailer.h"

/* The distance between the keys that are looked up in an index tree of 1000000 entries
 */
#define PFF_TEST_WRITE_INDEX_TREE_LARGE_LOOKUP_STEP	13

#define PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

/* The intermediate (branch) index page of [MS-PST] 3.3
 * Which is stored at offset 0x8200 and has the (page) identifier 0x206
 */
uint8_t pff_test_write_index_tree_page_data1[ 512 ] = {
	0x21, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x05, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x7e, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0f, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x41, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x22, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xfd, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x84, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x14, 0x18, 0x01, 0x00, 0x00, 0x00, 0x00,
	0x81, 0x81, 0x06, 0x80, 0x64, 0xb1, 0xe8, 0x02, 0x06, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/* The descriptors index (NBT) leaf page of [MS-PST] 3.4
 * Which is stored at offset 0x7000 and has the (page) identifier 0x6b
 */
uint8_t pff_test_write_index_tree_page_data2[ 512 ] = {
	0x0f, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x10, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x2b, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x4c, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x71, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x92, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0xb6, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0xd7, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0xf8, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x01, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x48, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x22, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x2d, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x2e, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x2f, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x42, 0x80, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x01, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0e, 0x0f, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x81, 0x81, 0x6b, 0x70, 0x49, 0x19, 0xc2, 0x39, 0x6b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_index_tree_environment pff_test_write_index_tree_environment_t;

struct pff_test_write_index_tree_environment
{
	/* The file IO handle
	 */
	libbfio_handle_t *file_io_handle;

	/* The write IO
	 */
	libpff_write_io_t *io;

	/* The allocator
	 */
	libpff_write_allocator_t *allocator;

	/* The page extents
	 */
	libpff_write_page_extents_t *page_extents;

	/* The next page identifier
	 */
	uint64_t next_page_identifier;
};

typedef struct pff_test_write_index_tree_walk pff_test_write_index_tree_walk_t;

struct pff_test_write_index_tree_walk
{
	/* The file IO handle
	 */
	libbfio_handle_t *file_io_handle;

	/* The index type
	 */
	uint8_t index_type;

	/* The expected number of entries of the leaf and branch pages except for the last one of a level
	 */
	uint8_t leaf_fill;
	uint8_t branch_fill;

	/* The index of the next leaf entry
	 */
	uint64_t next_entry_index;

	/* The number of pages and the number of entries of the last page per level
	 */
	uint64_t number_of_pages[ 8 ];
	uint16_t last_number_of_entries[ 8 ];

	/* The highest file offset and identifier of a page
	 */
	off64_t last_page_offset;
	uint64_t last_page_identifier;
};

/* Determines the key of a specific leaf entry
 * Returns the key
 */
uint64_t pff_test_write_index_tree_get_key(
          uint8_t index_type,
          uint64_t entry_index )
{
	if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		return( ( ( entry_index + 1 + ( entry_index / 7 ) ) << 5 ) | ( ( ( entry_index % 3 ) == 0 ) ? 0x02 : 0x04 ) );
	}
	return( ( ( entry_index + 1 + ( entry_index / 11 ) ) << 2 ) | ( ( ( entry_index % 5 ) == 0 ) ? 0x02 : 0x00 ) );
}

/* Determines the file offset of a specific offsets index leaf entry
 * Returns the file offset
 */
off64_t pff_test_write_index_tree_get_file_offset(
         uint64_t entry_index )
{
	return( (off64_t) 0x4400 + (off64_t) ( entry_index * 8192 ) );
}

/* Determines the data size of a specific offsets index leaf entry
 * Returns the data size
 */
uint16_t pff_test_write_index_tree_get_data_size(
          uint64_t entry_index )
{
	return( (uint16_t) ( 1 + ( ( entry_index * 37 ) % 8176 ) ) );
}

/* Creates the environment of an index tree: a file IO handle that stores the data
 * that was written in memory, a write IO, an allocator and page extents
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_environment_open(
     pff_test_write_index_tree_environment_t *environment )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	memory_set(
	 environment,
	 0,
	 sizeof( pff_test_write_index_tree_environment_t ) );

	result = pff_test_write_sparse_io_initialize(
	          &( environment->file_io_handle ),
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          environment->file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_io_initialize(
	          &( environment->io ),
	          environment->file_io_handle,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_io_append_zero_bytes(
	          environment->io,
	          LIBPFF_WRITE_FIRST_SECTION_OFFSET,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocator_initialize(
	          &( environment->allocator ),
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_page_extents_initialize(
	          &( environment->page_extents ),
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	environment->next_page_identifier = 1;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Frees the environment of an index tree
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_environment_close(
     pff_test_write_index_tree_environment_t *environment )
{
	if( environment->page_extents != NULL )
	{
		libpff_write_page_extents_free(
		 &( environment->page_extents ),
		 NULL );
	}
	if( environment->allocator != NULL )
	{
		libpff_write_allocator_free(
		 &( environment->allocator ),
		 NULL );
	}
	if( environment->io != NULL )
	{
		libpff_write_io_free(
		 &( environment->io ),
		 NULL );
	}
	if( environment->file_io_handle != NULL )
	{
		libbfio_handle_close(
		 environment->file_io_handle,
		 NULL );

		libbfio_handle_free(
		 &( environment->file_io_handle ),
		 NULL );
	}
	return( 1 );
}

/* Checks an index page and the pages it refers to using the read functions of the library
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_walk_page(
     pff_test_write_index_tree_walk_t *walk,
     off64_t page_offset,
     uint64_t page_identifier,
     uint8_t level,
     uint8_t is_root,
     uint64_t expected_first_key )
{
	uint8_t page_data[ 512 ];

	libcerror_error_t *error        = NULL;
	libpff_index_node_t *index_node = NULL;
	uint8_t *entry_data             = NULL;
	ssize_t read_count              = 0;
	uint64_t entry_index            = 0;
	uint64_t key                    = 0;
	uint64_t previous_key           = 0;
	uint64_t sub_page_identifier    = 0;
	uint64_t sub_page_offset        = 0;
	uint64_t value_64bit            = 0;
	uint32_t value_32bit            = 0;
	uint16_t calculated_signature   = 0;
	uint16_t number_of_entries      = 0;
	uint16_t stored_signature       = 0;
	uint16_t value_16bit            = 0;
	int result                      = 0;

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "level",
	 (int) level,
	 8 );

	read_count = libbfio_handle_read_buffer_at_offset(
	              walk->file_io_handle,
	              page_data,
	              512,
	              page_offset,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_index_node_initialize(
	          &index_node,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	/* libpff_index_node_read_file_io_handle reads the page with libpff_index_node_read_data
	 * and provides access to the entries
	 */
	result = libpff_index_node_read_file_io_handle(
	          index_node,
	          walk->file_io_handle,
	          page_offset,
	          LIBPFF_FILE_TYPE_64BIT,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "index_node->type",
	 index_node->type,
	 walk->index_type );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "index_node->level",
	 index_node->level,
	 level );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "index_node->back_pointer",
	 index_node->back_pointer,
	 page_identifier );

	if( level > 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "index_node->entry_size",
		 index_node->entry_size,
		 24 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "index_node->maximum_number_of_entries",
		 index_node->maximum_number_of_entries,
		 20 );
	}
	else if( walk->index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "index_node->entry_size",
		 index_node->entry_size,
		 32 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "index_node->maximum_number_of_entries",
		 index_node->maximum_number_of_entries,
		 15 );
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "index_node->entry_size",
		 index_node->entry_size,
		 24 );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "index_node->maximum_number_of_entries",
		 index_node->maximum_number_of_entries,
		 20 );
	}
	/* The page type copy, the signature and the padding of the footer
	 */
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "page_data[ 497 ]",
	 page_data[ 497 ],
	 walk->index_type );

	byte_stream_copy_to_uint32_little_endian(
	 &( page_data[ 492 ] ),
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "padding",
	 value_32bit,
	 0 );

	byte_stream_copy_to_uint16_little_endian(
	 &( page_data[ 498 ] ),
	 stored_signature );

	result = libpff_write_trailer_calculate_signature(
	          (uint64_t) page_offset,
	          page_identifier,
	          &calculated_signature,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "stored_signature",
	 stored_signature,
	 calculated_signature );

	/* The page is stored after the pages it refers to and
	 * every page except for the last one of a level is filled
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "page_offset % 512",
	 (uint64_t) ( page_offset % 512 ),
	 (uint64_t) 0 );

	if( page_offset > walk->last_page_offset )
	{
		walk->last_page_offset = page_offset;
	}
	if( page_identifier > walk->last_page_identifier )
	{
		walk->last_page_identifier = page_identifier;
	}
	if( walk->number_of_pages[ level ] > 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "walk->last_number_of_entries[ level ]",
		 walk->last_number_of_entries[ level ],
		 (uint16_t) ( ( level == 0 ) ? walk->leaf_fill : walk->branch_fill ) );
	}
	number_of_entries = index_node->number_of_entries;

	walk->number_of_pages[ level ]       += 1;
	walk->last_number_of_entries[ level ] = number_of_entries;

	if( is_root == 0 )
	{
		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "number_of_entries",
		 (int) number_of_entries,
		 0 );
	}
	if( level > 0 )
	{
		/* A branch page that is not filled only exists as the last page of its level,
		 * a root branch page refers to more than 1 page
		 */
		if( is_root != 0 )
		{
			PFF_TEST_ASSERT_GREATER_THAN_INT(
			 "number_of_entries",
			 (int) number_of_entries,
			 1 );
		}
	}
	for( entry_index = 0;
	     entry_index < (uint64_t) number_of_entries;
	     entry_index++ )
	{
		result = libpff_index_node_get_entry_data(
		          index_node,
		          (uint16_t) entry_index,
		          &entry_data,
		          &error );

		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "entry_data",
		 entry_data );

		byte_stream_copy_to_uint64_little_endian(
		 entry_data,
		 key );

		if( entry_index == 0 )
		{
			if( is_root == 0 )
			{
				PFF_TEST_ASSERT_EQUAL_UINT64(
				 "key",
				 key,
				 expected_first_key );
			}
		}
		else if( key <= previous_key )
		{
			fprintf(
			 stdout,
			 "%s:%d key (%" PRIu64 ") <= %" PRIu64 "\n",
			 __FILE__,
			 __LINE__,
			 key,
			 previous_key );

			goto on_error;
		}
		previous_key = key;

		if( level > 0 )
		{
			byte_stream_copy_to_uint64_little_endian(
			 &( entry_data[ 8 ] ),
			 sub_page_identifier );

			byte_stream_copy_to_uint64_little_endian(
			 &( entry_data[ 16 ] ),
			 sub_page_offset );

			if( (off64_t) sub_page_offset >= page_offset )
			{
				fprintf(
				 stdout,
				 "%s:%d sub_page_offset (%" PRIu64 ") >= %" PRIi64 "\n",
				 __FILE__,
				 __LINE__,
				 sub_page_offset,
				 page_offset );

				goto on_error;
			}
			result = pff_test_write_index_tree_walk_page(
			          walk,
			          (off64_t) sub_page_offset,
			          sub_page_identifier,
			          (uint8_t) ( level - 1 ),
			          0,
			          key );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "key",
			 key,
			 pff_test_write_index_tree_get_key(
			  walk->index_type,
			  walk->next_entry_index ) );

			if( walk->index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
			{
				byte_stream_copy_to_uint64_little_endian(
				 &( entry_data[ 8 ] ),
				 value_64bit );

				PFF_TEST_ASSERT_EQUAL_UINT64(
				 "data_identifier",
				 value_64bit,
				 ( walk->next_entry_index + 1 ) << 2 );

				byte_stream_copy_to_uint64_little_endian(
				 &( entry_data[ 16 ] ),
				 value_64bit );

				PFF_TEST_ASSERT_EQUAL_UINT64(
				 "sub_nodes_identifier",
				 value_64bit,
				 ( ( ( walk->next_entry_index % 4 ) == 0 ) ? ( ( ( walk->next_entry_index + 0x1000000UL ) << 2 ) | 2 ) : 0 ) );

				byte_stream_copy_to_uint32_little_endian(
				 &( entry_data[ 24 ] ),
				 value_32bit );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "parent_identifier",
				 value_32bit,
				 ( (uint32_t) ( ( walk->next_entry_index % 1000 ) << 5 ) | 0x02 ) );

				byte_stream_copy_to_uint32_little_endian(
				 &( entry_data[ 28 ] ),
				 value_32bit );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "padding",
				 value_32bit,
				 0 );
			}
			else
			{
				byte_stream_copy_to_uint64_little_endian(
				 &( entry_data[ 8 ] ),
				 value_64bit );

				PFF_TEST_ASSERT_EQUAL_UINT64(
				 "file_offset",
				 value_64bit,
				 (uint64_t) pff_test_write_index_tree_get_file_offset(
				             walk->next_entry_index ) );

				byte_stream_copy_to_uint16_little_endian(
				 &( entry_data[ 16 ] ),
				 value_16bit );

				PFF_TEST_ASSERT_EQUAL_UINT16(
				 "data_size",
				 value_16bit,
				 pff_test_write_index_tree_get_data_size(
				  walk->next_entry_index ) );

				byte_stream_copy_to_uint16_little_endian(
				 &( entry_data[ 18 ] ),
				 value_16bit );

				PFF_TEST_ASSERT_EQUAL_UINT16(
				 "reference_count",
				 value_16bit,
				 2 );

				byte_stream_copy_to_uint32_little_endian(
				 &( entry_data[ 20 ] ),
				 value_32bit );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "padding",
				 value_32bit,
				 0 );
			}
			walk->next_entry_index += 1;
		}
	}
	/* The space after the entries contains 0-byte values
	 */
	for( entry_index = (uint64_t) number_of_entries * index_node->entry_size;
	     entry_index < 488;
	     entry_index++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "page_data[ entry_index ]",
		 page_data[ entry_index ],
		 0 );
	}
	result = libpff_index_node_free(
	          &index_node,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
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
	if( index_node != NULL )
	{
		libpff_index_node_free(
		 &index_node,
		 NULL );
	}
	return( 0 );
}

/* Tests writing an index tree with a specific number of entries
 * Every page is read with libpff_index_node_read_data and the keys are looked up
 * with libpff_index_get_value_by_identifier, of every lookup step number of keys
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_with_number_of_entries(
     uint8_t index_type,
     uint8_t use_full_pages,
     uint64_t number_of_entries,
     uint64_t lookup_step )
{
	pff_test_write_index_tree_environment_t environment;
	pff_test_write_index_tree_walk_t walk;

	libcerror_error_t *error              = NULL;
	libpff_index_t *index                 = NULL;
	libpff_index_value_t *index_value     = NULL;
	libpff_io_handle_t *io_handle         = NULL;
	libpff_write_index_tree_t *index_tree = NULL;
	off64_t extent_offset                 = 0;
	off64_t root_offset                   = 0;
	uint64_t entry_index                  = 0;
	uint64_t expected_number_of_pages     = 0;
	uint64_t extent_number_of_pages       = 0;
	uint64_t key                          = 0;
	uint64_t level_number_of_pages        = 0;
	uint64_t number_of_pages              = 0;
	uint64_t root_identifier              = 0;
	uint8_t branch_fill                   = 0;
	uint8_t expected_root_level           = 0;
	uint8_t leaf_fill                     = 0;
	uint8_t level                         = 0;
	uint8_t root_level                    = 0;
	int extent_index                      = 0;
	int number_of_extents                 = 0;
	int result                            = 0;

	if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		leaf_fill = ( use_full_pages != 0 ) ? 15 : 14;
	}
	else
	{
		leaf_fill = ( use_full_pages != 0 ) ? 20 : 18;
	}
	branch_fill = ( use_full_pages != 0 ) ? 20 : 18;

	result = pff_test_write_index_tree_environment_open(
	          &environment );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          index_type,
	          use_full_pages,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		key = pff_test_write_index_tree_get_key(
		       index_type,
		       entry_index );

		if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
		{
			result = libpff_write_index_tree_append_descriptor(
			          index_tree,
			          (uint32_t) key,
			          ( entry_index + 1 ) << 2,
			          ( ( entry_index % 4 ) == 0 ) ? ( ( ( entry_index + 0x1000000UL ) << 2 ) | 2 ) : 0,
			          (uint32_t) ( ( entry_index % 1000 ) << 5 ) | 0x02,
			          &error );
		}
		else
		{
			result = libpff_write_index_tree_append_offset(
			          index_tree,
			          key,
			          pff_test_write_index_tree_get_file_offset(
			           entry_index ),
			          pff_test_write_index_tree_get_data_size(
			           entry_index ),
			          2,
			          &error );
		}
		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "index_tree->number_of_entries",
	 index_tree->number_of_entries,
	 number_of_entries );

	result = libpff_write_index_tree_finish(
	          index_tree,
	          &root_identifier,
	          &root_offset,
	          &root_level,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test appending to and finishing an index tree that was finished
	 */
	if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
	{
		result = libpff_write_index_tree_append_descriptor(
		          index_tree,
		          0xffffffe4UL,
		          0,
		          0,
		          0,
		          &error );
	}
	else
	{
		result = libpff_write_index_tree_append_offset(
		          index_tree,
		          0x7ffffffffffffffcULL,
		          0x4400,
		          1,
		          2,
		          &error );
	}
	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_finish(
	          index_tree,
	          &root_identifier,
	          &root_offset,
	          &root_level,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_free(
	          &index_tree,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_io_flush(
	          environment.io,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Determine the expected number of pages and level of the root page
	 */
	level_number_of_pages = ( number_of_entries + leaf_fill - 1 ) / leaf_fill;

	if( level_number_of_pages == 0 )
	{
		level_number_of_pages = 1;
	}
	expected_number_of_pages = level_number_of_pages;

	while( level_number_of_pages > 1 )
	{
		level_number_of_pages = ( level_number_of_pages + branch_fill - 1 ) / branch_fill;

		expected_number_of_pages += level_number_of_pages;
		expected_root_level      += 1;
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "root_level",
	 root_level,
	 expected_root_level );

	/* The root page is the last page written
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "root_identifier",
	 root_identifier,
	 expected_number_of_pages );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "environment.next_page_identifier",
	 environment.next_page_identifier,
	 expected_number_of_pages + 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "root_offset",
	 (uint64_t) root_offset,
	 (uint64_t) ( environment.io->size - 512 ) );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "environment.allocator->cursor",
	 (uint64_t) environment.allocator->cursor,
	 (uint64_t) environment.io->size );

	/* Check every page
	 */
	memory_set(
	 &walk,
	 0,
	 sizeof( pff_test_write_index_tree_walk_t ) );

	walk.file_io_handle = environment.file_io_handle;
	walk.index_type     = index_type;
	walk.leaf_fill      = leaf_fill;
	walk.branch_fill    = branch_fill;

	result = pff_test_write_index_tree_walk_page(
	          &walk,
	          root_offset,
	          root_identifier,
	          root_level,
	          1,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "walk.next_entry_index",
	 walk.next_entry_index,
	 number_of_entries );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "walk.last_page_offset",
	 (uint64_t) walk.last_page_offset,
	 (uint64_t) root_offset );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "walk.last_page_identifier",
	 walk.last_page_identifier,
	 root_identifier );

	for( level = 0;
	     level < 8;
	     level++ )
	{
		number_of_pages += walk.number_of_pages[ level ];
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_pages",
	 number_of_pages,
	 expected_number_of_pages );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "walk.number_of_pages[ root_level ]",
	 walk.number_of_pages[ root_level ],
	 (uint64_t) 1 );

	/* Check the page extents: no page is stored in the pages at the start of a section
	 */
	result = libpff_write_page_extents_get_number_of_extents(
	          environment.page_extents,
	          &number_of_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	number_of_pages = 0;

	for( extent_index = 0;
	     extent_index < number_of_extents;
	     extent_index++ )
	{
		result = libpff_write_page_extents_get_extent(
		          environment.page_extents,
		          extent_index,
		          &extent_offset,
		          &extent_number_of_pages,
		          &error );

		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "extent_offset % 512",
		 (uint64_t) ( extent_offset % 512 ),
		 (uint64_t) 0 );

		/* An extent does not cross a section boundary
		 */
		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "section",
		 (uint64_t) ( ( extent_offset - 0x4400 ) / 0x3e000 ),
		 (uint64_t) ( ( extent_offset + ( extent_number_of_pages * 512 ) - 1 - 0x4400 ) / 0x3e000 ) );

		if( ( ( extent_offset - 0x4400 ) % 0x3e000 ) < 0x200 )
		{
			fprintf(
			 stdout,
			 "%s:%d extent: %d at offset: 0x%08" PRIx64 " overlaps with an allocation table\n",
			 __FILE__,
			 __LINE__,
			 extent_index,
			 (uint64_t) extent_offset );

			goto on_error;
		}
		number_of_pages += extent_number_of_pages;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_pages",
	 number_of_pages,
	 expected_number_of_pages );

	/* Look up the keys
	 */
	result = libpff_io_handle_initialize(
	          &io_handle,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	io_handle->file_type = LIBPFF_FILE_TYPE_64BIT;
	io_handle->file_size = (size64_t) environment.io->size;

	result = libpff_index_initialize(
	          &index,
	          index_type,
	          root_offset,
	          root_identifier,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index += lookup_step )
	{
		key = pff_test_write_index_tree_get_key(
		       index_type,
		       entry_index );

		result = libpff_index_get_value_by_identifier(
		          index,
		          io_handle,
		          environment.file_io_handle,
		          key,
		          &index_value,
		          &error );

		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "index_value",
		 index_value );

		if( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR )
		{
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "index_value->identifier",
			 index_value->identifier,
			 key );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "index_value->data_identifier",
			 index_value->data_identifier,
			 ( entry_index + 1 ) << 2 );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "index_value->parent_identifier",
			 index_value->parent_identifier,
			 ( (uint32_t) ( ( entry_index % 1000 ) << 5 ) | 0x02 ) );
		}
		else
		{
			/* The reader removes the internal flag of the identifier
			 */
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "index_value->identifier",
			 ( index_value->identifier | 0x02 ),
			 ( key | 0x02 ) );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "index_value->file_offset",
			 (uint64_t) index_value->file_offset,
			 (uint64_t) pff_test_write_index_tree_get_file_offset(
			             entry_index ) );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "index_value->data_size",
			 (uint32_t) index_value->data_size,
			 (uint32_t) pff_test_write_index_tree_get_data_size(
			             entry_index ) );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "index_value->reference_count",
			 index_value->reference_count,
			 2 );
		}
		result = libpff_index_value_free(
		          &index_value,
		          &error );

		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );
	}
	/* A key that is not in the index, the keys of the descriptors have type 0x02 or 0x04
	 * and the lower 2 bits of the keys of the offsets are not set
	 */
	key = pff_test_write_index_tree_get_key(
	       index_type,
	       number_of_entries / 2 );

	result = libpff_index_get_value_by_identifier(
	          index,
	          io_handle,
	          environment.file_io_handle,
	          ( index_type == LIBPFF_INDEX_TYPE_DESCRIPTOR ) ? ( key | 0x1f ) : ( ( key + 0x100000000000ULL ) & ~( 0x03ULL ) ),
	          &index_value,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "index_value",
	 index_value );

	result = libpff_index_free(
	          &index,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_io_handle_free(
	          &io_handle,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_index_tree_environment_close(
	          &environment );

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
	fprintf(
	 stdout,
	 "index type: 0x%02" PRIx8 ", use full pages: %" PRIu8 ", number of entries: %" PRIu64 "\n",
	 index_type,
	 use_full_pages,
	 number_of_entries );

	if( index_value != NULL )
	{
		libpff_index_value_free(
		 &index_value,
		 NULL );
	}
	if( index != NULL )
	{
		libpff_index_free(
		 &index,
		 NULL );
	}
	if( io_handle != NULL )
	{
		libpff_io_handle_free(
		 &io_handle,
		 NULL );
	}
	if( index_tree != NULL )
	{
		libpff_write_index_tree_free(
		 &index_tree,
		 NULL );
	}
	pff_test_write_index_tree_environment_close(
	 &environment );

	return( 0 );
}

/* Tests writing index trees
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_write(
     void )
{
	uint64_t numbers_of_entries[ 13 ] = {
		0, 1, 14, 15, 18, 19, 20, 21, 14 * 18, ( 14 * 18 ) + 1, 18 * 18, ( 18 * 18 ) + 1, ( 18 * 18 * 18 ) + 1 };

	int number_index = 0;
	int result       = 0;
	int variant      = 0;

	for( number_index = 0;
	     number_index < 13;
	     number_index++ )
	{
		for( variant = 0;
		     variant < 4;
		     variant++ )
		{
			result = pff_test_write_index_tree_with_number_of_entries(
			          (uint8_t) ( ( ( variant & 1 ) == 0 ) ? LIBPFF_INDEX_TYPE_DESCRIPTOR : LIBPFF_INDEX_TYPE_OFFSET ),
			          (uint8_t) ( variant >> 1 ),
			          numbers_of_entries[ number_index ],
			          1 );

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

/* Tests writing index trees with 1000000 entries
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_write_large(
     void )
{
	int result = 0;

	result = pff_test_write_index_tree_with_number_of_entries(
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          1000000,
	          PFF_TEST_WRITE_INDEX_TREE_LARGE_LOOKUP_STEP );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_index_tree_with_number_of_entries(
	          LIBPFF_INDEX_TYPE_OFFSET,
	          0,
	          1000000,
	          PFF_TEST_WRITE_INDEX_TREE_LARGE_LOOKUP_STEP );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_index_tree_write_page_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_write_page_data(
     void )
{
	uint8_t page_data[ 512 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases: reproduce the pages of [MS-PST] 3.3 and 3.4 from their entries
	 */
	memory_set(
	 page_data,
	 0xa5,
	 512 );

	memory_copy(
	 page_data,
	 pff_test_write_index_tree_page_data1,
	 488 );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          1,
	          3,
	          0x8200,
	          0x206,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = memory_compare(
	          page_data,
	          pff_test_write_index_tree_page_data1,
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	memory_set(
	 page_data,
	 0xa5,
	 512 );

	memory_copy(
	 page_data,
	 pff_test_write_index_tree_page_data2,
	 488 );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          14,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = memory_compare(
	          page_data,
	          pff_test_write_index_tree_page_data2,
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = libpff_write_index_tree_write_page_data(
	          NULL,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          14,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          (size_t) SSIZE_MAX + 1,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          14,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          511,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          14,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_ALLOCATION_TABLE_TYPE_DATA,
	          0,
	          14,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          8,
	          14,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* A descriptors index leaf page contains 15 entries at most,
	 * an offsets index leaf page and a branch page 20
	 */
	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          16,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_OFFSET,
	          0,
	          21,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          1,
	          21,
	          0x7000,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* The file offset of a page is a multiple of 512
	 */
	result = libpff_write_index_tree_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          14,
	          0x7040,
	          0x6b,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_page_extents functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_page_extents(
     void )
{
	libcerror_error_t *error                  = NULL;
	libpff_write_page_extents_t *page_extents = NULL;
	off64_t page_offset                       = 0;
	uint64_t number_of_pages                  = 0;
	int extent_index                          = 0;
	int number_of_extents                     = 0;
	int result                                = 0;

	/* Test regular cases
	 */
	result = libpff_write_page_extents_initialize(
	          &page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "page_extents",
	 page_extents );

	/* 40 extents of 1, 2 and 3 pages in turn
	 */
	page_offset = 0x4600;

	for( extent_index = 0;
	     extent_index < 40;
	     extent_index++ )
	{
		for( number_of_pages = 0;
		     number_of_pages < (uint64_t) ( 1 + ( extent_index % 3 ) );
		     number_of_pages++ )
		{
			result = libpff_write_page_extents_append_page(
			          page_extents,
			          page_offset,
			          &error );

			PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
			 result,
			 error );

			page_offset += 512;
		}
		page_offset += 1024;
	}
	result = libpff_write_page_extents_get_number_of_extents(
	          page_extents,
	          &number_of_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_extents",
	 number_of_extents,
	 40 );

	result = libpff_write_page_extents_get_extent(
	          page_extents,
	          0,
	          &page_offset,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "page_offset",
	 (uint64_t) page_offset,
	 (uint64_t) 0x4600 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_pages",
	 number_of_pages,
	 (uint64_t) 1 );

	result = libpff_write_page_extents_get_extent(
	          page_extents,
	          2,
	          &page_offset,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "page_offset",
	 (uint64_t) page_offset,
	 (uint64_t) 0x4600 + ( 3 * 512 ) + ( 2 * 1024 ) );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_pages",
	 number_of_pages,
	 (uint64_t) 3 );

	/* Test error cases
	 */
	result = libpff_write_page_extents_initialize(
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_initialize(
	          &page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_append_page(
	          NULL,
	          0x100000,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* A page offset before the first section, one that is not a multiple of 512 and
	 * one before the end of the last extent
	 */
	result = libpff_write_page_extents_append_page(
	          page_extents,
	          0x4200,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_append_page(
	          page_extents,
	          0x100040,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_append_page(
	          page_extents,
	          0x4600,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_number_of_extents(
	          NULL,
	          &number_of_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_number_of_extents(
	          page_extents,
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_extent(
	          NULL,
	          0,
	          &page_offset,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_extent(
	          page_extents,
	          -1,
	          &page_offset,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_extent(
	          page_extents,
	          40,
	          &page_offset,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_extent(
	          page_extents,
	          0,
	          NULL,
	          &number_of_pages,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_get_extent(
	          page_extents,
	          0,
	          &page_offset,
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_page_extents_free(
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	result = libpff_write_page_extents_free(
	          &page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test libpff_write_page_extents_initialize with malloc failing
	 */
	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_page_extents_initialize(
	          &page_extents,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;

		if( page_extents != NULL )
		{
			libpff_write_page_extents_free(
			 &page_extents,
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
		 "page_extents",
		 page_extents );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
	result = libpff_write_page_extents_initialize(
	          &page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test libpff_write_page_extents_append_page with realloc failing
	 */
	pff_test_realloc_attempts_before_fail = 0;

	result = libpff_write_page_extents_append_page(
	          page_extents,
	          0x4600,
	          &error );

	if( pff_test_realloc_attempts_before_fail != -1 )
	{
		pff_test_realloc_attempts_before_fail = -1;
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

		PFF_TEST_ASSERT_EQUAL_INT(
		 "page_extents->number_of_extents",
		 page_extents->number_of_extents,
		 0 );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = libpff_write_page_extents_free(
	          &page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "page_extents",
	 page_extents );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( page_extents != NULL )
	{
		libpff_write_page_extents_free(
		 &page_extents,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_index_tree functions error cases
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_error_cases(
     void )
{
	pff_test_write_index_tree_environment_t environment;

	libcerror_error_t *error              = NULL;
	libpff_write_index_tree_t *index_tree = NULL;
	uint8_t *entry_data                   = NULL;
	off64_t root_offset                   = 0;
	uint64_t root_identifier              = 0;
	uint8_t root_level                    = 0;
	int result                            = 0;

	result = pff_test_write_index_tree_environment_open(
	          &environment );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libpff_write_index_tree_initialize error cases
	 */
	result = libpff_write_index_tree_initialize(
	          NULL,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_ALLOCATION_TABLE_TYPE_DATA,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          2,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          NULL,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          NULL,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          environment.allocator,
	          NULL,
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "index_tree",
	 index_tree );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_index_tree_initialize with malloc failing
	 */
	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;

		if( index_tree != NULL )
		{
			libpff_write_index_tree_free(
			 &index_tree,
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
		 "index_tree",
		 index_tree );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* Test append error cases
	 */
	result = libpff_write_index_tree_append_descriptor(
	          NULL,
	          0x00000021UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_offset(
	          NULL,
	          4,
	          0x4400,
	          100,
	          2,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_leaf_entry(
	          NULL,
	          4,
	          &entry_data,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_leaf_entry(
	          index_tree,
	          4,
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* An offset cannot be appended to a descriptors index tree
	 */
	result = libpff_write_index_tree_append_offset(
	          index_tree,
	          4,
	          0x4400,
	          100,
	          2,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* The keys must be in strict ascending order
	 */
	result = libpff_write_index_tree_append_descriptor(
	          index_tree,
	          0x00000061UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_index_tree_append_descriptor(
	          index_tree,
	          0x00000061UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_descriptor(
	          index_tree,
	          0x00000021UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "index_tree->number_of_entries",
	 index_tree->number_of_entries,
	 (uint64_t) 1 );

	/* Test flush and write page error cases
	 */
	result = libpff_write_index_tree_flush_level(
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* The highest level cannot be flushed
	 */
	result = libpff_write_index_tree_flush_level(
	          index_tree,
	          7,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* A level without entries cannot be flushed
	 */
	result = libpff_write_index_tree_flush_level(
	          index_tree,
	          1,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page(
	          NULL,
	          0,
	          &root_identifier,
	          &root_offset,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page(
	          index_tree,
	          8,
	          &root_identifier,
	          &root_offset,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page(
	          index_tree,
	          0,
	          NULL,
	          &root_offset,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_write_page(
	          index_tree,
	          0,
	          &root_identifier,
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* Test finish error cases
	 */
	result = libpff_write_index_tree_finish(
	          NULL,
	          &root_identifier,
	          &root_offset,
	          &root_level,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_finish(
	          index_tree,
	          NULL,
	          &root_offset,
	          &root_level,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_finish(
	          index_tree,
	          &root_identifier,
	          NULL,
	          &root_level,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_finish(
	          index_tree,
	          &root_identifier,
	          &root_offset,
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "environment.next_page_identifier",
	 environment.next_page_identifier,
	 (uint64_t) 1 );

	result = libpff_write_index_tree_free(
	          &index_tree,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "index_tree",
	 index_tree );

	result = libpff_write_index_tree_free(
	          NULL,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	/* Test libpff_write_index_tree_append_offset error cases
	 */
	result = libpff_write_index_tree_initialize(
	          &index_tree,
	          LIBPFF_INDEX_TYPE_OFFSET,
	          0,
	          environment.io,
	          environment.allocator,
	          &( environment.next_page_identifier ),
	          environment.page_extents,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_index_tree_append_descriptor(
	          index_tree,
	          0x00000021UL,
	          0,
	          0,
	          0,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_offset(
	          index_tree,
	          4,
	          0x4200,
	          100,
	          2,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_offset(
	          index_tree,
	          4,
	          0x4400,
	          0,
	          2,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_index_tree_append_offset(
	          index_tree,
	          4,
	          0x4400,
	          8177,
	          2,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "index_tree->number_of_entries",
	 index_tree->number_of_entries,
	 (uint64_t) 0 );

	result = libpff_write_index_tree_free(
	          &index_tree,
	          &error );

	PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_index_tree_environment_close(
	          &environment );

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
	if( index_tree != NULL )
	{
		libpff_write_index_tree_free(
		 &index_tree,
		 NULL );
	}
	pff_test_write_index_tree_environment_close(
	 &environment );

	return( 0 );
}

/* Tests writing an index tree with write failures
 * Writing is repeated with a write failing after an increasing number of writes
 * until it succeeds
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_index_tree_write_failure(
     void )
{
	pff_test_write_index_tree_environment_t environment;

	libcerror_error_t *error              = NULL;
	libpff_write_index_tree_t *index_tree = NULL;
	off64_t root_offset                   = 0;
	uint64_t entry_index                  = 0;
	uint64_t root_identifier              = 0;
	uint8_t root_level                    = 0;
	int maximum_number_of_writes          = 0;
	int number_of_failures                = 0;
	int result                            = 0;

	for( maximum_number_of_writes = 0;
	     maximum_number_of_writes < 16;
	     maximum_number_of_writes++ )
	{
		result = pff_test_write_index_tree_environment_open(
		          &environment );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_index_tree_initialize(
		          &index_tree,
		          LIBPFF_INDEX_TYPE_OFFSET,
		          0,
		          environment.io,
		          environment.allocator,
		          &( environment.next_page_identifier ),
		          environment.page_extents,
		          &error );

		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_sparse_io_set_maximum_number_of_writes(
		          environment.file_io_handle,
		          maximum_number_of_writes,
		          &error );

		PFF_TEST_WRITE_INDEX_TREE_ASSERT_SUCCESS(
		 result,
		 error );

		/* 80000 entries are stored in 4445 leaf, 247 + 14 branch pages and a root page,
		 * which is more than 2 times the size of the buffer of the write IO
		 */
		result = 1;

		for( entry_index = 0;
		     entry_index < 80000;
		     entry_index++ )
		{
			result = libpff_write_index_tree_append_offset(
			          index_tree,
			          ( entry_index + 1 ) << 2,
			          pff_test_write_index_tree_get_file_offset(
			           entry_index ),
			          pff_test_write_index_tree_get_data_size(
			           entry_index ),
			          2,
			          &error );

			if( result != 1 )
			{
				break;
			}
		}
		if( result == 1 )
		{
			result = libpff_write_index_tree_finish(
			          index_tree,
			          &root_identifier,
			          &root_offset,
			          &root_level,
			          &error );
		}
		if( result == 1 )
		{
			result = libpff_write_io_flush(
			          environment.io,
			          &error );
		}
		if( result != 1 )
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

			number_of_failures++;
		}
		else
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "root_level",
			 root_level,
			 3 );
		}
		libpff_write_index_tree_free(
		 &index_tree,
		 NULL );

		pff_test_write_index_tree_environment_close(
		 &environment );

		if( result == 1 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 1 );

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "maximum_number_of_writes",
	 maximum_number_of_writes,
	 16 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( index_tree != NULL )
	{
		libpff_write_index_tree_free(
		 &index_tree,
		 NULL );
	}
	pff_test_write_index_tree_environment_close(
	 &environment );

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
	 "libpff_write_page_extents",
	 pff_test_write_page_extents );

	PFF_TEST_RUN(
	 "libpff_write_index_tree_write_page_data",
	 pff_test_write_index_tree_write_page_data );

	PFF_TEST_RUN(
	 "libpff_write_index_tree_error_cases",
	 pff_test_write_index_tree_error_cases );

	PFF_TEST_RUN(
	 "libpff_write_index_tree_write",
	 pff_test_write_index_tree_write );

	PFF_TEST_RUN(
	 "libpff_write_index_tree_write_large",
	 pff_test_write_index_tree_write_large );

	PFF_TEST_RUN(
	 "libpff_write_index_tree_write_failure",
	 pff_test_write_index_tree_write_failure );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

