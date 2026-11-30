/*
 * The write heap (heap-on-node) functions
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

#if !defined( _LIBPFF_WRITE_HEAP_H )
#define _LIBPFF_WRITE_HEAP_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_ndb.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The heap signature, also see [MS-PST] 2.3.1.2
 */
#define LIBPFF_WRITE_HEAP_SIGNATURE				0xec

/* The sizes of the page headers: HNHDR, HNPAGEHDR and HNBITMAPHDR,
 * also see [MS-PST] 2.3.1.2, 2.3.1.3 and 2.3.1.4
 */
#define LIBPFF_WRITE_HEAP_FIRST_PAGE_HEADER_SIZE		12
#define LIBPFF_WRITE_HEAP_PAGE_HEADER_SIZE			2
#define LIBPFF_WRITE_HEAP_FILL_MAP_PAGE_HEADER_SIZE		66

/* The first page that contains a fill (level) map (HNBITMAPHDR) and
 * the number of pages a fill map describes, itself included
 */
#define LIBPFF_WRITE_HEAP_FIRST_FILL_MAP_PAGE			8
#define LIBPFF_WRITE_HEAP_FILL_MAP_INTERVAL			128

/* The heap modes
 * MEMORY:    all pages are kept in memory until the heap is written
 * STREAMING: a page is written when it is full, only the first page,
 *            the current fill map page and the current page are kept in memory
 */
enum LIBPFF_WRITE_HEAP_MODES
{
	LIBPFF_WRITE_HEAP_MODE_MEMORY		= 1,
	LIBPFF_WRITE_HEAP_MODE_STREAMING	= 2
};

typedef struct libpff_write_heap_page libpff_write_heap_page_t;

struct libpff_write_heap_page
{
	/* The (page) data
	 */
	uint8_t data[ LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ];

	/* The data size
	 * Which is the size of the header and the allocations
	 * without the padding and the page map
	 */
	uint16_t data_size;

	/* The number of allocations
	 */
	uint16_t number_of_allocations;

	/* The allocation offsets
	 * Which contains number of allocations + 1 values,
	 * the last one is the end offset of the last allocation
	 */
	uint16_t *allocation_offsets;

	/* The number of allocation offsets that can be stored in the allocated memory
	 */
	uint16_t allocation_offsets_capacity;

	/* The size of the page as a block
	 * Which includes the padding and the page map, 0 if the page is not sealed
	 */
	uint16_t block_size;

	/* Value to indicate the page is sealed
	 * A sealed page contains its page map and does not accept allocations
	 */
	uint8_t is_sealed;
};

typedef struct libpff_write_heap_mark libpff_write_heap_mark_t;

/* The mark of a heap in memory mode
 * Which describes the allocations at a certain moment,
 * so that the allocations made afterwards can be removed
 */
struct libpff_write_heap_mark
{
	/* The number of pages
	 */
	uint32_t number_of_pages;

	/* The data size of the last page
	 */
	uint16_t data_size;

	/* The number of allocations of the last page
	 */
	uint16_t number_of_allocations;

	/* Value to indicate the last page is sealed
	 */
	uint8_t is_sealed;
};

typedef struct libpff_write_heap libpff_write_heap_t;

struct libpff_write_heap
{
	/* The NDB
	 * Which is not owned by the heap
	 */
	libpff_write_ndb_t *ndb;

	/* The transaction the blocks are added to
	 * Which is not owned by the heap, can be NULL
	 */
	libpff_write_transaction_t *transaction;

	/* The client signature
	 * 0xbc for a property context, 0x7c for a table context
	 */
	uint8_t client_signature;

	/* The mode
	 */
	uint8_t mode;

	/* Value to indicate the first page is sealed
	 */
	uint8_t first_page_is_sealed;

	/* Value to indicate the heap was written
	 */
	uint8_t is_written;

	/* The user root (heap identifier)
	 */
	uint32_t user_root;

	/* The size of the data of the heap
	 * Which is that of the blocks of the pages and set when the heap is written
	 */
	uint64_t data_size;

	/* The number of pages
	 */
	uint32_t number_of_pages;

	/* The first page
	 * Which is kept in memory until the heap is written
	 */
	libpff_write_heap_page_t *first_page;

	/* The current fill map page
	 * Which is only used in streaming mode and kept in memory until
	 * the pages it describes were written, can be NULL
	 */
	libpff_write_heap_page_t *fill_map_page;

	/* The current (last) page
	 * Which can be the first page or the current fill map page
	 */
	libpff_write_heap_page_t *current_page;

	/* The pages
	 * Which is only used in memory mode
	 */
	libpff_write_heap_page_t **pages;

	/* The (block) identifiers of the pages
	 * Which is only used in streaming mode, the identifier
	 * of a page that is kept in memory is 0
	 */
	uint64_t *page_identifiers;

	/* The number of pages for which memory is allocated in
	 * the pages or the page identifiers
	 */
	uint32_t pages_capacity;
};

int libpff_write_heap_get_page_header_size(
     uint32_t page_index,
     uint16_t *page_header_size,
     libcerror_error_t **error );

int libpff_write_heap_get_fill_level(
     uint16_t block_size,
     uint8_t *fill_level,
     libcerror_error_t **error );

int libpff_write_heap_page_initialize(
     libpff_write_heap_page_t **page,
     uint32_t page_index,
     uint8_t client_signature,
     libcerror_error_t **error );

int libpff_write_heap_page_free(
     libpff_write_heap_page_t **page,
     libcerror_error_t **error );

int libpff_write_heap_page_seal(
     libpff_write_heap_page_t *page,
     libcerror_error_t **error );

int libpff_write_heap_page_has_space(
     libpff_write_heap_page_t *page,
     size_t data_size,
     libcerror_error_t **error );

int libpff_write_heap_initialize(
     libpff_write_heap_t **heap,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     uint8_t client_signature,
     uint8_t mode,
     libcerror_error_t **error );

int libpff_write_heap_free(
     libpff_write_heap_t **heap,
     libcerror_error_t **error );

int libpff_write_heap_get_page(
     libpff_write_heap_t *heap,
     uint32_t page_index,
     libpff_write_heap_page_t **page,
     libcerror_error_t **error );

int libpff_write_heap_set_fill_level(
     libpff_write_heap_t *heap,
     uint32_t page_index,
     uint8_t fill_level,
     libcerror_error_t **error );

int libpff_write_heap_seal_page(
     libpff_write_heap_t *heap,
     uint32_t page_index,
     libcerror_error_t **error );

int libpff_write_heap_write_page(
     libpff_write_heap_t *heap,
     libpff_write_heap_page_t *page,
     uint8_t is_last_page,
     uint64_t *identifier,
     libcerror_error_t **error );

int libpff_write_heap_flush_pages(
     libpff_write_heap_t *heap,
     uint8_t flush_all,
     libcerror_error_t **error );

int libpff_write_heap_append_page(
     libpff_write_heap_t *heap,
     libcerror_error_t **error );

int libpff_write_heap_allocate(
     libpff_write_heap_t *heap,
     const uint8_t *data,
     size_t data_size,
     uint32_t *heap_identifier,
     libcerror_error_t **error );

int libpff_write_heap_get_mark(
     libpff_write_heap_t *heap,
     libpff_write_heap_mark_t *mark,
     libcerror_error_t **error );

int libpff_write_heap_rollback(
     libpff_write_heap_t *heap,
     const libpff_write_heap_mark_t *mark,
     libcerror_error_t **error );

int libpff_write_heap_get_allocation(
     libpff_write_heap_t *heap,
     uint32_t heap_identifier,
     uint8_t **data,
     size_t *data_size,
     libcerror_error_t **error );

int libpff_write_heap_set_user_root(
     libpff_write_heap_t *heap,
     uint32_t heap_identifier,
     libcerror_error_t **error );

int libpff_write_heap_seal_first_page(
     libpff_write_heap_t *heap,
     libcerror_error_t **error );

int libpff_write_heap_get_number_of_pages(
     libpff_write_heap_t *heap,
     uint32_t *number_of_pages,
     libcerror_error_t **error );

int libpff_write_heap_get_data_size(
     libpff_write_heap_t *heap,
     uint64_t *data_size,
     libcerror_error_t **error );

int libpff_write_heap_get_memory_usage(
     libpff_write_heap_t *heap,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_heap_write(
     libpff_write_heap_t *heap,
     uint64_t *data_identifier,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_HEAP_H ) */

