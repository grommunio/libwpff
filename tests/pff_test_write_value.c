/*
 * Library write value functions test program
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
#include <narrow_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"

#include "../libpff/libpff_write_value.h"

#define PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_VALUE_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The number of value types that can be written
 */
#define PFF_TEST_WRITE_VALUE_NUMBER_OF_VALUE_TYPES	26

/* The value types that can be written, also see [MS-PST] 2.3.3.3 and 2.3.4.2:
 * the value type, the fixed size, the element size, the storage type in
 * a property context, the size and the storage type of a table cell
 * The error (0x000a), server identifier (0x00fb), restriction (0x00fd) and
 * rule action (0x00fe) value types cannot be written, the Inbox Repair Tool
 * rejects them
 * The size of the table cell is 0 if the value type cannot be the value type
 * of a column: the 32-bit floating point (0x0004) value type
 */
uint16_t pff_test_write_value_types[ PFF_TEST_WRITE_VALUE_NUMBER_OF_VALUE_TYPES ][ 6 ] = {
	{ 0x0002, 2, 2, 1, 2, 1 },
	{ 0x0003, 4, 4, 1, 4, 1 },
	{ 0x0004, 4, 4, 1, 0, 1 },
	{ 0x0005, 8, 8, 2, 8, 1 },
	{ 0x0006, 8, 8, 2, 8, 1 },
	{ 0x0007, 8, 8, 2, 8, 1 },
	{ 0x000b, 1, 1, 1, 1, 1 },
	{ 0x000d, 8, 8, 2, 4, 3 },
	{ 0x0014, 8, 8, 2, 8, 1 },
	{ 0x001e, 0, 1, 3, 4, 3 },
	{ 0x001f, 0, 2, 3, 4, 3 },
	{ 0x0040, 8, 8, 2, 8, 1 },
	{ 0x0048, 16, 16, 2, 4, 2 },
	{ 0x0102, 0, 1, 3, 4, 3 },
	{ 0x1002, 0, 2, 3, 4, 3 },
	{ 0x1003, 0, 4, 3, 4, 3 },
	{ 0x1004, 0, 4, 3, 4, 3 },
	{ 0x1005, 0, 8, 3, 4, 3 },
	{ 0x1006, 0, 8, 3, 4, 3 },
	{ 0x1007, 0, 8, 3, 4, 3 },
	{ 0x1014, 0, 8, 3, 4, 3 },
	{ 0x101e, 0, 1, 3, 4, 3 },
	{ 0x101f, 0, 1, 3, 4, 3 },
	{ 0x1040, 0, 8, 3, 4, 3 },
	{ 0x1048, 0, 16, 3, 4, 3 },
	{ 0x1102, 0, 1, 3, 4, 3 } };

/* Retrieves the test values of a value type
 * Returns the test values or NULL if the value type cannot be written
 */
uint16_t *pff_test_write_value_get_test_values(
           uint16_t value_type )
{
	int value_type_index = 0;

	for( value_type_index = 0;
	     value_type_index < PFF_TEST_WRITE_VALUE_NUMBER_OF_VALUE_TYPES;
	     value_type_index++ )
	{
		if( pff_test_write_value_types[ value_type_index ][ 0 ] == value_type )
		{
			return( pff_test_write_value_types[ value_type_index ] );
		}
	}
	return( NULL );
}

/* Tests the libpff_write_value_validate_entry_type function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_validate_entry_type(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_write_value_validate_entry_type(
	          0x0001,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_value_validate_entry_type(
	          0xfffe,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases
	 */
	result = libpff_write_value_validate_entry_type(
	          0x0000,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_validate_entry_type(
	          0xffff,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_validate_entry_type(
	          0x00010001UL,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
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

/* Tests the libpff_write_value_type_get_sizes, libpff_write_value_type_get_property_storage_type,
 * libpff_write_value_type_get_table_cell and libpff_write_value_type_is_variable_multi_value
 * functions with every value type
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_type(
     void )
{
	libcerror_error_t *error = NULL;
	uint16_t *test_values    = NULL;
	size_t element_size      = 0;
	size_t fixed_size        = 0;
	uint32_t value_type      = 0;
	uint8_t cell_size        = 0;
	uint8_t storage_type     = 0;
	int number_of_types      = 0;
	int result               = 0;

	for( value_type = 0;
	     value_type <= 0xffff;
	     value_type++ )
	{
		test_values = pff_test_write_value_get_test_values(
		               (uint16_t) value_type );

		result = libpff_write_value_type_get_sizes(
		          (uint16_t) value_type,
		          &fixed_size,
		          &element_size,
		          &error );

		if( test_values == NULL )
		{
			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			result = libpff_write_value_type_get_property_storage_type(
			          (uint16_t) value_type,
			          &storage_type,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			result = libpff_write_value_type_get_table_cell(
			          (uint16_t) value_type,
			          &cell_size,
			          &storage_type,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			result = libpff_write_value_validate_size(
			          (uint16_t) value_type,
			          8,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			result = libpff_write_value_validate(
			          (uint16_t) value_type,
			          (uint8_t *) "\x01\x00\x00\x00\x08\x00\x00\x00",
			          8,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			result = libpff_write_value_type_is_variable_multi_value(
			          (uint16_t) value_type );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			continue;
		}
		number_of_types++;

		PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "fixed_size",
		 fixed_size,
		 (size_t) test_values[ 1 ] );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "element_size",
		 element_size,
		 (size_t) test_values[ 2 ] );

		result = libpff_write_value_type_get_property_storage_type(
		          (uint16_t) value_type,
		          &storage_type,
		          &error );

		PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "storage_type",
		 storage_type,
		 (uint8_t) test_values[ 3 ] );

		result = libpff_write_value_type_get_table_cell(
		          (uint16_t) value_type,
		          &cell_size,
		          &storage_type,
		          &error );

		if( test_values[ 4 ] == 0 )
		{
			/* The value type cannot be the value type of a column
			 */
			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );
		}
		else
		{
			PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "cell_size",
			 cell_size,
			 (uint8_t) test_values[ 4 ] );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "storage_type",
			 storage_type,
			 (uint8_t) test_values[ 5 ] );
		}

		result = libpff_write_value_type_is_variable_multi_value(
		          (uint16_t) value_type );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 ( ( value_type == 0x101e ) || ( value_type == 0x101f ) || ( value_type == 0x1102 ) ) ? 1 : 0 );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_types",
	 number_of_types,
	 PFF_TEST_WRITE_VALUE_NUMBER_OF_VALUE_TYPES );

	/* Test error cases
	 */
	result = libpff_write_value_type_get_sizes(
	          0x0003,
	          NULL,
	          &element_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_type_get_sizes(
	          0x0003,
	          &fixed_size,
	          NULL,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_type_get_property_storage_type(
	          0x0003,
	          NULL,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_type_get_table_cell(
	          0x0003,
	          NULL,
	          &storage_type,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_type_get_table_cell(
	          0x0003,
	          &cell_size,
	          NULL,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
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

/* Tests the libpff_write_value_validate_size and libpff_write_value_validate
 * functions with every value type and a range of sizes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_validate_size(
     void )
{
	uint8_t value_data[ 64 ];

	size64_t test_sizes[ 16 ]  = { 0, 1, 2, 3, 4, 5, 6, 8, 15, 16, 24, 32, 3580, 3581, 0xffffffffUL, (size64_t) 0xffffffffUL + 1 };
	libcerror_error_t *error   = NULL;
	uint16_t *test_values      = NULL;
	size64_t value_data_size   = 0;
	uint16_t value_type        = 0;
	int expected_result        = 0;
	int result                 = 0;
	int size_index             = 0;
	int value_type_index       = 0;

	memory_set(
	 value_data,
	 0,
	 64 );

	for( value_type_index = 0;
	     value_type_index < PFF_TEST_WRITE_VALUE_NUMBER_OF_VALUE_TYPES;
	     value_type_index++ )
	{
		test_values = pff_test_write_value_types[ value_type_index ];
		value_type  = test_values[ 0 ];

		for( size_index = 0;
		     size_index < 16;
		     size_index++ )
		{
			value_data_size = test_sizes[ size_index ];

			if( value_data_size > 0xffffffffUL )
			{
				expected_result = -1;
			}
			else if( test_values[ 1 ] != 0 )
			{
				expected_result = ( value_data_size == test_values[ 1 ] ) ? 1 : -1;
			}
			else if( ( value_type == 0x101e )
			      || ( value_type == 0x101f )
			      || ( value_type == 0x1102 ) )
			{
				/* A multi value of elements of variable size consists
				 * of the number of values at least
				 */
				expected_result = ( value_data_size >= 4 ) ? 1 : -1;
			}
			else
			{
				expected_result = ( ( value_data_size % test_values[ 2 ] ) == 0 ) ? 1 : -1;
			}
			result = libpff_write_value_validate_size(
			          value_type,
			          value_data_size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 expected_result );

			if( result == 1 )
			{
				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			else
			{
				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );
			}
			if( value_data_size > 32 )
			{
				continue;
			}
			/* The value data consists of 0-byte values, hence a multi value
			 * of elements of variable size must have a size of 4
			 */
			if( ( ( value_type == 0x101e )
			  ||  ( value_type == 0x101f )
			  ||  ( value_type == 0x1102 ) )
			 && ( value_data_size > 4 ) )
			{
				expected_result = -1;
			}
			/* An object cannot be set as value data
			 */
			if( value_type == 0x000d )
			{
				expected_result = -1;
			}
			result = libpff_write_value_validate(
			          value_type,
			          value_data,
			          (size_t) value_data_size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 expected_result );

			if( result == 1 )
			{
				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			else
			{
				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "error",
				 error );

				libcerror_error_free(
				 &error );
			}
		}
	}
	/* Test error cases
	 */
	result = libpff_write_value_validate(
	          0x0003,
	          NULL,
	          4,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	/* No value data is needed if the size is 0
	 */
	result = libpff_write_value_validate(
	          0x0102,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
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

/* Tests the libpff_write_value_validate function with multi values
 * of elements of variable size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_validate_multi_value(
     void )
{
	/* The value type, the expected result, the value data size and the value data
	 */
	struct
	{
		uint16_t value_type;
		int expected_result;
		size_t value_data_size;
		const char *value_data;
	}
	test_values[ 22 ] = {
		/* No values */
		{ 0x101e, 1, 4, "\x00\x00\x00\x00" },
		{ 0x101e, -1, 5, "\x00\x00\x00\x00\x00" },
		{ 0x101e, -1, 8, "\x00\x00\x00\x00\x08\x00\x00\x00" },
		/* A single value */
		{ 0x101e, 1, 11, "\x01\x00\x00\x00\x08\x00\x00\x00" "abc" },
		{ 0x101e, 1, 8, "\x01\x00\x00\x00\x08\x00\x00\x00" },
		{ 0x101e, -1, 11, "\x01\x00\x00\x00\x09\x00\x00\x00" "abc" },
		{ 0x101e, -1, 11, "\x01\x00\x00\x00\x04\x00\x00\x00" "abc" },
		{ 0x101e, -1, 11, "\x01\x00\x00\x00\x0c\x00\x00\x00" "abc" },
		/* The number of values exceeds the size */
		{ 0x101e, -1, 11, "\x02\x00\x00\x00\x08\x00\x00\x00" "abc" },
		{ 0x101e, -1, 8, "\xff\xff\xff\xff\x08\x00\x00\x00" },
		{ 0x101e, -1, 8, "\x00\x00\x00\x40\x08\x00\x00\x00" },
		/* Multiple values */
		{ 0x1102, 1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x13\x00\x00\x00\x13\x00\x00\x00" "abcdef" },
		{ 0x1102, 1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x16\x00\x00\x00\x16\x00\x00\x00" "abcdef" },
		{ 0x1102, -1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x14\x00\x00\x00\x13\x00\x00\x00" "abcdef" },
		{ 0x1102, -1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x13\x00\x00\x00\x17\x00\x00\x00" "abcdef" },
		{ 0x1102, -1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x13\x00\x00\x00\xff\xff\xff\xff" "abcdef" },
		/* The size of a Unicode string must be a multitude of 2 */
		{ 0x101f, 1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x12\x00\x00\x00\x12\x00\x00\x00" "a\0b\0c\0" },
		{ 0x101f, 1, 16, "\x03\x00\x00\x00\x10\x00\x00\x00\x10\x00\x00\x00\x10\x00\x00\x00" },
		{ 0x101f, -1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x13\x00\x00\x00\x14\x00\x00\x00" "a\0b\0c\0" },
		{ 0x101f, -1, 22, "\x03\x00\x00\x00\x10\x00\x00\x00\x12\x00\x00\x00\x13\x00\x00\x00" "a\0b\0c\0" },
		{ 0x101f, -1, 21, "\x03\x00\x00\x00\x10\x00\x00\x00\x12\x00\x00\x00\x14\x00\x00\x00" "a\0b\0c" },
		{ 0x101e, 1, 21, "\x03\x00\x00\x00\x10\x00\x00\x00\x12\x00\x00\x00\x14\x00\x00\x00" "a\0b\0c" } };

	libcerror_error_t *error = NULL;
	int result               = 0;
	int test_index           = 0;

	for( test_index = 0;
	     test_index < 22;
	     test_index++ )
	{
		result = libpff_write_value_validate(
		          test_values[ test_index ].value_type,
		          (const uint8_t *) test_values[ test_index ].value_data,
		          test_values[ test_index ].value_data_size,
		          &error );

		if( result != test_values[ test_index ].expected_result )
		{
			fprintf(
			 stdout,
			 "test: %d\n",
			 test_index );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 test_values[ test_index ].expected_result );

		if( result == 1 )
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		else
		{
			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "error",
			 error );

			libcerror_error_free(
			 &error );
		}
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests that the libpff_write_value_validate function does not read
 * the value offsets of a multi value, with elements of variable size,
 * beyond the size of the value data, also see [MS-PST] 2.3.3.4.2
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_validate_multi_value_bounds(
     void )
{
	/* The value type, the value data size and the value data
	 * The data after the value data size is not part of the value data, it
	 * consists of value offsets that would be read if the number of values
	 * was not checked against the value data size
	 */
	struct
	{
		uint16_t value_type;
		size_t value_data_size;
		uint8_t value_data[ 16 ];
	}
	test_values[ 12 ] = {
		/* No room for the value offsets */
		{ 0x1102, 4, { 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x101e, 4, { 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x101f, 4, { 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x1102, 4, { 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		/* A partial value offset */
		{ 0x1102, 5, { 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x1102, 7, { 0x01, 0x00, 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x1102, 11, { 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		/* Room for fewer value offsets than the number of values */
		{ 0x1102, 8, { 0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x1102, 12, { 0x03, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00 } },
		/* A number of values for which the size of the value offsets overflows 32-bit */
		{ 0x1102, 4, { 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x1102, 4, { 0x00, 0x00, 0x00, 0x40, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } },
		{ 0x1102, 8, { 0x01, 0x00, 0x00, 0x40, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 } } };

	char error_string[ 256 ];

	libcerror_error_t *error = NULL;
	uint8_t *value_data      = NULL;
	int print_count          = 0;
	int result               = 0;
	int test_index           = 0;

	/* Test that the value data is rejected because of the number of values
	 */
	for( test_index = 0;
	     test_index < 12;
	     test_index++ )
	{
		result = libpff_write_value_validate(
		          test_values[ test_index ].value_type,
		          test_values[ test_index ].value_data,
		          test_values[ test_index ].value_data_size,
		          &error );

		if( result != -1 )
		{
			fprintf(
			 stdout,
			 "test: %d\n",
			 test_index );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		print_count = libcerror_error_sprint(
		               error,
		               error_string,
		               256 );

		libcerror_error_free(
		 &error );

		if( ( print_count <= 0 )
		 || ( print_count >= 256 ) )
		{
			goto on_error;
		}
		error_string[ print_count ] = 0;

		if( narrow_string_search_string(
		     error_string,
		     "number of values: ",
		     print_count ) == NULL )
		{
			fprintf(
			 stdout,
			 "test: %d unexpected error: %s\n",
			 test_index,
			 error_string );

			goto on_error;
		}
	}
	/* Test with value data in an allocation of the exact size, so that a read
	 * beyond the size of the value data is detected by a memory checker
	 */
	for( test_index = 0;
	     test_index < 12;
	     test_index++ )
	{
		value_data = (uint8_t *) memory_allocate(
		                          test_values[ test_index ].value_data_size );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "value_data",
		 value_data );

		memory_copy(
		 value_data,
		 test_values[ test_index ].value_data,
		 test_values[ test_index ].value_data_size );

		result = libpff_write_value_validate(
		          test_values[ test_index ].value_type,
		          value_data,
		          test_values[ test_index ].value_data_size,
		          &error );

		memory_free(
		 value_data );

		value_data = NULL;

		PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
		 result,
		 error );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( value_data != NULL )
	{
		memory_free(
		 value_data );
	}
	return( 0 );
}

/* Tests the libpff_write_value_copy_to_inline_value function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_copy_to_inline_value(
     void )
{
	uint8_t value_data[ 4 ]  = { 0x12, 0x34, 0x56, 0x78 };
	libcerror_error_t *error = NULL;
	uint32_t inline_value    = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_write_value_copy_to_inline_value(
	          0x0002,
	          value_data,
	          2,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "inline_value",
	 inline_value,
	 (uint32_t) 0x00003412UL );

	result = libpff_write_value_copy_to_inline_value(
	          0x0003,
	          value_data,
	          4,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "inline_value",
	 inline_value,
	 (uint32_t) 0x78563412UL );

	result = libpff_write_value_copy_to_inline_value(
	          0x0004,
	          value_data,
	          4,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "inline_value",
	 inline_value,
	 (uint32_t) 0x78563412UL );

	/* A boolean is stored as 0 or 1
	 */
	result = libpff_write_value_copy_to_inline_value(
	          0x000b,
	          value_data,
	          1,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "inline_value",
	 inline_value,
	 (uint32_t) 1 );

	value_data[ 0 ] = 0;

	result = libpff_write_value_copy_to_inline_value(
	          0x000b,
	          value_data,
	          1,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "inline_value",
	 inline_value,
	 (uint32_t) 0 );

	/* Test error cases
	 */
	result = libpff_write_value_copy_to_inline_value(
	          0x0003,
	          NULL,
	          4,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_copy_to_inline_value(
	          0x0003,
	          value_data,
	          4,
	          NULL,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_copy_to_inline_value(
	          0x0003,
	          value_data,
	          2,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	/* A value type that is not stored inline
	 */
	result = libpff_write_value_copy_to_inline_value(
	          0x0014,
	          value_data,
	          4,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_copy_to_inline_value(
	          0x0001,
	          value_data,
	          4,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	/* The error value type cannot be written: Outlook stores no property
	 * of this value type and the Inbox Repair Tool repairs an item that has one
	 */
	result = libpff_write_value_copy_to_inline_value(
	          0x000a,
	          value_data,
	          4,
	          &inline_value,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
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

/* Tests the libpff_write_value_pack_multi_value function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_value_pack_multi_value(
     void )
{
	uint8_t expected_data1[ 12 ] = {
		0x01, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00 };

	uint8_t expected_data2[ 22 ] = {
		0x03, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00, 0x14, 0x00, 0x00, 0x00,
		0x61, 0x00, 0x62, 0x00, 0x63, 0x00 };

	uint8_t values[ 3 ][ 16 ] = {
		{ 0x01, 0x00, 0x00, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 0x02, 0x00, 0x00, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
		{ 0x03, 0x00, 0x00, 0x00, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 } };

	uint8_t strings[ 3 ][ 4 ] = {
		{ 0x61, 0x00, 0x62, 0x00 },
		{ 0, 0, 0, 0 },
		{ 0x63, 0x00, 0, 0 } };

	size_t values_data_sizes[ 3 ];
	uint8_t *values_data[ 3 ];

	libcerror_error_t *error = NULL;
	uint8_t *data            = NULL;
	uint16_t *test_values    = NULL;
	size_t data_size         = 0;
	uint16_t value_type      = 0;
	int result               = 0;
	int value_index          = 0;
	int value_type_index     = 0;

	/* Test a multi value of elements of fixed size
	 */
	for( value_index = 0;
	     value_index < 3;
	     value_index++ )
	{
		values_data[ value_index ]       = values[ value_index ];
		values_data_sizes[ value_index ] = 4;
	}
	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data",
	 data );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_size",
	 data_size,
	 (size_t) 12 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "data",
	 memory_compare(
	  data,
	  expected_data1,
	  12 ),
	 0 );

	result = libpff_write_value_validate(
	          0x1003,
	          data,
	          data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases: data value already set
	 */
	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	memory_free(
	 data );

	data = NULL;

	/* Test a multi value of elements of variable size,
	 * the second value has no data
	 */
	values_data[ 0 ]       = strings[ 0 ];
	values_data_sizes[ 0 ] = 4;
	values_data[ 1 ]       = NULL;
	values_data_sizes[ 1 ] = 0;
	values_data[ 2 ]       = strings[ 2 ];
	values_data_sizes[ 2 ] = 2;

	result = libpff_write_value_pack_multi_value(
	          0x101f,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_size",
	 data_size,
	 (size_t) 22 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "data",
	 memory_compare(
	  data,
	  expected_data2,
	  22 ),
	 0 );

	result = libpff_write_value_validate(
	          0x101f,
	          data,
	          data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	memory_free(
	 data );

	data = NULL;

	/* A Unicode string with a size that is not a multitude of 2
	 */
	values_data_sizes[ 2 ] = 1;

	result = libpff_write_value_pack_multi_value(
	          0x101f,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "data",
	 data );

	result = libpff_write_value_pack_multi_value(
	          0x101e,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_size",
	 data_size,
	 (size_t) 21 );

	result = libpff_write_value_validate(
	          0x101e,
	          data,
	          data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
	 result,
	 error );

	memory_free(
	 data );

	data = NULL;

	/* Test every multi value type with 0, 1 and 3 values
	 */
	for( value_type_index = 0;
	     value_type_index < PFF_TEST_WRITE_VALUE_NUMBER_OF_VALUE_TYPES;
	     value_type_index++ )
	{
		test_values = pff_test_write_value_types[ value_type_index ];
		value_type  = test_values[ 0 ];

		for( value_index = 0;
		     value_index < 3;
		     value_index++ )
		{
			values_data[ value_index ]       = values[ value_index ];
			values_data_sizes[ value_index ] = ( test_values[ 2 ] > 1 ) ? (size_t) test_values[ 2 ] : (size_t) 6;
		}
		data_size = 1;

		result = libpff_write_value_pack_multi_value(
		          value_type,
		          values_data,
		          values_data_sizes,
		          0,
		          &data,
		          &data_size,
		          &error );

		if( ( value_type & 0x1000 ) == 0 )
		{
			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			continue;
		}
		PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
		 result,
		 error );

		if( test_values[ 2 ] > 1 )
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "data",
			 data );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "data_size",
			 data_size,
			 (size_t) 0 );
		}
		else
		{
			/* Without values the value data of elements of variable size
			 * consists of the number of values, the Inbox Repair Tool
			 * rejects such a multi value without value data
			 */
			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "data",
			 data );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "data_size",
			 data_size,
			 (size_t) 4 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "data",
			 memory_compare(
			  data,
			  "\x00\x00\x00\x00",
			  4 ),
			 0 );

			result = libpff_write_value_validate(
			          value_type,
			          data,
			          data_size,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_value_validate(
			          value_type,
			          NULL,
			          0,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			memory_free(
			 data );

			data = NULL;
		}
		for( value_index = 1;
		     value_index <= 3;
		     value_index += 2 )
		{
			result = libpff_write_value_pack_multi_value(
			          value_type,
			          values_data,
			          values_data_sizes,
			          value_index,
			          &data,
			          &data_size,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "data",
			 data );

			if( test_values[ 2 ] > 1 )
			{
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "data_size",
				 data_size,
				 (size_t) value_index * test_values[ 2 ] );
			}
			else
			{
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "data_size",
				 data_size,
				 (size_t) 4 + ( (size_t) value_index * 10 ) );
			}
			result = libpff_write_value_validate(
			          value_type,
			          data,
			          data_size,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_SUCCESS(
			 result,
			 error );

			memory_free(
			 data );

			data = NULL;
		}
		/* A value with a size that does not match the element size
		 */
		if( test_values[ 2 ] > 1 )
		{
			values_data_sizes[ 1 ] += 1;

			result = libpff_write_value_pack_multi_value(
			          value_type,
			          values_data,
			          values_data_sizes,
			          3,
			          &data,
			          &data_size,
			          &error );

			PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
			 result,
			 error );

			PFF_TEST_ASSERT_IS_NULL(
			 "data",
			 data );
		}
	}
	/* Test error cases
	 */
	values_data_sizes[ 0 ] = 4;
	values_data_sizes[ 1 ] = 4;
	values_data_sizes[ 2 ] = 4;

	result = libpff_write_value_pack_multi_value(
	          0x1001,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          NULL,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          NULL,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          -1,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          3,
	          NULL,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          NULL,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	/* A value without data but with a size
	 */
	values_data[ 1 ] = NULL;

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
	 result,
	 error );

	values_data[ 1 ] = values[ 1 ];

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_value_pack_multi_value with malloc failing
	 */
	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_value_pack_multi_value(
	          0x1003,
	          values_data,
	          values_data_sizes,
	          3,
	          &data,
	          &data_size,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;

		if( data != NULL )
		{
			memory_free(
			 data );

			data = NULL;
		}
	}
	else
	{
		PFF_TEST_WRITE_VALUE_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "data",
		 data );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( data != NULL )
	{
		memory_free(
		 data );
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
	 "libpff_write_value_validate_entry_type",
	 pff_test_write_value_validate_entry_type );

	PFF_TEST_RUN(
	 "libpff_write_value_type",
	 pff_test_write_value_type );

	PFF_TEST_RUN(
	 "libpff_write_value_validate_size",
	 pff_test_write_value_validate_size );

	PFF_TEST_RUN(
	 "libpff_write_value_validate_multi_value",
	 pff_test_write_value_validate_multi_value );

	PFF_TEST_RUN(
	 "libpff_write_value_validate_multi_value_bounds",
	 pff_test_write_value_validate_multi_value_bounds );

	PFF_TEST_RUN(
	 "libpff_write_value_copy_to_inline_value",
	 pff_test_write_value_copy_to_inline_value );

	PFF_TEST_RUN(
	 "libpff_write_value_pack_multi_value",
	 pff_test_write_value_pack_multi_value );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

