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

#include <common.h>
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_write_columns.h"
#include "libpff_write_definitions.h"
#include "libpff_write_value.h"

typedef struct libpff_write_table_template libpff_write_table_template_t;

/* A table template
 */
struct libpff_write_table_template
{
	/* The template type
	 */
	int template_type;

	/* The columns
	 */
	const libpff_write_column_t *columns;

	/* The number of columns
	 */
	int number_of_columns;

	/* The end offsets (rgib)
	 */
	uint16_t end_offsets[ 4 ];
};

/* The columns of the table templates sorted by tag: the tag, the offset
 * and the size of the cell and the index of the cell existence bit
 * These are the layouts of the template nodes of a message store
 * created by Outlook
 */

/* The hierarchy table, also see [MS-PST] 2.4.4.4.1
 */
static const libpff_write_column_t libpff_write_columns_hierarchy[ 13 ] = {
	{ 0x0e300102UL,  20, 4,  6 },
	{ 0x0e330014UL,  24, 8,  7 },
	{ 0x0e340102UL,  32, 4,  8 },
	{ 0x0e380003UL,  36, 4,  9 },
	{ 0x3001001fUL,   8, 4,  2 },
	{ 0x36020003UL,  12, 4,  3 },
	{ 0x36030003UL,  16, 4,  4 },
	{ 0x360a000bUL,  52, 1,  5 },
	{ 0x3613001fUL,  40, 4, 10 },
	{ 0x66350003UL,  44, 4, 11 },
	{ 0x66360003UL,  48, 4, 12 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The contents table, also see [MS-PST] 2.4.4.5.1
 */
static const libpff_write_column_t libpff_write_columns_contents[ 28 ] = {
	{ 0x00170003UL,  20, 4,  5 },
	{ 0x001a001fUL,  12, 4,  3 },
	{ 0x00360003UL,  60, 4, 15 },
	{ 0x0037001fUL,  28, 4,  7 },
	{ 0x00390040UL,  40, 8,  9 },
	{ 0x0042001fUL,  24, 4,  6 },
	{ 0x0057000bUL, 120, 1, 13 },
	{ 0x0058000bUL, 121, 1, 14 },
	{ 0x0070001fUL,  68, 4, 17 },
	{ 0x00710102UL,  72, 4, 18 },
	{ 0x0e03001fUL,  56, 4, 12 },
	{ 0x0e04001fUL,  52, 4, 11 },
	{ 0x0e060040UL,  32, 8,  8 },
	{ 0x0e070003UL,  16, 4,  4 },
	{ 0x0e080003UL,  48, 4, 10 },
	{ 0x0e170003UL,   8, 4,  2 },
	{ 0x0e300102UL,  92, 4, 22 },
	{ 0x0e330014UL,  96, 8, 23 },
	{ 0x0e340102UL, 104, 4, 24 },
	{ 0x0e380003UL, 116, 4, 27 },
	{ 0x0e3c0102UL, 112, 4, 26 },
	{ 0x0e3d0102UL, 108, 4, 25 },
	{ 0x10970003UL,  64, 4, 16 },
	{ 0x30080040UL,  84, 8, 21 },
	{ 0x30130102UL,  76, 4, 19 },
	{ 0x65c60003UL,  80, 4, 20 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The associated contents table, also see [MS-PST] 2.4.4.6.1
 */
static const libpff_write_column_t libpff_write_columns_associated_contents[ 15 ] = {
	{ 0x001a001fUL,  12, 4,  3 },
	{ 0x0e070003UL,  16, 4,  4 },
	{ 0x0e170003UL,   8, 4,  2 },
	{ 0x3001001fUL,  20, 4,  5 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 },
	{ 0x6800001fUL,  44, 4, 11 },
	{ 0x6803000bUL,  56, 1, 12 },
	{ 0x68051003UL,  48, 4, 13 },
	{ 0x682f001fUL,  52, 4, 14 },
	{ 0x70030003UL,  24, 4,  6 },
	{ 0x70040102UL,  28, 4,  7 },
	{ 0x70050102UL,  32, 4,  8 },
	{ 0x7006001fUL,  36, 4,  9 },
	{ 0x70070003UL,  40, 4, 10 } };

/* The search contents table, also see [MS-PST] 2.4.8.6.2.1
 */
static const libpff_write_column_t libpff_write_columns_search_contents[ 19 ] = {
	{ 0x00170003UL,  28, 4,  7 },
	{ 0x001a001fUL,  20, 4,  5 },
	{ 0x00360003UL,  60, 4, 16 },
	{ 0x0037001fUL,  36, 4,  9 },
	{ 0x0042001fUL,  32, 4,  8 },
	{ 0x0057000bUL,  72, 1, 14 },
	{ 0x0058000bUL,  73, 1, 15 },
	{ 0x0e03001fUL,  56, 4, 13 },
	{ 0x0e04001fUL,  52, 4, 12 },
	{ 0x0e05001fUL,  12, 4,  3 },
	{ 0x0e060040UL,  40, 8, 10 },
	{ 0x0e070003UL,  24, 4,  6 },
	{ 0x0e080003UL,  48, 4, 11 },
	{ 0x0e170003UL,  16, 4,  4 },
	{ 0x0e2a000bUL,  74, 1, 17 },
	{ 0x30080040UL,  64, 8, 18 },
	{ 0x67f10003UL,   8, 4,  2 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The attachment table, also see [MS-PST] 2.4.6.1.1
 */
static const libpff_write_column_t libpff_write_columns_attachments[ 6 ] = {
	{ 0x0e200003UL,  12, 4,  3 },
	{ 0x3704001fUL,  20, 4,  5 },
	{ 0x37050003UL,  16, 4,  4 },
	{ 0x370b0003UL,   8, 4,  2 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The recipient table, also see [MS-PST] 2.4.5.3.1
 */
static const libpff_write_column_t libpff_write_columns_recipients[ 14 ] = {
	{ 0x0c150003UL,  24, 4,  7 },
	{ 0x0e0f000bUL,  48, 1,  2 },
	{ 0x0ff90102UL,  32, 4,  9 },
	{ 0x0ffe0003UL,  36, 4, 10 },
	{ 0x0fff0102UL,  16, 4,  5 },
	{ 0x3001001fUL,  20, 4,  6 },
	{ 0x3002001fUL,   8, 4,  3 },
	{ 0x3003001fUL,  12, 4,  4 },
	{ 0x300b0102UL,  28, 4,  8 },
	{ 0x39000003UL,  40, 4, 11 },
	{ 0x39ff001fUL,  44, 4, 13 },
	{ 0x3a40000bUL,  49, 1, 12 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The receive folder table
 * Which is not described by [MS-PST]
 */
static const libpff_write_column_t libpff_write_columns_receive_folders[ 4 ] = {
	{ 0x001a001fUL,  12, 4,  3 },
	{ 0x66050003UL,   8, 4,  2 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The outgoing queue table
 * Which is not described by [MS-PST] beyond its node identifier type
 * (NID_TYPE_OUTGOING_QUEUE_TABLE), the layout is that of the node 0x64c
 * of a message store created by Outlook
 */
static const libpff_write_column_t libpff_write_columns_outgoing_queue[ 5 ] = {
	{ 0x00390040UL,  16, 8,  4 },
	{ 0x0e100003UL,  12, 4,  3 },
	{ 0x0e140003UL,   8, 4,  2 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

/* The table templates of the node identifier types 0x16, 0x17 and 0x18
 * Which are not described by [MS-PST], the layouts are those of the nodes
 * 0x6b6, 0x6d7 and 0x6f8 of a message store created by Outlook
 */
static const libpff_write_column_t libpff_write_columns_internal_type_16[ 5 ] = {
	{ 0x0e330014UL,   8, 8,  2 },
	{ 0x0e370102UL,  16, 4,  3 },
	{ 0x0e380003UL,  20, 4,  4 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

static const libpff_write_column_t libpff_write_columns_internal_type_17[ 9 ] = {
	{ 0x001a001fUL,  36, 4,  8 },
	{ 0x0e300102UL,  16, 4,  4 },
	{ 0x0e310102UL,  12, 4,  3 },
	{ 0x0e330014UL,  28, 8,  7 },
	{ 0x0e340102UL,  24, 4,  6 },
	{ 0x0e380003UL,  20, 4,  5 },
	{ 0x0e3e0102UL,   8, 4,  2 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

static const libpff_write_column_t libpff_write_columns_internal_type_18[ 4 ] = {
	{ 0x0e330014UL,  16, 8,  3 },
	{ 0x30070040UL,   8, 8,  2 },
	{ 0x67f20003UL,   0, 4,  0 },
	{ 0x67f30003UL,   4, 4,  1 } };

static const libpff_write_table_template_t libpff_write_table_templates[ ] = {
	{ LIBPFF_WRITE_TABLE_TEMPLATE_HIERARCHY,           libpff_write_columns_hierarchy,           13, {  52,  52,  53,  55 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS,            libpff_write_columns_contents,            28, { 120, 120, 122, 126 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS, libpff_write_columns_associated_contents, 15, {  56,  56,  57,  59 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_SEARCH_CONTENTS,     libpff_write_columns_search_contents,     19, {  72,  72,  75,  78 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_ATTACHMENTS,         libpff_write_columns_attachments,          6, {  24,  24,  24,  25 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,          libpff_write_columns_recipients,          14, {  48,  48,  50,  52 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_RECEIVE_FOLDERS,     libpff_write_columns_receive_folders,      4, {  16,  16,  16,  17 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_OUTGOING_QUEUE,      libpff_write_columns_outgoing_queue,       5, {  24,  24,  24,  25 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_16,    libpff_write_columns_internal_type_16,     5, {  24,  24,  24,  25 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_17,    libpff_write_columns_internal_type_17,     9, {  40,  40,  40,  42 } },
	{ LIBPFF_WRITE_TABLE_TEMPLATE_INTERNAL_TYPE_18,    libpff_write_columns_internal_type_18,     4, {  24,  24,  24,  25 } } };

#define LIBPFF_WRITE_NUMBER_OF_TABLE_TEMPLATES \
	( (int) ( sizeof( libpff_write_table_templates ) / sizeof( libpff_write_table_template_t ) ) )

/* The tags of the extended set of contents table columns
 * Adding these columns to the contents table template in this order
 * gives the layout of the contents table of a folder Outlook has shown,
 * as written by Outlook
 * Outlook adds the columns a view or a client asks for to a contents table
 * and writes all its rows again to do so, a contents table of the template
 * only is extended the first time its folder is opened
 * The entry types 0x8010 up to 0x8022 are those of named properties,
 * 0x6619 is the start of the body of the message
 */
const uint32_t libpff_write_columns_extended_contents_tags[ LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS ] = {
	0x10800003UL, 0x80100003UL, 0x80110003UL, 0x36020003UL,
	0x10950003UL, 0x10900003UL, 0x8012000bUL, 0x8013101fUL,
	0x80140003UL, 0x8015000bUL, 0x8016000bUL, 0x8017000bUL,
	0x300b0102UL, 0x1035001fUL, 0x80180102UL, 0x80190040UL,
	0x801a0040UL, 0x801b0040UL, 0x801c000bUL, 0x0e2b0003UL,
	0x6e010003UL, 0x0ea20003UL, 0x801d001fUL, 0x801e000bUL,
	0x801f0003UL, 0x80200003UL, 0x80210003UL, 0x00300040UL,
	0x00150040UL, 0x80220003UL, 0x6619001fUL };

/* Validates the layout of columns, also see [MS-PST] 2.3.4.1, 2.3.4.2 and 2.3.4.4.1
 * The columns do not need to be sorted
 * The layout is valid if:
 *   the number of columns is in the range 2 to 255
 *   the end offsets ascend and the last one (TCI_bm) is the end of
 *   the 1-byte cells (TCI_1b) plus the size of the cell existence bitmap
 *   a row is not larger than a block
 *   the value type of every column is supported and determines the cell size
 *   no entry type is used more than once
 *   the 8-byte and 4-byte cells are stored before TCI_4b, the 2-byte cells
 *   between TCI_4b and TCI_2b, the 1-byte cells between TCI_2b and TCI_1b
 *   the 8-byte and 4-byte cells are 4-byte aligned and the 2-byte cells
 *   2-byte aligned, hence TCI_4b is a multiple of 4 and TCI_2b - TCI_4b
 *   a multiple of 2
 *   no cells overlap
 *   the bit indexes are unique and less than the number of columns
 *   the row identifier column is stored at offset 0 with bit index 0 and
 *   the row version column at offset 4 with bit index 1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_validate(
     const libpff_write_column_t *columns,
     int number_of_columns,
     const uint16_t *end_offsets,
     libcerror_error_t **error )
{
	const libpff_write_column_t *column       = NULL;
	const libpff_write_column_t *other_column = NULL;
	static char *function                     = "libpff_write_column_set_validate";
	uint32_t group_end_offset                 = 0;
	uint32_t group_start_offset               = 0;
	uint8_t cell_size                         = 0;
	uint8_t storage_type                      = 0;
	int column_index                          = 0;
	int has_row_identifier                    = 0;
	int has_row_version                       = 0;
	int other_column_index                    = 0;

	if( columns == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid columns.",
		 function );

		return( -1 );
	}
	if( ( number_of_columns < 2 )
	 || ( number_of_columns > LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of columns value out of bounds.",
		 function );

		return( -1 );
	}
	if( end_offsets == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid end offsets.",
		 function );

		return( -1 );
	}
	if( ( end_offsets[ 0 ] > end_offsets[ 1 ] )
	 || ( end_offsets[ 1 ] > end_offsets[ 2 ] )
	 || ( ( (uint32_t) end_offsets[ 2 ] + ( ( (uint32_t) number_of_columns + 7 ) / 8 ) ) != (uint32_t) end_offsets[ 3 ] )
	 || ( end_offsets[ 3 ] > LIBPFF_WRITE_COLUMN_SET_MAXIMUM_ROW_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid end offsets value out of bounds.",
		 function );

		return( -1 );
	}
	/* The cells of 4 and 8 bytes are 4-byte aligned and those of 2 bytes
	 * 2-byte aligned, also see [MS-PST] 2.3.4.4.1, hence the group of
	 * the cells of 4 and 8 bytes consists of a multiple of 4 bytes and
	 * that of the cells of 2 bytes of a multiple of 2 bytes
	 */
	if( ( ( end_offsets[ 0 ] % 4 ) != 0 )
	 || ( ( ( end_offsets[ 1 ] - end_offsets[ 0 ] ) % 2 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid end offsets - unsupported alignment.",
		 function );

		return( -1 );
	}
	for( column_index = 0;
	     column_index < number_of_columns;
	     column_index++ )
	{
		column = &( columns[ column_index ] );

		if( libpff_write_value_validate_entry_type(
		     column->tag >> 16,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid column: %d - unsupported entry type: 0x%04" PRIx32 ".",
			 function,
			 column_index,
			 column->tag >> 16 );

			return( -1 );
		}
		if( libpff_write_value_type_get_table_cell(
		     (uint16_t) ( column->tag & 0x0000ffffUL ),
		     &cell_size,
		     &storage_type,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid column: %d - unsupported value type: 0x%04" PRIx32 ".",
			 function,
			 column_index,
			 (uint32_t) ( column->tag & 0x0000ffffUL ) );

			return( -1 );
		}
		if( column->size != cell_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid column: %d - size: %" PRIu8 " does not match that of the value type: %" PRIu8 ".",
			 function,
			 column_index,
			 column->size,
			 cell_size );

			return( -1 );
		}
		if( cell_size >= 4 )
		{
			group_start_offset = 0;
			group_end_offset   = (uint32_t) end_offsets[ 0 ];
		}
		else if( cell_size == 2 )
		{
			group_start_offset = (uint32_t) end_offsets[ 0 ];
			group_end_offset   = (uint32_t) end_offsets[ 1 ];
		}
		else
		{
			group_start_offset = (uint32_t) end_offsets[ 1 ];
			group_end_offset   = (uint32_t) end_offsets[ 2 ];
		}
		if( ( (uint32_t) column->offset < group_start_offset )
		 || ( ( (uint32_t) column->offset + (uint32_t) cell_size ) > group_end_offset ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid column: %d - offset: %" PRIu16 " value out of bounds.",
			 function,
			 column_index,
			 column->offset );

			return( -1 );
		}
		if( ( ( cell_size >= 4 )
		  && ( ( column->offset % 4 ) != 0 ) )
		 || ( ( cell_size == 2 )
		  && ( ( ( (uint32_t) column->offset - group_start_offset ) % 2 ) != 0 ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid column: %d - offset: %" PRIu16 " is not aligned.",
			 function,
			 column_index,
			 column->offset );

			return( -1 );
		}
		if( (int) column->bit_index >= number_of_columns )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid column: %d - bit index: %" PRIu8 " value out of bounds.",
			 function,
			 column_index,
			 column->bit_index );

			return( -1 );
		}
		if( ( column->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_IDENTIFIER )
		 && ( column->offset == 0 )
		 && ( column->bit_index == 0 ) )
		{
			has_row_identifier = 1;
		}
		else if( ( column->tag == LIBPFF_WRITE_COLUMN_TAG_ROW_VERSION )
		      && ( column->offset == 4 )
		      && ( column->bit_index == 1 ) )
		{
			has_row_version = 1;
		}
		for( other_column_index = 0;
		     other_column_index < column_index;
		     other_column_index++ )
		{
			other_column = &( columns[ other_column_index ] );

			if( ( other_column->tag >> 16 ) == ( column->tag >> 16 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
				 "%s: invalid column: %d - entry type: 0x%04" PRIx32 " was already used by column: %d.",
				 function,
				 column_index,
				 column->tag >> 16,
				 other_column_index );

				return( -1 );
			}
			if( other_column->bit_index == column->bit_index )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
				 "%s: invalid column: %d - bit index: %" PRIu8 " was already used by column: %d.",
				 function,
				 column_index,
				 column->bit_index,
				 other_column_index );

				return( -1 );
			}
			if( ( (uint32_t) column->offset < ( (uint32_t) other_column->offset + (uint32_t) other_column->size ) )
			 && ( (uint32_t) other_column->offset < ( (uint32_t) column->offset + (uint32_t) column->size ) ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
				 "%s: invalid column: %d - cell overlaps with that of column: %d.",
				 function,
				 column_index,
				 other_column_index );

				return( -1 );
			}
		}
	}
	if( ( has_row_identifier == 0 )
	 || ( has_row_version == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid columns - missing row identifier or row version column.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Creates a column set from an explicit layout
 * Make sure the value column_set is referencing, is set to NULL
 * The layout is validated, the columns are copied and sorted by tag
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_initialize(
     libpff_write_column_set_t **column_set,
     const libpff_write_column_t *columns,
     int number_of_columns,
     const uint16_t *end_offsets,
     libcerror_error_t **error )
{
	libpff_write_column_t column;

	libpff_write_column_set_t *safe_column_set = NULL;
	static char *function                      = "libpff_write_column_set_initialize";
	int column_index                           = 0;
	int other_column_index                     = 0;

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( *column_set != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid column set value already set.",
		 function );

		return( -1 );
	}
	if( libpff_write_column_set_validate(
	     columns,
	     number_of_columns,
	     end_offsets,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported column layout.",
		 function );

		return( -1 );
	}
	safe_column_set = memory_allocate_structure(
	                   libpff_write_column_set_t );

	if( safe_column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create column set.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     safe_column_set,
	     0,
	     sizeof( libpff_write_column_set_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear column set.",
		 function );

		memory_free(
		 safe_column_set );

		return( -1 );
	}
	safe_column_set->columns = (libpff_write_column_t *) memory_allocate(
	                                                      sizeof( libpff_write_column_t ) * (size_t) number_of_columns );

	if( safe_column_set->columns == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create columns.",
		 function );

		goto on_error;
	}
	/* Copy the columns sorted by tag using an insertion sort,
	 * the number of columns is small and the columns are sorted most of the time
	 */
	for( column_index = 0;
	     column_index < number_of_columns;
	     column_index++ )
	{
		column = columns[ column_index ];

		for( other_column_index = column_index;
		     other_column_index > 0;
		     other_column_index-- )
		{
			if( safe_column_set->columns[ other_column_index - 1 ].tag <= column.tag )
			{
				break;
			}
			safe_column_set->columns[ other_column_index ] = safe_column_set->columns[ other_column_index - 1 ];
		}
		safe_column_set->columns[ other_column_index ] = column;
	}
	safe_column_set->number_of_columns = number_of_columns;
	safe_column_set->end_offsets[ 0 ]  = end_offsets[ 0 ];
	safe_column_set->end_offsets[ 1 ]  = end_offsets[ 1 ];
	safe_column_set->end_offsets[ 2 ]  = end_offsets[ 2 ];
	safe_column_set->end_offsets[ 3 ]  = end_offsets[ 3 ];

	*column_set = safe_column_set;

	return( 1 );

on_error:
	if( safe_column_set != NULL )
	{
		if( safe_column_set->columns != NULL )
		{
			memory_free(
			 safe_column_set->columns );
		}
		memory_free(
		 safe_column_set );
	}
	return( -1 );
}

/* Creates a column set from a table template
 * Make sure the value column_set is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_initialize_from_template(
     libpff_write_column_set_t **column_set,
     int template_type,
     libcerror_error_t **error )
{
	const libpff_write_table_template_t *table_template = NULL;
	static char *function                               = "libpff_write_column_set_initialize_from_template";
	int template_index                                  = 0;

	for( template_index = 0;
	     template_index < LIBPFF_WRITE_NUMBER_OF_TABLE_TEMPLATES;
	     template_index++ )
	{
		if( libpff_write_table_templates[ template_index ].template_type == template_type )
		{
			table_template = &( libpff_write_table_templates[ template_index ] );

			break;
		}
	}
	if( table_template == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported template type: %d.",
		 function,
		 template_type );

		return( -1 );
	}
	if( libpff_write_column_set_initialize(
	     column_set,
	     table_template->columns,
	     table_template->number_of_columns,
	     table_template->end_offsets,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create column set of template type: %d.",
		 function,
		 template_type );

		return( -1 );
	}
	return( 1 );
}

/* Frees a column set
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_free(
     libpff_write_column_set_t **column_set,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_column_set_free";

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( *column_set != NULL )
	{
		if( ( *column_set )->columns != NULL )
		{
			memory_free(
			 ( *column_set )->columns );
		}
		memory_free(
		 *column_set );

		*column_set = NULL;
	}
	return( 1 );
}

/* Clones a column set
 * Make sure the value destination_column_set is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_clone(
     libpff_write_column_set_t **destination_column_set,
     const libpff_write_column_set_t *source_column_set,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_column_set_clone";

	if( source_column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid source column set.",
		 function );

		return( -1 );
	}
	if( libpff_write_column_set_initialize(
	     destination_column_set,
	     source_column_set->columns,
	     source_column_set->number_of_columns,
	     source_column_set->end_offsets,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create destination column set.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the number of columns
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_get_number_of_columns(
     const libpff_write_column_set_t *column_set,
     int *number_of_columns,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_column_set_get_number_of_columns";

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( number_of_columns == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of columns.",
		 function );

		return( -1 );
	}
	*number_of_columns = column_set->number_of_columns;

	return( 1 );
}

/* Retrieves the size of a row
 * Which is the end offset of the cell existence bitmap (TCI_bm)
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_get_row_size(
     const libpff_write_column_set_t *column_set,
     uint16_t *row_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_column_set_get_row_size";

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( row_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid row size.",
		 function );

		return( -1 );
	}
	*row_size = column_set->end_offsets[ LIBPFF_WRITE_COLUMN_SET_END_OFFSET_BITMAP ];

	return( 1 );
}

/* Retrieves the index of the column with a specific tag
 * Returns 1 if successful, 0 if no such column or -1 on error
 */
int libpff_write_column_set_get_column_index_by_tag(
     const libpff_write_column_set_t *column_set,
     uint32_t tag,
     int *column_index,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_column_set_get_column_index_by_tag";
	int first_index       = 0;
	int last_index        = 0;
	int middle_index      = 0;

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( column_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column index.",
		 function );

		return( -1 );
	}
	last_index = column_set->number_of_columns - 1;

	while( first_index <= last_index )
	{
		middle_index = first_index + ( ( last_index - first_index ) / 2 );

		if( column_set->columns[ middle_index ].tag == tag )
		{
			*column_index = middle_index;

			return( 1 );
		}
		if( column_set->columns[ middle_index ].tag < tag )
		{
			first_index = middle_index + 1;
		}
		else
		{
			last_index = middle_index - 1;
		}
	}
	return( 0 );
}

/* Retrieves the memory usage
 * Returns 1 if successful or -1 on error
 */
int libpff_write_column_set_get_memory_usage(
     const libpff_write_column_set_t *column_set,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_column_set_get_memory_usage";

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid memory usage.",
		 function );

		return( -1 );
	}
	*memory_usage = (size64_t) sizeof( libpff_write_column_set_t )
	              + ( (size64_t) sizeof( libpff_write_column_t ) * column_set->number_of_columns );

	return( 1 );
}

/* Adds a column
 * The layout is extended the way Outlook does: a 4-byte or 8-byte cell is
 * placed at the end of the 4-byte and 8-byte cells (TCI_4b), a 2-byte cell
 * at the end of the 2-byte cells (TCI_2b) and a 1-byte cell at the end
 * of the 1-byte cells (TCI_1b), the cells behind it are moved by the size
 * of the cell and keep their order
 * The index of the cell existence bit is the previous number of columns
 * The column set is not changed on error
 * Returns 1 if the column was added, 0 if the column set already
 * contains the column or -1 on error
 */
int libpff_write_column_set_add_column(
     libpff_write_column_set_t *column_set,
     uint32_t tag,
     libcerror_error_t **error )
{
	libpff_write_column_t *columns = NULL;
	static char *function          = "libpff_write_column_set_add_column";
	uint32_t bitmap_size           = 0;
	uint16_t cell_offset           = 0;
	uint8_t cell_size              = 0;
	uint8_t storage_type           = 0;
	int column_index               = 0;
	int insert_index               = 0;

	if( column_set == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid column set.",
		 function );

		return( -1 );
	}
	if( ( column_set->columns == NULL )
	 || ( column_set->number_of_columns < 2 )
	 || ( column_set->number_of_columns > LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid column set - number of columns value out of bounds.",
		 function );

		return( -1 );
	}
	if( libpff_write_value_validate_entry_type(
	     tag >> 16,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported entry type: 0x%04" PRIx32 ".",
		 function,
		 tag >> 16 );

		return( -1 );
	}
	if( libpff_write_value_type_get_table_cell(
	     (uint16_t) ( tag & 0x0000ffffUL ),
	     &cell_size,
	     &storage_type,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx32 ".",
		 function,
		 (uint32_t) ( tag & 0x0000ffffUL ) );

		return( -1 );
	}
	/* Determine the position of the column in the columns, which are sorted by tag
	 */
	for( insert_index = 0;
	     insert_index < column_set->number_of_columns;
	     insert_index++ )
	{
		if( column_set->columns[ insert_index ].tag == tag )
		{
			return( 0 );
		}
		if( ( column_set->columns[ insert_index ].tag >> 16 ) == ( tag >> 16 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_CONFLICTING_VALUE,
			 "%s: entry type: 0x%04" PRIx32 " already used by a column with value type: 0x%04" PRIx32 ".",
			 function,
			 tag >> 16,
			 (uint32_t) ( column_set->columns[ insert_index ].tag & 0x0000ffffUL ) );

			return( -1 );
		}
		if( column_set->columns[ insert_index ].tag > tag )
		{
			break;
		}
	}
	if( column_set->number_of_columns >= LIBPFF_WRITE_TABLE_MAXIMUM_COLUMNS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid column set - number of columns value exceeds maximum.",
		 function );

		return( -1 );
	}
	bitmap_size = ( (uint32_t) column_set->number_of_columns + 1 + 7 ) / 8;

	if( ( (uint32_t) column_set->end_offsets[ 2 ] + (uint32_t) cell_size + bitmap_size ) > (uint32_t) LIBPFF_WRITE_COLUMN_SET_MAXIMUM_ROW_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid column set - row size value exceeds maximum.",
		 function );

		return( -1 );
	}
	columns = (libpff_write_column_t *) memory_reallocate(
	                                     column_set->columns,
	                                     sizeof( libpff_write_column_t ) * ( (size_t) column_set->number_of_columns + 1 ) );

	if( columns == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to resize columns.",
		 function );

		return( -1 );
	}
	column_set->columns = columns;

	if( cell_size >= 4 )
	{
		cell_offset = column_set->end_offsets[ 0 ];

		column_set->end_offsets[ 0 ] += cell_size;
		column_set->end_offsets[ 1 ] += cell_size;
	}
	else if( cell_size == 2 )
	{
		cell_offset = column_set->end_offsets[ 1 ];

		column_set->end_offsets[ 1 ] += cell_size;
	}
	else
	{
		cell_offset = column_set->end_offsets[ 2 ];
	}
	column_set->end_offsets[ 2 ] += cell_size;
	column_set->end_offsets[ 3 ]  = (uint16_t) ( (uint32_t) column_set->end_offsets[ 2 ] + bitmap_size );

	/* Move the cells of the groups behind the cell
	 * and make room for the column
	 */
	for( column_index = column_set->number_of_columns - 1;
	     column_index >= 0;
	     column_index-- )
	{
		if( ( columns[ column_index ].size < cell_size )
		 && ( columns[ column_index ].size < 4 ) )
		{
			columns[ column_index ].offset += cell_size;
		}
		if( column_index >= insert_index )
		{
			columns[ column_index + 1 ] = columns[ column_index ];
		}
	}
	columns[ insert_index ].tag       = tag;
	columns[ insert_index ].offset    = cell_offset;
	columns[ insert_index ].size      = cell_size;
	columns[ insert_index ].bit_index = (uint8_t) column_set->number_of_columns;

	column_set->number_of_columns += 1;

	return( 1 );
}

