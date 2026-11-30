/*
 * Library mapi_value functions test program
 *
 * Copyright (C) 2009-2026, Joachim Metz <joachim.metz@gmail.com>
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
#include "pff_test_unused.h"

#include "../libpff/libpff_mapi_value.h"

uint8_t pff_test_mapi_value_string_ascii_data[ 13 ] = {
	0x4a, 0x6f, 0x61, 0x63, 0x68, 0x69, 0x6d, 0x20, 0x4d, 0x65, 0x74, 0x7a, 0x00 };

uint8_t pff_test_mapi_value_string_unicode_data[ 26 ] = {
	0x4a, 0x00, 0x6f, 0x00, 0x61, 0x00, 0x63, 0x00, 0x68, 0x00, 0x69, 0x00, 0x6d, 0x00, 0x20, 0x00,
	0x4d, 0x00, 0x65, 0x00, 0x74, 0x00, 0x7a, 0x00, 0x00, 0x00 };

/* U+FEFF "a" */
uint8_t pff_test_mapi_value_string_bom1_data[ 4 ] = {
	0xff, 0xfe, 0x61, 0x00 };

/* U+FFFE U+FEFF "b" and an end of string character */
uint8_t pff_test_mapi_value_string_bom2_data[ 8 ] = {
	0xfe, 0xff, 0xff, 0xfe, 0x62, 0x00, 0x00, 0x00 };

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Tests the libpff_mapi_value_data_contains_zero_bytes function
 * Returns 1 if successful or 0 if not
 */
int pff_test_mapi_value_data_contains_zero_bytes(
     void )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_mapi_value_data_contains_zero_bytes(
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_data_contains_zero_bytes(
	          pff_test_mapi_value_string_unicode_data,
	          26,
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
	result = libpff_mapi_value_data_contains_zero_bytes(
	          NULL,
	          13,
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

	result = libpff_mapi_value_data_contains_zero_bytes(
	          pff_test_mapi_value_string_ascii_data,
	          (size_t) SSIZE_MAX + 1,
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

/* Tests the libpff_mapi_value_get_data_as_utf8_string_size function
 * Returns 1 if successful or 0 if not
 */
int pff_test_mapi_value_get_data_as_utf8_string_size(
     void )
{
	libcerror_error_t *error = NULL;
	size_t utf8_string_size  = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          NULL,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          0,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          1200,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

/* TODO test codepage 65000 UTF-7 */

	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          65001,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          -1,
	          &utf8_string_size,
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

	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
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

/* Tests the libpff_mapi_value_get_data_as_utf8_string function
 * Returns 1 if successful or 0 if not
 */
int pff_test_mapi_value_get_data_as_utf8_string(
     void )
{
	uint8_t utf8_string[ 32 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          NULL,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          0,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          1200,
	          utf8_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

/* TODO test codepage 65000 UTF-7 */

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          65001,
	          utf8_string,
	          32,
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
	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          -1,
	          utf8_string,
	          32,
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

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          NULL,
	          32,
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

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          (size_t) SSIZE_MAX + 1,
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

/* Tests the libpff_mapi_value_get_data_as_utf16_string_size function
 * Returns 1 if successful or 0 if not
 */
int pff_test_mapi_value_get_data_as_utf16_string_size(
     void )
{
	libcerror_error_t *error = NULL;
	size_t utf16_string_size = 0;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          NULL,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          0,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          1200,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

/* TODO test codepage 65000 UTF-7 */

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          65001,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 13 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases
	 */
	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          -1,
	          &utf16_string_size,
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

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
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

/* Tests the libpff_mapi_value_get_data_as_utf16_string function
 * Returns 1 if successful or 0 if not
 */
int pff_test_mapi_value_get_data_as_utf16_string(
     void )
{
	uint16_t utf16_string[ 32 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	/* Test regular cases
	 */
	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          NULL,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          0,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          1200,
	          utf16_string,
	          32,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

/* TODO test codepage 65000 UTF-7 */

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          65001,
	          utf16_string,
	          32,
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
	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          -1,
	          utf16_string,
	          32,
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

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          NULL,
	          32,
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

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          pff_test_mapi_value_string_ascii_data,
	          13,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          (size_t) SSIZE_MAX + 1,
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

/* Tests the string functions with a value that starts with U+FEFF or U+FFFE:
 * these are characters of the string, not a byte order mark of the encoding
 * Returns 1 if successful or 0 if not
 */
int pff_test_mapi_value_byte_order_mark(
     void )
{
	uint8_t utf8_string[ 16 ];
	uint16_t utf16_string[ 16 ];

	uint8_t expected_utf8_string1[ 5 ] = {
		0xef, 0xbb, 0xbf, 0x61, 0x00 };

	uint8_t expected_utf8_string2[ 8 ] = {
		0xef, 0xbf, 0xbe, 0xef, 0xbb, 0xbf, 0x62, 0x00 };

	uint8_t expected_utf8_string3[ 4 ] = {
		0xef, 0xbb, 0xbf, 0x00 };

	libcerror_error_t *error  = NULL;
	size_t number_of_marks    = 0;
	size_t utf16_string_size  = 0;
	size_t utf8_string_size   = 0;
	int result                = 0;

	/* Test the number of byte order marks
	 */
	result = libpff_mapi_value_get_number_of_byte_order_marks(
	          pff_test_mapi_value_string_unicode_data,
	          26,
	          &number_of_marks,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "number_of_marks",
	 number_of_marks,
	 (size_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_number_of_byte_order_marks(
	          pff_test_mapi_value_string_bom2_data,
	          8,
	          &number_of_marks,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "number_of_marks",
	 number_of_marks,
	 (size_t) 2 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* An incomplete character at the end is no mark
	 */
	result = libpff_mapi_value_get_number_of_byte_order_marks(
	          pff_test_mapi_value_string_bom2_data,
	          3,
	          &number_of_marks,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "number_of_marks",
	 number_of_marks,
	 (size_t) 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_number_of_byte_order_marks(
	          NULL,
	          8,
	          &number_of_marks,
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

	result = libpff_mapi_value_get_number_of_byte_order_marks(
	          pff_test_mapi_value_string_bom2_data,
	          8,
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

	/* U+FEFF "a", without end of string character
	 */
	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          4,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 5 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          4,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          5,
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
	          expected_utf8_string1,
	          5 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          4,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 3 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          4,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          3,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 0 ]",
	 (int) utf16_string[ 0 ],
	 0xfeff );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 1 ]",
	 (int) utf16_string[ 1 ],
	 0x0061 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 2 ]",
	 (int) utf16_string[ 2 ],
	 0 );

	/* U+FFFE U+FEFF "b" and an end of string character
	 */
	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom2_data,
	          8,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 8 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom2_data,
	          8,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          8,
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
	          expected_utf8_string2,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom2_data,
	          8,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 4 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom2_data,
	          8,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 0 ]",
	 (int) utf16_string[ 0 ],
	 0xfffe );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 1 ]",
	 (int) utf16_string[ 1 ],
	 0xfeff );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 2 ]",
	 (int) utf16_string[ 2 ],
	 0x0062 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 3 ]",
	 (int) utf16_string[ 3 ],
	 0 );

	/* U+FEFF only
	 */
	result = libpff_mapi_value_get_data_as_utf8_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf8_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf8_string_size",
	 utf8_string_size,
	 (size_t) 4 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
	          4,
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
	          expected_utf8_string3,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_mapi_value_get_data_as_utf16_string_size(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          &utf16_string_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_string_size",
	 utf16_string_size,
	 (size_t) 2 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
	          2,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 0 ]",
	 (int) utf16_string[ 0 ],
	 0xfeff );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "utf16_string[ 1 ]",
	 (int) utf16_string[ 1 ],
	 0 );

	/* Test error cases: a string that is too small
	 */
	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          4,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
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

	result = libpff_mapi_value_get_data_as_utf8_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf8_string,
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

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          4,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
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

	result = libpff_mapi_value_get_data_as_utf16_string(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_mapi_value_string_bom1_data,
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1252,
	          utf16_string,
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
	 "libpff_mapi_value_data_contains_zero_bytes",
	 pff_test_mapi_value_data_contains_zero_bytes )

	PFF_TEST_RUN(
	 "libpff_mapi_value_get_data_as_utf8_string_size",
	 pff_test_mapi_value_get_data_as_utf8_string_size )

	PFF_TEST_RUN(
	 "libpff_mapi_value_get_data_as_utf8_string",
	 pff_test_mapi_value_get_data_as_utf8_string )

	PFF_TEST_RUN(
	 "libpff_mapi_value_get_data_as_utf16_string_size",
	 pff_test_mapi_value_get_data_as_utf16_string_size )

	PFF_TEST_RUN(
	 "libpff_mapi_value_get_data_as_utf16_string",
	 pff_test_mapi_value_get_data_as_utf16_string )

	PFF_TEST_RUN(
	 "libpff_mapi_value_get_number_of_byte_order_marks",
	 pff_test_mapi_value_byte_order_mark )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}

