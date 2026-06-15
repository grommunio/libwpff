/*
 * The write b-tree-on-heap (BTH) functions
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

#if !defined( _LIBPFF_WRITE_BTH_H )
#define _LIBPFF_WRITE_BTH_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_heap.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The b-tree-on-heap signature and the size of its header (BTHHEADER),
 * also see [MS-PST] 2.3.2.1
 */
#define LIBPFF_WRITE_BTH_SIGNATURE			0xb5
#define LIBPFF_WRITE_BTH_HEADER_SIZE			8

/* The maximum number of levels, the leaf level included
 */
#define LIBPFF_WRITE_BTH_MAXIMUM_LEVELS			8

/* The maximum sizes of a key and of a (leaf) value
 */
#define LIBPFF_WRITE_BTH_MAXIMUM_KEY_SIZE		16
#define LIBPFF_WRITE_BTH_MAXIMUM_VALUE_SIZE		32

/* The b-tree-on-heap modes
 * APPEND:  the records are appended in the order of their key,
 *          the arrays of records are allocated when they are filled
 * RESERVE: the arrays of a known number of records are allocated
 *          at once and the records are set afterwards
 */
enum LIBPFF_WRITE_BTH_MODES
{
	LIBPFF_WRITE_BTH_MODE_UNSET	= 0,
	LIBPFF_WRITE_BTH_MODE_APPEND	= 1,
	LIBPFF_WRITE_BTH_MODE_RESERVE	= 2
};

typedef struct libpff_write_bth libpff_write_bth_t;

struct libpff_write_bth
{
	/* The heap
	 * Which is not owned by the b-tree-on-heap
	 */
	libpff_write_heap_t *heap;

	/* The key size
	 * Which is 2, 4, 8 or 16
	 */
	uint8_t key_size;

	/* The (leaf) value size
	 * Which is in the range 1 to 32
	 */
	uint8_t value_size;

	/* The mode
	 */
	uint8_t mode;

	/* Value to indicate the b-tree-on-heap was finalized
	 */
	uint8_t is_finalized;

	/* The heap identifier of the header (BTHHEADER)
	 */
	uint32_t header_identifier;

	/* The number of records
	 */
	uint64_t number_of_records;

	/* The key of the last record that was appended
	 */
	uint8_t last_key[ LIBPFF_WRITE_BTH_MAXIMUM_KEY_SIZE ];

	/* The maximum number of records in a leaf array
	 */
	uint16_t maximum_leaf_records;

	/* The number of records after which a leaf array is cut
	 */
	uint16_t leaf_records_cut;

	/* The maximum number of records in an index (branch) array
	 */
	uint16_t maximum_index_records;

	/* The number of records after which an index (branch) array is cut
	 */
	uint16_t index_records_cut;

	/* The data of the pending array per level
	 * Which is only used in append mode, level 0 contains the leaf records
	 */
	uint8_t *level_data[ LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ];

	/* The number of records in the pending array per level
	 */
	uint16_t level_number_of_records[ LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ];

	/* The number of levels
	 * In append mode the number of levels with a pending array,
	 * in reserve mode the number of levels of reserved arrays
	 */
	uint8_t number_of_levels;

	/* The heap identifiers of the reserved leaf arrays
	 * Which is only used in reserve mode
	 */
	uint32_t *leaf_identifiers;

	/* The number of leaf identifiers
	 */
	int number_of_leaf_identifiers;

	/* The number of records per reserved leaf array, the last one can contain less
	 */
	uint16_t records_per_leaf;

	/* The heap identifiers of the reserved index (branch) arrays
	 * Which is only used in reserve mode and contains the identifiers
	 * of level 1 followed by those of the higher levels
	 */
	uint32_t *index_identifiers;

	/* The number of index identifiers
	 */
	int number_of_index_identifiers;

	/* The number of reserved arrays per level
	 * Which is only used in reserve mode
	 */
	int level_number_of_arrays[ LIBPFF_WRITE_BTH_MAXIMUM_LEVELS ];
};

int libpff_write_bth_compare_keys(
     const uint8_t *first_key,
     const uint8_t *second_key,
     uint8_t key_size );

int libpff_write_bth_initialize(
     libpff_write_bth_t **bth,
     libpff_write_heap_t *heap,
     uint8_t key_size,
     uint8_t value_size,
     libcerror_error_t **error );

int libpff_write_bth_free(
     libpff_write_bth_t **bth,
     libcerror_error_t **error );

int libpff_write_bth_get_header_identifier(
     libpff_write_bth_t *bth,
     uint32_t *heap_identifier,
     libcerror_error_t **error );

int libpff_write_bth_get_number_of_records(
     libpff_write_bth_t *bth,
     uint64_t *number_of_records,
     libcerror_error_t **error );

int libpff_write_bth_get_memory_usage(
     libpff_write_bth_t *bth,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_bth_flush_level(
     libpff_write_bth_t *bth,
     uint8_t level,
     libcerror_error_t **error );

int libpff_write_bth_append_record(
     libpff_write_bth_t *bth,
     const uint8_t *key,
     const uint8_t *value,
     libcerror_error_t **error );

int libpff_write_bth_reserve(
     libpff_write_bth_t *bth,
     uint64_t number_of_records,
     libcerror_error_t **error );

int libpff_write_bth_set_record(
     libpff_write_bth_t *bth,
     uint64_t record_index,
     const uint8_t *key,
     const uint8_t *value,
     libcerror_error_t **error );

int libpff_write_bth_finalize_reserved(
     libpff_write_bth_t *bth,
     uint8_t *number_of_index_levels,
     uint32_t *root_identifier,
     libcerror_error_t **error );

int libpff_write_bth_finalize(
     libpff_write_bth_t *bth,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_BTH_H ) */

