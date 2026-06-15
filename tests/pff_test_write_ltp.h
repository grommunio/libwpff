/*
 * Functions to write and read back a test file of nodes that
 * contain lists, tables and properties (LTP) data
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

#if !defined( _PFF_TEST_WRITE_LTP_H )
#define _PFF_TEST_WRITE_LTP_H

#include <common.h>
#include <types.h>

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"

#include "../libpff/libpff_descriptors_index.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_ndb.h"

#if defined( __cplusplus )
extern "C" {
#endif

typedef struct pff_test_write_ltp_file pff_test_write_ltp_file_t;

struct pff_test_write_ltp_file
{
	/* The name of the file
	 * Which is empty if the data of the file is kept in memory
	 */
	char filename[ 1024 ];

	/* The file IO handle
	 */
	libbfio_handle_t *file_io_handle;

	/* The encryption type
	 */
	uint8_t encryption_type;

	/* The NDB
	 * Which is set while the file is written
	 */
	libpff_write_ndb_t *ndb;

	/* The IO handle
	 * Which is set while the file is read
	 */
	libpff_io_handle_t *io_handle;

	/* The descriptors index
	 * Which is set while the file is read
	 */
	libpff_descriptors_index_t *descriptors_index;

	/* The offsets index
	 * Which is set while the file is read
	 */
	libpff_offsets_index_t *offsets_index;
};

int pff_test_write_ltp_file_open_write(
     pff_test_write_ltp_file_t *file,
     const char *filename,
     uint8_t encryption_type,
     libcerror_error_t **error );

int pff_test_write_ltp_file_open_read(
     pff_test_write_ltp_file_t *file,
     libcerror_error_t **error );

int pff_test_write_ltp_file_read_table(
     pff_test_write_ltp_file_t *file,
     uint32_t node_identifier,
     libpff_table_t **table,
     libcerror_error_t **error );

int pff_test_write_ltp_file_close(
     pff_test_write_ltp_file_t *file,
     libcerror_error_t **error );

int pff_test_write_ltp_run_validator(
     const char *filename,
     const char *level,
     const char *arguments );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _PFF_TEST_WRITE_LTP_H ) */

