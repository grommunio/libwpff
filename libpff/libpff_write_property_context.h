/*
 * Write property context functions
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

#if !defined( _LIBPFF_WRITE_PROPERTY_CONTEXT_H )
#define _LIBPFF_WRITE_PROPERTY_CONTEXT_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_ndb.h"
#include "libpff_write_property_set.h"
#include "libpff_write_sub_node_tree.h"
#include "libpff_write_transaction.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The client signature of the heap of a property context,
 * also see [MS-PST] 2.3.1.2
 */
#define LIBPFF_WRITE_PROPERTY_CONTEXT_CLIENT_SIGNATURE		0xbc

/* The sizes of the key and of the value of a property record,
 * also see [MS-PST] 2.3.3.3
 */
#define LIBPFF_WRITE_PROPERTY_CONTEXT_KEY_SIZE			2
#define LIBPFF_WRITE_PROPERTY_CONTEXT_VALUE_SIZE		6

int libpff_write_property_context_sort_property_indexes(
     libpff_write_property_set_t *property_set,
     int *property_indexes,
     int number_of_property_indexes,
     libcerror_error_t **error );

int libpff_write_property_context_write(
     libpff_write_property_set_t *property_set,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libpff_write_sub_node_tree_t *sub_node_tree,
     uint16_t size_entry_type,
     uint64_t *data_identifier,
     uint64_t *data_size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_PROPERTY_CONTEXT_H ) */

