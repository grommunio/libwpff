/*
 * Functions for testing the write support through the public functions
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

#if !defined( _PFF_TEST_WRITE_FUNCTIONS_H )
#define _PFF_TEST_WRITE_FUNCTIONS_H

#include <common.h>
#include <types.h>

#include "pff_test_libpff.h"

#if defined( __cplusplus )
extern "C" {
#endif

int pff_test_write_functions_get_filename(
     char *filename,
     size_t filename_size,
     const char *directory,
     const char *name );

int pff_test_write_functions_run_validator(
     const char *filename,
     const char *arguments );

int pff_test_write_functions_file_has_signature(
     const char *filename );

int pff_test_write_functions_get_node_identifiers(
     const char *filename,
     uint32_t *identifiers,
     uint32_t *parent_identifiers,
     int maximum_number_of_identifiers,
     int *number_of_identifiers );

int pff_test_write_functions_get_node_data(
     const char *filename,
     uint32_t identifier,
     uint8_t *data,
     size_t data_size,
     size_t *data_data_size );

int pff_test_write_functions_get_node_size(
     const char *filename,
     const uint32_t *identifiers,
     int number_of_identifiers,
     uint64_t *node_size );

int pff_test_write_functions_copy_ascii_to_utf16_stream(
     const char *string,
     uint8_t *utf16_stream,
     size_t utf16_stream_size,
     size_t *utf16_stream_data_size );

int pff_test_write_functions_item_get_value(
     libpff_item_t *item,
     uint32_t entry_type,
     uint32_t value_type,
     uint8_t *value_data,
     size_t value_data_size,
     size_t *value_data_data_size );

int pff_test_write_functions_item_has_value(
     libpff_item_t *item,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t *value_data,
     size_t value_data_size );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _PFF_TEST_WRITE_FUNCTIONS_H ) */

