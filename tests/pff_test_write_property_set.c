/*
 * Library write property set functions test program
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

#include "pff_test_libbfio.h"
#include "pff_test_libcdata.h"
#include "pff_test_libcerror.h"
#include "pff_test_libfcache.h"
#include "pff_test_libfdata.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_ltp.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_property_set.h"
#include "../libpff/libpff_write_value.h"

#define PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The size of the test data
 * Which is the retained value maximum size + 1
 */
#define PFF_TEST_WRITE_PROPERTY_SET_DATA_SIZE	( 1048576 + 1 )

/* The test data
 */
uint8_t *pff_test_write_property_set_data = NULL;

/* Creates the test data
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_data_initialize(
     void )
{
	size_t data_offset = 0;
	uint32_t value     = 0x12345678UL;

	pff_test_write_property_set_data = (uint8_t *) memory_allocate(
	                                                PFF_TEST_WRITE_PROPERTY_SET_DATA_SIZE );

	if( pff_test_write_property_set_data == NULL )
	{
		return( 0 );
	}
	for( data_offset = 0;
	     data_offset < PFF_TEST_WRITE_PROPERTY_SET_DATA_SIZE;
	     data_offset++ )
	{
		value = ( value * 1103515245UL ) + 12345;

		pff_test_write_property_set_data[ data_offset ] = (uint8_t) ( value >> 16 );
	}
	return( 1 );
}

/* Retrieves the number of blocks that are not deleted
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_get_number_of_live_blocks(
     libpff_write_ndb_t *ndb,
     uint64_t *number_of_live_blocks )
{
	libcerror_error_t *error = NULL;
	off64_t file_offset      = 0;
	uint64_t entry_index     = 0;
	uint64_t identifier      = 0;
	uint16_t data_size       = 0;
	uint8_t flags            = 0;
	int result               = 0;

	*number_of_live_blocks = 0;

	for( entry_index = 0;
	     entry_index < ndb->block_index->number_of_entries;
	     entry_index++ )
	{
		result = libpff_write_block_index_get_entry(
		          ndb->block_index,
		          entry_index,
		          &identifier,
		          &file_offset,
		          &data_size,
		          &flags,
		          &error );

		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );

		if( ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) == 0 )
		{
			*number_of_live_blocks += 1;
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

/* Checks if the number of blocks that are not deleted matches the expected value
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_check_number_of_live_blocks(
     libpff_write_ndb_t *ndb,
     uint64_t expected_number_of_live_blocks )
{
	uint64_t number_of_live_blocks = 0;
	int result                     = 0;

	result = pff_test_write_property_set_get_number_of_live_blocks(
	          ndb,
	          &number_of_live_blocks );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_live_blocks",
	 number_of_live_blocks,
	 expected_number_of_live_blocks );

	return( 1 );

on_error:
	return( 0 );
}

/* Checks if a value matches the expected values
 * The expected value data is NULL if the value has none
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_check_value(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint16_t expected_value_type,
     const uint8_t *expected_value_data,
     size_t expected_value_data_size )
{
	libcerror_error_t *error  = NULL;
	const uint8_t *value_data = NULL;
	size_t value_data_size    = 0;
	uint16_t value_type       = 0;
	int result                = 0;

	result = libpff_write_property_set_get_value(
	          property_set,
	          entry_type,
	          &value_type,
	          &value_data,
	          &value_data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "value_type",
	 value_type,
	 expected_value_type );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 expected_value_data_size );

	if( expected_value_data == NULL )
	{
		PFF_TEST_ASSERT_IS_NULL(
		 "value_data",
		 value_data );
	}
	else
	{
		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "value_data",
		 value_data );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "value_data",
		 memory_compare( value_data, expected_value_data, value_data_size ),
		 0 );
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

/* Tests the libpff_write_property_set_initialize and libpff_write_property_set_free functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_initialize(
     void )
{
	libpff_write_mirror_property_t mirror_properties[ 3 ] = {
		{ 0x0037, 0x001f },
		{ 0x0e07, 0x0003 },
		{ 0x3001, 0x001f } };

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	size64_t memory_usage                     = 0;
	int number_of_properties                  = 0;
	int result                                = 0;

	/* Test regular cases
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "property_set",
	 property_set );

	result = libpff_write_property_set_get_number_of_properties(
	          property_set,
	          &number_of_properties,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_properties",
	 number_of_properties,
	 0 );

	result = libpff_write_property_set_get_memory_usage(
	          property_set,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) sizeof( libpff_write_property_set_t ) );

	result = libpff_write_property_set_get_number_of_properties(
	          NULL,
	          &number_of_properties,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_number_of_properties(
	          property_set,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_memory_usage(
	          NULL,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_memory_usage(
	          property_set,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* Test error cases: property set value already set
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "property_set",
	 property_set );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          mirror_properties,
	          3,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* The mirror properties of a message are sorted
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          libpff_write_property_set_message_mirror_properties,
	          LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases
	 */
	result = libpff_write_property_set_initialize(
	          NULL,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          0,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          3,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          mirror_properties,
	          -1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* Mirror properties that are not sorted
	 */
	mirror_properties[ 1 ].entry_type = 0x3001;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          mirror_properties,
	          3,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	mirror_properties[ 1 ].entry_type = 0x3002;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          mirror_properties,
	          3,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	mirror_properties[ 1 ].entry_type = 0x0e07;

	/* A mirror property with an unsupported entry or value type
	 */
	mirror_properties[ 1 ].value_type = 0x0001;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          mirror_properties,
	          3,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	mirror_properties[ 1 ].value_type = 0x000d;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          mirror_properties,
	          3,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	mirror_properties[ 1 ].value_type = 0x0003;
	mirror_properties[ 2 ].entry_type = 0xffff;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          mirror_properties,
	          3,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	mirror_properties[ 2 ].entry_type = 0x3001;

	PFF_TEST_ASSERT_IS_NULL(
	 "property_set",
	 property_set );

	result = libpff_write_property_set_free(
	          NULL,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

#if defined( HAVE_PFF_TEST_MEMORY )

	/* Test libpff_write_property_set_initialize with malloc failing
	 */
	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;

		if( property_set != NULL )
		{
			libpff_write_property_set_free(
			 &property_set,
			 NULL,
			 0,
			 NULL );
		}
	}
	else
	{
		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "property_set",
		 property_set );
	}
	/* Test libpff_write_property_set_initialize with memset failing
	 */
	pff_test_memset_attempts_before_fail = 0;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	if( pff_test_memset_attempts_before_fail != -1 )
	{
		pff_test_memset_attempts_before_fail = -1;

		if( property_set != NULL )
		{
			libpff_write_property_set_free(
			 &property_set,
			 NULL,
			 0,
			 NULL );
		}
	}
	else
	{
		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
		 result,
		 error );

		PFF_TEST_ASSERT_IS_NULL(
		 "property_set",
		 property_set );
	}
#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	return( 0 );
}

/* Tests the libpff_write_property_set_set_value, libpff_write_property_set_get_value
 * and libpff_write_property_set_remove_value functions with values that are kept in memory
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_set_value(
     void )
{
	uint8_t value_data1[ 16 ] = {
		0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10 };

	uint8_t value_data2[ 1 ] = {
		0x01 };

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	const libpff_write_property_t *property   = NULL;
	const uint8_t *value_data                 = NULL;
	size_t value_data_size                    = 0;
	uint16_t value_type                       = 0;
	int number_of_properties                  = 0;
	int result                                = 0;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test regular cases
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3001,
	          0x001f,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0e07,
	          0x0003,
	          value_data1,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0001,
	          0x0102,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0xfffe,
	          0x0048,
	          value_data1,
	          16,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* A boolean is stored as 0 or 1
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0e1b,
	          0x000b,
	          &( value_data1[ 4 ] ),
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 5 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 29 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x3001,
	          0x001f,
	          value_data1,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0e07,
	          0x0003,
	          value_data1,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0001,
	          0x0102,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0xfffe,
	          0x0048,
	          value_data1,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0e1b,
	          0x000b,
	          value_data2,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The value data is a copy
	 */
	result = libpff_write_property_set_get_value(
	          property_set,
	          0x3001,
	          &value_type,
	          &value_data,
	          &value_data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	if( value_data == value_data1 )
	{
		goto on_error;
	}
	/* A value that is not set
	 */
	result = libpff_write_property_set_get_value(
	          property_set,
	          0x3002,
	          &value_type,
	          &value_data,
	          &value_data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A value that is set again is replaced and keeps its position
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0e07,
	          0x0102,
	          value_data1,
	          11,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 5 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 36 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          1,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x0e07 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->value_type",
	 property->value_type,
	 0x0102 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "property->value_data_size",
	 property->value_data_size,
	 (uint32_t) 11 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 0 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          4,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x0e1b );

	/* Test libpff_write_property_set_remove_value
	 */
	result = libpff_write_property_set_remove_value(
	          property_set,
	          NULL,
	          0x0e07,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_remove_value(
	          property_set,
	          NULL,
	          0x0e07,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 4 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 25 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x3001 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          1,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x0001 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          3,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x0e1b );

	/* The last value is removed
	 */
	result = libpff_write_property_set_remove_value(
	          property_set,
	          NULL,
	          0x0e1b,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_get_number_of_properties(
	          property_set,
	          &number_of_properties,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_properties",
	 number_of_properties,
	 3 );

	/* A value that was removed can be set again and is appended
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0e07,
	          0x0003,
	          value_data1,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          3,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x0e07 );

	/* Test error cases
	 */
	result = libpff_write_property_set_set_value(
	          NULL,
	          NULL,
	          0x3001,
	          0x001f,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0000,
	          0x001f,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0xffff,
	          0x001f,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3001,
	          0x001f,
	          value_data1,
	          7,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3001,
	          0x001f,
	          NULL,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3001,
	          0x0003,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3001,
	          0x0000,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3001,
	          0x0001,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* An object cannot be set as value data
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x3701,
	          0x000d,
	          value_data1,
	          8,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 4 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 28 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x3001,
	          0x001f,
	          value_data1,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_value(
	          NULL,
	          0x3001,
	          &value_type,
	          &value_data,
	          &value_data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_value(
	          property_set,
	          0x3001,
	          NULL,
	          &value_data,
	          &value_data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_value(
	          property_set,
	          0x3001,
	          &value_type,
	          NULL,
	          &value_data_size,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_value(
	          property_set,
	          0x3001,
	          &value_type,
	          &value_data,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_remove_value(
	          NULL,
	          NULL,
	          0x3001,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          NULL,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          -1,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          4,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	return( 0 );
}

/* Tests the property set with many properties, which uses the lookup table
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_lookup(
     void )
{
	uint8_t value_data[ 4 ];

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	const libpff_write_property_t *property   = NULL;
	size64_t memory_usage                     = 0;
	uint32_t property_number                  = 0;
	uint32_t value_32bit                      = 0;
	uint16_t entry_type                       = 0;
	int expected_number_of_properties         = 0;
	int property_index                        = 0;
	int result                                = 0;

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Set a value for every entry type in a scattered order
	 * 7919 and 65534 are relatively prime
	 */
	for( property_number = 0;
	     property_number < 65534;
	     property_number++ )
	{
		entry_type = (uint16_t) ( ( ( property_number * 7919 ) % 65534 ) + 1 );

		byte_stream_copy_from_uint32_little_endian(
		 value_data,
		 property_number );

		result = libpff_write_property_set_set_value(
		          property_set,
		          NULL,
		          entry_type,
		          0x0003,
		          value_data,
		          4,
		          &error );

		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );

		if( ( property_number == 15 )
		 || ( property_number == 16 ) )
		{
			/* The lookup table is created for more than 16 properties
			 */
			if( property_number == 15 )
			{
				PFF_TEST_ASSERT_IS_NULL(
				 "property_set->lookup",
				 property_set->lookup );
			}
			else
			{
				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "property_set->lookup",
				 property_set->lookup );
			}
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 65534 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 65534 * 4 );

	result = libpff_write_property_set_get_memory_usage(
	          property_set,
	          &memory_usage,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "memory_usage",
	 (uint64_t) memory_usage,
	 (uint64_t) sizeof( libpff_write_property_set_t ) + ( (uint64_t) 65536 * sizeof( libpff_write_property_t ) ) + ( 131072 * 2 ) + ( 65534 * 4 ) );

	for( property_number = 0;
	     property_number < 65534;
	     property_number++ )
	{
		entry_type = (uint16_t) ( ( ( property_number * 7919 ) % 65534 ) + 1 );

		result = libpff_write_property_set_get_property_index(
		          property_set,
		          entry_type,
		          &property_index,
		          &error );

		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "property_index",
		 property_index,
		 (int) property_number );
	}
	/* Replace every 5th and remove every 3rd value
	 */
	expected_number_of_properties = 65534;

	for( property_number = 0;
	     property_number < 65534;
	     property_number++ )
	{
		entry_type = (uint16_t) ( ( ( property_number * 7919 ) % 65534 ) + 1 );

		if( ( property_number % 5 ) == 0 )
		{
			byte_stream_copy_from_uint32_little_endian(
			 value_data,
			 property_number + 0x10000000UL );

			result = libpff_write_property_set_set_value(
			          property_set,
			          NULL,
			          entry_type,
			          0x0004,
			          value_data,
			          4,
			          &error );

			PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
			 result,
			 error );
		}
		/* Removing a value moves the values after it, hence only
		 * a part of the values is removed
		 */
		if( ( ( property_number % 3 ) == 0 )
		 && ( property_number >= 64000 ) )
		{
			result = libpff_write_property_set_remove_value(
			          property_set,
			          NULL,
			          entry_type,
			          &error );

			PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
			 result,
			 error );

			expected_number_of_properties--;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 expected_number_of_properties );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) expected_number_of_properties * 4 );

	expected_number_of_properties = 0;

	for( property_number = 0;
	     property_number < 65534;
	     property_number++ )
	{
		entry_type = (uint16_t) ( ( ( property_number * 7919 ) % 65534 ) + 1 );

		result = libpff_write_property_set_get_property_index(
		          property_set,
		          entry_type,
		          &property_index,
		          &error );

		if( ( ( property_number % 3 ) == 0 )
		 && ( property_number >= 64000 ) )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			continue;
		}
		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );

		/* The values keep their order
		 */
		PFF_TEST_ASSERT_EQUAL_INT(
		 "property_index",
		 property_index,
		 expected_number_of_properties );

		expected_number_of_properties++;

		result = libpff_write_property_set_get_property_by_index(
		          property_set,
		          property_index,
		          &property,
		          &error );

		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "property->entry_type",
		 property->entry_type,
		 entry_type );

		PFF_TEST_ASSERT_EQUAL_UINT16(
		 "property->value_type",
		 property->value_type,
		 ( ( ( property_number % 5 ) == 0 ) ? 0x0004 : 0x0003 ) );

		byte_stream_copy_to_uint32_little_endian(
		 property->value_data,
		 value_32bit );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "value_32bit",
		 value_32bit,
		 ( ( ( property_number % 5 ) == 0 ) ? (uint32_t) ( property_number + 0x10000000UL ) : property_number ) );
	}
	/* Test error cases
	 */
	result = libpff_write_property_set_get_property_index(
	          NULL,
	          0x0001,
	          &property_index,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_property_index(
	          property_set,
	          0x0001,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_reserve(
	          NULL,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_reserve(
	          property_set,
	          -1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_reserve(
	          property_set,
	          65535,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_rebuild_lookup(
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	return( 0 );
}

/* Tests the spill policies of the property set
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_spill(
     void )
{
	pff_test_write_ltp_file_t file;

	/* The states of the NDB other than writing
	 */
	uint8_t states[ 4 ]                       = {
		LIBPFF_WRITE_STATE_CONFIGURING,
		LIBPFF_WRITE_STATE_FINALIZED,
		LIBPFF_WRITE_STATE_FAILED,
		LIBPFF_WRITE_STATE_ABORTED };

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	const libpff_write_property_t *property   = NULL;
	uint8_t *data                             = pff_test_write_property_set_data;
	uint16_t entry_type                       = 0;
	int result                                = 0;
	int state_index                           = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test the spill policy immediately
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* A value of the maximum size of a heap allocation is kept in memory
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          data,
	          3580,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x0102,
	          data,
	          3580 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A larger value is written as the data of a sub node
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x0102,
	          data,
	          3581,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1001,
	          0x0102,
	          NULL,
	          3581 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          1,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 LIBPFF_WRITE_PROPERTY_FLAG_SPILLED );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "property->sub_node_identifier & 0x1f",
	 ( property->sub_node_identifier & 0x1f ),
	 (uint32_t) 0x1f );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "property->transaction",
	 property->transaction );

	if( property->sub_node_data_identifier == 0 )
	{
		goto on_error;
	}
	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* 20000 bytes are stored in 3 data blocks and a data array
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1002,
	          0x001f,
	          data,
	          20000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          5 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 3580 + 3581 + 20000 );

	/* Replace a value that was spilled by a value that is kept in memory
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x0003,
	          data,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1001,
	          0x0003,
	          data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          1,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "property->transaction",
	 property->transaction );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Replace a value that was spilled by one that is spilled
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1002,
	          0x0102,
	          data,
	          8177,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Replace a value that is kept in memory by one that is spilled
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          data,
	          8176,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x1000 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 LIBPFF_WRITE_PROPERTY_FLAG_SPILLED );

	PFF_TEST_ASSERT_IS_NULL(
	 "property->value_data",
	 property->value_data );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 8176 + 4 + 8177 );

	/* The NDB is needed to replace a value that was spilled and to spill a value
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x1000,
	          0x0003,
	          data,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x1003,
	          0x0102,
	          data,
	          3581,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_remove_value(
	          property_set,
	          NULL,
	          0x1000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 3 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Remove a value that was spilled
	 */
	result = libpff_write_property_set_remove_value(
	          property_set,
	          file.ndb,
	          0x1000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The retained value maximum size does not apply
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1004,
	          0x0102,
	          data,
	          1048577,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          133 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The blocks remain if the property set is freed without rollback
	 */
	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          133 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The blocks are marked as deleted if the property set is freed with rollback
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          data,
	          100000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x0102,
	          data,
	          100,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1002,
	          0x001e,
	          data,
	          5000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          133 + 14 + 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          133 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test the spill policy at write
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          data,
	          3581,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x0102,
	          data,
	          3581 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x1001,
	          0x0102,
	          data,
	          1048576,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1001,
	          0x0102,
	          data,
	          1048576 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          1,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "property->transaction",
	 property->transaction );

	/* A value larger than the retained value maximum size
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1002,
	          0x0102,
	          data,
	          1048577,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x0102,
	          data,
	          1048577,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1001,
	          0x0102,
	          data,
	          1048576 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 2 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          133 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          133 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test that a rollback is skipped, without an error, if the state
	 * of the NDB is not writing, so that the property sets of a file
	 * that failed can be freed with rollback
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	for( entry_type = 0x1000;
	     entry_type < 0x1003;
	     entry_type++ )
	{
		result = libpff_write_property_set_set_value(
		          property_set,
		          file.ndb,
		          entry_type,
		          0x0102,
		          data,
		          3581,
		          &error );

		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );
	}
	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          136 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "property->transaction",
	 property->transaction );

	for( state_index = 0;
	     state_index < 4;
	     state_index++ )
	{
		file.ndb->state = states[ state_index ];

		result = libpff_write_property_set_rollback_transaction(
		          file.ndb,
		          property->transaction,
		          &error );

		file.ndb->state = LIBPFF_WRITE_STATE_WRITING;

		PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
		 result,
		 error );

		result = pff_test_write_property_set_check_number_of_live_blocks(
		          file.ndb,
		          136 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* The same transaction is rolled back if the state of the NDB is writing
	 */
	result = libpff_write_property_set_rollback_transaction(
	          file.ndb,
	          property->transaction,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          135 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Freeing the property set with rollback is skipped as well
	 */
	file.ndb->state = LIBPFF_WRITE_STATE_FAILED;

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	file.ndb->state = LIBPFF_WRITE_STATE_WRITING;

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_IS_NULL(
	 "property_set",
	 property_set );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          135 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_property_set_rollback_transaction(
	          NULL,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_rollback_transaction(
	          file.ndb,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_release_property(
	          NULL,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the mirror properties of the property set
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_mirror(
     void )
{
	uint16_t value_type = 0;

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	const libpff_write_property_t *property   = NULL;
	uint8_t *data                             = pff_test_write_property_set_data;
	uint64_t data_identifier                  = 0;
	int result                                = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          libpff_write_property_set_message_mirror_properties,
	          LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* The value type of a mirror property must match
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0037,
	          0x001e,
	          data,
	          10,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0017,
	          0x0002,
	          data,
	          2,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x7007,
	          0x0102,
	          data,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_object(
	          property_set,
	          file.ndb,
	          0x7004,
	          0x0000803f,
	          100,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 0 );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0017,
	          0x0003,
	          data,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x7007,
	          0x0003,
	          data,
	          4,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* A small value of a mirror property is not spilled
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0037,
	          0x001f,
	          data,
	          2046,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          2,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 0 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_value_data_identifier(
	          property_set,
	          0x0037,
	          &data_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A value of a mirror property of 2048 bytes or more is spilled although
	 * it fits a heap allocation: the row of the table refers to the data of
	 * the sub node, as written by Outlook, a copy is kept as well
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0037,
	          0x001f,
	          data,
	          2048,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0037,
	          0x001f,
	          data,
	          2048 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          2,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 ( LIBPFF_WRITE_PROPERTY_FLAG_SPILLED | LIBPFF_WRITE_PROPERTY_FLAG_MIRRORED ) );

	result = libpff_write_property_set_get_value_data_identifier(
	          property_set,
	          0x0037,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_identifier",
	 data_identifier,
	 property->sub_node_data_identifier );

	if( data_identifier == 0 )
	{
		goto on_error;
	}
	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_property_set_get_value_data_identifier(
	          NULL,
	          0x0037,
	          &data_identifier,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_value_data_identifier(
	          property_set,
	          0x0037,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* A copy is kept of a larger value of a mirror property that is spilled
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0037,
	          0x001f,
	          data,
	          3582,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0037,
	          0x001f,
	          data,
	          3582 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          2,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 ( LIBPFF_WRITE_PROPERTY_FLAG_SPILLED | LIBPFF_WRITE_PROPERTY_FLAG_MIRRORED ) );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "property->transaction",
	 property->transaction );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The mirror value maximum size is 256 KiB, which is stored
	 * in 33 data blocks and a data array
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0071,
	          0x0102,
	          data,
	          262144,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0071,
	          0x0102,
	          data,
	          262144 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          35 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x7004,
	          0x0102,
	          data,
	          262145,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0071,
	          0x0102,
	          data,
	          262145,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0071,
	          0x0102,
	          data,
	          262144 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 4 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          35 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A property that is no mirror property has no such limit and no copy
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          data,
	          262145,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x0102,
	          NULL,
	          262145 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          35 + 34 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* With the spill policy at write a mirror property is kept in memory
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          libpff_write_property_set_message_mirror_properties,
	          LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0037,
	          0x001f,
	          data,
	          262144,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 0 );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0037,
	          0x001f,
	          data,
	          262146,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value(
	          property_set,
	          NULL,
	          0x0037,
	          0x0102,
	          data,
	          16,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases
	 */
	result = libpff_write_property_set_get_mirror_value_type(
	          NULL,
	          0x0037,
	          &value_type,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_get_mirror_value_type(
	          property_set,
	          0x0037,
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the libpff_write_property_set_set_object function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_set_object(
     void )
{
	uint8_t expected_value_data[ 8 ] = {
		0x3f, 0x80, 0x00, 0x00, 0x78, 0x56, 0x34, 0x12 };

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	const libpff_write_property_t *property   = NULL;
	uint8_t *data                             = pff_test_write_property_set_data;
	int result                                = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_set_object(
	          property_set,
	          NULL,
	          0x3701,
	          0x0000803f,
	          0x12345678UL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x3701,
	          0x000d,
	          expected_value_data,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 LIBPFF_WRITE_PROPERTY_FLAG_OBJECT );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 8 );

	/* An object replaces a value and a value replaces an object
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x3702,
	          0x0102,
	          data,
	          5000,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_set_object(
	          property_set,
	          NULL,
	          0x3702,
	          0x0000803f,
	          0x12345678UL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_object(
	          property_set,
	          file.ndb,
	          0x3702,
	          0x0000803f,
	          0x12345678UL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x3702,
	          0x000d,
	          expected_value_data,
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x3701,
	          0x0102,
	          data,
	          16,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 2 );

	/* Test error cases
	 */
	result = libpff_write_property_set_set_object(
	          NULL,
	          NULL,
	          0x3701,
	          0x0000803f,
	          100,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_object(
	          property_set,
	          NULL,
	          0x0000,
	          0x0000803f,
	          100,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_object(
	          property_set,
	          NULL,
	          0xffff,
	          0x0000803f,
	          100,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_object(
	          property_set,
	          NULL,
	          0x3701,
	          0,
	          100,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

/* Tests the stream functions of the property set
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_stream(
     void )
{
	ssize_t write_count = 0;
	size_t data_offset  = 0;

	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	const libpff_write_property_t *property   = NULL;
	uint8_t *data                             = pff_test_write_property_set_data;
	int result                                = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	result = pff_test_write_ltp_file_open_write(
	          &file,
	          NULL,
	          LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_IMMEDIATELY,
	          libpff_write_property_set_message_mirror_properties,
	          LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases: no stream is open
	 */
	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               16,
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

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* Aborting has no effect if no stream is open
	 */
	result = libpff_write_property_set_abort_stream(
	          property_set,
	          file.ndb,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	/* Test error cases of libpff_write_property_set_open_stream
	 */
	result = libpff_write_property_set_open_stream(
	          NULL,
	          file.ndb,
	          0x1000,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          NULL,
	          0x1000,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x0000,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0xffff,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* Value types that are unsupported, of fixed size
	 * or a multi value of elements of variable size
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0001,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0003,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x000d,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0048,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x101f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x1102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	/* The value type of a mirror property must match
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x0037,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	/* Test a stream that fits a heap allocation
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 1 );

	/* Test error cases: a stream is already open
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               100,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 100 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               NULL,
	               0,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               &( data[ 100 ] ),
	               3480,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 3480 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test error cases that do not abort the stream
	 */
	write_count = libpff_write_property_set_write_stream(
	               NULL,
	               data,
	               16,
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

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               NULL,
	               16,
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

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               (size_t) SSIZE_MAX + 1,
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

	/* The value is not set before the stream is closed
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 0 );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x0102,
	          data,
	          3580 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a stream without data
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x001e,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1001,
	          0x001e,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a stream that does not fit a heap allocation
	 * 16000 bytes are stored in 2 data blocks and a data array
	 * The stream replaces a value, that keeps its position
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x001f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	for( data_offset = 0;
	     data_offset < 16000;
	     data_offset += 3200 )
	{
		write_count = libpff_write_property_set_write_stream(
		               property_set,
		               &( data[ data_offset ] ),
		               3200,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 3200 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = pff_test_write_property_set_check_number_of_live_blocks(
		          file.ndb,
		          ( data_offset < 6400 ) ? 0 : 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x0102,
	          data,
	          3580 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x001f,
	          NULL,
	          16000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          0,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "property->entry_type",
	 property->entry_type,
	 0x1000 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 LIBPFF_WRITE_PROPERTY_FLAG_SPILLED );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "property->sub_node_identifier & 0x1f",
	 ( property->sub_node_identifier & 0x1f ),
	 (uint32_t) 0x1f );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "property->transaction",
	 property->transaction );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "property_set->total_value_data_size",
	 property_set->total_value_data_size,
	 (uint64_t) 16000 );

	/* A stream that is aborted is rolled back
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1002,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               20000,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 20000 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          5 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_abort_stream(
	          property_set,
	          file.ndb,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 2 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A stream of a Unicode string with a size that is not a multitude of 2
	 * is rejected when the stream is closed and rolled back
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1002,
	          0x001f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               3,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 3 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 2 );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x001f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               9001,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 9001 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The value that would have been replaced remains
	 */
	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x001f,
	          NULL,
	          16000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A stream of a mirror property is kept in memory and spilled when it is closed
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x0037,
	          0x001f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	for( data_offset = 0;
	     data_offset < 10000;
	     data_offset += 2500 )
	{
		write_count = libpff_write_property_set_write_stream(
		               property_set,
		               &( data[ data_offset ] ),
		               2500,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 2500 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0037,
	          0x001f,
	          data,
	          10000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_get_property_by_index(
	          property_set,
	          2,
	          &property,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property->flags",
	 property->flags,
	 ( LIBPFF_WRITE_PROPERTY_FLAG_SPILLED | LIBPFF_WRITE_PROPERTY_FLAG_MIRRORED ) );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A stream of a mirror property is aborted by the write that exceeds
	 * the mirror value maximum size
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x0e04,
	          0x001f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	for( data_offset = 0;
	     data_offset < 262144;
	     data_offset += 32768 )
	{
		write_count = libpff_write_property_set_write_stream(
		               property_set,
		               &( data[ data_offset ] ),
		               32768,
		               &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "write_count",
		 write_count,
		 (ssize_t) 32768 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               2,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 3 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          6 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A stream of a mirror property of the mirror value maximum size
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x0e04,
	          0x001f,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               262144,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 262144 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0e04,
	          0x001f,
	          data,
	          262144 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          6 + 34 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A value of a mirror property that exceeds the mirror value maximum size
	 * can only be set with a larger maximum size, which is what the library
	 * does for a value it derives from values it retains
	 */
	result = libpff_write_property_set_set_value(
	          property_set,
	          file.ndb,
	          0x0e04,
	          0x001f,
	          data,
	          262146,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_set_value_with_maximum_size(
	          property_set,
	          file.ndb,
	          0x0e04,
	          0x001f,
	          data,
	          262146,
	          262144,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0e04,
	          0x001f,
	          data,
	          262144 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_set_value_with_maximum_size(
	          property_set,
	          file.ndb,
	          0x0e04,
	          0x001f,
	          data,
	          262146,
	          262146,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x0e04,
	          0x001f,
	          data,
	          262146 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          6 + 34 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* An open stream is rolled back if the property set is freed with rollback
	 */
	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1005,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               100000,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 100000 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          6 + 34 + 12 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test the spill policy at write: the stream is kept in memory
	 * up to the retained value maximum size
	 */
	result = libpff_write_property_set_initialize(
	          &property_set,
	          LIBPFF_WRITE_SPILL_AT_WRITE,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1000,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               1048576,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 1048576 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_property_set_close_stream(
	          property_set,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_property_set_check_value(
	          property_set,
	          0x1000,
	          0x0102,
	          data,
	          1048576 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_property_set_open_stream(
	          property_set,
	          file.ndb,
	          0x1001,
	          0x0102,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               1048576,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) 1048576 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	write_count = libpff_write_property_set_write_stream(
	               property_set,
	               data,
	               1,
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

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "property_set->stream_is_open",
	 property_set->stream_is_open,
	 0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "property_set->number_of_properties",
	 property_set->number_of_properties,
	 1 );

	result = pff_test_write_property_set_check_number_of_live_blocks(
	          file.ndb,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	result = libpff_write_property_set_close_stream(
	          NULL,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_abort_stream(
	          NULL,
	          file.ndb,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_discard_stream(
	          NULL,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_property_set_free(
	          &property_set,
	          file.ndb,
	          1,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_ltp_file_close(
	          &file,
	          &error );

	PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the property set with malloc and realloc failing
 * Either a function succeeds or the property set and the blocks are not changed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_property_set_memory_failure(
     void )
{
	pff_test_write_ltp_file_t file;

	libcerror_error_t *error                  = NULL;
	libpff_write_property_set_t *property_set = NULL;
	uint8_t *data                             = pff_test_write_property_set_data;
	ssize_t write_count                       = 0;
	uint64_t number_of_live_blocks            = 0;
	uint16_t entry_type                       = 0;
	int number_of_failures                    = 0;
	int result                                = 0;
	int test_number                           = 0;
	int test_type                             = 0;

	memory_set(
	 &file,
	 0,
	 sizeof( pff_test_write_ltp_file_t ) );

	/* The test types are:
	 * 0: set a value that is spilled with malloc failing
	 * 1: set a value that is spilled with realloc failing
	 * 2: write to and close a stream that is spilled with malloc failing
	 * 3: write to and close a stream that is spilled with realloc failing
	 */
	for( test_type = 0;
	     test_type < 4;
	     test_type++ )
	{
		for( test_number = 0;
		     test_number < 64;
		     test_number++ )
		{
			result = pff_test_write_ltp_file_open_write(
			          &file,
			          NULL,
			          LIBPFF_ENCRYPTION_TYPE_NONE,
			          &error );

			PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_write_property_set_initialize(
			          &property_set,
			          LIBPFF_WRITE_SPILL_IMMEDIATELY,
			          libpff_write_property_set_message_mirror_properties,
			          LIBPFF_WRITE_PROPERTY_SET_NUMBER_OF_MESSAGE_MIRROR_PROPERTIES,
			          &error );

			PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
			 result,
			 error );

			/* The 17th property needs the properties to be resized and the lookup table
			 */
			for( entry_type = 0x1000;
			     entry_type < 0x1010;
			     entry_type++ )
			{
				result = libpff_write_property_set_set_value(
				          property_set,
				          file.ndb,
				          entry_type,
				          0x0102,
				          data,
				          ( entry_type == 0x1008 ) ? 9000 : 100,
				          &error );

				PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
				 result,
				 error );
			}
			if( test_type >= 2 )
			{
				result = libpff_write_property_set_open_stream(
				          property_set,
				          file.ndb,
				          0x2000,
				          0x0102,
				          &error );

				PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
				 result,
				 error );
			}
			if( ( test_type % 2 ) == 0 )
			{
				pff_test_malloc_attempts_before_fail = test_number;
			}
			else
			{
				pff_test_realloc_attempts_before_fail = test_number;
			}
			if( test_type < 2 )
			{
				result = libpff_write_property_set_set_value(
				          property_set,
				          file.ndb,
				          0x0037,
				          0x001f,
				          data,
				          30000,
				          &error );
			}
			else
			{
				write_count = libpff_write_property_set_write_stream(
				               property_set,
				               data,
				               30000,
				               &error );

				result = ( write_count == 30000 ) ? 1 : -1;

				if( result == 1 )
				{
					result = libpff_write_property_set_close_stream(
					          property_set,
					          &error );
				}
			}
			if( ( pff_test_malloc_attempts_before_fail != -1 )
			 || ( pff_test_realloc_attempts_before_fail != -1 ) )
			{
				/* The allocation that should have failed was not reached
				 */
				pff_test_malloc_attempts_before_fail  = -1;
				pff_test_realloc_attempts_before_fail = -1;

				PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
				 result,
				 error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "property_set->number_of_properties",
				 property_set->number_of_properties,
				 17 );

				test_number = 64;
			}
			else
			{
				PFF_TEST_WRITE_PROPERTY_SET_ASSERT_FAILURE(
				 result,
				 error );

				number_of_failures++;

				PFF_TEST_ASSERT_EQUAL_INT(
				 "property_set->number_of_properties",
				 property_set->number_of_properties,
				 16 );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "property_set->stream_is_open",
				 property_set->stream_is_open,
				 0 );

				PFF_TEST_ASSERT_EQUAL_UINT64(
				 "property_set->total_value_data_size",
				 property_set->total_value_data_size,
				 (uint64_t) ( 15 * 100 ) + 9000 );

				if( file.ndb->state == LIBPFF_WRITE_STATE_WRITING )
				{
					result = pff_test_write_property_set_get_number_of_live_blocks(
					          file.ndb,
					          &number_of_live_blocks );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					PFF_TEST_ASSERT_EQUAL_UINT64(
					 "number_of_live_blocks",
					 number_of_live_blocks,
					 (uint64_t) 3 );
				}
			}
			result = libpff_write_property_set_free(
			          &property_set,
			          file.ndb,
			          1,
			          &error );

			PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
			 result,
			 error );

			result = pff_test_write_ltp_file_close(
			          &file,
			          &error );

			PFF_TEST_WRITE_PROPERTY_SET_ASSERT_SUCCESS(
			 result,
			 error );
		}
	}
	/* At least the property and the lookup table are allocated
	 */
	if( number_of_failures < 4 )
	{
		fprintf(
		 stdout,
		 "%s:%d number of failures: %d is too small\n",
		 __FILE__,
		 __LINE__,
		 number_of_failures );

		goto on_error;
	}
	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail  = -1;
	pff_test_realloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( property_set != NULL )
	{
		libpff_write_property_set_free(
		 &property_set,
		 NULL,
		 0,
		 NULL );
	}
	pff_test_write_ltp_file_close(
	 &file,
	 NULL );

	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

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

	if( pff_test_write_property_set_data_initialize() != 1 )
	{
		goto on_error;
	}
	PFF_TEST_RUN(
	 "libpff_write_property_set_initialize",
	 pff_test_write_property_set_initialize );

	PFF_TEST_RUN(
	 "libpff_write_property_set_set_value",
	 pff_test_write_property_set_set_value );

	PFF_TEST_RUN(
	 "libpff_write_property_set_lookup",
	 pff_test_write_property_set_lookup );

	PFF_TEST_RUN(
	 "libpff_write_property_set_spill",
	 pff_test_write_property_set_spill );

	PFF_TEST_RUN(
	 "libpff_write_property_set_mirror",
	 pff_test_write_property_set_mirror );

	PFF_TEST_RUN(
	 "libpff_write_property_set_set_object",
	 pff_test_write_property_set_set_object );

	PFF_TEST_RUN(
	 "libpff_write_property_set_stream",
	 pff_test_write_property_set_stream );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_property_set_memory_failure",
	 pff_test_write_property_set_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	memory_free(
	 pff_test_write_property_set_data );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	if( pff_test_write_property_set_data != NULL )
	{
		memory_free(
		 pff_test_write_property_set_data );
	}
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

