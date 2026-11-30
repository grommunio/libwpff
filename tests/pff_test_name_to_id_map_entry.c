/*
 * Library name_to_id_map_entry type testing program
 *
 * Copyright (C) 2008-2026, Joachim Metz <joachim.metz@gmail.com>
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"

#include "../libpff/libpff_name_to_id_map.h"

/* The class identifiers stream of the tests: one class identifier, {00062008-0000-0000-C000-000000000046}
 */
uint8_t pff_test_name_to_id_map_entry_class_identifiers_data[ 16 ] = {
	0x08, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

uint8_t pff_test_name_to_id_map_entry_class_identifier_mapi[ 16 ] = {
	0x28, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

uint8_t pff_test_name_to_id_map_entry_class_identifier_public_strings[ 16 ] = {
	0x29, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

/* The strings stream of the tests: the name "ab"
 */
uint8_t pff_test_name_to_id_map_entry_strings_data[ 8 ] = {
	0x04, 0x00, 0x00, 0x00, 0x61, 0x00, 0x62, 0x00 };

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Reads a name to id map entry of a certain entry type (wGuid and N of the NAMEID)
 * and compares its class identifier
 * Returns 1 if successful or 0 if not
 */
int pff_test_name_to_id_map_entry_read_entry_type(
     uint16_t entry_type,
     const uint8_t *expected_guid )
{
	uint8_t entry_data[ 8 ] = {
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x00 };

	uint8_t guid[ 16 ];

	libcerror_error_t *error                          = NULL;
	libpff_name_to_id_map_entry_t *name_to_id_map_entry = NULL;
	uint32_t number                                   = 0;
	uint8_t type                                      = 0;
	int result                                        = 0;

	/* A numeric name has the number 0x80ea, a string name the offset 0 in the strings stream
	 */
	if( ( entry_type & 0x0001 ) == 0 )
	{
		entry_data[ 0 ] = 0xea;
		entry_data[ 1 ] = 0x80;
	}
	entry_data[ 4 ] = (uint8_t) ( entry_type & 0xff );
	entry_data[ 5 ] = (uint8_t) ( entry_type >> 8 );

	result = libpff_name_to_id_map_entry_initialize(
	          &name_to_id_map_entry,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "name_to_id_map_entry",
	 name_to_id_map_entry );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_name_to_id_map_entry_read(
	          name_to_id_map_entry,
	          entry_data,
	          8,
	          pff_test_name_to_id_map_entry_class_identifiers_data,
	          16,
	          pff_test_name_to_id_map_entry_strings_data,
	          8,
	          LIBPFF_FILE_TYPE_64BIT,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_name_to_id_map_entry_get_type(
	          name_to_id_map_entry,
	          &type,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( ( entry_type & 0x0001 ) == 0 )
	{
		PFF_TEST_ASSERT_EQUAL_INT(
		 "type",
		 (int) type,
		 LIBPFF_NAME_TO_ID_MAP_ENTRY_TYPE_NUMERIC );

		result = libpff_name_to_id_map_entry_get_number(
		          name_to_id_map_entry,
		          &number,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "number",
		 number,
		 (uint32_t) 0x80ea );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_INT(
		 "type",
		 (int) type,
		 LIBPFF_NAME_TO_ID_MAP_ENTRY_TYPE_STRING );
	}
	result = libpff_name_to_id_map_entry_get_guid(
	          name_to_id_map_entry,
	          guid,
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
	          guid,
	          expected_guid,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_name_to_id_map_entry_free(
	          &name_to_id_map_entry,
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
	if( name_to_id_map_entry != NULL )
	{
		libpff_name_to_id_map_entry_free(
		 &name_to_id_map_entry,
		 NULL );
	}
	return( 0 );
}

/* Tests the class identifier of the libpff_name_to_id_map_entry_read function:
 * PS_MAPI (wGuid 1), PS_PUBLIC_STRINGS (wGuid 2) and the first class identifier
 * of the stream (wGuid 3), each for a numeric and for a string name ([MS-PST] 2.4.7.1)
 * Returns 1 if successful or 0 if not
 */
int pff_test_name_to_id_map_entry_read(
     void )
{
	if( pff_test_name_to_id_map_entry_read_entry_type(
	     0x0002,
	     pff_test_name_to_id_map_entry_class_identifier_mapi ) != 1 )
	{
		return( 0 );
	}
	if( pff_test_name_to_id_map_entry_read_entry_type(
	     0x0003,
	     pff_test_name_to_id_map_entry_class_identifier_mapi ) != 1 )
	{
		return( 0 );
	}
	if( pff_test_name_to_id_map_entry_read_entry_type(
	     0x0004,
	     pff_test_name_to_id_map_entry_class_identifier_public_strings ) != 1 )
	{
		return( 0 );
	}
	if( pff_test_name_to_id_map_entry_read_entry_type(
	     0x0005,
	     pff_test_name_to_id_map_entry_class_identifier_public_strings ) != 1 )
	{
		return( 0 );
	}
	if( pff_test_name_to_id_map_entry_read_entry_type(
	     0x0006,
	     pff_test_name_to_id_map_entry_class_identifiers_data ) != 1 )
	{
		return( 0 );
	}
	if( pff_test_name_to_id_map_entry_read_entry_type(
	     0x0007,
	     pff_test_name_to_id_map_entry_class_identifiers_data ) != 1 )
	{
		return( 0 );
	}
	return( 1 );
}

/* Tests the string of the libpff_name_to_id_map_entry_read function:
 * a name of a 64-bit file is an UTF-16 little-endian string, also if it
 * does not contain zero bytes ([MS-PST] 2.4.7.6)
 * Returns 1 if successful or 0 if not
 */
int pff_test_name_to_id_map_entry_read_string(
     void )
{
	uint8_t entry_data[ 8 ] = {
		0x00, 0x00, 0x00, 0x00, 0x05, 0x00, 0x07, 0x00 };

	/* The name U+041d U+043e and a name that ends with a Latin character
	 */
	uint8_t strings_data[ 20 ] = {
		0x04, 0x00, 0x00, 0x00, 0x1d, 0x04, 0x3e, 0x04,
		0x06, 0x00, 0x00, 0x00, 0x1d, 0x04, 0x3e, 0x04, 0x31, 0x00, 0x00, 0x00 };

	uint8_t expected_utf8_string[ 6 ] = {
		0xd0, 0x9d, 0xd0, 0xbe, 0x31, 0x00 };

	uint8_t utf8_string[ 16 ];

	libcerror_error_t *error                            = NULL;
	libpff_name_to_id_map_entry_t *name_to_id_map_entry = NULL;
	size_t expected_utf8_string_size                    = 0;
	size_t utf8_string_size                             = 0;
	int result                                          = 0;
	int string_index                                    = 0;

	for( string_index = 0;
	     string_index < 2;
	     string_index++ )
	{
		entry_data[ 0 ] = (uint8_t) ( string_index * 8 );

		result = libpff_name_to_id_map_entry_initialize(
		          &name_to_id_map_entry,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_name_to_id_map_entry_read(
		          name_to_id_map_entry,
		          entry_data,
		          8,
		          pff_test_name_to_id_map_entry_class_identifiers_data,
		          16,
		          strings_data,
		          20,
		          LIBPFF_FILE_TYPE_64BIT,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		expected_utf8_string_size = (size_t) ( 5 + string_index );

		result = libpff_name_to_id_map_entry_get_utf8_string_size(
		          name_to_id_map_entry,
		          &utf8_string_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "utf8_string_size",
		 utf8_string_size,
		 expected_utf8_string_size );

		result = libpff_name_to_id_map_entry_get_utf8_string(
		          name_to_id_map_entry,
		          utf8_string,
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
		          utf8_string,
		          expected_utf8_string,
		          expected_utf8_string_size - 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "utf8_string",
		 utf8_string[ expected_utf8_string_size - 1 ],
		 (uint8_t) 0 );

		result = libpff_name_to_id_map_entry_free(
		          &name_to_id_map_entry,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( name_to_id_map_entry != NULL )
	{
		libpff_name_to_id_map_entry_free(
		 &name_to_id_map_entry,
		 NULL );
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
	 "libpff_name_to_id_map_entry_read",
	 pff_test_name_to_id_map_entry_read )

	PFF_TEST_RUN(
	 "libpff_name_to_id_map_entry_read",
	 pff_test_name_to_id_map_entry_read_string )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

