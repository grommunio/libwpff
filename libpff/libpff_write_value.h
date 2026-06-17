/*
 * Write value functions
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

#if !defined( _LIBPFF_WRITE_VALUE_H )
#define _LIBPFF_WRITE_VALUE_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The size of the value data of an object: the (sub) node identifier
 * and the size of the object, also see [MS-PST] 2.3.3.5
 */
#define LIBPFF_WRITE_VALUE_OBJECT_DATA_SIZE			8

/* The storage types of a value
 * INLINE:           the value is stored in the property record or the table cell
 * HEAP:             the value is stored in a heap allocation (HID)
 * HEAP_OR_SUB_NODE: the value is stored in a heap allocation or,
 *                   if it is larger than 3580 bytes, in a sub node (HNID)
 */
enum LIBPFF_WRITE_VALUE_STORAGE_TYPES
{
	LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE			= 1,
	LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP			= 2,
	LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE	= 3
};

int libpff_write_value_validate_entry_type(
     uint32_t entry_type,
     libcerror_error_t **error );

int libpff_write_value_type_get_sizes(
     uint16_t value_type,
     size_t *fixed_size,
     size_t *element_size,
     libcerror_error_t **error );

int libpff_write_value_type_is_variable_multi_value(
     uint16_t value_type );

int libpff_write_value_type_get_property_storage_type(
     uint16_t value_type,
     uint8_t *storage_type,
     libcerror_error_t **error );

int libpff_write_value_type_get_table_cell(
     uint16_t value_type,
     uint8_t *cell_size,
     uint8_t *storage_type,
     libcerror_error_t **error );

int libpff_write_value_validate_size(
     uint16_t value_type,
     size64_t value_data_size,
     libcerror_error_t **error );

int libpff_write_value_validate(
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error );

int libpff_write_value_copy_to_inline_value(
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     uint32_t *inline_value,
     libcerror_error_t **error );

int libpff_write_value_pack_multi_value(
     uint16_t value_type,
     uint8_t * const *values_data,
     const size_t *values_data_sizes,
     int number_of_values,
     uint8_t **data,
     size_t *data_size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_VALUE_H ) */

