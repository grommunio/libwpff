/*
 * The write index tree functions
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

#if !defined( _LIBPFF_WRITE_INDEX_TREE_H )
#define _LIBPFF_WRITE_INDEX_TREE_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_allocator.h"
#include "libpff_write_definitions.h"
#include "libpff_write_io.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The size of the entries and the maximum number of entries of the index pages,
 * also see [MS-PST] 2.2.2.7.7
 */
#define LIBPFF_WRITE_INDEX_TREE_BRANCH_ENTRY_SIZE			24
#define LIBPFF_WRITE_INDEX_TREE_BRANCH_MAXIMUM_ENTRIES			20
#define LIBPFF_WRITE_INDEX_TREE_DESCRIPTOR_ENTRY_SIZE			32
#define LIBPFF_WRITE_INDEX_TREE_DESCRIPTOR_MAXIMUM_ENTRIES		15
#define LIBPFF_WRITE_INDEX_TREE_OFFSET_ENTRY_SIZE			24
#define LIBPFF_WRITE_INDEX_TREE_OFFSET_MAXIMUM_ENTRIES			20

typedef struct libpff_write_page_extents libpff_write_page_extents_t;

struct libpff_write_page_extents
{
	/* The extents
	 * An extent consists of 2 values: the file offset of the first page and
	 * the number of contiguous pages
	 * The extents are in ascending order of file offset
	 */
	uint64_t *extents;

	/* The number of extents
	 */
	int number_of_extents;

	/* The number of extents that can be stored in the allocated memory
	 */
	int capacity;
};

typedef struct libpff_write_index_tree_level libpff_write_index_tree_level_t;

struct libpff_write_index_tree_level
{
	/* The data of the page that is being filled
	 */
	uint8_t page_data[ LIBPFF_WRITE_PAGE_SIZE ];

	/* The number of entries in the page that is being filled
	 */
	uint8_t number_of_entries;

	/* The number of pages of the level that were written
	 */
	uint64_t number_of_pages;
};

typedef struct libpff_write_index_tree libpff_write_index_tree_t;

struct libpff_write_index_tree
{
	/* The index type
	 * Which is the page type of the pages of the index
	 */
	uint8_t index_type;

	/* The size of a leaf entry
	 */
	uint8_t leaf_entry_size;

	/* The number of entries written per leaf page
	 */
	uint8_t leaf_fill;

	/* The number of entries written per branch page
	 */
	uint8_t branch_fill;

	/* The levels
	 * Level 0 contains the leaf pages
	 */
	libpff_write_index_tree_level_t levels[ LIBPFF_WRITE_INDEX_MAXIMUM_LEVELS ];

	/* The number of leaf entries
	 */
	uint64_t number_of_entries;

	/* The key of the last leaf entry
	 */
	uint64_t last_key;

	/* Value to indicate the root page was written
	 */
	uint8_t is_finished;

	/* The write IO
	 * Which is not owned by the index tree
	 */
	libpff_write_io_t *io;

	/* The allocator
	 * Which is not owned by the index tree
	 */
	libpff_write_allocator_t *allocator;

	/* The next page (block) identifier
	 * Which is not owned by the index tree
	 */
	uint64_t *next_page_identifier;

	/* The page extents
	 * Which are not owned by the index tree
	 */
	libpff_write_page_extents_t *page_extents;
};

int libpff_write_page_extents_initialize(
     libpff_write_page_extents_t **page_extents,
     libcerror_error_t **error );

int libpff_write_page_extents_free(
     libpff_write_page_extents_t **page_extents,
     libcerror_error_t **error );

int libpff_write_page_extents_append_page(
     libpff_write_page_extents_t *page_extents,
     off64_t page_offset,
     libcerror_error_t **error );

int libpff_write_page_extents_get_number_of_extents(
     libpff_write_page_extents_t *page_extents,
     int *number_of_extents,
     libcerror_error_t **error );

int libpff_write_page_extents_get_extent(
     libpff_write_page_extents_t *page_extents,
     int extent_index,
     off64_t *page_offset,
     uint64_t *number_of_pages,
     libcerror_error_t **error );

int libpff_write_index_tree_initialize(
     libpff_write_index_tree_t **index_tree,
     uint8_t index_type,
     uint8_t use_full_pages,
     libpff_write_io_t *io,
     libpff_write_allocator_t *allocator,
     uint64_t *next_page_identifier,
     libpff_write_page_extents_t *page_extents,
     libcerror_error_t **error );

int libpff_write_index_tree_free(
     libpff_write_index_tree_t **index_tree,
     libcerror_error_t **error );

int libpff_write_index_tree_write_page_data(
     uint8_t *page_data,
     size_t page_data_size,
     uint8_t index_type,
     uint8_t level,
     uint8_t number_of_entries,
     uint64_t file_offset,
     uint64_t identifier,
     libcerror_error_t **error );

int libpff_write_index_tree_write_page(
     libpff_write_index_tree_t *index_tree,
     uint8_t level,
     uint64_t *page_identifier,
     off64_t *page_offset,
     libcerror_error_t **error );

int libpff_write_index_tree_flush_level(
     libpff_write_index_tree_t *index_tree,
     uint8_t level,
     libcerror_error_t **error );

int libpff_write_index_tree_append_leaf_entry(
     libpff_write_index_tree_t *index_tree,
     uint64_t key,
     uint8_t **entry_data,
     libcerror_error_t **error );

int libpff_write_index_tree_append_descriptor(
     libpff_write_index_tree_t *index_tree,
     uint32_t identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     uint32_t parent_identifier,
     libcerror_error_t **error );

int libpff_write_index_tree_append_offset(
     libpff_write_index_tree_t *index_tree,
     uint64_t identifier,
     off64_t file_offset,
     uint16_t data_size,
     uint16_t reference_count,
     libcerror_error_t **error );

int libpff_write_index_tree_finish(
     libpff_write_index_tree_t *index_tree,
     uint64_t *root_identifier,
     off64_t *root_offset,
     uint8_t *root_level,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_INDEX_TREE_H ) */

