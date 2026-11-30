/*
 * Write columns functions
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

#if !defined( _LIBPFF_WRITE_COLUMNS_H )
#define _LIBPFF_WRITE_COLUMNS_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The columns every table context has, also see [MS-PST] 2.3.4.4.1
 * The row identifier (dwRowID) is stored at offset 0 with bit index 0,
 * the row version (dwRowVer) at offset 4 with bit index 1
 */
#define LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER			0x67f20003UL
#define LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION			0x67f30003UL

/* The size of a column definition (TCOLDESC), also see [MS-PST] 2.3.4.2
 */
#define LIBPFF_WRITE_COLUMN_DEFINITION_SIZE			8

/* The maximum size of a row
 * A row is stored in a single block
 */
#define LIBPFF_WRITE_COLUMN_SET_MAXIMUM_ROW_SIZE		LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE

/* The number of columns the extended set of contents table columns
 * adds to the contents table template
 */
#define LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS	31

/* The end offsets (rgib) of a column set, also see [MS-PST] 2.3.4.1
 * VALUES_4BYTE: the end of the 4-byte and 8-byte cells (TCI_4b)
 * VALUES_2BYTE: the end of the 2-byte cells (TCI_2b)
 * VALUES_1BYTE: the end of the 1-byte cells (TCI_1b)
 * BITMAP:       the end of the cell existence bitmap (TCI_bm),
 *               which is the size of a row
 */
enum LIBPFF_WRITE_COLUMN_SET_END_OFFSETS
{
	LIBPFF_WRITE_COLUMN_SET_END_OFFSET_VALUES_4BYTE		= 0,
	LIBPFF_WRITE_COLUMN_SET_END_OFFSET_VALUES_2BYTE		= 1,
	LIBPFF_WRITE_COLUMN_SET_END_OFFSET_VALUES_1BYTE		= 2,
	LIBPFF_WRITE_COLUMN_SET_END_OFFSET_BITMAP		= 3
};

/* The table templates, also see [MS-PST] 2.4.4.4.1, 2.4.4.5.1, 2.4.4.6.1,
 * 2.4.8.6.2.1, 2.4.6.1.1 and 2.4.5.3.1
 * The value in parentheses is the node identifier of the template
 * HIERARCHY:           the hierarchy table (0x60d)
 * CONTENTS:            the contents table (0x60e)
 * ASSOCIATED_CONTENTS: the associated contents table (0x60f)
 * SEARCH_CONTENTS:     the search contents table (0x610)
 * ATTACHMENTS:         the attachment table (0x671)
 * RECIPIENTS:          the recipient table (0x692)
 * RECEIVE_FOLDERS:     the receive folder table (0x62b)
 * OUTGOING_QUEUE:      the outgoing queue table (0x64c)
 * INTERNAL_TYPE_16:    the table of the node identifier type 0x16 (0x6b6)
 * INTERNAL_TYPE_17:    the table of the node identifier type 0x17 (0x6d7)
 * INTERNAL_TYPE_18:    the table of the node identifier type 0x18 (0x6f8)
 * The last four are not described by [MS-PST], Outlook creates them in every
 * message store and the Inbox Repair Tool reports a file without them
 */
enum LIBPFF_WRITE_TABLE_TEMPLATES
{
	LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY			= 1,
	LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS			= 2,
	LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS		= 3,
	LIBPFF_WRITE_TABLE_TEMPLATE_SEARCH_CONTENTS		= 4,
	LIBPFF_WRITE_TABLE_TEMPLATE_ATTACHMENTS			= 5,
	LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS			= 6,
	LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS		= 7,
	LIBPFF_WRITE_TABLE_TEMPLATE_OUTGOING_QUEUE		= 8,
	LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_16		= 9,
	LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_17		= 10,
	LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_18		= 11
};

typedef struct libpff_write_column libpff_write_column_t;

/* A column, also see [MS-PST] 2.3.4.2
 */
struct libpff_write_column
{
	/* The tag
	 * Which consists of the entry type in the upper
	 * and the value type in the lower 16 bits
	 */
	uint32_t tag;

	/* The offset of the cell in a row (ibData)
	 */
	uint16_t offset;

	/* The size of the cell (cbData)
	 * Which is 1, 2, 4 or 8
	 */
	uint8_t size;

	/* The index of the bit in the cell existence bitmap (iBit)
	 */
	uint8_t bit_index;
};

typedef struct libpff_write_column_set libpff_write_column_set_t;

struct libpff_write_column_set
{
	/* The columns
	 * Which are sorted by tag
	 */
	libpff_write_column_t *columns;

	/* The number of columns
	 */
	int number_of_columns;

	/* The end offsets (rgib)
	 */
	uint16_t end_offsets[ 4 ];
};

extern const uint32_t libpff_write_columns_extended_contents_tags[ LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS ];

int libpff_write_column_set_validate(
     const libpff_write_column_t *columns,
     int number_of_columns,
     const uint16_t *end_offsets,
     libcerror_error_t **error );

int libpff_write_column_set_initialize(
     libpff_write_column_set_t **column_set,
     const libpff_write_column_t *columns,
     int number_of_columns,
     const uint16_t *end_offsets,
     libcerror_error_t **error );

int libpff_write_column_set_initialize_from_template(
     libpff_write_column_set_t **column_set,
     int template_type,
     libcerror_error_t **error );

int libpff_write_column_set_free(
     libpff_write_column_set_t **column_set,
     libcerror_error_t **error );

int libpff_write_column_set_clone(
     libpff_write_column_set_t **destination_column_set,
     const libpff_write_column_set_t *source_column_set,
     libcerror_error_t **error );

int libpff_write_column_set_get_number_of_columns(
     const libpff_write_column_set_t *column_set,
     int *number_of_columns,
     libcerror_error_t **error );

int libpff_write_column_set_get_row_size(
     const libpff_write_column_set_t *column_set,
     uint16_t *row_size,
     libcerror_error_t **error );

int libpff_write_column_set_get_column_index_by_tag(
     const libpff_write_column_set_t *column_set,
     uint32_t tag,
     int *column_index,
     libcerror_error_t **error );

int libpff_write_column_set_get_memory_usage(
     const libpff_write_column_set_t *column_set,
     size64_t *memory_usage,
     libcerror_error_t **error );

int libpff_write_column_set_add_column(
     libpff_write_column_set_t *column_set,
     uint32_t tag,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_COLUMNS_H ) */

