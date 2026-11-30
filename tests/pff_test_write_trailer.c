/*
 * Library write trailer functions test program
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

#include "pff_test_functions.h"
#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_unused.h"

#include "../libpff/libpff_checksum.h"
#include "../libpff/libpff_data_block.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_trailer.h"

/* The sample intermediate (branch) index page of [MS-PST] 3.3, at file offset 0x8200
 */
uint8_t pff_test_write_trailer_index_page_data1[ 512 ] = {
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

/* The sample leaf descriptors index page of [MS-PST] 3.4, at file offset 0x7000
 */
uint8_t pff_test_write_trailer_index_page_data2[ 512 ] = {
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

/* The sample data array (XBLOCK) of [MS-PST] 3.6, at file offset 0x5a6600
 */
uint8_t pff_test_write_trailer_data_array_data1[ 448 ] = {
	0x01, 0x01, 0x35, 0x00, 0x49, 0x9c, 0x06, 0x00, 0x5c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x64, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x68, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x6c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x70, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x74, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x78, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x7c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x80, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x84, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x88, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x8c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x90, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x94, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x98, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x9c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xa0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xa4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xa8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xac, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xb4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xb8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xbc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xc4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xcc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xd4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xd8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xdc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xe4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xe8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xec, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf0, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xf4, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xf8, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xfc, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x04, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x0c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x14, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x18, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x1c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x20, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x24, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x28, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x2c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0xb0, 0x01, 0x38, 0x67, 0x51, 0xcd, 0xee, 0x3f, 0x62, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/* The sample sub node (SLBLOCK) block of [MS-PST] 3.7, at file offset 0x594d80
 */
uint8_t pff_test_write_trailer_sub_node_block_data1[ 64 ] = {
	0x02, 0x00, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x7f, 0x81, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x80, 0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x20, 0x00, 0x5f, 0x5e, 0x50, 0x5e, 0xd4, 0xd9, 0x86, 0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

/* The trailer of the density list page, at file offset 0x4200, of an empty PST file
 * created by Outlook, the page data consists of 0-byte values
 */
uint8_t pff_test_write_trailer_density_list_trailer_data1[ 16 ] = {
	0x86, 0x86, 0x7f, 0x43, 0x00, 0x00, 0x00, 0x00, 0x7f, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Tests the libpff_write_trailer_calculate_signature function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_trailer_calculate_signature(
     void )
{
	libcerror_error_t *error = NULL;
	uint16_t signature       = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_write_trailer_calculate_signature(
	          0x8200,
	          0x206,
	          &signature,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0x8006 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_trailer_calculate_signature(
	          0x7000,
	          0x6b,
	          &signature,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0x706b );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_trailer_calculate_signature(
	          0x5a6600,
	          0x162,
	          &signature,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0x6738 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_trailer_calculate_signature(
	          0x594d80,
	          0x1386,
	          &signature,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0x5e5f );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A page with an identifier equal to its file offset has signature 0
	 */
	result = libpff_write_trailer_calculate_signature(
	          0x4200,
	          0x4200,
	          &signature,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Only the lower 32-bit of the file offset and identifier are used
	 */
	result = libpff_write_trailer_calculate_signature(
	          ( (uint64_t) 0x0000000cUL << 32 ) | 0x005a6600UL,
	          ( (uint64_t) 0xfedcba98UL << 32 ) | 0x00000162UL,
	          &signature,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0x6738 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_write_trailer_calculate_signature(
	          0x8200,
	          0x206,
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

/* Tests the libpff_write_trailer_write_block_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_trailer_write_block_data(
     void )
{
	uint8_t block_data[ 8256 ];

	libcerror_error_t *error = NULL;
	void *memset_result      = NULL;
	size_t block_size        = 0;
	int result               = 0;

	/* Test regular cases
	 */
	memset_result = memory_set(
	                 block_data,
	                 0xa5,
	                 8192 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	memory_copy(
	 block_data,
	 pff_test_write_trailer_data_array_data1,
	 0x1b0 );

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          0x1b0,
	          0x5a6600,
	          0x162,
	          &block_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "block_size",
	 block_size,
	 (size_t) 448 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          block_data,
	          pff_test_write_trailer_data_array_data1,
	          448 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 448 ]",
	 block_data[ 448 ],
	 0xa5 );

	memset_result = memory_set(
	                 block_data,
	                 0xa5,
	                 8192 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	memory_copy(
	 block_data,
	 pff_test_write_trailer_sub_node_block_data1,
	 0x20 );

	/* The block data size is the minimum required
	 */
	result = libpff_write_trailer_write_block_data(
	          block_data,
	          64,
	          0x20,
	          0x594d80,
	          0x1386,
	          &block_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "block_size",
	 block_size,
	 (size_t) 64 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          block_data,
	          pff_test_write_trailer_sub_node_block_data1,
	          64 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "block_data[ 64 ]",
	 block_data[ 64 ],
	 0xa5 );

	/* Test error cases
	 */
	block_size = 0;

	result = libpff_write_trailer_write_block_data(
	          NULL,
	          8192,
	          0x20,
	          0x594d80,
	          0x1386,
	          &block_size,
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

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          (size_t) SSIZE_MAX + 1,
	          0x20,
	          0x594d80,
	          0x1386,
	          &block_size,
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

	/* The block data size is too small to hold the padding and trailer
	 */
	result = libpff_write_trailer_write_block_data(
	          block_data,
	          63,
	          0x20,
	          0x594d80,
	          0x1386,
	          &block_size,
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

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8191,
	          8176,
	          0x594d80,
	          0x1386,
	          &block_size,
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

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          0,
	          0x594d80,
	          0x1386,
	          &block_size,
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

	/* The data size exceeds the maximum of 8176, the block data size
	 * is large enough to hold the padding and trailer
	 */
	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8256,
	          8177,
	          0x594d80,
	          0x1386,
	          &block_size,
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

	/* The file offset is not a multiple of 64
	 */
	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          0x20,
	          0x594d81,
	          0x1386,
	          &block_size,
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

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          0x20,
	          0x594da0,
	          0x1386,
	          &block_size,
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

	result = libpff_write_trailer_write_block_data(
	          block_data,
	          8192,
	          0x20,
	          0x594d80,
	          0x1386,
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

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "block_size",
	 block_size,
	 (size_t) 0 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests that blocks of every size written by the libpff_write_trailer_write_block_data function
 * are read by the libpff_data_block_read_file_io_handle function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_trailer_write_block_data_read(
     void )
{
	uint8_t file_data[ 16384 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_data_block_t *data_block  = NULL;
	libpff_io_handle_t *io_handle    = NULL;
	uint8_t *block_data              = NULL;
	size_t block_offset              = 0;
	size_t block_size                = 0;
	size_t data_offset               = 0;
	size_t expected_block_size       = 0;
	size_t trailer_offset            = 0;
	uint64_t back_pointer            = 0;
	uint64_t identifier              = 0;
	uint32_t calculated_checksum     = 0;
	uint32_t stored_checksum         = 0;
	uint16_t data_size               = 0;
	uint16_t expected_signature      = 0;
	uint16_t signature               = 0;
	uint16_t stored_data_size        = 0;
	uint8_t expected_flags           = 0;
	int result                       = 0;

	/* Initialize test
	 */
	result = libpff_io_handle_initialize(
	          &io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "io_handle",
	 io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The memory range reads from file_data, which is changed in between reads
	 */
	result = pff_test_open_file_io_handle(
	          &file_io_handle,
	          file_data,
	          16384,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "file_io_handle",
	 file_io_handle );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test regular cases
	 */
	for( data_size = 1;
	     data_size <= LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
	     data_size++ )
	{
		/* Vary the offset of the block and the identifier
		 */
		block_offset = 64 * (size_t) ( data_size % 127 );
		identifier   = ( (uint64_t) data_size << 2 ) + ( (uint64_t) 1 << 32 );

		if( ( data_size % 3 ) == 0 )
		{
			identifier |= LIBPFF_OFFSET_INDEX_IDENTIFIER_FLAG_INTERNAL;
		}
		block_data = &( file_data[ block_offset ] );

		memory_set(
		 file_data,
		 0x5a,
		 16384 );

		for( data_offset = 0;
		     data_offset < (size_t) data_size;
		     data_offset++ )
		{
			block_data[ data_offset ] = (uint8_t) ( ( data_offset * 31 ) + data_size );
		}
		expected_block_size = ( ( (size_t) data_size + 16 + 63 ) / 64 ) * 64;

		result = libpff_write_trailer_write_block_data(
		          block_data,
		          8192,
		          data_size,
		          (uint64_t) block_offset,
		          identifier,
		          &block_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "block_size",
		 block_size,
		 expected_block_size );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* The data is unchanged, the padding consists of 0-byte values
		 * and nothing is written outside the block
		 */
		for( data_offset = 0;
		     data_offset < (size_t) data_size;
		     data_offset++ )
		{
			if( block_data[ data_offset ] != (uint8_t) ( ( data_offset * 31 ) + data_size ) )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "data_offset",
		 data_offset,
		 (size_t) data_size );

		trailer_offset = block_size - 16;

		for( data_offset = (size_t) data_size;
		     data_offset < trailer_offset;
		     data_offset++ )
		{
			if( block_data[ data_offset ] != 0 )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "data_offset",
		 data_offset,
		 trailer_offset );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "block_data[ block_size ]",
		 block_data[ block_size ],
		 0x5a );

		if( block_offset > 0 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "file_data[ block_offset - 1 ]",
			 file_data[ block_offset - 1 ],
			 0x5a );
		}
		/* Check the trailer values
		 */
		byte_stream_copy_to_uint16_little_endian(
		 &( block_data[ trailer_offset ] ),
		 stored_data_size );

		byte_stream_copy_to_uint16_little_endian(
		 &( block_data[ trailer_offset + 2 ] ),
		 signature );

		byte_stream_copy_to_uint32_little_endian(
		 &( block_data[ trailer_offset + 4 ] ),
		 stored_checksum );

		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ trailer_offset + 8 ] ),
		 back_pointer );

		expected_signature = (uint16_t) ( ( ( block_offset ^ ( identifier & 0xffffffffUL ) ) >> 16 )
		                   ^ ( ( block_offset ^ identifier ) & 0xffff ) );

		result = libpff_checksum_calculate_weak_crc32(
		          &calculated_checksum,
		          block_data,
		          (size_t) data_size,
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "stored_data_size",
		 stored_data_size,
		 data_size );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "signature",
		 signature,
		 expected_signature );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "stored_checksum",
		 stored_checksum,
		 calculated_checksum );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "back_pointer",
		 back_pointer,
		 identifier );

		/* Read the block
		 */
		result = libpff_data_block_initialize(
		          &data_block,
		          io_handle,
		          0,
		          identifier,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block",
		 data_block );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_data_block_read_file_io_handle(
		          data_block,
		          file_io_handle,
		          (off64_t) block_offset,
		          (size32_t) data_size,
		          LIBPFF_FILE_TYPE_64BIT,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "data_block->data",
		 data_block->data );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "data_block->data_size",
		 data_block->data_size,
		 (uint32_t) data_size );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "data_block->stored_checksum",
		 data_block->stored_checksum,
		 calculated_checksum );

		/* The reader must have validated the block without finding a mismatch
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "data_block->flags",
		 data_block->flags,
		 LIBPFF_DATA_BLOCK_FLAG_VALIDATED );

		result = memory_compare(
		          data_block->data,
		          block_data,
		          (size_t) data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = libpff_data_block_free(
		          &data_block,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Test that the reader detects a block that was changed after it was written,
	 * the last block is still in file_data
	 */
	block_data[ 0 ] ^= 0x01;

	result = libpff_data_block_initialize(
	          &data_block,
	          io_handle,
	          0,
	          identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_block",
	 data_block );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_data_block_read_file_io_handle(
	          data_block,
	          file_io_handle,
	          (off64_t) block_offset,
	          (size32_t) LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
	          LIBPFF_FILE_TYPE_64BIT,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	expected_flags = LIBPFF_DATA_BLOCK_FLAG_VALIDATED | LIBPFF_DATA_BLOCK_FLAG_CRC_MISMATCH;

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data_block->flags",
	 data_block->flags,
	 expected_flags );

	result = libpff_data_block_free(
	          &data_block,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Clean up
	 */
	result = pff_test_close_file_io_handle(
	          &file_io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_io_handle_free(
	          &io_handle,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "io_handle",
	 io_handle );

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
	if( data_block != NULL )
	{
		libpff_data_block_free(
		 &data_block,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	if( io_handle != NULL )
	{
		libpff_io_handle_free(
		 &io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_trailer_write_page_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_trailer_write_page_data(
     void )
{
	uint8_t page_data[ 512 ];

	libcerror_error_t *error     = NULL;
	void *memset_result          = NULL;
	uint64_t back_pointer        = 0;
	uint32_t calculated_checksum = 0;
	uint32_t stored_checksum     = 0;
	uint16_t signature           = 0;
	int result                   = 0;

	/* Test regular cases
	 */
	memset_result = memory_set(
	                 page_data,
	                 0xa5,
	                 512 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	memory_copy(
	 page_data,
	 pff_test_write_trailer_index_page_data1,
	 496 );

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x8200,
	          0x206,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          page_data,
	          pff_test_write_trailer_index_page_data1,
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	memset_result = memory_set(
	                 page_data,
	                 0xa5,
	                 512 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	memory_copy(
	 page_data,
	 pff_test_write_trailer_index_page_data2,
	 496 );

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x7000,
	          0x6b,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          page_data,
	          pff_test_write_trailer_index_page_data2,
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test a density list page
	 */
	memset_result = memory_set(
	                 page_data,
	                 0,
	                 512 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_PAGE_TYPE_DENSITY_LIST,
	          LIBPFF_WRITE_DENSITY_LIST_OFFSET,
	          0x17f,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = memory_compare(
	          &( page_data[ 496 ] ),
	          pff_test_write_trailer_density_list_trailer_data1,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test an allocation table page, which has no signature
	 * and the file offset as identifier
	 */
	memset_result = memory_set(
	                 page_data,
	                 0xff,
	                 512 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "memset_result",
	 memset_result );

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_ALLOCATION_TABLE_TYPE_DATA,
	          0x12344400,
	          0x12344400,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	byte_stream_copy_to_uint16_little_endian(
	 &( page_data[ 498 ] ),
	 signature );

	byte_stream_copy_to_uint32_little_endian(
	 &( page_data[ 500 ] ),
	 stored_checksum );

	byte_stream_copy_to_uint64_little_endian(
	 &( page_data[ 504 ] ),
	 back_pointer );

	result = libpff_checksum_calculate_weak_crc32(
	          &calculated_checksum,
	          page_data,
	          496,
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
	 "page_data[ 495 ]",
	 page_data[ 495 ],
	 0xff );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "page_data[ 496 ]",
	 page_data[ 496 ],
	 LIBPFF_ALLOCATION_TABLE_TYPE_DATA );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "page_data[ 497 ]",
	 page_data[ 497 ],
	 LIBPFF_ALLOCATION_TABLE_TYPE_DATA );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "stored_checksum",
	 stored_checksum,
	 calculated_checksum );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "back_pointer",
	 back_pointer,
	 (uint64_t) 0x12344400UL );

	/* Test that no signature is calculated if the identifier differs from the file offset
	 */
	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_ALLOCATION_TABLE_TYPE_DATA,
	          0x12344400,
	          0x4400,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	byte_stream_copy_to_uint16_little_endian(
	 &( page_data[ 498 ] ),
	 signature );

	byte_stream_copy_to_uint64_little_endian(
	 &( page_data[ 504 ] ),
	 back_pointer );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "back_pointer",
	 back_pointer,
	 (uint64_t) 0x4400UL );

	/* Test that the same file offset and identifier have a non-zero signature
	 */
	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_ALLOCATION_TABLE_TYPE_DATA,
	          0x12344400,
	          0x4400,
	          1,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	byte_stream_copy_to_uint16_little_endian(
	 &( page_data[ 498 ] ),
	 signature );

	byte_stream_copy_to_uint64_little_endian(
	 &( page_data[ 504 ] ),
	 back_pointer );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "signature",
	 signature,
	 0x1234 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "back_pointer",
	 back_pointer,
	 (uint64_t) 0x4400UL );

	/* Test error cases
	 */
	result = libpff_write_trailer_write_page_data(
	          NULL,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x8200,
	          0x206,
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

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          (size_t) SSIZE_MAX + 1,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x8200,
	          0x206,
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

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          511,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x8200,
	          0x206,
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

	/* Unsupported page type
	 */
	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          0x87,
	          0x8200,
	          0x206,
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

	/* The file offset is not a multiple of 512
	 */
	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x8240,
	          0x206,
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

	result = libpff_write_trailer_write_page_data(
	          page_data,
	          512,
	          LIBPFF_INDEX_TYPE_DESCRIPTOR,
	          0x8300,
	          0x206,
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

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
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
	 "libpff_write_trailer_calculate_signature",
	 pff_test_write_trailer_calculate_signature );

	PFF_TEST_RUN(
	 "libpff_write_trailer_write_block_data",
	 pff_test_write_trailer_write_block_data );

	PFF_TEST_RUN(
	 "libpff_write_trailer_write_block_data_read",
	 pff_test_write_trailer_write_block_data_read );

	PFF_TEST_RUN(
	 "libpff_write_trailer_write_page_data",
	 pff_test_write_trailer_write_page_data );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

