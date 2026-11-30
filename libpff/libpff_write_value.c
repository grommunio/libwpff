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

#include <common.h>
#include <byte_stream.h>
#include <memory.h>
#include <types.h>

#include "libpff_libcerror.h"
#include "libpff_mapi.h"
#include "libpff_write_definitions.h"
#include "libpff_write_value.h"

typedef struct libpff_write_value_type_definition libpff_write_value_type_definition_t;

/* The definition of a value type that can be written
 */
struct libpff_write_value_type_definition
{
	/* The value type
	 */
	uint16_t value_type;

	/* The size of the value data, 0 if the size is variable
	 */
	uint8_t fixed_size;

	/* The element size
	 * The size of the value data must be a multitude of the element size
	 */
	uint8_t element_size;

	/* The storage type in a property context
	 */
	uint8_t property_storage_type;

	/* The size of the cell in a table context
	 */
	uint8_t table_cell_size;

	/* The storage type in a table context
	 */
	uint8_t table_cell_storage_type;
};

#define LIBPFF_WRITE_VALUE_INLINE	LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE
#define LIBPFF_WRITE_VALUE_HEAP		LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP
#define LIBPFF_WRITE_VALUE_HNID		LIBPFF_WRITE_VALUE_STORAGE_TYPE_HEAP_OR_SUB_NODE

/* The value types that can be written sorted by value type,
 * also see [MS-PST] 2.3.3.3 and 2.3.4.2
 * The value types that are not listed, such as unspecified (0x0000)
 * and null (0x0001), are not supported
 * The server identifier (0x00fb), restriction (0x00fd) and rule action (0x00fe)
 * value types are not listed: the Inbox Repair Tool reports a property
 * ("PC ... invalid HNID") and a column ("TCINFO ... invalid type for tag")
 * of these value types as an error
 * The error (0x000a) value type is not listed either: an error is what
 * a property that could not be retrieved has in place of a value, Outlook
 * stores no property of this value type and the Inbox Repair Tool repairs
 * a folder, a message or an attachment that has one, does not count it in
 * the attachment size ("missing or invalid PR_ATTACH_SIZE") and reports
 * a column of it ("TCINFO ... invalid type for tag")
 * A table cell size of 0 is that of a value type that cannot be the value
 * type of a column: the Inbox Repair Tool takes the cell of a column of
 * the 32-bit floating point (0x0004) value type for a HNID ("cell failed
 * addref") where [MS-PST] 2.3.4.4.2 has the value itself, a property of
 * this value type it accepts
 */
static const libpff_write_value_type_definition_t libpff_write_value_type_definitions[ ] = {
	{ LIBPFF_VALUE_TYPE_INTEGER_16BIT_SIGNED,              2,  2, LIBPFF_WRITE_VALUE_INLINE, 2, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,              4,  4, LIBPFF_WRITE_VALUE_INLINE, 4, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_FLOAT_32BIT,                       4,  4, LIBPFF_WRITE_VALUE_INLINE, 0, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_DOUBLE_64BIT,                      8,  8, LIBPFF_WRITE_VALUE_HEAP,   8, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_CURRENCY,                          8,  8, LIBPFF_WRITE_VALUE_HEAP,   8, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_FLOATINGTIME,                      8,  8, LIBPFF_WRITE_VALUE_HEAP,   8, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_BOOLEAN,                           1,  1, LIBPFF_WRITE_VALUE_INLINE, 1, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_OBJECT,                            8,  8, LIBPFF_WRITE_VALUE_HEAP,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_INTEGER_64BIT_SIGNED,              8,  8, LIBPFF_WRITE_VALUE_HEAP,   8, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_STRING_ASCII,                      0,  1, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_STRING_UNICODE,                    0,  2, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_FILETIME,                          8,  8, LIBPFF_WRITE_VALUE_HEAP,   8, LIBPFF_WRITE_VALUE_INLINE },
	{ LIBPFF_VALUE_TYPE_GUID,                              16, 16, LIBPFF_WRITE_VALUE_HEAP,  4, LIBPFF_WRITE_VALUE_HEAP },
	{ LIBPFF_VALUE_TYPE_BINARY_DATA,                       0,  1, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_16BIT_SIGNED,  0,  2, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,  0,  4, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_FLOAT_32BIT,           0,  4, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_DOUBLE_64BIT,          0,  8, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_CURRENCY,              0,  8, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_FLOATINGTIME,          0,  8, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_64BIT_SIGNED,  0,  8, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII,          0,  1, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE,        0,  1, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_FILETIME,              0,  8, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_GUID,                  0,  16, LIBPFF_WRITE_VALUE_HNID,  4, LIBPFF_WRITE_VALUE_HNID },
	{ LIBPFF_VALUE_TYPE_MULTI_VALUE_BINARY_DATA,           0,  1, LIBPFF_WRITE_VALUE_HNID,   4, LIBPFF_WRITE_VALUE_HNID } };

#define LIBPFF_WRITE_VALUE_NUMBER_OF_TYPE_DEFINITIONS \
	( (int) ( sizeof( libpff_write_value_type_definitions ) / sizeof( libpff_write_value_type_definition_t ) ) )

/* Retrieves the definition of a value type
 * Returns the definition or NULL if the value type is not supported
 */
static const libpff_write_value_type_definition_t *libpff_write_value_type_get_definition(
                                                    uint16_t value_type )
{
	int definition_index = 0;

	for( definition_index = 0;
	     definition_index < LIBPFF_WRITE_VALUE_NUMBER_OF_TYPE_DEFINITIONS;
	     definition_index++ )
	{
		if( libpff_write_value_type_definitions[ definition_index ].value_type == value_type )
		{
			return( &( libpff_write_value_type_definitions[ definition_index ] ) );
		}
	}
	return( NULL );
}

/* Validates the entry type of a property, also see [MS-PST] 2.3.3.3
 * The entry type must be in the range 0x0001 to 0xfffe
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_validate_entry_type(
     uint32_t entry_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_value_validate_entry_type";

	if( ( entry_type < 0x0001UL )
	 || ( entry_type > 0xfffeUL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid entry type: 0x%08" PRIx32 " value out of bounds.",
		 function,
		 entry_type );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the sizes of a value type
 * The fixed size is 0 if the size of the value data is variable,
 * the size of the value data must be a multitude of the element size
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_type_get_sizes(
     uint16_t value_type,
     size_t *fixed_size,
     size_t *element_size,
     libcerror_error_t **error )
{
	const libpff_write_value_type_definition_t *definition = NULL;
	static char *function                                  = "libpff_write_value_type_get_sizes";

	if( fixed_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid fixed size.",
		 function );

		return( -1 );
	}
	if( element_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid element size.",
		 function );

		return( -1 );
	}
	definition = libpff_write_value_type_get_definition(
	              value_type );

	if( definition == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	*fixed_size   = (size_t) definition->fixed_size;
	*element_size = (size_t) definition->element_size;

	return( 1 );
}

/* Determines if the value type is a multi value of elements of variable size
 * Returns 1 if so or 0 if not
 */
int libpff_write_value_type_is_variable_multi_value(
     uint16_t value_type )
{
	if( ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII )
	 || ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE )
	 || ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_BINARY_DATA ) )
	{
		return( 1 );
	}
	return( 0 );
}

/* Retrieves the storage type of a value type in a property context,
 * also see [MS-PST] 2.3.3.3
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_type_get_property_storage_type(
     uint16_t value_type,
     uint8_t *storage_type,
     libcerror_error_t **error )
{
	const libpff_write_value_type_definition_t *definition = NULL;
	static char *function                                  = "libpff_write_value_type_get_property_storage_type";

	if( storage_type == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid storage type.",
		 function );

		return( -1 );
	}
	definition = libpff_write_value_type_get_definition(
	              value_type );

	if( definition == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	*storage_type = definition->property_storage_type;

	return( 1 );
}

/* Retrieves the size and the storage type of the cell of a value type
 * in a table context, also see [MS-PST] 2.3.4.4.2
 * A cell with storage type inline contains the value data, one with storage type
 * heap a heap identifier (HID) and one with storage type heap or sub node a HNID
 * Fails for a value type that cannot be the value type of a column
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_type_get_table_cell(
     uint16_t value_type,
     uint8_t *cell_size,
     uint8_t *storage_type,
     libcerror_error_t **error )
{
	const libpff_write_value_type_definition_t *definition = NULL;
	static char *function                                  = "libpff_write_value_type_get_table_cell";

	if( cell_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid cell size.",
		 function );

		return( -1 );
	}
	if( storage_type == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid storage type.",
		 function );

		return( -1 );
	}
	definition = libpff_write_value_type_get_definition(
	              value_type );

	if( definition == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	if( definition->table_cell_size == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 " - cannot be the value type of a column.",
		 function,
		 value_type );

		return( -1 );
	}
	*cell_size    = definition->table_cell_size;
	*storage_type = definition->table_cell_storage_type;

	return( 1 );
}

/* Validates the size of the value data of a value type
 * The content of the value data is not validated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_validate_size(
     uint16_t value_type,
     size64_t value_data_size,
     libcerror_error_t **error )
{
	const libpff_write_value_type_definition_t *definition = NULL;
	static char *function                                  = "libpff_write_value_validate_size";

	definition = libpff_write_value_type_get_definition(
	              value_type );

	if( definition == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	if( value_data_size > (size64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid value data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( definition->fixed_size != 0 )
	{
		if( value_data_size != (size64_t) definition->fixed_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid value data size: %" PRIu64 " of value type: 0x%04" PRIx16 " - expected: %" PRIu8 ".",
			 function,
			 value_data_size,
			 value_type,
			 definition->fixed_size );

			return( -1 );
		}
	}
	else if( ( value_data_size % definition->element_size ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid value data size: %" PRIu64 " of value type: 0x%04" PRIx16 " - not a multitude of: %" PRIu8 ".",
		 function,
		 value_data_size,
		 value_type,
		 definition->element_size );

		return( -1 );
	}
	else if( ( libpff_write_value_type_is_variable_multi_value(
	            value_type ) != 0 )
	      && ( value_data_size < 4 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid value data size: %" PRIu64 " of value type: 0x%04" PRIx16 " - value too small.",
		 function,
		 value_data_size,
		 value_type );

		return( -1 );
	}
	return( 1 );
}

/* Validates the value data of a value type that can be set
 * The value data is in the encoding used by the file, strings have
 * no end-of-string character
 * A multi value of elements of variable size consists of: the number of
 * values, an offset per value and the values, also see [MS-PST] 2.3.3.4.2
 * Without values it consists of the number of values, value data without
 * size is not valid: the Inbox Repair Tool reports such a property or
 * cell as an invalid HNID (0)
 * The object (0x000d) cannot be set as value data
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_validate(
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_value_validate";
	size_t value_data_offset     = 0;
	uint32_t number_of_values    = 0;
	uint32_t previous_offset     = 0;
	uint32_t value_index         = 0;
	uint32_t value_offset        = 0;
	uint32_t values_start_offset = 0;

	if( value_type == LIBPFF_VALUE_TYPE_OBJECT )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 " - an object cannot be set as value data.",
		 function,
		 value_type );

		return( -1 );
	}
	if( libpff_write_value_validate_size(
	     value_type,
	     (size64_t) value_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value data size.",
		 function );

		return( -1 );
	}
	if( value_data_size == 0 )
	{
		return( 1 );
	}
	if( value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data.",
		 function );

		return( -1 );
	}
	if( libpff_write_value_type_is_variable_multi_value(
	     value_type ) == 0 )
	{
		return( 1 );
	}
	byte_stream_copy_to_uint32_little_endian(
	 value_data,
	 number_of_values );

	if( (size_t) number_of_values > ( ( value_data_size - 4 ) / 4 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid multi value - number of values: %" PRIu32 " value out of bounds.",
		 function,
		 number_of_values );

		return( -1 );
	}
	values_start_offset = 4 + ( 4 * number_of_values );

	if( number_of_values == 0 )
	{
		if( value_data_size != 4 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid multi value - data after the number of values.",
			 function );

			return( -1 );
		}
		return( 1 );
	}
	value_data_offset = 4;

	for( value_index = 0;
	     value_index < number_of_values;
	     value_index++ )
	{
		byte_stream_copy_to_uint32_little_endian(
		 &( value_data[ value_data_offset ] ),
		 value_offset );

		value_data_offset += 4;

		if( value_index == 0 )
		{
			if( value_offset != values_start_offset )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid multi value - offset of first value: %" PRIu32 " does not match the end of the offsets: %" PRIu32 ".",
				 function,
				 value_offset,
				 values_start_offset );

				return( -1 );
			}
		}
		else
		{
			if( value_offset < previous_offset )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid multi value - offset of value: %" PRIu32 " is less than that of the previous value.",
				 function,
				 value_index );

				return( -1 );
			}
			if( ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE )
			 && ( ( ( value_offset - previous_offset ) % 2 ) != 0 ) )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid multi value - size of value: %" PRIu32 " is not a multitude of 2.",
				 function,
				 value_index - 1 );

				return( -1 );
			}
		}
		if( (size_t) value_offset > value_data_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid multi value - offset of value: %" PRIu32 " value out of bounds.",
			 function,
			 value_index );

			return( -1 );
		}
		previous_offset = value_offset;
	}
	if( ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE )
	 && ( ( ( value_data_size - (size_t) previous_offset ) % 2 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid multi value - size of value: %" PRIu32 " is not a multitude of 2.",
		 function,
		 number_of_values - 1 );

		return( -1 );
	}
	return( 1 );
}

/* Copies the value data of a value type that is stored inline
 * to its inline value, also see [MS-PST] 2.3.3.3
 * A value of less than 4 bytes is extended with 0-byte values,
 * a boolean is stored as 0 or 1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_copy_to_inline_value(
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     uint32_t *inline_value,
     libcerror_error_t **error )
{
	const libpff_write_value_type_definition_t *definition = NULL;
	static char *function                                  = "libpff_write_value_copy_to_inline_value";

	if( value_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid value data.",
		 function );

		return( -1 );
	}
	if( inline_value == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid inline value.",
		 function );

		return( -1 );
	}
	definition = libpff_write_value_type_get_definition(
	              value_type );

	if( ( definition == NULL )
	 || ( definition->property_storage_type != LIBPFF_WRITE_VALUE_STORAGE_TYPE_INLINE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	if( value_data_size != (size_t) definition->fixed_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid value data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( value_data_size == 1 )
	{
		*inline_value = (uint32_t) value_data[ 0 ];

		if( ( value_type == LIBPFF_VALUE_TYPE_BOOLEAN )
		 && ( *inline_value != 0 ) )
		{
			*inline_value = 1;
		}
	}
	else if( value_data_size == 2 )
	{
		byte_stream_copy_to_uint16_little_endian(
		 value_data,
		 *inline_value );
	}
	else
	{
		byte_stream_copy_to_uint32_little_endian(
		 value_data,
		 *inline_value );
	}
	return( 1 );
}

/* Packs values into the value data of a multi value, also see [MS-PST] 2.3.3.4
 * For elements of fixed size the value data consists of the values,
 * for elements of variable size of: the number of values, an offset per value
 * and the values
 * The value data is created by this function and must be freed by the caller,
 * without values the value data of elements of variable size consists of
 * the number of values, for elements of fixed size no value data is created
 * Returns 1 if successful or -1 on error
 */
int libpff_write_value_pack_multi_value(
     uint16_t value_type,
     uint8_t * const *values_data,
     const size_t *values_data_sizes,
     int number_of_values,
     uint8_t **data,
     size_t *data_size,
     libcerror_error_t **error )
{
	uint8_t *safe_data       = NULL;
	static char *function    = "libpff_write_value_pack_multi_value";
	size_t data_offset       = 0;
	size_t element_size      = 0;
	size_t fixed_size        = 0;
	size_t safe_data_size    = 0;
	size_t value_offset      = 0;
	int is_variable          = 0;
	int value_index          = 0;

	if( ( value_type & 0x1000 ) == 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported value type: 0x%04" PRIx16 " - not a multi value.",
		 function,
		 value_type );

		return( -1 );
	}
	if( libpff_write_value_type_get_sizes(
	     value_type,
	     &fixed_size,
	     &element_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve sizes of value type: 0x%04" PRIx16 ".",
		 function,
		 value_type );

		return( -1 );
	}
	if( number_of_values < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_LESS_THAN_ZERO,
		 "%s: invalid number of values value less than zero.",
		 function );

		return( -1 );
	}
	if( number_of_values > 0 )
	{
		if( values_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
			 "%s: invalid values data.",
			 function );

			return( -1 );
		}
		if( values_data_sizes == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
			 "%s: invalid values data sizes.",
			 function );

			return( -1 );
		}
	}
	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( *data != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid data value already set.",
		 function );

		return( -1 );
	}
	if( data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data size.",
		 function );

		return( -1 );
	}
	is_variable = libpff_write_value_type_is_variable_multi_value(
	               value_type );

	if( is_variable != 0 )
	{
		safe_data_size = 4 + ( 4 * (size_t) number_of_values );
	}
	for( value_index = 0;
	     value_index < number_of_values;
	     value_index++ )
	{
		if( ( values_data[ value_index ] == NULL )
		 && ( values_data_sizes[ value_index ] != 0 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
			 "%s: invalid values data: %d.",
			 function,
			 value_index );

			return( -1 );
		}
		if( is_variable == 0 )
		{
			if( values_data_sizes[ value_index ] != element_size )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
				 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
				 "%s: invalid values data size: %d value out of bounds.",
				 function,
				 value_index );

				return( -1 );
			}
		}
		else if( ( value_type == LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE )
		      && ( ( values_data_sizes[ value_index ] % 2 ) != 0 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid values data size: %d - not a multitude of 2.",
			 function,
			 value_index );

			return( -1 );
		}
		if( ( values_data_sizes[ value_index ] > (size_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE )
		 || ( safe_data_size > ( (size_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE - values_data_sizes[ value_index ] ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid values data size: %d value exceeds maximum.",
			 function,
			 value_index );

			return( -1 );
		}
		safe_data_size += values_data_sizes[ value_index ];
	}
	if( safe_data_size > (size_t) MEMORY_MAXIMUM_ALLOCATION_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum allocation size.",
		 function );

		return( -1 );
	}
	if( safe_data_size == 0 )
	{
		*data      = NULL;
		*data_size = 0;

		return( 1 );
	}
	safe_data = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * safe_data_size );

	if( safe_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create data.",
		 function );

		return( -1 );
	}
	if( is_variable != 0 )
	{
		byte_stream_copy_from_uint32_little_endian(
		 safe_data,
		 (uint32_t) number_of_values );

		data_offset  = 4;
		value_offset = 4 + ( 4 * (size_t) number_of_values );

		for( value_index = 0;
		     value_index < number_of_values;
		     value_index++ )
		{
			byte_stream_copy_from_uint32_little_endian(
			 &( safe_data[ data_offset ] ),
			 (uint32_t) value_offset );

			data_offset  += 4;
			value_offset += values_data_sizes[ value_index ];
		}
	}
	for( value_index = 0;
	     value_index < number_of_values;
	     value_index++ )
	{
		if( values_data_sizes[ value_index ] == 0 )
		{
			continue;
		}
		if( memory_copy(
		     &( safe_data[ data_offset ] ),
		     values_data[ value_index ],
		     values_data_sizes[ value_index ] ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy values data: %d.",
			 function,
			 value_index );

			goto on_error;
		}
		data_offset += values_data_sizes[ value_index ];
	}
	*data      = safe_data;
	*data_size = safe_data_size;

	return( 1 );

on_error:
	if( safe_data != NULL )
	{
		memory_free(
		 safe_data );
	}
	return( -1 );
}

