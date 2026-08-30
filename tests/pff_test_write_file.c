/*
 * Library file write functions test program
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
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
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
#include "pff_test_write_functions.h"
#include "pff_test_write_sparse_io.h"

#if !defined( LIBPFF_HAVE_BFIO )

LIBPFF_EXTERN \
int libpff_file_open_file_io_handle(
     libpff_file_t *file,
     libbfio_handle_t *file_io_handle,
     int access_flags,
     libpff_error_t **error );

#endif /* !defined( LIBPFF_HAVE_BFIO ) */

/* The size of a file without messages and added folders:
 * the file header, the density list and 1 section
 */
#define PFF_TEST_WRITE_FILE_EMPTY_FILE_SIZE		271360

/* The directory the files are written to, the current directory if NULL
 */
static const char *pff_test_write_file_output_directory = NULL;

static const uint8_t pff_test_write_file_record_key[ 16 ] = {
	0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, 0xfe, 0xdc, 0xba, 0x98, 0x76, 0x54, 0x32, 0x10 };

/* The GUID of the property set PSETID_Common in little-endian byte order
 */
static const uint8_t pff_test_write_file_guid[ 16 ] = {
	0x08, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

/* The nodes of a file without messages and added folders, also see [MS-PST] 2.7.1
 */
static const uint32_t pff_test_write_file_node_identifiers[ 38 ] = {
	0x0021, 0x0061, 0x0122, 0x012d, 0x012e, 0x012f, 0x01e1, 0x0201, 0x0261, 0x060d, 0x060e,
	0x060f, 0x0610, 0x062b, 0x064c, 0x0671, 0x0692, 0x06b6, 0x06d7, 0x06f8, 0x0c01, 0x0ec1,
	0x2223, 0x2226, 0x2227, 0x2230, 0x8022, 0x802d, 0x802e, 0x802f, 0x8042, 0x804d, 0x804e,
	0x804f, 0x8062, 0x806d, 0x806e, 0x806f };

static const uint32_t pff_test_write_file_node_parent_identifiers[ 38 ] = {
	0x0000, 0x0000, 0x0122, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
	0x0122, 0x0000, 0x0000, 0x0000, 0x0122, 0x0000, 0x0000, 0x0000, 0x0122, 0x0000, 0x0000,
	0x0000, 0x8022, 0x0000, 0x0000, 0x0000 };

/* The data of the nodes of a file without messages and added folders that do not
 * depend on the record key or on values of the application, as it is stored in a file
 * that is not encrypted
 * The data equals that of the same nodes of a file without messages created by Outlook:
 * Empty.pst of outlook-pst-rs (https://github.com/microsoft/outlook-pst-rs)
 */
static const uint8_t pff_test_write_file_empty_root_folder_data[ 62 ] = {
	0x34, 0x00, 0xec, 0xbc, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x02, 0x06, 0x00,
	0x40, 0x00, 0x00, 0x00, 0x01, 0x30, 0x1f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x36, 0x03, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x03, 0x36, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x36, 0x0b, 0x00,
	0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x34, 0x00 };

static const uint8_t pff_test_write_file_empty_search_activity_list_data[ 4 ] = {
	0x23, 0x22, 0x00, 0x00 };

static const uint8_t pff_test_write_file_empty_hierarchy_table_data[ 156 ] = {
	0x92, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x0d, 0x34, 0x00, 0x34, 0x00, 0x35, 0x00, 0x37, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x01, 0x30, 0x0e, 0x14, 0x00,
	0x04, 0x06, 0x14, 0x00, 0x33, 0x0e, 0x18, 0x00, 0x08, 0x07, 0x02, 0x01, 0x34, 0x0e, 0x20, 0x00,
	0x04, 0x08, 0x03, 0x00, 0x38, 0x0e, 0x24, 0x00, 0x04, 0x09, 0x1f, 0x00, 0x01, 0x30, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0x02, 0x36, 0x0c, 0x00, 0x04, 0x03, 0x03, 0x00, 0x03, 0x36, 0x10, 0x00,
	0x04, 0x04, 0x0b, 0x00, 0x0a, 0x36, 0x34, 0x00, 0x01, 0x05, 0x1f, 0x00, 0x13, 0x36, 0x28, 0x00,
	0x04, 0x0a, 0x03, 0x00, 0x35, 0x66, 0x2c, 0x00, 0x04, 0x0b, 0x03, 0x00, 0x36, 0x66, 0x30, 0x00,
	0x04, 0x0c, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x92, 0x00 };

static const uint8_t pff_test_write_file_empty_contents_table_data[ 276 ] = {
	0x0a, 0x01, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x1c, 0x78, 0x00, 0x78, 0x00, 0x7a, 0x00, 0x7e, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x17, 0x00, 0x14, 0x00,
	0x04, 0x05, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00, 0x04, 0x03, 0x03, 0x00, 0x36, 0x00, 0x3c, 0x00,
	0x04, 0x0f, 0x1f, 0x00, 0x37, 0x00, 0x1c, 0x00, 0x04, 0x07, 0x40, 0x00, 0x39, 0x00, 0x28, 0x00,
	0x08, 0x09, 0x1f, 0x00, 0x42, 0x00, 0x18, 0x00, 0x04, 0x06, 0x0b, 0x00, 0x57, 0x00, 0x78, 0x00,
	0x01, 0x0d, 0x0b, 0x00, 0x58, 0x00, 0x79, 0x00, 0x01, 0x0e, 0x1f, 0x00, 0x70, 0x00, 0x44, 0x00,
	0x04, 0x11, 0x02, 0x01, 0x71, 0x00, 0x48, 0x00, 0x04, 0x12, 0x1f, 0x00, 0x03, 0x0e, 0x38, 0x00,
	0x04, 0x0c, 0x1f, 0x00, 0x04, 0x0e, 0x34, 0x00, 0x04, 0x0b, 0x40, 0x00, 0x06, 0x0e, 0x20, 0x00,
	0x08, 0x08, 0x03, 0x00, 0x07, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x03, 0x00, 0x08, 0x0e, 0x30, 0x00,
	0x04, 0x0a, 0x03, 0x00, 0x17, 0x0e, 0x08, 0x00, 0x04, 0x02, 0x02, 0x01, 0x30, 0x0e, 0x5c, 0x00,
	0x04, 0x16, 0x14, 0x00, 0x33, 0x0e, 0x60, 0x00, 0x08, 0x17, 0x02, 0x01, 0x34, 0x0e, 0x68, 0x00,
	0x04, 0x18, 0x03, 0x00, 0x38, 0x0e, 0x74, 0x00, 0x04, 0x1b, 0x02, 0x01, 0x3c, 0x0e, 0x70, 0x00,
	0x04, 0x1a, 0x02, 0x01, 0x3d, 0x0e, 0x6c, 0x00, 0x04, 0x19, 0x03, 0x00, 0x97, 0x10, 0x40, 0x00,
	0x04, 0x10, 0x40, 0x00, 0x08, 0x30, 0x54, 0x00, 0x08, 0x15, 0x02, 0x01, 0x13, 0x30, 0x4c, 0x00,
	0x04, 0x13, 0x03, 0x00, 0xc6, 0x65, 0x50, 0x00, 0x04, 0x14, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x0a, 0x01 };

static const uint8_t pff_test_write_file_empty_associated_contents_table_data[ 172 ] = {
	0xa2, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x0f, 0x38, 0x00, 0x38, 0x00, 0x39, 0x00, 0x3b, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x00, 0x1a, 0x00, 0x0c, 0x00,
	0x04, 0x03, 0x03, 0x00, 0x07, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x03, 0x00, 0x17, 0x0e, 0x08, 0x00,
	0x04, 0x02, 0x1f, 0x00, 0x01, 0x30, 0x14, 0x00, 0x04, 0x05, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x1f, 0x00, 0x00, 0x68, 0x2c, 0x00,
	0x04, 0x0b, 0x0b, 0x00, 0x03, 0x68, 0x38, 0x00, 0x01, 0x0c, 0x03, 0x10, 0x05, 0x68, 0x30, 0x00,
	0x04, 0x0d, 0x1f, 0x00, 0x2f, 0x68, 0x34, 0x00, 0x04, 0x0e, 0x03, 0x00, 0x03, 0x70, 0x18, 0x00,
	0x04, 0x06, 0x02, 0x01, 0x04, 0x70, 0x1c, 0x00, 0x04, 0x07, 0x02, 0x01, 0x05, 0x70, 0x20, 0x00,
	0x04, 0x08, 0x1f, 0x00, 0x06, 0x70, 0x24, 0x00, 0x04, 0x09, 0x03, 0x00, 0x07, 0x70, 0x28, 0x00,
	0x04, 0x0a, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0xa2, 0x00 };

static const uint8_t pff_test_write_file_empty_search_contents_table_data[ 204 ] = {
	0xc2, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x13, 0x48, 0x00, 0x48, 0x00, 0x4b, 0x00, 0x4e, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x17, 0x00, 0x1c, 0x00,
	0x04, 0x07, 0x1f, 0x00, 0x1a, 0x00, 0x14, 0x00, 0x04, 0x05, 0x03, 0x00, 0x36, 0x00, 0x3c, 0x00,
	0x04, 0x10, 0x1f, 0x00, 0x37, 0x00, 0x24, 0x00, 0x04, 0x09, 0x1f, 0x00, 0x42, 0x00, 0x20, 0x00,
	0x04, 0x08, 0x0b, 0x00, 0x57, 0x00, 0x48, 0x00, 0x01, 0x0e, 0x0b, 0x00, 0x58, 0x00, 0x49, 0x00,
	0x01, 0x0f, 0x1f, 0x00, 0x03, 0x0e, 0x38, 0x00, 0x04, 0x0d, 0x1f, 0x00, 0x04, 0x0e, 0x34, 0x00,
	0x04, 0x0c, 0x1f, 0x00, 0x05, 0x0e, 0x0c, 0x00, 0x04, 0x03, 0x40, 0x00, 0x06, 0x0e, 0x28, 0x00,
	0x08, 0x0a, 0x03, 0x00, 0x07, 0x0e, 0x18, 0x00, 0x04, 0x06, 0x03, 0x00, 0x08, 0x0e, 0x30, 0x00,
	0x04, 0x0b, 0x03, 0x00, 0x17, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x0b, 0x00, 0x2a, 0x0e, 0x4a, 0x00,
	0x01, 0x11, 0x40, 0x00, 0x08, 0x30, 0x40, 0x00, 0x08, 0x12, 0x03, 0x00, 0xf1, 0x67, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0xc2, 0x00 };

static const uint8_t pff_test_write_file_empty_attachment_table_data[ 100 ] = {
	0x5a, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x06, 0x18, 0x00, 0x18, 0x00, 0x18, 0x00, 0x19, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x20, 0x0e, 0x0c, 0x00,
	0x04, 0x03, 0x1f, 0x00, 0x04, 0x37, 0x14, 0x00, 0x04, 0x05, 0x03, 0x00, 0x05, 0x37, 0x10, 0x00,
	0x04, 0x04, 0x03, 0x00, 0x0b, 0x37, 0x08, 0x00, 0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x5a, 0x00 };

static const uint8_t pff_test_write_file_empty_recipient_table_data[ 164 ] = {
	0x9a, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x0e, 0x30, 0x00, 0x30, 0x00, 0x32, 0x00, 0x34, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x03, 0x00, 0x15, 0x0c, 0x18, 0x00,
	0x04, 0x07, 0x0b, 0x00, 0x0f, 0x0e, 0x30, 0x00, 0x01, 0x02, 0x02, 0x01, 0xf9, 0x0f, 0x20, 0x00,
	0x04, 0x09, 0x03, 0x00, 0xfe, 0x0f, 0x24, 0x00, 0x04, 0x0a, 0x02, 0x01, 0xff, 0x0f, 0x10, 0x00,
	0x04, 0x05, 0x1f, 0x00, 0x01, 0x30, 0x14, 0x00, 0x04, 0x06, 0x1f, 0x00, 0x02, 0x30, 0x08, 0x00,
	0x04, 0x03, 0x1f, 0x00, 0x03, 0x30, 0x0c, 0x00, 0x04, 0x04, 0x02, 0x01, 0x0b, 0x30, 0x1c, 0x00,
	0x04, 0x08, 0x03, 0x00, 0x00, 0x39, 0x28, 0x00, 0x04, 0x0b, 0x1f, 0x00, 0xff, 0x39, 0x2c, 0x00,
	0x04, 0x0d, 0x0b, 0x00, 0x40, 0x3a, 0x31, 0x00, 0x01, 0x0c, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x9a, 0x00 };

static const uint8_t pff_test_write_file_empty_search_folder_data[ 104 ] = {
	0x5c, 0x00, 0xec, 0xbc, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x02, 0x06, 0x00,
	0x40, 0x00, 0x00, 0x00, 0x01, 0x30, 0x1f, 0x00, 0x60, 0x00, 0x00, 0x00, 0x02, 0x36, 0x03, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x03, 0x36, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x36, 0x0b, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x53, 0x00, 0x50, 0x00, 0x41, 0x00, 0x4d, 0x00, 0x20, 0x00, 0x53, 0x00,
	0x65, 0x00, 0x61, 0x00, 0x72, 0x00, 0x63, 0x00, 0x68, 0x00, 0x20, 0x00, 0x46, 0x00, 0x6f, 0x00,
	0x6c, 0x00, 0x64, 0x00, 0x65, 0x00, 0x72, 0x00, 0x20, 0x00, 0x32, 0x00, 0x03, 0x00, 0x00, 0x00,
	0x0c, 0x00, 0x14, 0x00, 0x34, 0x00, 0x5c, 0x00 };

static const uint8_t pff_test_write_file_empty_search_criteria_data[ 38 ] = {
	0x1c, 0x00, 0xec, 0xbc, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x02, 0x06, 0x00,
	0x40, 0x00, 0x00, 0x00, 0x0b, 0x66, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00,
	0x0c, 0x00, 0x14, 0x00, 0x1c, 0x00 };

static const uint8_t pff_test_write_file_empty_search_root_folder_data[ 86 ] = {
	0x4a, 0x00, 0xec, 0xbc, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x02, 0x06, 0x00,
	0x40, 0x00, 0x00, 0x00, 0x01, 0x30, 0x1f, 0x00, 0x60, 0x00, 0x00, 0x00, 0x02, 0x36, 0x03, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x03, 0x36, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0a, 0x36, 0x0b, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x53, 0x00, 0x65, 0x00, 0x61, 0x00, 0x72, 0x00, 0x63, 0x00, 0x68, 0x00,
	0x20, 0x00, 0x52, 0x00, 0x6f, 0x00, 0x6f, 0x00, 0x74, 0x00, 0x03, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x34, 0x00, 0x4a, 0x00 };

static const uint8_t pff_test_write_file_empty_outgoing_queue_table_data[ 92 ] = {
	0x52, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x05, 0x18, 0x00, 0x18, 0x00, 0x18, 0x00, 0x19, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x39, 0x00, 0x10, 0x00,
	0x08, 0x04, 0x03, 0x00, 0x10, 0x0e, 0x0c, 0x00, 0x04, 0x03, 0x03, 0x00, 0x14, 0x0e, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x52, 0x00 };

static const uint8_t pff_test_write_file_empty_internal_table_16_data[ 92 ] = {
	0x52, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x05, 0x18, 0x00, 0x18, 0x00, 0x18, 0x00, 0x19, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x33, 0x0e, 0x08, 0x00,
	0x08, 0x02, 0x02, 0x01, 0x37, 0x0e, 0x10, 0x00, 0x04, 0x03, 0x03, 0x00, 0x38, 0x0e, 0x14, 0x00,
	0x04, 0x04, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x52, 0x00 };

static const uint8_t pff_test_write_file_empty_internal_table_17_data[ 124 ] = {
	0x72, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x09, 0x28, 0x00, 0x28, 0x00, 0x28, 0x00, 0x2a, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x00, 0x1a, 0x00, 0x24, 0x00,
	0x04, 0x08, 0x02, 0x01, 0x30, 0x0e, 0x10, 0x00, 0x04, 0x04, 0x02, 0x01, 0x31, 0x0e, 0x0c, 0x00,
	0x04, 0x03, 0x14, 0x00, 0x33, 0x0e, 0x1c, 0x00, 0x08, 0x07, 0x02, 0x01, 0x34, 0x0e, 0x18, 0x00,
	0x04, 0x06, 0x03, 0x00, 0x38, 0x0e, 0x14, 0x00, 0x04, 0x05, 0x02, 0x01, 0x3e, 0x0e, 0x08, 0x00,
	0x04, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00, 0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00,
	0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x14, 0x00, 0x72, 0x00 };

static const uint8_t pff_test_write_file_empty_internal_table_18_data[ 84 ] = {
	0x4a, 0x00, 0xec, 0x7c, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb5, 0x04, 0x04, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x7c, 0x04, 0x18, 0x00, 0x18, 0x00, 0x18, 0x00, 0x19, 0x00, 0x20, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x14, 0x00, 0x33, 0x0e, 0x10, 0x00,
	0x08, 0x03, 0x40, 0x00, 0x07, 0x30, 0x08, 0x00, 0x08, 0x02, 0x03, 0x00, 0xf2, 0x67, 0x00, 0x00,
	0x04, 0x00, 0x03, 0x00, 0xf3, 0x67, 0x04, 0x00, 0x04, 0x01, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00,
	0x14, 0x00, 0x4a, 0x00 };

static const uint8_t pff_test_write_file_empty_item_identifier_map_data[ 34 ] = {
	0x18, 0x00, 0xec, 0x9c, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x00, 0x00,
	0xb5, 0x10, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x10, 0x00,
	0x18, 0x00 };

typedef struct pff_test_write_file_empty_node pff_test_write_file_empty_node_t;

struct pff_test_write_file_empty_node
{
	/* The node identifier
	 */
	uint32_t identifier;

	/* The data, NULL if the node has no data
	 */
	const uint8_t *data;

	/* The data size
	 */
	size_t data_size;
};

static const pff_test_write_file_empty_node_t pff_test_write_file_empty_nodes[ 28 ] = {
	{ 0x0122, pff_test_write_file_empty_root_folder_data, 62 },
	{ 0x012e, pff_test_write_file_empty_contents_table_data, 276 },
	{ 0x01e1, NULL, 0 },
	{ 0x0201, pff_test_write_file_empty_search_activity_list_data, 4 },
	{ 0x0261, NULL, 0 },
	{ 0x060d, pff_test_write_file_empty_hierarchy_table_data, 156 },
	{ 0x060e, pff_test_write_file_empty_contents_table_data, 276 },
	{ 0x060f, pff_test_write_file_empty_associated_contents_table_data, 172 },
	{ 0x0610, pff_test_write_file_empty_search_contents_table_data, 204 },
	{ 0x064c, pff_test_write_file_empty_outgoing_queue_table_data, 92 },
	{ 0x0671, pff_test_write_file_empty_attachment_table_data, 100 },
	{ 0x0692, pff_test_write_file_empty_recipient_table_data, 164 },
	{ 0x06b6, pff_test_write_file_empty_internal_table_16_data, 92 },
	{ 0x06d7, pff_test_write_file_empty_internal_table_17_data, 124 },
	{ 0x06f8, pff_test_write_file_empty_internal_table_18_data, 84 },
	{ 0x0c01, pff_test_write_file_empty_item_identifier_map_data, 34 },
	{ 0x0ec1, NULL, 0 },
	{ 0x2223, pff_test_write_file_empty_search_folder_data, 104 },
	{ 0x2226, NULL, 0 },
	{ 0x2227, pff_test_write_file_empty_search_criteria_data, 38 },
	{ 0x2230, pff_test_write_file_empty_search_contents_table_data, 204 },
	{ 0x802f, pff_test_write_file_empty_associated_contents_table_data, 172 },
	{ 0x8042, pff_test_write_file_empty_search_root_folder_data, 86 },
	{ 0x804e, pff_test_write_file_empty_contents_table_data, 276 },
	{ 0x804f, pff_test_write_file_empty_associated_contents_table_data, 172 },
	{ 0x806d, pff_test_write_file_empty_hierarchy_table_data, 156 },
	{ 0x806e, pff_test_write_file_empty_contents_table_data, 276 },
	{ 0x806f, pff_test_write_file_empty_associated_contents_table_data, 172 } };

/* Creates a file and opens it for writing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_open(
     libpff_file_t **file,
     const char *name,
     char *filename,
     size_t filename_size )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          filename_size,
	          pff_test_write_file_output_directory,
	          name );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_initialize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          *file,
	          filename,
	          LIBPFF_OPEN_WRITE,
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
	return( 0 );
}

/* Removes a test file unless a directory to keep the test files in was provided
 */
void pff_test_write_file_remove(
      const char *filename )
{
	if( pff_test_write_file_output_directory == NULL )
	{
		remove(
		 filename );
	}
}

/* Tests the libpff_get_access_flags_write function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_get_access_flags_write(
     void )
{
	int access_flags = 0;

	access_flags = libpff_get_access_flags_write();

	PFF_TEST_ASSERT_EQUAL_INT(
	 "access_flags",
	 access_flags,
	 LIBPFF_ACCESS_FLAG_WRITE );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests closing a file that was not finalized
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_close_without_finalize(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error    = NULL;
	libpff_file_t *file         = NULL;
	libpff_write_item_t *folder = NULL;
	uint8_t item_type           = 0;
	int result                  = 0;

	/* Test close of a file nothing was done with
	 */
	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.not_finalized.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_close(
	          file,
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

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test opening a file with read and write access
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ_WRITE,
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

	/* Test close of a file that was written to
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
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

	/* Test that the folder was detached
	 */
	result = libpff_write_item_get_type(
	          folder,
	          &item_type,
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

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that the file cannot be closed twice
	 */
	result = libpff_file_close(
	          file,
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

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test free without close of a file that was not finalized
	 */
	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.not_finalized.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_free(
	          &file,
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

	PFF_TEST_ASSERT_IS_NULL(
	 "file",
	 file );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the functions to read a file on a file opened for writing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_read_functions(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error = NULL;
	libpff_file_t *file      = NULL;
	libpff_item_t *item      = NULL;
	size64_t size            = 0;
	off64_t offset           = 0;
	uint8_t value_8bit       = 0;
	int pass                 = 0;
	int result               = 0;
	int value_int            = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.read_functions.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The first pass tests a file nothing was done with,
	 * the second pass a file that was finalized
	 */
	for( pass = 0;
	     pass < 2;
	     pass++ )
	{
		result = libpff_file_is_corrupted(
		          file,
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

		result = libpff_file_recover_items(
		          file,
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

		result = libpff_file_get_size(
		          file,
		          &size,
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

		result = libpff_file_get_content_type(
		          file,
		          &value_8bit,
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

		result = libpff_file_get_type(
		          file,
		          &value_8bit,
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

		result = libpff_file_get_encryption_type(
		          file,
		          &value_8bit,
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

		/* The ASCII codepage is that of the extended ASCII strings that are set
		 */
		result = libpff_file_get_ascii_codepage(
		          file,
		          &value_int,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "value_int",
		 value_int,
		 1252 );

		result = libpff_file_set_ascii_codepage(
		          file,
		          1252,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_get_number_of_unallocated_blocks(
		          file,
		          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
		          &value_int,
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

		result = libpff_file_get_unallocated_block(
		          file,
		          LIBPFF_UNALLOCATED_BLOCK_TYPE_DATA,
		          0,
		          &offset,
		          &size,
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

		result = libpff_file_get_root_item(
		          file,
		          &item,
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

		result = libpff_file_get_message_store(
		          file,
		          &item,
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

		result = libpff_file_get_name_to_id_map(
		          file,
		          &item,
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

		result = libpff_file_get_root_folder(
		          file,
		          &item,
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

		result = libpff_file_get_item_by_identifier(
		          file,
		          0x122,
		          &item,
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

		result = libpff_file_get_number_of_orphan_items(
		          file,
		          &value_int,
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

		result = libpff_file_get_orphan_item_by_index(
		          file,
		          0,
		          &item,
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

		result = libpff_file_get_number_of_recovered_items(
		          file,
		          &value_int,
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

		result = libpff_file_get_recovered_item_by_index(
		          file,
		          0,
		          &item,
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

#if defined( __GNUC__ )
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif
		result = libpff_file_get_orphan_item(
		          file,
		          0,
		          &item,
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

		result = libpff_file_get_recovered_item(
		          file,
		          0,
		          &item,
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

#if defined( __GNUC__ )
#pragma GCC diagnostic pop
#endif
		PFF_TEST_ASSERT_IS_NULL(
		 "item",
		 item );

		if( pass == 0 )
		{
			result = libpff_file_write_finalize(
			          file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
	}
	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_set_encryption_type, libpff_file_set_record_key and
 * libpff_file_get_record_key functions and the functions to write a file
 * on a file opened for reading
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_configuration(
     void )
{
	char filename[ 1024 ];
	uint8_t other_record_key[ 16 ];
	uint8_t record_key[ 16 ];

	libcerror_error_t *error    = NULL;
	libpff_file_t *file         = NULL;
	libpff_write_item_t *store  = NULL;
	size64_t index_memory_usage = 0;
	size64_t size               = 0;
	size64_t table_memory_usage = 0;
	size64_t write_size         = 0;
	uint8_t encryption_type     = 0;
	int result                  = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.configuration.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_file_set_encryption_type(
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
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

	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_HIGH,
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

	result = libpff_file_set_encryption_type(
	          file,
	          3,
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

	result = libpff_file_set_record_key(
	          NULL,
	          pff_test_write_file_record_key,
	          16,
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

	result = libpff_file_set_record_key(
	          file,
	          NULL,
	          16,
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

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          15,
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

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          17,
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

	result = libpff_file_get_record_key(
	          NULL,
	          record_key,
	          16,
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

	result = libpff_file_get_record_key(
	          file,
	          NULL,
	          16,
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

	result = libpff_file_get_record_key(
	          file,
	          record_key,
	          15,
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

	/* Test regular cases
	 */
	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_record_key(
	          file,
	          record_key,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          record_key,
	          pff_test_write_file_record_key,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test that the functions that only retrieve a value do not start the file:
	 * the encryption type and the record key can still be set
	 */
	result = libpff_file_get_write_size(
	          file,
	          &write_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "write_size",
	 (uint64_t) write_size,
	 (uint64_t) 271360 );

	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
	          &table_memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x00008082UL,
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "store",
	 store );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that the encryption type and the record key can no longer be set
	 * after the first write item was retrieved
	 */
	result = libpff_file_get_write_message_store(
	          file,
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "store",
	 store );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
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

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          16,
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

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that a file cannot be finalized twice
	 */
	result = libpff_file_write_finalize(
	          file,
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

	result = libpff_file_get_record_key(
	          file,
	          record_key,
	          16,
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

	result = libpff_file_get_write_message_store(
	          file,
	          &store,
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

	result = libpff_file_get_write_size(
	          file,
	          &size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 (uint64_t) size,
	 (uint64_t) PFF_TEST_WRITE_FILE_EMPTY_FILE_SIZE );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the functions to write on a file opened for reading
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_encryption_type(
	          file,
	          &encryption_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "encryption_type",
	 encryption_type,
	 LIBPFF_ENCRYPTION_TYPE_NONE );

	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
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

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          16,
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

	result = libpff_file_get_record_key(
	          file,
	          record_key,
	          16,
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

	result = libpff_file_get_write_message_store(
	          file,
	          &store,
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

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
	          &store,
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

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x122,
	          &store,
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

	result = libpff_file_get_write_size(
	          file,
	          &size,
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

	result = libpff_file_get_write_memory_usage(
	          file,
	          &size,
	          &size,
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

	result = libpff_file_write_finalize(
	          file,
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

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that a record key is generated if none was set
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_record_key(
	          file,
	          record_key,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_record_key(
	          file,
	          other_record_key,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          record_key,
	          other_record_key,
	          16 );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests a file without messages and added folders
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_empty(
     uint8_t encryption_type,
     const char *name )
{
	char filename[ 1024 ];
	uint8_t value_data[ 64 ];
	uint32_t identifiers[ 64 ];
	uint32_t parent_identifiers[ 64 ];

	libcerror_error_t *error   = NULL;
	libpff_file_t *file        = NULL;
	libpff_item_t *folder      = NULL;
	libpff_item_t *sub_folder  = NULL;
	size64_t size              = 0;
	size_t value_data_size     = 0;
	uint32_t identifier        = 0;
	uint8_t value_8bit         = 0;
	int identifier_index       = 0;
	int number_of_identifiers  = 0;
	int number_of_sub_folders  = 0;
	int result                 = 0;

	result = pff_test_write_file_open(
	          &file,
	          name,
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_set_encryption_type(
	          file,
	          encryption_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          16,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_size(
	          file,
	          &size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 (uint64_t) size,
	 (uint64_t) PFF_TEST_WRITE_FILE_EMPTY_FILE_SIZE );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_size(
	          file,
	          &size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 (uint64_t) size,
	 (uint64_t) PFF_TEST_WRITE_FILE_EMPTY_FILE_SIZE );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the nodes of the file
	 */
	result = pff_test_write_functions_get_node_identifiers(
	          filename,
	          identifiers,
	          parent_identifiers,
	          64,
	          &number_of_identifiers );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_identifiers",
	 number_of_identifiers,
	 38 );

	for( identifier_index = 0;
	     identifier_index < 38;
	     identifier_index++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "identifier",
		 identifiers[ identifier_index ],
		 pff_test_write_file_node_identifiers[ identifier_index ] );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "parent_identifier",
		 parent_identifiers[ identifier_index ],
		 pff_test_write_file_node_parent_identifiers[ identifier_index ] );
	}
	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test reading the file
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_size(
	          file,
	          &size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 (uint64_t) size,
	 (uint64_t) PFF_TEST_WRITE_FILE_EMPTY_FILE_SIZE );

	result = libpff_file_get_encryption_type(
	          file,
	          &value_8bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "encryption_type",
	 value_8bit,
	 encryption_type );

	result = libpff_file_get_type(
	          file,
	          &value_8bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "file_type",
	 value_8bit,
	 LIBPFF_FILE_TYPE_64BIT );

	result = libpff_file_get_content_type(
	          file,
	          &value_8bit,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "content_type",
	 value_8bit,
	 LIBPFF_FILE_CONTENT_TYPE_PST );

	result = libpff_file_is_corrupted(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the message store
	 */
	result = libpff_file_get_message_store(
	          file,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x0ff9,
	          0x0102,
	          pff_test_write_file_record_key,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          "Personal Folders",
	          value_data,
	          sizeof( value_data ),
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3001,
	          0x001f,
	          value_data,
	          value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The valid folder mask has the IPM sub tree, wastebasket and finder flags set
	 */
	value_data[ 0 ] = 0x89;
	value_data[ 1 ] = 0;
	value_data[ 2 ] = 0;
	value_data[ 3 ] = 0;

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x35df,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	value_data[ 0 ] = 0;

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x67ff,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The IPM sub tree entry identifier
	 */
	memory_set(
	 value_data,
	 0,
	 24 );

	memory_copy(
	 &( value_data[ 4 ] ),
	 pff_test_write_file_record_key,
	 16 );

	value_data[ 20 ] = 0x22;
	value_data[ 21 ] = 0x80;

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x35e0,
	          0x0102,
	          value_data,
	          24 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	value_data[ 20 ] = 0x42;

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x35e7,
	          0x0102,
	          value_data,
	          24 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	value_data[ 20 ] = 0x62;

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x35e3,
	          0x0102,
	          value_data,
	          24 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the root folder
	 */
	result = libpff_file_get_root_folder(
	          file,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_get_identifier(
	          folder,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x122 );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3001,
	          0x001f,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_number_of_sub_folders(
	          folder,
	          &number_of_sub_folders,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 3 );

	/* Test the IPM sub tree, the sub folders are read in the order of their identifiers
	 */
	result = libpff_folder_get_sub_folder(
	          folder,
	          1,
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_get_identifier(
	          sub_folder,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x8022 );

	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          "Top of Personal Folders",
	          value_data,
	          sizeof( value_data ),
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          sub_folder,
	          0x3001,
	          0x001f,
	          value_data,
	          value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_number_of_sub_folders(
	          sub_folder,
	          &number_of_sub_folders,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 1 );

	result = libpff_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the search root
	 */
	result = libpff_folder_get_sub_folder(
	          folder,
	          2,
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_get_identifier(
	          sub_folder,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x8042 );

	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          "Search Root",
	          value_data,
	          sizeof( value_data ),
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          sub_folder,
	          0x3001,
	          0x001f,
	          value_data,
	          value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the search folder
	 */
	result = libpff_folder_get_sub_folder(
	          folder,
	          0,
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_get_identifier(
	          sub_folder,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x2223 );

	result = libpff_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test the deleted items folder
	 */
	result = libpff_file_get_item_by_identifier(
	          file,
	          0x8062,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          "Deleted Items",
	          value_data,
	          sizeof( value_data ),
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3001,
	          0x001f,
	          value_data,
	          value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_folder_get_number_of_sub_folders(
	          folder,
	          &number_of_sub_folders,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 0 );

	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( sub_folder != NULL )
	{
		libpff_item_free(
		 &sub_folder,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_item_free(
		 &folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests a file without messages and added folders that is not encrypted
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_empty_none(
     void )
{
	return( pff_test_write_file_empty(
	         LIBPFF_ENCRYPTION_TYPE_NONE,
	         "pff_test_write_file.empty.none.pst" ) );
}

/* Tests a file without messages and added folders with compressible encryption
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_empty_compressible(
     void )
{
	return( pff_test_write_file_empty(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	         "pff_test_write_file.empty.compressible.pst" ) );
}

/* Tests the data of the nodes of a file without messages and added folders
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_empty_node_data(
     void )
{
	char filename[ 1024 ];
	uint8_t node_data[ 8192 ];

	libcerror_error_t *error = NULL;
	libpff_file_t *file      = NULL;
	size_t node_data_size    = 0;
	int node_index           = 0;
	int result               = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.empty_node_data.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The data of the nodes is compared as it is stored in the file
	 */
	result = libpff_file_set_encryption_type(
	          file,
	          LIBPFF_ENCRYPTION_TYPE_NONE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( node_index = 0;
	     node_index < 28;
	     node_index++ )
	{
		node_data_size = 0;

		result = pff_test_write_functions_get_node_data(
		          filename,
		          pff_test_write_file_empty_nodes[ node_index ].identifier,
		          node_data,
		          sizeof( node_data ),
		          &node_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "node_data_size",
		 node_data_size,
		 pff_test_write_file_empty_nodes[ node_index ].data_size );

		if( node_data_size > 0 )
		{
			result = memory_compare(
			          node_data,
			          pff_test_write_file_empty_nodes[ node_index ].data,
			          node_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
	}
	/* Test a node that does not exist
	 */
	result = pff_test_write_functions_get_node_data(
	          filename,
	          0x0123,
	          node_data,
	          sizeof( node_data ),
	          &node_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_add_named_property_by_number,
 * libpff_file_add_named_property_by_utf8_name and
 * libpff_file_add_named_property_by_utf16_name functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_named_properties(
     void )
{
	char filename[ 1024 ];
	uint8_t value_data[ 4 ]                           = { 0x78, 0x56, 0x34, 0x12 };
	uint16_t utf16_name[ 4 ]                          = { 'N', 'a', 'm', 0x00e9 };

	libcerror_error_t *error                          = NULL;
	libpff_file_t *file                               = NULL;
	libpff_item_t *item                               = NULL;
	libpff_name_to_id_map_entry_t *name_to_id_map_entry = NULL;
	libpff_record_entry_t *record_entry               = NULL;
	libpff_record_set_t *record_set                   = NULL;
	libpff_write_item_t *folder                       = NULL;
	uint32_t entry_type                               = 0;
	uint32_t number                                   = 0;
	uint32_t other_entry_type                         = 0;
	int result                                        = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.named_properties.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_file_add_named_property_by_number(
	          NULL,
	          pff_test_write_file_guid,
	          16,
	          0x8501,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_number(
	          file,
	          NULL,
	          16,
	          0x8501,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_number(
	          file,
	          pff_test_write_file_guid,
	          15,
	          0x8501,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_number(
	          file,
	          pff_test_write_file_guid,
	          16,
	          0x8501,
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

	result = libpff_file_add_named_property_by_utf8_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          NULL,
	          4,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_utf8_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          (uint8_t *) "Name",
	          0,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_utf8_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          (uint8_t *) "N\xff\xfe",
	          3,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_utf16_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          NULL,
	          4,
	          &entry_type,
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

	result = libpff_file_add_named_property_by_utf16_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          utf16_name,
	          0,
	          &entry_type,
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

	/* Test regular cases: the first entry type follows those of the 35 default names
	 */
	result = libpff_file_add_named_property_by_number(
	          file,
	          pff_test_write_file_guid,
	          16,
	          0x8501,
	          &entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 entry_type,
	 (uint32_t) 0x8023 );

	result = libpff_file_add_named_property_by_number(
	          file,
	          pff_test_write_file_guid,
	          16,
	          0x8501,
	          &other_entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 other_entry_type,
	 (uint32_t) 0x8023 );

	/* A default name
	 */
	result = libpff_file_add_named_property_by_number(
	          file,
	          pff_test_write_file_guid,
	          16,
	          0x8580,
	          &other_entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 other_entry_type,
	 (uint32_t) 0x800d );

	result = libpff_file_add_named_property_by_utf8_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          (uint8_t *) "Nam\xc3\xa9",
	          5,
	          &other_entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 other_entry_type,
	 (uint32_t) 0x8024 );

	result = libpff_file_add_named_property_by_utf16_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          utf16_name,
	          4,
	          &other_entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 other_entry_type,
	 (uint32_t) 0x8024 );

	/* The names are compared exactly
	 */
	result = libpff_file_add_named_property_by_utf8_name(
	          file,
	          pff_test_write_file_guid,
	          16,
	          (uint8_t *) "nam\xc3\xa9",
	          5,
	          &other_entry_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 other_entry_type,
	 (uint32_t) 0x8025 );

	/* Test that only the entry type of a named property of the file can be set
	 */
	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x8026,
	          0x0003,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0xfffe,
	          0x0003,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0xffff,
	          0x0003,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x18023,
	          0x0003,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x8023,
	          0x0003,
	          value_data,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x8000,
	          0x0003,
	          value_data,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test reading the file
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_item_by_identifier(
	          file,
	          0x8022,
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_get_record_set_by_index(
	          item,
	          0,
	          &record_set,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_record_set_get_entry_by_type(
	          record_set,
	          0x8023,
	          0x0003,
	          &record_entry,
	          LIBPFF_ENTRY_VALUE_FLAG_IGNORE_NAME_TO_ID_MAP,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_record_entry_get_name_to_id_map_entry(
	          record_entry,
	          &name_to_id_map_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_name_to_id_map_entry_get_number(
	          name_to_id_map_entry,
	          &number,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number",
	 number,
	 (uint32_t) 0x8501 );

	result = libpff_record_entry_get_data_as_32bit_integer(
	          record_entry,
	          &number,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number",
	 number,
	 (uint32_t) 0x12345678UL );

	result = libpff_record_entry_free(
	          &record_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_record_set_free(
	          &record_set,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_free(
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( record_entry != NULL )
	{
		libpff_record_entry_free(
		 &record_entry,
		 NULL );
	}
	if( record_set != NULL )
	{
		libpff_record_set_free(
		 &record_set,
		 NULL );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_set_receive_folder function and the valid folder mask
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_receive_folders(
     void )
{
	char filename[ 1024 ];
	char other_filename[ 1024 ];
	uint8_t entry_identifier[ 24 ];
	uint8_t value_data[ 4 ];

	/* Message classes with a period at the start or at the end, with
	 * 2 successive periods and with a character outside of 0x20 up to 0x7e,
	 * the Inbox Repair Tool removes such a row of the receive folder table
	 */
	const char *invalid_message_classes[ 6 ] = {
		".",
		"IPM.",
		".IPM",
		"IPM..Note",
		"IPM.N\xc3\xb6te",
		"IPM.A\x01" "B" };

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_file_t *other_file        = NULL;
	libpff_item_t *item              = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *sub_folder  = NULL;
	libpff_write_item_t *store       = NULL;
	int message_class_index          = 0;
	int result                       = 0;

	result = pff_test_write_file_open(
	          &other_file,
	          "pff_test_write_file.receive_folders.other.pst",
	          other_filename,
	          sizeof( other_filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_get_write_folder(
	          other_file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.receive_folders.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_get_write_message_store(
	          file,
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_add_sub_folder(
	          ipm_subtree,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3001,
	          (uint8_t *) "Inbox",
	          5,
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
	result = libpff_file_set_receive_folder(
	          NULL,
	          (uint8_t *) "",
	          0,
	          folder,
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

	result = libpff_file_set_receive_folder(
	          file,
	          NULL,
	          1,
	          folder,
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

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "",
	          0,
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

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "",
	          0,
	          store,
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

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "",
	          0,
	          sub_folder,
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

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "IPM\xff",
	          4,
	          folder,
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

	for( message_class_index = 0;
	     message_class_index < 6;
	     message_class_index++ )
	{
		result = libpff_file_set_receive_folder(
		          file,
		          (uint8_t *) invalid_message_classes[ message_class_index ],
		          narrow_string_length(
		           invalid_message_classes[ message_class_index ] ),
		          folder,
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
	}
	/* Test regular cases
	 */
	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "IPM.Note",
	          8,
	          ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "ipm.NOTE",
	          8,
	          folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "",
	          0,
	          folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "IPM.Task",
	          8,
	          ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The outbox entry identifier sets a flag of the valid folder mask
	 */
	result = libpff_write_item_get_entry_identifier(
	          folder,
	          entry_identifier,
	          24,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          store,
	          0x35e2,
	          0x0102,
	          entry_identifier,
	          23,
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

	result = libpff_write_item_set_entry_value(
	          store,
	          0x35e2,
	          0x001f,
	          entry_identifier,
	          24,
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

	result = libpff_write_item_set_entry_value(
	          store,
	          0x35e2,
	          0x0102,
	          entry_identifier,
	          24,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &other_file,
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

	/* The validator checks the receive folder table and the valid folder mask
	 */
	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_message_store(
	          file,
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The IPM sub tree, inbox, outbox, wastebasket and finder flags
	 */
	value_data[ 0 ] = 0x8f;
	value_data[ 1 ] = 0;
	value_data[ 2 ] = 0;
	value_data[ 3 ] = 0;

	result = pff_test_write_functions_item_has_value(
	          item,
	          0x35df,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 other_filename );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( item != NULL )
	{
		libpff_item_free(
		 &item,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( sub_folder != NULL )
	{
		libpff_write_item_free(
		 &sub_folder,
		 NULL );
	}
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	if( store != NULL )
	{
		libpff_write_item_free(
		 &store,
		 NULL );
	}
	if( other_file != NULL )
	{
		libpff_file_free(
		 &other_file,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the write item functions on the message store and on folders
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_write_items(
     void )
{
	char filename[ 1024 ];
	uint8_t entry_identifier[ 24 ];
	uint8_t expected_entry_identifier[ 24 ];
	uint8_t value_data[ 8 ]              = { 1, 0, 0, 0, 0, 0, 0, 0 };
	const uint8_t *values_data[ 2 ]      = { (uint8_t *) "a\0b\0", (uint8_t *) "c\0" };
	size_t values_data_sizes[ 2 ]        = { 4, 2 };

	libcerror_error_t *error             = NULL;
	libpff_file_t *file                  = NULL;
	libpff_write_item_t *folder          = NULL;
	libpff_write_item_t *message         = NULL;
	libpff_write_item_t *other_folder    = NULL;
	libpff_write_item_t *store           = NULL;
	libpff_write_item_t *sub_folder      = NULL;
	ssize_t write_count                  = 0;
	uint32_t identifier                  = 0;
	uint8_t item_type                    = 0;
	int folder_type                      = 0;
	int result                           = 0;

	static const uint32_t folder_identifiers[ 4 ] = { 0x122, 0x8022, 0x8042, 0x8062 };

	/* The entry types of values that are maintained by the library
	 */
	static const uint32_t folder_entry_types[ 22 ] = {
		0x0e09, 0x0e30, 0x0e33, 0x0e34, 0x0e38, 0x0e3c, 0x0e3d, 0x0ff8, 0x0ff9, 0x0ffa, 0x0ffb,
		0x0ffe, 0x0fff, 0x3414, 0x3601, 0x3602, 0x3603, 0x360a, 0x360e, 0x360f, 0x3610, 0x3617 };

	static const uint32_t store_entry_types[ 20 ] = {
		0x0e09, 0x0e30, 0x0e33, 0x0e34, 0x0e38, 0x0e3c, 0x0e3d, 0x0ff8, 0x0ff9, 0x0ffa, 0x0ffb,
		0x0ffe, 0x0fff, 0x340e, 0x3414, 0x35df, 0x35e0, 0x35e3, 0x35e7, 0x6600 };

	int entry_type_index                 = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.write_items.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_set_record_key(
	          file,
	          pff_test_write_file_record_key,
	          16,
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
	result = libpff_file_get_write_message_store(
	          NULL,
	          &store,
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

	result = libpff_file_get_write_message_store(
	          file,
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

	result = libpff_file_get_write_folder(
	          NULL,
	          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
	          &folder,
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

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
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

	result = libpff_file_get_write_folder(
	          file,
	          0,
	          &folder,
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

	result = libpff_file_get_write_folder(
	          file,
	          5,
	          &folder,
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

	result = libpff_write_item_free(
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

	result = libpff_write_item_get_type(
	          NULL,
	          &item_type,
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

	/* Test the message store
	 */
	result = libpff_file_get_write_message_store(
	          file,
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_message_store(
	          file,
	          &store,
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

	result = libpff_write_item_get_type(
	          store,
	          &item_type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE );

	result = libpff_write_item_get_type(
	          store,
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

	result = libpff_write_item_get_identifier(
	          store,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x21 );

	result = libpff_write_item_get_identifier(
	          store,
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

	result = libpff_write_item_get_entry_identifier(
	          store,
	          entry_identifier,
	          24,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( entry_type_index = 0;
	     entry_type_index < 20;
	     entry_type_index++ )
	{
		result = libpff_write_item_set_entry_value(
		          store,
		          store_entry_types[ entry_type_index ],
		          0x0003,
		          value_data,
		          4,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_item_set_entry_value(
	          store,
	          0x67fe,
	          0x0003,
	          value_data,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          store,
	          0x67ff,
	          0x0003,
	          value_data,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          store,
	          0x67ff,
	          0x0102,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          store,
	          0x3001,
	          0x0102,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value_utf8_string(
	          store,
	          0x3001,
	          (uint8_t *) "Test store",
	          10,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_commit(
	          store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_add_sub_folder(
	          store,
	          &sub_folder,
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

	result = libpff_write_folder_can_add_message(
	          store,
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

	result = libpff_write_folder_seal_contents(
	          store,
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

	/* Test the predefined folders
	 */
	memory_set(
	 expected_entry_identifier,
	 0,
	 24 );

	memory_copy(
	 &( expected_entry_identifier[ 4 ] ),
	 pff_test_write_file_record_key,
	 16 );

	for( folder_type = LIBPFF_WRITE_FOLDER_TYPE_ROOT;
	     folder_type <= LIBPFF_WRITE_FOLDER_TYPE_DELETED_ITEMS;
	     folder_type++ )
	{
		result = libpff_file_get_write_folder(
		          file,
		          folder_type,
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_get_type(
		          folder,
		          &item_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "item_type",
		 item_type,
		 LIBPFF_WRITE_ITEM_TYPE_FOLDER );

		result = libpff_write_item_get_identifier(
		          folder,
		          &identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "identifier",
		 identifier,
		 folder_identifiers[ folder_type - 1 ] );

		result = libpff_write_item_get_entry_identifier(
		          folder,
		          entry_identifier,
		          24,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		expected_entry_identifier[ 20 ] = (uint8_t) ( identifier & 0xff );
		expected_entry_identifier[ 21 ] = (uint8_t) ( ( identifier >> 8 ) & 0xff );

		result = memory_compare(
		          entry_identifier,
		          expected_entry_identifier,
		          24 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		/* A second write item of the same folder
		 */
		result = libpff_file_get_write_folder_by_identifier(
		          file,
		          identifier,
		          &other_folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_free(
		          &other_folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_free(
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x8082,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x802d,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x2223,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x8002,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0xffffffe2UL,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test a folder
	 */
	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_get_entry_identifier(
	          folder,
	          NULL,
	          24,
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

	result = libpff_write_item_get_entry_identifier(
	          folder,
	          entry_identifier,
	          23,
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

	for( entry_type_index = 0;
	     entry_type_index < 22;
	     entry_type_index++ )
	{
		result = libpff_write_item_set_entry_value(
		          folder,
		          folder_entry_types[ entry_type_index ],
		          0x0003,
		          value_data,
		          4,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_item_set_entry_value(
	          folder,
	          0x67ff,
	          0x0003,
	          value_data,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3602,
	          (uint8_t *) "1",
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          NULL,
	          0x3001,
	          0x001f,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x0000,
	          0x0003,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3001,
	          0x0102,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3613,
	          0x0102,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3001,
	          0x001f,
	          value_data,
	          3,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x001f,
	          NULL,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x1001f,
	          value_data,
	          4,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x000d,
	          value_data,
	          8,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x0003,
	          value_data,
	          8,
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

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3004,
	          (uint8_t *) "\xc3",
	          1,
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

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3004,
	          NULL,
	          1,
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

	result = libpff_write_item_set_entry_value_utf16_string(
	          folder,
	          0x3004,
	          NULL,
	          1,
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

	result = libpff_write_item_set_entry_multi_value(
	          folder,
	          0x3a00,
	          0x101f,
	          NULL,
	          values_data_sizes,
	          2,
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

	result = libpff_write_item_set_entry_multi_value(
	          folder,
	          0x3a00,
	          0x001f,
	          values_data,
	          values_data_sizes,
	          2,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x001f,
	          NULL,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3004,
	          (uint8_t *) "Comment",
	          7,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3a01,
	          0x0014,
	          value_data,
	          8,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_multi_value(
	          folder,
	          0x3a00,
	          0x101f,
	          values_data,
	          values_data_sizes,
	          2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Entry value streams are supported for messages and attachments only
	 */
	result = libpff_write_item_open_entry_value_stream(
	          folder,
	          0x3004,
	          0x001f,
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

	write_count = libpff_write_item_write_entry_value_buffer(
	               folder,
	               value_data,
	               4,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	result = libpff_write_item_close_entry_value_stream(
	          folder,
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

	result = libpff_write_item_commit(
	          folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_commit(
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

	/* Test the folder functions
	 */
	result = libpff_write_folder_add_sub_folder(
	          NULL,
	          &sub_folder,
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

	result = libpff_write_folder_add_sub_folder(
	          folder,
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

	result = libpff_write_folder_add_sub_folder(
	          folder,
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_add_sub_folder(
	          folder,
	          &sub_folder,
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

	result = libpff_write_item_get_identifier(
	          sub_folder,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x8082 );

	result = libpff_file_get_write_folder_by_identifier(
	          file,
	          0x8082,
	          &other_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value_utf8_string(
	          other_folder,
	          0x3001,
	          (uint8_t *) "Sub folder",
	          10,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &other_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_can_add_message(
	          sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_can_add_message(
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

	result = libpff_write_folder_seal_contents(
	          sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_seal_contents(
	          sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_seal_contents(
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

	result = libpff_write_folder_can_add_message(
	          sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Sub folders and values remain possible after the contents were sealed
	 */
	result = libpff_write_folder_add_sub_folder(
	          sub_folder,
	          &other_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value_utf8_string(
	          sub_folder,
	          0x3613,
	          (uint8_t *) "IPF.Note",
	          8,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &other_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A message cannot be added to a folder of which the contents were sealed,
	 * a message that is freed without being committed is discarded,
	 * a folder is not a message or an attachment
	 */
	result = libpff_write_folder_add_message(
	          sub_folder,
	          &message,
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

	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_message_set_associated(
	          folder,
	          1,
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

	result = libpff_write_message_add_recipient(
	          folder,
	          &message,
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

	result = libpff_write_message_add_attachment(
	          folder,
	          &message,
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

	result = libpff_write_attachment_add_embedded_message(
	          folder,
	          &message,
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

	PFF_TEST_ASSERT_IS_NULL(
	 "message",
	 message );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that the write items were detached
	 */
	result = libpff_write_item_get_type(
	          folder,
	          &item_type,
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

	result = libpff_write_item_get_identifier(
	          folder,
	          &identifier,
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

	result = libpff_write_item_get_entry_identifier(
	          folder,
	          entry_identifier,
	          24,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x001f,
	          NULL,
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

	result = libpff_write_item_commit(
	          store,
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

	result = libpff_write_folder_add_sub_folder(
	          folder,
	          &other_folder,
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

	result = libpff_write_folder_can_add_message(
	          folder,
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

	result = libpff_write_folder_seal_contents(
	          folder,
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

	result = libpff_file_set_receive_folder(
	          file,
	          (uint8_t *) "",
	          0,
	          folder,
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

	result = libpff_write_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( other_folder != NULL )
	{
		libpff_write_item_free(
		 &other_folder,
		 NULL );
	}
	if( sub_folder != NULL )
	{
		libpff_write_item_free(
		 &sub_folder,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( store != NULL )
	{
		libpff_write_item_free(
		 &store,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests an abort that is signalled before the file is opened for writing and
 * that an abort does not apply to the next use of the file
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_signal_abort_before_open(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error    = NULL;
	libpff_file_t *file         = NULL;
	libpff_write_item_t *folder = NULL;
	size64_t size               = 0;
	int result                  = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_file_output_directory,
	          "pff_test_write_file.signal_abort_before_open.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_signal_abort(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The abort is honoured by the first function that writes
	 */
	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &folder,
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

	PFF_TEST_ASSERT_IS_NULL(
	 "folder",
	 folder );

	result = libpff_file_get_write_size(
	          file,
	          &size,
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

	result = libpff_file_write_finalize(
	          file,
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

	/* A file that was aborted can be closed without error
	 */
	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* The abort does not apply to the next use of the file
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The file can be read after an abort was signalled while it was written
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_signal_abort(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_recover_items(
	          file,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_close(
		 file,
		 NULL );
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests opening a file for writing with a file IO handle that was opened by
 * the caller: the file must be empty, the library cannot truncate it, and
 * the file IO handle must have been opened for writing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_open_file_io_handle_of_existing_file(
     void )
{
	char filename[ 1024 ];

	FILE *file_stream                = NULL;
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	int access_flags                 = 0;
	int result                       = 0;
	int test_index                   = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_file_output_directory,
	          "pff_test_write_file.existing_file.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test 0: a file with data, opened for writing without truncating it
	 * Test 1: an empty file, opened for reading
	 * Test 2: an empty file, opened for writing
	 */
	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		file_stream = file_stream_open(
		               filename,
		               FILE_STREAM_BINARY_OPEN_WRITE );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "file_stream",
		 file_stream );

		if( test_index == 0 )
		{
			result = (int) file_stream_write(
			                file_stream,
			                "data",
			                4 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 4 );
		}
		file_stream_close(
		 file_stream );

		file_stream = NULL;

		result = libbfio_file_initialize(
		          &file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_file_set_name(
		          file_io_handle,
		          filename,
		          narrow_string_length(
		           filename ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		access_flags = ( test_index == 1 ) ? LIBBFIO_OPEN_READ : LIBBFIO_OPEN_WRITE;

		result = libbfio_handle_open(
		          file_io_handle,
		          access_flags,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_initialize(
		          &file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBPFF_OPEN_WRITE,
		          &error );

		if( test_index < 2 )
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
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_write_finalize(
			          file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_close(
			          file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		result = libpff_file_free(
		          &file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_handle_close(
		          file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( test_index == 2 )
		{
			result = pff_test_write_functions_file_has_signature(
			          filename );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_stream != NULL )
	{
		file_stream_close(
		 file_stream );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* The number of files of the record key test
 */
#define PFF_TEST_WRITE_FILE_NUMBER_OF_RECORD_KEYS	64

/* Tests the record key that is generated for a file without one:
 * the record keys of files that are opened one after another differ
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_generated_record_key(
     void )
{
	char filename[ 1024 ];
	uint8_t record_keys[ PFF_TEST_WRITE_FILE_NUMBER_OF_RECORD_KEYS ][ 16 ];

	libcerror_error_t *error = NULL;
	libpff_file_t *file      = NULL;
	int file_index           = 0;
	int other_file_index     = 0;
	int result               = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_file_output_directory,
	          "pff_test_write_file.generated_record_key.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( file_index = 0;
	     file_index < PFF_TEST_WRITE_FILE_NUMBER_OF_RECORD_KEYS;
	     file_index++ )
	{
		result = libpff_file_initialize(
		          &file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_open(
		          file,
		          filename,
		          LIBPFF_OPEN_WRITE,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_get_record_key(
		          file,
		          record_keys[ file_index ],
		          16,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		for( other_file_index = 0;
		     other_file_index < file_index;
		     other_file_index++ )
		{
			result = memory_compare(
			          record_keys[ file_index ],
			          record_keys[ other_file_index ],
			          16 );

			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		/* A file that was not finalized is not a valid file
		 */
		result = libpff_file_close(
		          file,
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

		result = libpff_file_free(
		          &file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

	}
	remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_close(
		 file,
		 NULL );
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_signal_abort function on a file opened for writing
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_signal_abort(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error        = NULL;
	libpff_file_t *file             = NULL;
	libpff_write_item_t *folder     = NULL;
	libpff_write_item_t *sub_folder = NULL;
	size64_t size                   = 0;
	int result                      = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.signal_abort.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_signal_abort(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_folder_add_sub_folder(
	          folder,
	          &sub_folder,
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

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x3004,
	          0x001f,
	          NULL,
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

	result = libpff_file_get_write_size(
	          file,
	          &size,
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

	result = libpff_file_write_finalize(
	          file,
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

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A file that was aborted can be closed without error
	 */
	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test that an abort after the file was finalized changes nothing
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_signal_abort(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_get_write_size and libpff_file_get_write_memory_usage functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_write_size(
     void )
{
	char filename[ 1024 ];
	char name[ 32 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	size64_t estimated_size          = 0;
	size64_t index_memory_usage      = 0;
	size64_t previous_memory_usage   = 0;
	size64_t size                    = 0;
	size64_t table_memory_usage      = 0;
	int folder_index                 = 0;
	int print_count                  = 0;
	int result                       = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.write_size.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_file_get_write_size(
	          NULL,
	          &size,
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

	result = libpff_file_get_write_size(
	          file,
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

	result = libpff_file_get_write_memory_usage(
	          NULL,
	          &index_memory_usage,
	          &table_memory_usage,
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

	result = libpff_file_get_write_memory_usage(
	          file,
	          NULL,
	          &table_memory_usage,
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

	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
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

	result = libpff_file_write_finalize(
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

	/* Test regular cases
	 */
	result = libpff_file_get_write_memory_usage(
	          file,
	          &previous_memory_usage,
	          &table_memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_memory_usage",
	 (uint64_t) table_memory_usage,
	 (uint64_t) 0 );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( folder_index = 0;
	     folder_index < 3000;
	     folder_index++ )
	{
		print_count = narrow_string_snprintf(
		               name,
		               sizeof( name ),
		               "Folder %d",
		               folder_index );

		result = libpff_write_folder_add_sub_folder(
		          ipm_subtree,
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value_utf8_string(
		          folder,
		          0x3001,
		          (uint8_t *) name,
		          (size_t) print_count,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_free(
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( ( folder_index % 500 ) == 499 )
		{
			/* The estimate grows with the folders, that are written when the file is finalized
			 */
			result = libpff_file_get_write_size(
			          file,
			          &size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			if( size < estimated_size )
			{
				goto on_error;
			}
			estimated_size = size;
		}
	}
	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
	          &table_memory_usage,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( index_memory_usage <= previous_memory_usage )
	{
		goto on_error;
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_memory_usage",
	 (uint64_t) table_memory_usage,
	 (uint64_t) 0 );

	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_size(
	          file,
	          &size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The estimate is not smaller than the size of the file and
	 * at most 1 section and 10 percent larger
	 */
	if( ( estimated_size < size )
	 || ( estimated_size > ( size + ( size / 10 ) + 253952 ) ) )
	{
		fprintf(
		 stdout,
		 "Estimated size: %" PRIu64 " size: %" PRIu64 "\n",
		 (uint64_t) estimated_size,
		 (uint64_t) size );

		goto on_error;
	}
	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_size(
	          file,
	          &estimated_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "size",
	 (uint64_t) estimated_size,
	 (uint64_t) size );

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests that the size retrieved by libpff_file_get_write_size before the file
 * is finalized is not smaller than the size of the finalized file and
 * at most the percentage and 1 section larger
 * The file is finalized, closed, freed and removed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_check_write_size(
     libpff_file_t **file,
     const char *filename,
     int maximum_percentage )
{
	libcerror_error_t *error = NULL;
	size64_t estimated_size  = 0;
	size64_t size            = 0;
	int result               = 0;

	result = libpff_file_get_write_size(
	          *file,
	          &estimated_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_write_finalize(
	          *file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_size(
	          *file,
	          &size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( ( estimated_size < size )
	 || ( estimated_size > ( size + ( ( size / 100 ) * (size64_t) maximum_percentage ) + 253952 ) ) )
	{
		fprintf(
		 stdout,
		 "Estimated size: %" PRIu64 " size: %" PRIu64 "\n",
		 (uint64_t) estimated_size,
		 (uint64_t) size );

		goto on_error;
	}
	result = libpff_file_close(
	          *file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_free(
	          file,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_file_get_write_size function with many receive folders,
 * of which the table is written when the file is finalized
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_write_size_receive_folders(
     void )
{
	char filename[ 1024 ];
	char message_class[ 256 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	int message_class_index          = 0;
	int print_count                  = 0;
	int result                       = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.write_size_receive_folders.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( message_class_index = 0;
	     message_class_index < 3000;
	     message_class_index++ )
	{
		/* Message classes of 9 up to 255 characters
		 */
		print_count = narrow_string_snprintf(
		               message_class,
		               sizeof( message_class ),
		               "IPM.%05d",
		               message_class_index );

		while( print_count < ( 9 + ( ( message_class_index * 7 ) % 247 ) ) )
		{
			message_class[ print_count ] = (char) ( 'a' + ( print_count % 26 ) );

			print_count++;
		}
		result = libpff_file_set_receive_folder(
		          file,
		          (uint8_t *) message_class,
		          (size_t) print_count,
		          ipm_subtree,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_file_check_write_size(
	          &file,
	          filename,
	          15 );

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
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_get_write_size function with many named properties,
 * of which the name to id map is written when the file is finalized
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_write_size_named_properties(
     void )
{
	char filename[ 1024 ];
	char name[ 128 ];

	libcerror_error_t *error = NULL;
	libpff_file_t *file      = NULL;
	uint32_t entry_type      = 0;
	int name_index           = 0;
	int print_count          = 0;
	int result               = 0;

	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.write_size_named_properties.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( name_index = 0;
	     name_index < 20000;
	     name_index++ )
	{
		print_count = narrow_string_snprintf(
		               name,
		               sizeof( name ),
		               "a-named-property-with-a-rather-long-name-%060d",
		               name_index );

		result = libpff_file_add_named_property_by_utf8_name(
		          file,
		          pff_test_write_file_guid,
		          16,
		          (uint8_t *) name,
		          (size_t) print_count,
		          &entry_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = pff_test_write_file_check_write_size(
	          &file,
	          filename,
	          15 );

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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_file_get_write_size function with values of folders and
 * of the message store, that are written when the file is finalized:
 * many small values, values that leave heap pages partially unused and
 * values that are stored in sub nodes
 * The estimate of values of 1023 up to 3580 bytes is twice their size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_write_size_values(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *store       = NULL;
	uint8_t *value_data              = NULL;
	size_t value_data_size           = 0;
	int folder_index                 = 0;
	int result                       = 0;
	int value_index                  = 0;

	value_data = (uint8_t *) memory_allocate(
	                          100000 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "value_data",
	 value_data );

	/* UTF-16 little-endian characters, that are not compressible
	 * by a reader or a file system
	 */
	for( value_data_size = 0;
	     value_data_size < 100000;
	     value_data_size += 2 )
	{
		value_data[ value_data_size ]     = (uint8_t) ( 0x21 + ( ( value_data_size * 7 ) % 93 ) );
		value_data[ value_data_size + 1 ] = 0;
	}
	result = pff_test_write_file_open(
	          &file,
	          "pff_test_write_file.write_size_values.pst",
	          filename,
	          sizeof( filename ) );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_get_write_message_store(
	          file,
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value(
	          store,
	          0x7c00,
	          0x0102,
	          value_data,
	          100000,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_free(
	          &store,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( folder_index = 0;
	     folder_index < 400;
	     folder_index++ )
	{
		result = libpff_write_folder_add_sub_folder(
		          ipm_subtree,
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		switch( folder_index % 4 )
		{
			case 0:
				/* Values of which 2 fit in a heap page and 3 do not
				 */
				value_data_size = 2730;
				break;

			case 1:
				/* The largest values that are stored in a heap page
				 */
				value_data_size = 3580;
				break;

			case 2:
				/* The smallest values that are stored in a sub node
				 */
				value_data_size = 3582;
				break;

			default:
				value_data_size = 1022;
				break;
		}
		/* The display name and the container class, which are also stored in
		 * the hierarchy table, are limited to 1023 characters: the Inbox
		 * Repair Tool reports the row of a folder with a longer one
		 */
		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3001,
		          0x001f,
		          value_data,
		          2048,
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

		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3613,
		          0x001f,
		          value_data,
		          2048,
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

		/* The display name is set twice, the first value is replaced
		 */
		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3001,
		          0x001f,
		          value_data,
		          2046,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3001,
		          0x001f,
		          value_data,
		          ( value_data_size < 2046 ) ? value_data_size : 2046,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3613,
		          0x001f,
		          value_data,
		          ( value_data_size < 2046 ) ? value_data_size : 2046,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* The comment (0x3004) and the default post message class (0x36e5)
		 * have the sizes described above, the comment is set twice,
		 * the first value is replaced
		 */
		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3004,
		          0x001f,
		          value_data,
		          50000,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value(
		          folder,
		          0x3004,
		          0x001f,
		          value_data,
		          value_data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value(
		          folder,
		          0x36e5,
		          0x001f,
		          value_data,
		          value_data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value(
		          folder,
		          0x7c00,
		          0x0102,
		          value_data,
		          value_data_size + 5000,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* Values that are stored in the record of the value
		 */
		for( value_index = 0;
		     value_index < 150;
		     value_index++ )
		{
			result = libpff_write_item_set_entry_value(
			          folder,
			          (uint32_t) ( 0x7000 + value_index ),
			          0x000b,
			          value_data,
			          1,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		result = libpff_write_item_free(
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	memory_free(
	 value_data );

	value_data = NULL;

	result = pff_test_write_file_check_write_size(
	          &file,
	          filename,
	          50 );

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
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	if( store != NULL )
	{
		libpff_write_item_free(
		 &store,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( 0 );
}

/* Writes a small file: values of the message store, sub folders with values,
 * receive folders, a named property and finalizes the file
 * Returns 1 if successful or 0 if a function failed
 */
int pff_test_write_file_write_small_file(
     libpff_file_t *file )
{
	uint8_t value_data[ 5000 ];

	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *store       = NULL;
	uint32_t entry_type              = 0;
	int folder_index                 = 0;
	int result                       = 0;

	memory_set(
	 value_data,
	 0x5a,
	 5000 );

	if( libpff_file_get_write_message_store(
	     file,
	     &store,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     store,
	     0x3001,
	     (uint8_t *) "Small file",
	     10,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_get_write_folder(
	     file,
	     LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	     &ipm_subtree,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_add_named_property_by_utf8_name(
	     file,
	     pff_test_write_file_guid,
	     16,
	     (uint8_t *) "Name",
	     4,
	     &entry_type,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	for( folder_index = 0;
	     folder_index < 20;
	     folder_index++ )
	{
		if( libpff_write_folder_add_sub_folder(
		     ipm_subtree,
		     &folder,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_set_entry_value_utf8_string(
		     folder,
		     0x3001,
		     (uint8_t *) "Folder",
		     6,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_set_entry_value(
		     folder,
		     entry_type,
		     0x0102,
		     value_data,
		     ( folder_index == 3 ) ? 5000 : 16,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( ( folder_index == 0 )
		 && ( libpff_file_set_receive_folder(
		       file,
		       (uint8_t *) "IPM.Note",
		       8,
		       folder,
		       NULL ) != 1 ) )
		{
			goto on_error;
		}
		if( ( folder_index == 5 )
		 && ( libpff_write_folder_seal_contents(
		       folder,
		       NULL ) != 1 ) )
		{
			goto on_error;
		}
		if( libpff_write_item_free(
		     &folder,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	result = libpff_file_write_finalize(
	          file,
	          NULL );

on_error:
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	if( store != NULL )
	{
		libpff_write_item_free(
		 &store,
		 NULL );
	}
	return( ( result == 1 ) ? 1 : 0 );
}

/* Tests writing a file with a file IO handle of which a write fails
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_write_failure(
     void )
{
	uint8_t signature[ 4 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *folder      = NULL;
	ssize_t read_count               = 0;
	int maximum_number_of_writes     = 0;
	int number_of_failures           = 0;
	int result                       = 0;
	int was_written                  = 0;

	for( maximum_number_of_writes = 0;
	     maximum_number_of_writes < 256;
	     maximum_number_of_writes++ )
	{
		result = pff_test_write_sparse_io_initialize(
		          &file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_handle_open(
		          file_io_handle,
		          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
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
		          maximum_number_of_writes,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_initialize(
		          &file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBPFF_OPEN_WRITE,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		was_written = pff_test_write_file_write_small_file(
		               file );

		if( was_written == 0 )
		{
			/* After a write failed no function succeeds and the file has no signature
			 */
			number_of_failures++;

			result = libpff_file_get_write_folder(
			          file,
			          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
			          &folder,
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

			result = libpff_file_write_finalize(
			          file,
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

			result = libpff_file_close(
			          file,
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
		}
		else
		{
			result = libpff_file_close(
			          file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		result = libpff_file_free(
		          &file,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		memory_set(
		 signature,
		 0,
		 4 );

		read_count = libbfio_handle_read_buffer_at_offset(
		              file_io_handle,
		              signature,
		              4,
		              0,
		              &error );

		if( was_written == 0 )
		{
			if( read_count == -1 )
			{
				libcerror_error_free(
				 &error );
			}
			result = memory_compare(
			          signature,
			          "!BDN",
			          4 );

			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) 4 );

			result = memory_compare(
			          signature,
			          "!BDN",
			          4 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		result = libbfio_handle_close(
		          file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( was_written != 0 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "was_written",
	 was_written,
	 1 );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 2 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests writing a file while a memory allocation fails
 * After the failure the file either can be finalized, and is read
 * without error, or cannot be finalized and has no signature
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_memory_failure(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error    = NULL;
	libpff_file_t *file         = NULL;
	libpff_item_t *root_folder  = NULL;
	int *attempts_before_fail   = NULL;
	int number_of_attempts      = 0;
	int number_of_failures      = 0;
	int number_of_recoveries    = 0;
	int result                  = 0;
	int test_index              = 0;
	int was_finalized           = 0;
	int was_written             = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_file_output_directory,
	          "pff_test_write_file.memory_failure.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_index = 0;
	     test_index < 2;
	     test_index++ )
	{
		if( test_index == 0 )
		{
			attempts_before_fail = &pff_test_malloc_attempts_before_fail;
		}
		else
		{
			attempts_before_fail = &pff_test_realloc_attempts_before_fail;
		}
		for( number_of_attempts = 0;
		     number_of_attempts < 100000;
		     number_of_attempts++ )
		{
			result = libpff_file_initialize(
			          &file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_open(
			          file,
			          filename,
			          LIBPFF_OPEN_WRITE,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			*attempts_before_fail = number_of_attempts;

			was_written = pff_test_write_file_write_small_file(
			               file );

			if( *attempts_before_fail != -1 )
			{
				/* No memory allocation failed
				 */
				*attempts_before_fail = -1;

				PFF_TEST_ASSERT_EQUAL_INT(
				 "was_written",
				 was_written,
				 1 );

				result = libpff_file_close(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_free(
				          &file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				break;
			}
			was_finalized = was_written;

			if( was_written == 0 )
			{
				number_of_failures++;

				/* The file can be finalized unless the failure left it without valid state
				 */
				was_finalized = libpff_file_write_finalize(
				                 file,
				                 NULL );

				if( was_finalized == 1 )
				{
					number_of_recoveries++;
				}
			}
			if( was_finalized == 1 )
			{
				result = libpff_file_close(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			else
			{
				result = libpff_file_close(
				          file,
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
			}
			result = pff_test_write_functions_file_has_signature(
			          filename );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 ( was_finalized == 1 ) ? 1 : 0 );

			if( was_finalized == 1 )
			{
				result = libpff_file_open(
				          file,
				          filename,
				          LIBPFF_OPEN_READ,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_is_corrupted(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_get_root_folder(
				          file,
				          &root_folder,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_item_free(
				          &root_folder,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_close(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			result = libpff_file_free(
			          &file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "number_of_attempts",
		 number_of_attempts,
		 100000 );
	}
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 10 );

	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail  = -1;
	pff_test_realloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( root_folder != NULL )
	{
		libpff_item_free(
		 &root_folder,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_folder_add_sub_folder function while a memory
 * allocation fails
 * After the failure no write item was created and the file either can be
 * finalized, and contains no other sub folders than those of which a write
 * item was created, or cannot be finalized and has no signature
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_file_add_sub_folder_memory_failure(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *sub_folder        = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	int *attempts_before_fail        = NULL;
	int folder_index                 = 0;
	int number_of_attempts           = 0;
	int number_of_failures           = 0;
	int number_of_read_sub_folders   = 0;
	int number_of_sub_folders        = 0;
	int result                       = 0;
	int test_index                   = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_file_output_directory,
	          "pff_test_write_file.add_sub_folder_memory_failure.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_index = 0;
	     test_index < 2;
	     test_index++ )
	{
		if( test_index == 0 )
		{
			attempts_before_fail = &pff_test_malloc_attempts_before_fail;
		}
		else
		{
			attempts_before_fail = &pff_test_realloc_attempts_before_fail;
		}
		for( number_of_attempts = 0;
		     number_of_attempts < 1000;
		     number_of_attempts++ )
		{
			result = libpff_file_initialize(
			          &file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_open(
			          file,
			          filename,
			          LIBPFF_OPEN_WRITE,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_get_write_folder(
			          file,
			          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
			          &ipm_subtree,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			/* A file has 4 folders and memory for 16 folders at first,
			 * so that the memory of the folders is resized for the next one
			 */
			for( folder_index = 0;
			     folder_index < 12;
			     folder_index++ )
			{
				result = libpff_write_folder_add_sub_folder(
				          ipm_subtree,
				          &folder,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_write_item_set_entry_value_utf8_string(
				          folder,
				          0x3001,
				          (uint8_t *) "Folder",
				          6,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_write_item_free(
				          &folder,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			*attempts_before_fail = number_of_attempts;

			result = libpff_write_folder_add_sub_folder(
			          ipm_subtree,
			          &folder,
			          &error );

			if( *attempts_before_fail != -1 )
			{
				/* No memory allocation failed
				 */
				*attempts_before_fail = -1;

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "folder",
				 folder );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			else
			{
				number_of_failures++;

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 -1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "folder",
				 folder );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );
			}
			number_of_sub_folders = ( folder != NULL ) ? 14 : 13;

			result = libpff_write_item_free(
			          &folder,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_write_item_free(
			          &ipm_subtree,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_write_finalize(
			          file,
			          &error );

			if( result != 1 )
			{
				/* The file cannot be finalized after a failure only
				 */
				PFF_TEST_ASSERT_EQUAL_INT(
				 "number_of_sub_folders",
				 number_of_sub_folders,
				 13 );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );

				result = libpff_file_close(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 -1 );

				libcerror_error_free(
				 &error );

				result = pff_test_write_functions_file_has_signature(
				          filename );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );
			}
			else
			{
				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_close(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				/* The IPM sub tree contains the deleted items folder and
				 * the sub folders of which a write item was created
				 */
				result = libpff_file_open(
				          file,
				          filename,
				          LIBPFF_OPEN_READ,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_get_item_by_identifier(
				          file,
				          0x8022,
				          &sub_folder,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_folder_get_number_of_sub_folders(
				          sub_folder,
				          &number_of_read_sub_folders,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "number_of_read_sub_folders",
				 number_of_read_sub_folders,
				 number_of_sub_folders );

				result = libpff_item_free(
				          &sub_folder,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_file_close(
				          file,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			result = libpff_file_free(
			          &file,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			if( number_of_sub_folders == 14 )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "number_of_attempts",
		 number_of_attempts,
		 1000 );
	}
	/* The write item, the folder and its values and the resize of the folders
	 */
	if( number_of_failures < 3 )
	{
		fprintf(
		 stdout,
		 "Number of failures: %d\n",
		 number_of_failures );

		goto on_error;
	}
	pff_test_write_file_remove(
	 filename );

	return( 1 );

on_error:
	if( attempts_before_fail != NULL )
	{
		*attempts_before_fail = -1;
	}
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( sub_folder != NULL )
	{
		libpff_item_free(
		 &sub_folder,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
		 NULL );
	}
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

/* The main program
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
#else
	if( argc > 1 )
	{
		pff_test_write_file_output_directory = argv[ 1 ];
	}
#endif
	PFF_TEST_RUN(
	 "libpff_get_access_flags_write",
	 pff_test_write_file_get_access_flags_write );

	PFF_TEST_RUN(
	 "libpff_file_close",
	 pff_test_write_file_close_without_finalize );

	PFF_TEST_RUN(
	 "libpff_file_read_functions",
	 pff_test_write_file_read_functions );

	PFF_TEST_RUN(
	 "libpff_file_set_encryption_type",
	 pff_test_write_file_configuration );

	PFF_TEST_RUN(
	 "libpff_file_write_finalize_empty_none",
	 pff_test_write_file_empty_none );

	PFF_TEST_RUN(
	 "libpff_file_write_finalize_empty_compressible",
	 pff_test_write_file_empty_compressible );

	PFF_TEST_RUN(
	 "libpff_file_write_finalize_empty_node_data",
	 pff_test_write_file_empty_node_data );

	PFF_TEST_RUN(
	 "libpff_file_add_named_property",
	 pff_test_write_file_named_properties );

	PFF_TEST_RUN(
	 "libpff_file_set_receive_folder",
	 pff_test_write_file_receive_folders );

	PFF_TEST_RUN(
	 "libpff_write_item",
	 pff_test_write_file_write_items );

	PFF_TEST_RUN(
	 "libpff_file_signal_abort",
	 pff_test_write_file_signal_abort );

	PFF_TEST_RUN(
	 "libpff_file_signal_abort before libpff_file_open",
	 pff_test_write_file_signal_abort_before_open );

	PFF_TEST_RUN(
	 "libpff_file_open_file_io_handle of an existing file",
	 pff_test_write_file_open_file_io_handle_of_existing_file );

	PFF_TEST_RUN(
	 "libpff_file_get_record_key of generated record key",
	 pff_test_write_file_generated_record_key );

	PFF_TEST_RUN(
	 "libpff_file_get_write_size",
	 pff_test_write_file_write_size );

	PFF_TEST_RUN(
	 "libpff_file_get_write_size_receive_folders",
	 pff_test_write_file_write_size_receive_folders );

	PFF_TEST_RUN(
	 "libpff_file_get_write_size_named_properties",
	 pff_test_write_file_write_size_named_properties );

	PFF_TEST_RUN(
	 "libpff_file_get_write_size_values",
	 pff_test_write_file_write_size_values );

	PFF_TEST_RUN(
	 "libpff_file_write_finalize_write_failure",
	 pff_test_write_file_write_failure );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_file_write_finalize_memory_failure",
	 pff_test_write_file_memory_failure );

	PFF_TEST_RUN(
	 "libpff_write_folder_add_sub_folder_memory_failure",
	 pff_test_write_file_add_sub_folder_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}

