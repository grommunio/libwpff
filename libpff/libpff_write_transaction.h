/*
 * The write transaction functions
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

#if !defined( _LIBPFF_WRITE_TRANSACTION_H )
#define _LIBPFF_WRITE_TRANSACTION_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct libpff_write_transaction libpff_write_transaction_t;

struct libpff_write_transaction
{
	/* The ranges
	 * A range is a pair of values that consists of the index of
	 * the first block index entry and the number of entries
	 */
	uint64_t *ranges;

	/* The number of ranges
	 */
	int number_of_ranges;

	/* The number of ranges that can be stored in the allocated memory
	 */
	int capacity;
};

int libpff_write_transaction_initialize(
     libpff_write_transaction_t **transaction,
     libcerror_error_t **error );

int libpff_write_transaction_free(
     libpff_write_transaction_t **transaction,
     libcerror_error_t **error );

int libpff_write_transaction_clear(
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error );

int libpff_write_transaction_resize(
     libpff_write_transaction_t *transaction,
     int number_of_ranges,
     libcerror_error_t **error );

int libpff_write_transaction_add_block(
     libpff_write_transaction_t *transaction,
     uint64_t entry_index,
     libcerror_error_t **error );

int libpff_write_transaction_merge(
     libpff_write_transaction_t *transaction,
     libpff_write_transaction_t *source,
     libcerror_error_t **error );

int libpff_write_transaction_get_number_of_ranges(
     libpff_write_transaction_t *transaction,
     int *number_of_ranges,
     libcerror_error_t **error );

int libpff_write_transaction_get_range(
     libpff_write_transaction_t *transaction,
     int range_index,
     uint64_t *first_entry_index,
     uint64_t *number_of_entries,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_TRANSACTION_H ) */

