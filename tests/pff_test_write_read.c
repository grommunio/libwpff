/*
 * Library write and read back test program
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

#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_unused.h"
#include "pff_test_write_functions.h"

/* The number of folders that are added, the maximum depth of a folder,
 * the root folder has depth 0, and the number of sub folders of the wide folder
 */
#define PFF_TEST_WRITE_READ_NUMBER_OF_FOLDERS		5000
#define PFF_TEST_WRITE_READ_MAXIMUM_DEPTH		200
#define PFF_TEST_WRITE_READ_NUMBER_OF_WIDE_SUB_FOLDERS	2000

/* The index of the first folder that is added,
 * the folders before are the folders every file contains
 */
#define PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX		4

/* The size of the large value
 */
#define PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE		6000

typedef struct pff_test_write_read_folder pff_test_write_read_folder_t;

struct pff_test_write_read_folder
{
	/* The index of the parent folder
	 */
	int parent_index;

	/* The number of sub folders
	 */
	int number_of_sub_folders;

	/* Value to indicate the folder was read
	 */
	uint8_t was_read;
};

/* The directory to keep the test files in or NULL if the test files should be removed
 */
static const char *pff_test_write_read_output_directory = NULL;

/* The folders
 */
static pff_test_write_read_folder_t pff_test_write_read_folders[ PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX + PFF_TEST_WRITE_READ_NUMBER_OF_FOLDERS ];

static int pff_test_write_read_number_of_folders = 0;

/* Retrieves the name of a folder as an UTF-16 string
 * Which is a name of 255 characters, a name with characters outside
 * the basic multilingual plane or a short ASCII name
 * Returns the number of characters
 */
size_t pff_test_write_read_get_name(
        int folder_index,
        uint16_t *utf16_string )
{
	char string[ 32 ];

	size_t string_index  = 0;
	size_t string_length = 0;
	int print_count      = 0;

	print_count = narrow_string_snprintf(
	               string,
	               sizeof( string ),
	               "Folder %d",
	               folder_index );

	for( string_index = 0;
	     string_index < (size_t) print_count;
	     string_index++ )
	{
		utf16_string[ string_index ] = (uint16_t) string[ string_index ];
	}
	string_length = (size_t) print_count;

	if( ( folder_index % 97 ) == 5 )
	{
		while( string_length < 255 )
		{
			utf16_string[ string_length ] = (uint16_t) ( 'a' + ( string_length % 26 ) );

			string_length++;
		}
	}
	else if( ( folder_index % 7 ) == 3 )
	{
		/* Latin, Cyrillic, CJK, Hebrew and a surrogate pair (U+1F4EC)
		 */
		utf16_string[ string_length++ ] = (uint16_t) ' ';
		utf16_string[ string_length++ ] = 0x00e4;
		utf16_string[ string_length++ ] = 0x00f6;
		utf16_string[ string_length++ ] = 0x00fc;
		utf16_string[ string_length++ ] = 0x00df;
		utf16_string[ string_length++ ] = 0x041f;
		utf16_string[ string_length++ ] = 0x043e;
		utf16_string[ string_length++ ] = 0x0447;
		utf16_string[ string_length++ ] = 0x0442;
		utf16_string[ string_length++ ] = 0x0430;
		utf16_string[ string_length++ ] = 0x65e5;
		utf16_string[ string_length++ ] = 0x672c;
		utf16_string[ string_length++ ] = 0x8a9e;
		utf16_string[ string_length++ ] = 0x05e2;
		utf16_string[ string_length++ ] = 0x05d1;
		utf16_string[ string_length++ ] = 0xd83d;
		utf16_string[ string_length++ ] = 0xdcec;
	}
	return( string_length );
}

/* Retrieves the container class of a folder
 * Returns the container class or NULL if the folder has none
 */
const char *pff_test_write_read_get_container_class(
             int folder_index )
{
	if( folder_index < PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX )
	{
		return( NULL );
	}
	switch( folder_index % 4 )
	{
		case 0:
			return( "IPF.Note" );

		case 1:
			return( "IPF.Contact" );

		case 2:
			return( "" );

		default:
			break;
	}
	return( NULL );
}

/* Adds a sub folder and sets its values
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_add_sub_folder(
     libpff_write_item_t *folder,
     libpff_write_item_t **sub_folder )
{
	uint16_t utf16_string[ 256 ];
	uint8_t utf8_string[ 256 ];
	uint8_t value_data[ PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE ];

	libcerror_error_t *error     = NULL;
	const char *container_class  = NULL;
	size_t string_index          = 0;
	size_t string_length         = 0;
	uint32_t identifier          = 0;
	int folder_index             = 0;
	int parent_folder_index      = 0;
	int result                   = 0;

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

	parent_folder_index = ( identifier == 0x122 ) ? 0 : (int) ( identifier >> 5 ) - 0x400;

	result = libpff_write_folder_add_sub_folder(
	          folder,
	          sub_folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_get_identifier(
	          *sub_folder,
	          &identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	folder_index = (int) ( identifier >> 5 ) - 0x400;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "folder_index",
	 folder_index,
	 pff_test_write_read_number_of_folders );

	pff_test_write_read_folders[ folder_index ].parent_index           = parent_folder_index;
	pff_test_write_read_folders[ folder_index ].number_of_sub_folders  = 0;
	pff_test_write_read_folders[ folder_index ].was_read               = 0;

	pff_test_write_read_folders[ parent_folder_index ].number_of_sub_folders += 1;

	pff_test_write_read_number_of_folders += 1;

	string_length = pff_test_write_read_get_name(
	                 folder_index,
	                 utf16_string );

	if( ( ( folder_index % 2 ) == 0 )
	 && ( utf16_string[ string_length - 1 ] < 0x80 ) )
	{
		/* An ASCII name is set as an UTF-8 string
		 */
		for( string_index = 0;
		     string_index < string_length;
		     string_index++ )
		{
			utf8_string[ string_index ] = (uint8_t) utf16_string[ string_index ];
		}
		result = libpff_write_item_set_entry_value_utf8_string(
		          *sub_folder,
		          0x3001,
		          utf8_string,
		          string_length,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	else
	{
		result = libpff_write_item_set_entry_value_utf16_string(
		          *sub_folder,
		          0x3001,
		          utf16_string,
		          string_length,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	container_class = pff_test_write_read_get_container_class(
	                   folder_index );

	if( container_class != NULL )
	{
		string_length = narrow_string_length(
		                 container_class );

		result = libpff_write_item_set_entry_value_utf8_string(
		          *sub_folder,
		          0x3613,
		          (uint8_t *) container_class,
		          string_length,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	if( ( folder_index % 1000 ) == 7 )
	{
		/* A value that is larger than a heap allocation is stored in a sub node
		 */
		memory_set(
		 value_data,
		 (uint8_t) folder_index,
		 PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE );

		result = libpff_write_item_set_entry_value(
		          *sub_folder,
		          0x7c00,
		          0x0102,
		          value_data,
		          PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE,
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
	return( 0 );
}

/* Reads a folder and its sub folders and compares them with the folders that were written
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_read_folder(
     libpff_item_t *folder,
     int parent_folder_index,
     int *number_of_folders_read )
{
	uint16_t utf16_string[ 256 ];
	uint8_t value_data[ PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE ];

	libcerror_error_t *error    = NULL;
	libpff_item_t *sub_folder   = NULL;
	const char *container_class = NULL;
	size_t string_index         = 0;
	size_t string_length        = 0;
	size_t value_data_size      = 0;
	uint32_t identifier         = 0;
	uint8_t item_type           = 0;
	int expected_number         = 0;
	int folder_index            = 0;
	int number_of_sub_folders   = 0;
	int result                  = 0;
	int sub_folder_index        = 0;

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

	result = libpff_item_get_type(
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
	 LIBPFF_ITEM_TYPE_FOLDER );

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

	if( identifier == 0x2223 )
	{
		/* The search folder
		 */
		PFF_TEST_ASSERT_EQUAL_INT(
		 "parent_folder_index",
		 parent_folder_index,
		 0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_sub_folders",
		 number_of_sub_folders,
		 0 );

		return( 1 );
	}
	folder_index = ( identifier == 0x122 ) ? 0 : (int) ( identifier >> 5 ) - 0x400;

	if( ( folder_index < 0 )
	 || ( folder_index >= pff_test_write_read_number_of_folders ) )
	{
		fprintf(
		 stdout,
		 "Folder: 0x%08" PRIx32 " was not written.\n",
		 identifier );

		goto on_error;
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "was_read",
	 pff_test_write_read_folders[ folder_index ].was_read,
	 0 );

	pff_test_write_read_folders[ folder_index ].was_read = 1;

	*number_of_folders_read += 1;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "parent_folder_index",
	 parent_folder_index,
	 pff_test_write_read_folders[ folder_index ].parent_index );

	/* The root folder has the search folder as an additional sub folder
	 */
	expected_number = pff_test_write_read_folders[ folder_index ].number_of_sub_folders;

	if( folder_index == 0 )
	{
		expected_number += 1;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 expected_number );

	/* Test the name
	 */
	if( folder_index >= PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX )
	{
		string_length = pff_test_write_read_get_name(
		                 folder_index,
		                 utf16_string );

		for( string_index = 0;
		     string_index < string_length;
		     string_index++ )
		{
			value_data[ string_index * 2 ]         = (uint8_t) ( utf16_string[ string_index ] & 0xff );
			value_data[ ( string_index * 2 ) + 1 ] = (uint8_t) ( utf16_string[ string_index ] >> 8 );
		}
		result = pff_test_write_functions_item_has_value(
		          folder,
		          0x3001,
		          0x001f,
		          value_data,
		          string_length * 2 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* Test the container class
	 */
	container_class = pff_test_write_read_get_container_class(
	                   folder_index );

	if( container_class != NULL )
	{
		result = pff_test_write_functions_copy_ascii_to_utf16_stream(
		          container_class,
		          value_data,
		          sizeof( value_data ),
		          &value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_functions_item_has_value(
		          folder,
		          0x3613,
		          0x001f,
		          value_data,
		          value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	else
	{
		result = pff_test_write_functions_item_get_value(
		          folder,
		          0x3613,
		          0x001f,
		          value_data,
		          sizeof( value_data ),
		          &value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );
	}
	/* Test the content count, the content unread count and the sub folders value
	 */
	memory_set(
	 value_data,
	 0,
	 4 );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3602,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3603,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	value_data[ 0 ] = ( expected_number != 0 ) ? 1 : 0;

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x360a,
	          0x000b,
	          value_data,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test the large value
	 */
	if( ( folder_index >= PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX )
	 && ( ( folder_index % 1000 ) == 7 ) )
	{
		memory_set(
		 value_data,
		 (uint8_t) folder_index,
		 PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE );

		result = pff_test_write_functions_item_has_value(
		          folder,
		          0x7c00,
		          0x0102,
		          value_data,
		          PFF_TEST_WRITE_READ_LARGE_VALUE_SIZE );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	for( sub_folder_index = 0;
	     sub_folder_index < number_of_sub_folders;
	     sub_folder_index++ )
	{
		result = libpff_folder_get_sub_folder(
		          folder,
		          sub_folder_index,
		          &sub_folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = pff_test_write_read_read_folder(
		          sub_folder,
		          folder_index,
		          number_of_folders_read );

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
	}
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
	return( 0 );
}

/* Tests writing folders and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_folders_with_encryption_type(
     uint8_t encryption_type,
     const char *name )
{
	char filename[ 1024 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *root_folder       = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *parent      = NULL;
	libpff_write_item_t *sub_folder  = NULL;
	int depth                        = 0;
	int number_of_folders_read       = 0;
	int result                       = 0;
	int sub_folder_index             = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_read_output_directory,
	          name );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	memory_set(
	 pff_test_write_read_folders,
	 0,
	 sizeof( pff_test_write_read_folders ) );

	/* The IPM sub tree and the search root are sub folders of the root folder,
	 * the deleted items folder is a sub folder of the IPM sub tree
	 */
	pff_test_write_read_folders[ 0 ].number_of_sub_folders = 2;
	pff_test_write_read_folders[ 1 ].number_of_sub_folders = 1;
	pff_test_write_read_folders[ 3 ].parent_index          = 1;

	pff_test_write_read_number_of_folders = PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX;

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

	/* A folder of every depth up to the maximum depth, the IPM sub tree has depth 1
	 */
	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &parent,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( depth = 2;
	     depth <= PFF_TEST_WRITE_READ_MAXIMUM_DEPTH;
	     depth++ )
	{
		result = pff_test_write_read_add_sub_folder(
		          parent,
		          &folder );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_item_free(
		          &parent,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		parent = folder;
		folder = NULL;
	}
	/* Test that a folder beyond the maximum depth cannot be added
	 */
	result = libpff_write_folder_add_sub_folder(
	          parent,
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

	result = libpff_write_item_free(
	          &parent,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* A folder with many sub folders, of which the hierarchy table
	 * does not fit a single block
	 */
	result = pff_test_write_read_add_sub_folder(
	          ipm_subtree,
	          &parent );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( sub_folder_index = 0;
	     sub_folder_index < PFF_TEST_WRITE_READ_NUMBER_OF_WIDE_SUB_FOLDERS;
	     sub_folder_index++ )
	{
		result = pff_test_write_read_add_sub_folder(
		          parent,
		          &folder );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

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
	          &parent,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Sub folders of the root folder and of the deleted items folder
	 */
	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
	          &parent,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_read_add_sub_folder(
	          parent,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	          &parent,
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
	          LIBPFF_WRITE_FOLDER_TYPE_DELETED_ITEMS,
	          &parent,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_read_add_sub_folder(
	          parent,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	          &parent,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The remaining folders: folders with 60 sub folders that have 2 sub folders each
	 */
	while( pff_test_write_read_number_of_folders < ( PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX + PFF_TEST_WRITE_READ_NUMBER_OF_FOLDERS ) )
	{
		result = pff_test_write_read_add_sub_folder(
		          ipm_subtree,
		          &parent );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		for( sub_folder_index = 0;
		     ( sub_folder_index < 180 )
		  && ( pff_test_write_read_number_of_folders < ( PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX + PFF_TEST_WRITE_READ_NUMBER_OF_FOLDERS ) );
		     sub_folder_index++ )
		{
			if( ( sub_folder_index % 3 ) == 0 )
			{
				if( folder != NULL )
				{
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
				result = pff_test_write_read_add_sub_folder(
				          parent,
				          &folder );
			}
			else
			{
				result = pff_test_write_read_add_sub_folder(
				          folder,
				          &sub_folder );
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			if( sub_folder != NULL )
			{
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
			}
		}
		if( folder != NULL )
		{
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
		          &parent,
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

	/* Read the folders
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

	result = pff_test_write_read_read_folder(
	          root_folder,
	          0,
	          &number_of_folders_read );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_folders_read",
	 number_of_folders_read,
	 PFF_TEST_WRITE_READ_FIRST_FOLDER_INDEX + PFF_TEST_WRITE_READ_NUMBER_OF_FOLDERS );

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

	if( pff_test_write_read_output_directory == NULL )
	{
		remove(
		 filename );
	}
	return( 1 );

on_error:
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
	if( parent != NULL )
	{
		libpff_write_item_free(
		 &parent,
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

/* Tests writing folders without encryption and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_folders_none(
     void )
{
	return( pff_test_write_read_folders_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE,
	         "pff_test_write_read.folders.none.pst" ) );
}

/* Tests writing folders with compressible encryption and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_folders_compressible(
     void )
{
	return( pff_test_write_read_folders_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	         "pff_test_write_read.folders.compressible.pst" ) );
}

/* Tests writing folders without a display name and folders with an empty
 * container class directly below the IPM sub tree and reading them
 * In the hierarchy table such a value is a cell that exists and
 * has no data, also see [MS-PST] 2.3.4.4.1
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_unnamed_folders(
     void )
{
	char filename[ 1024 ];
	uint8_t value_data[ 32 ];
	uint32_t identifiers[ 4 ];

	libcerror_error_t *error          = NULL;
	libpff_file_t *file               = NULL;
	libpff_item_t *item               = NULL;
	libpff_write_item_t *folders[ 4 ] = { NULL, NULL, NULL, NULL };
	libpff_write_item_t *ipm_subtree  = NULL;
	size_t value_data_size            = 0;
	int folder_index                  = 0;
	int number_of_sub_folders         = 0;
	int result                        = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_read_output_directory,
	          "pff_test_write_read.unnamed.pst" );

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

	/* Folder 0 has no display name set, the display name of folder 1 is
	 * replaced by an empty one, folder 2 has an empty container class
	 * and folder 3 is a sub folder of folder 0
	 */
	for( folder_index = 0;
	     folder_index < 4;
	     folder_index++ )
	{
		result = libpff_write_folder_add_sub_folder(
		          ( folder_index == 3 ) ? folders[ 0 ] : ipm_subtree,
		          &( folders[ folder_index ] ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_get_identifier(
		          folders[ folder_index ],
		          &( identifiers[ folder_index ] ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( folder_index == 0 )
		{
			continue;
		}
		result = libpff_write_item_set_entry_value_utf8_string(
		          folders[ folder_index ],
		          0x3001,
		          (uint8_t *) "Named",
		          5,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( folder_index == 3 )
		{
			continue;
		}
		result = libpff_write_item_set_entry_value_utf8_string(
		          folders[ folder_index ],
		          ( folder_index == 1 ) ? 0x3001 : 0x3613,
		          (uint8_t *) "",
		          0,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	for( folder_index = 0;
	     folder_index < 4;
	     folder_index++ )
	{
		result = libpff_write_item_free(
		          &( folders[ folder_index ] ),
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

	/* Read the folders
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

	result = libpff_folder_get_number_of_sub_folders(
	          item,
	          &number_of_sub_folders,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The deleted items folder and the folders 0, 1 and 2
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 4 );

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

	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          "Named",
	          value_data,
	          sizeof( value_data ),
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( folder_index = 0;
	     folder_index < 4;
	     folder_index++ )
	{
		result = libpff_file_get_item_by_identifier(
		          file,
		          identifiers[ folder_index ],
		          &item,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = pff_test_write_functions_item_has_value(
		          item,
		          0x3001,
		          0x001f,
		          value_data,
		          ( folder_index < 2 ) ? 0 : value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_functions_item_has_value(
		          item,
		          0x3613,
		          0x001f,
		          value_data,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 ( folder_index == 2 ) ? 1 : 0 );

		result = libpff_folder_get_number_of_sub_folders(
		          item,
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
		 ( folder_index == 0 ) ? 1 : 0 );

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

	if( pff_test_write_read_output_directory == NULL )
	{
		remove(
		 filename );
	}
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
	for( folder_index = 0;
	     folder_index < 4;
	     folder_index++ )
	{
		if( folders[ folder_index ] != NULL )
		{
			libpff_write_item_free(
			 &( folders[ folder_index ] ),
			 NULL );
		}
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

/* The number of messages that are added, every third message is freed
 * without being committed, the number of value types and
 * the number of messages that are kept open
 */
#define PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES			120
#define PFF_TEST_WRITE_READ_NUMBER_OF_VALUE_TYPES		25
#define PFF_TEST_WRITE_READ_NUMBER_OF_OPEN_MESSAGES		3

/* The entry types of the values of a message: the index of the message and
 * the first of the values of every value type, and the first of the additional
 * values of a recipient
 */
#define PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX			0x4001
#define PFF_TEST_WRITE_READ_ENTRY_TYPE_FIRST_VALUE		0x4100
#define PFF_TEST_WRITE_READ_ENTRY_TYPE_FIRST_RECIPIENT_VALUE	0x5000

/* The number of additional values of the recipients of the message
 * with the largest number of recipients
 */
#define PFF_TEST_WRITE_READ_NUMBER_OF_RECIPIENT_VALUES		40

/* The size of the buffers of the values
 */
#define PFF_TEST_WRITE_READ_VALUE_BUFFER_SIZE			65536

/* The value types that can be written, without the object value type
 */
static const uint16_t pff_test_write_read_value_types[ PFF_TEST_WRITE_READ_NUMBER_OF_VALUE_TYPES ] = {
	0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x000b, 0x0014, 0x001e, 0x001f,
	0x0040, 0x0048, 0x0102, 0x1002, 0x1003, 0x1004, 0x1005, 0x1006, 0x1007, 0x1014,
	0x101e, 0x101f, 0x1040, 0x1048, 0x1102 };

/* The GUID of the common property set (PSETID_Common) and of
 * the public strings property set (PS_PUBLIC_STRINGS)
 */
static const uint8_t pff_test_write_read_common_guid[ 16 ] = {
	0x08, 0x20, 0x06, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

static const uint8_t pff_test_write_read_public_strings_guid[ 16 ] = {
	0x29, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

static uint8_t pff_test_write_read_value_data[ PFF_TEST_WRITE_READ_VALUE_BUFFER_SIZE ];

static uint8_t pff_test_write_read_read_value_data[ PFF_TEST_WRITE_READ_VALUE_BUFFER_SIZE ];

/* The entry types of the named properties
 */
static uint32_t pff_test_write_read_named_entry_types[ 2 ] = { 0, 0 };

/* The name of the named property with a string name in UTF-8 with
 * end-of-string character: U+041d U+043e U+043c U+0435 U+0440, a name
 * that does not contain zero bytes in UTF-16
 */
static const uint8_t pff_test_write_read_property_name[ 11 ] = {
	0xd0, 0x9d, 0xd0, 0xbe, 0xd0, 0xbc, 0xd0, 0xb5, 0xd1, 0x80, 0 };

/* Value to indicate per message that it was read
 */
static uint8_t pff_test_write_read_message_was_read[ PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES ];

/* Retrieves the number of recipients of a message
 */
int pff_test_write_read_get_number_of_recipients(
     int message_index )
{
	if( message_index == 7 )
	{
		return( 500 );
	}
	if( message_index == 13 )
	{
		return( 5000 );
	}
	return( message_index % 4 );
}

/* Creates the value data of a value from a seed
 * The size class determines the size of the value data of a value type
 * that has no fixed size: 0 for no value data, which for a multi value of
 * elements of variable size is the number of elements, 1 for a single element,
 * 2 for 40 bytes, 3 and 4 for the largest size that is stored in the heap
 * and the first that is not, 5 for more than a block and 6 for 20000 bytes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_get_value_data(
     uint32_t seed,
     uint16_t value_type,
     int size_class,
     uint8_t *value_data,
     size_t *value_data_size )
{
	static const size_t class_sizes[ 7 ] = { 0, 1, 40, 3580, 3581, 8200, 20000 };
	size_t data_offset                   = 0;
	size_t data_size                     = 0;
	size_t element_index                 = 0;
	size_t element_size                  = 0;
	size_t header_size                   = 0;
	size_t number_of_elements            = 0;
	uint32_t state                       = 0;
	int has_no_elements                  = 0;
	int is_text                          = 0;

	if( ( size_class < 0 )
	 || ( size_class > 6 ) )
	{
		return( 0 );
	}
	switch( value_type )
	{
		case 0x000b:
			element_size = 1;
			data_size    = 1;
			break;

		case 0x0002:
			element_size = 2;
			data_size    = 2;
			break;

		case 0x0003:
		case 0x0004:
			element_size = 4;
			data_size    = 4;
			break;

		case 0x0005:
		case 0x0006:
		case 0x0007:
		case 0x0014:
		case 0x0040:
			element_size = 8;
			data_size    = 8;
			break;

		case 0x0048:
			element_size = 16;
			data_size    = 16;
			break;

		case 0x001e:
			is_text      = 1;
			element_size = 1;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x001f:
			is_text      = 1;
			element_size = 2;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x0102:
			element_size = 1;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x1002:
			element_size = 2;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x1003:
		case 0x1004:
			element_size = 4;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x1005:
		case 0x1006:
		case 0x1007:
		case 0x1014:
		case 0x1040:
			element_size = 8;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x1048:
			element_size = 16;
			data_size    = class_sizes[ size_class ];
			break;

		case 0x101e:
		case 0x101f:
		case 0x1102:
			/* The number of elements, the offsets of the elements and the elements,
			 * the first element has no size
			 * Without elements the value data consists of the number of elements
			 */
			is_text            = ( value_type != 0x1102 );
			element_size       = 1;
			data_size          = class_sizes[ size_class ];
			number_of_elements = 0;

			if( data_size == 0 )
			{
				has_no_elements = 1;
				data_size       = 4;
			}
			else
			{
				number_of_elements = 3;
				header_size        = 4 + ( 4 * number_of_elements );

				if( data_size < ( header_size + 4 ) )
				{
					data_size = header_size + 4;
				}
				element_size = ( ( data_size - header_size ) / 4 ) * 2;
				data_size    = header_size + ( 2 * element_size );
			}
			break;

		default:
			return( 0 );
	}
	if( number_of_elements == 0 )
	{
		/* The size is a multitude of the element size and at least a single element
		 * unless the value has no data
		 */
		if( ( data_size > 0 )
		 && ( data_size < element_size ) )
		{
			data_size = element_size;
		}
		data_size -= data_size % element_size;
	}
	if( data_size > PFF_TEST_WRITE_READ_VALUE_BUFFER_SIZE )
	{
		return( 0 );
	}
	state = ( seed * 2654435761UL ) + 0x9e3779b9UL + value_type;

	for( data_offset = 0;
	     data_offset < data_size;
	     data_offset++ )
	{
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;

		if( is_text == 0 )
		{
			value_data[ data_offset ] = (uint8_t) ( state >> 8 );
		}
		else if( ( value_type == 0x001e )
		      || ( value_type == 0x101e )
		      || ( ( data_offset % 2 ) == 0 ) )
		{
			value_data[ data_offset ] = (uint8_t) ( 'a' + ( ( state >> 8 ) % 26 ) );
		}
		else
		{
			value_data[ data_offset ] = 0;
		}
	}
	if( value_type == 0x000b )
	{
		value_data[ 0 ] &= 0x01;
	}
	else if( ( value_type == 0x0040 )
	      || ( value_type == 0x1040 ) )
	{
		/* A date and time in the years 1829 up to 2057
		 */
		for( data_offset = 7;
		     data_offset < data_size;
		     data_offset += 8 )
		{
			value_data[ data_offset ] = 0x01;
		}
	}
	if( has_no_elements != 0 )
	{
		value_data[ 0 ] = 0;
		value_data[ 1 ] = 0;
		value_data[ 2 ] = 0;
		value_data[ 3 ] = 0;
	}
	if( number_of_elements != 0 )
	{
		value_data[ 0 ] = (uint8_t) number_of_elements;
		value_data[ 1 ] = 0;
		value_data[ 2 ] = 0;
		value_data[ 3 ] = 0;

		data_offset = header_size;

		for( element_index = 0;
		     element_index < number_of_elements;
		     element_index++ )
		{
			value_data[ 4 + ( element_index * 4 ) ]     = (uint8_t) ( data_offset & 0xff );
			value_data[ 4 + ( element_index * 4 ) + 1 ] = (uint8_t) ( ( data_offset >> 8 ) & 0xff );
			value_data[ 4 + ( element_index * 4 ) + 2 ] = 0;
			value_data[ 4 + ( element_index * 4 ) + 3 ] = 0;

			if( element_index > 0 )
			{
				data_offset += element_size;
			}
		}
	}
	*value_data_size = data_size;

	return( 1 );
}

/* Retrieves a value of a message
 * Value 0 is the index of the message, the values 1 up to 25 are a value
 * of every value type, 30 and 31 the values of the named properties,
 * 32 the message flags, 33 the subject and 34 the body of every fifth message,
 * which has one of 4 sizes
 * Returns 1 if successful, 0 if the message has no such value or -1 on error
 */
int pff_test_write_read_get_message_value(
     int message_index,
     int value_index,
     uint32_t *entry_type,
     uint32_t *value_type,
     uint8_t *value_data,
     size_t *value_data_size )
{
	size_t body_size   = 0;
	size_t data_offset = 0;
	int result         = 0;

	if( value_index == 0 )
	{
		*entry_type      = PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX;
		*value_type      = 0x0003;
		*value_data_size = 4;

		value_data[ 0 ] = (uint8_t) ( message_index & 0xff );
		value_data[ 1 ] = (uint8_t) ( ( message_index >> 8 ) & 0xff );
		value_data[ 2 ] = 0;
		value_data[ 3 ] = 0;

		return( 1 );
	}
	if( value_index <= PFF_TEST_WRITE_READ_NUMBER_OF_VALUE_TYPES )
	{
		*entry_type = (uint32_t) ( PFF_TEST_WRITE_READ_ENTRY_TYPE_FIRST_VALUE + value_index );
		*value_type = pff_test_write_read_value_types[ value_index - 1 ];

		result = pff_test_write_read_get_value_data(
		          (uint32_t) ( ( message_index << 8 ) | value_index ),
		          (uint16_t) *value_type,
		          ( message_index + value_index ) % 7,
		          value_data,
		          value_data_size );

		return( ( result == 1 ) ? 1 : -1 );
	}
	switch( value_index )
	{
		case 30:
			*entry_type = pff_test_write_read_named_entry_types[ 0 ];
			*value_type = 0x0003;

			result = pff_test_write_read_get_value_data(
			          (uint32_t) ( ( message_index << 8 ) | value_index ),
			          0x0003,
			          1,
			          value_data,
			          value_data_size );

			return( ( result == 1 ) ? 1 : -1 );

		case 31:
			*entry_type = pff_test_write_read_named_entry_types[ 1 ];
			*value_type = 0x001f;

			result = pff_test_write_read_get_value_data(
			          (uint32_t) ( ( message_index << 8 ) | value_index ),
			          0x001f,
			          2 + ( message_index % 3 ),
			          value_data,
			          value_data_size );

			return( ( result == 1 ) ? 1 : -1 );

		case 32:
			/* The read flag
			 */
			*entry_type      = 0x0e07;
			*value_type      = 0x0003;
			*value_data_size = 4;

			value_data[ 0 ] = (uint8_t) ( message_index % 2 );
			value_data[ 1 ] = 0;
			value_data[ 2 ] = 0;
			value_data[ 3 ] = 0;

			return( 1 );

		case 33:
			/* The subject: empty, short, with marker or 1023 characters with marker,
			 * the largest string the Inbox Repair Tool accepts in a contents table,
			 * also see [MS-PST] 2.5.3.1.1
			 */
			*entry_type = 0x0037;
			*value_type = 0x001f;

			switch( message_index % 4 )
			{
				case 0:
					*value_data_size = 0;
					break;

				case 1:
					result = pff_test_write_read_get_value_data(
					          (uint32_t) message_index,
					          0x001f,
					          2,
					          value_data,
					          value_data_size );

					if( result != 1 )
					{
						return( -1 );
					}
					break;

				default:
					result = pff_test_write_read_get_value_data(
					          (uint32_t) message_index,
					          0x001f,
					          2,
					          value_data,
					          value_data_size );

					if( result != 1 )
					{
						return( -1 );
					}
					if( ( message_index % 4 ) == 3 )
					{
						for( data_offset = *value_data_size;
						     data_offset < 2046;
						     data_offset += 2 )
						{
							value_data[ data_offset ]     = (uint8_t) ( 'A' + ( ( data_offset / 2 ) % 26 ) );
							value_data[ data_offset + 1 ] = 0;
						}
						*value_data_size = 2046;
					}
					value_data[ 0 ] = 0x01;
					value_data[ 1 ] = 0x00;
					value_data[ 2 ] = 0x01;
					value_data[ 3 ] = 0x00;

					break;
			}
			return( 1 );

		case 34:
			if( ( message_index % 5 ) != 0 )
			{
				return( 0 );
			}
			*entry_type = 0x1000;
			*value_type = 0x001f;

			result = pff_test_write_read_get_value_data(
			          (uint32_t) message_index,
			          0x001f,
			          6,
			          value_data,
			          value_data_size );

			if( result != 1 )
			{
				return( -1 );
			}
			/* The size of the body: 50000 bytes, a few characters,
			 * the 255 characters of a body prefix or 1000 characters of
			 * which number 255 and 256 are a surrogate pair, the body
			 * prefix of which has 254 characters
			 */
			switch( ( message_index / 5 ) % 4 )
			{
				case 0:
					body_size = 50000;
					break;

				case 1:
					body_size = *value_data_size;
					break;

				case 2:
					body_size = 510;
					break;

				default:
					body_size = 2000;
					break;
			}
			for( data_offset = *value_data_size;
			     data_offset < body_size;
			     data_offset += 2 )
			{
				value_data[ data_offset ]     = (uint8_t) ( '0' + ( ( data_offset / 2 ) % 10 ) );
				value_data[ data_offset + 1 ] = 0;
			}
			if( body_size == 2000 )
			{
				value_data[ 508 ] = 0x3d;
				value_data[ 509 ] = 0xd8;
				value_data[ 510 ] = 0x00;
				value_data[ 511 ] = 0xde;
			}
			*value_data_size = body_size;

			return( 1 );

		default:
			break;
	}
	return( 0 );
}

/* Retrieves a value of a recipient
 * Value 0 is the display name, 1 the recipient type, 2 the address type and
 * 3 the email address, the recipients of message 13 have 40 more values and
 * a recipient of message 7 a value that is not stored in the heap
 * Returns 1 if successful, 0 if the recipient has no such value or -1 on error
 */
int pff_test_write_read_get_recipient_value(
     int message_index,
     int recipient_index,
     int value_index,
     uint32_t *entry_type,
     uint32_t *value_type,
     uint8_t *value_data,
     size_t *value_data_size )
{
	char string[ 64 ];

	size_t string_index = 0;
	int print_count     = 0;
	int result          = 0;

	switch( value_index )
	{
		case 0:
		case 3:
			if( value_index == 0 )
			{
				*entry_type = 0x3001;

				print_count = narrow_string_snprintf(
				               string,
				               sizeof( string ),
				               "Recipient %d of %d",
				               recipient_index,
				               message_index );
			}
			else
			{
				*entry_type = 0x3003;

				print_count = narrow_string_snprintf(
				               string,
				               sizeof( string ),
				               "recipient%d@message%d.example.com",
				               recipient_index,
				               message_index );
			}
			if( ( print_count <= 0 )
			 || ( (size_t) print_count >= sizeof( string ) ) )
			{
				return( -1 );
			}
			*value_type = 0x001f;

			for( string_index = 0;
			     string_index < (size_t) print_count;
			     string_index++ )
			{
				value_data[ string_index * 2 ]         = (uint8_t) string[ string_index ];
				value_data[ ( string_index * 2 ) + 1 ] = 0;
			}
			*value_data_size = (size_t) print_count * 2;

			return( 1 );

		case 1:
			/* To, cc or bcc
			 */
			*entry_type      = 0x0c15;
			*value_type      = 0x0003;
			*value_data_size = 4;

			value_data[ 0 ] = (uint8_t) ( 1 + ( recipient_index % 3 ) );
			value_data[ 1 ] = 0;
			value_data[ 2 ] = 0;
			value_data[ 3 ] = 0;

			return( 1 );

		case 2:
			*entry_type      = 0x3002;
			*value_type      = 0x001f;
			*value_data_size = 8;

			value_data[ 0 ] = (uint8_t) 'S';
			value_data[ 1 ] = 0;
			value_data[ 2 ] = (uint8_t) 'M';
			value_data[ 3 ] = 0;
			value_data[ 4 ] = (uint8_t) 'T';
			value_data[ 5 ] = 0;
			value_data[ 6 ] = (uint8_t) 'P';
			value_data[ 7 ] = 0;

			return( 1 );

		default:
			break;
	}
	if( ( message_index == 13 )
	 && ( value_index < ( 4 + PFF_TEST_WRITE_READ_NUMBER_OF_RECIPIENT_VALUES ) ) )
	{
		/* Every fourth of the additional values is missing
		 */
		if( ( ( recipient_index + value_index ) % 4 ) == 3 )
		{
			return( 0 );
		}
		*entry_type = (uint32_t) ( PFF_TEST_WRITE_READ_ENTRY_TYPE_FIRST_RECIPIENT_VALUE + value_index );
		*value_type = pff_test_write_read_value_types[ value_index % PFF_TEST_WRITE_READ_NUMBER_OF_VALUE_TYPES ];

		/* A value of a recipient is a cell of the recipient table, the 32-bit
		 * floating point value type cannot be that of a column
		 */
		if( *value_type == 0x0004 )
		{
			*value_type = 0x0003;
		}

		result = pff_test_write_read_get_value_data(
		          (uint32_t) ( ( recipient_index << 8 ) | value_index ),
		          (uint16_t) *value_type,
		          ( recipient_index + value_index ) % 3,
		          value_data,
		          value_data_size );

		return( ( result == 1 ) ? 1 : -1 );
	}
	if( ( message_index == 7 )
	 && ( value_index == 4 )
	 && ( ( recipient_index % 100 ) == 17 ) )
	{
		*entry_type = PFF_TEST_WRITE_READ_ENTRY_TYPE_FIRST_RECIPIENT_VALUE;
		*value_type = 0x0102;

		result = pff_test_write_read_get_value_data(
		          (uint32_t) recipient_index,
		          0x0102,
		          4 + ( ( recipient_index / 100 ) % 3 ),
		          value_data,
		          value_data_size );

		return( ( result == 1 ) ? 1 : -1 );
	}
	return( 0 );
}

/* Adds a message with its values and recipients to a folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_add_message(
     libpff_write_item_t *folder,
     int message_index,
     libpff_write_item_t **message )
{
	uint8_t status_data[ 4 ];

	libcerror_error_t *error       = NULL;
	libpff_write_item_t *recipient = NULL;
	size_t data_offset             = 0;
	size_t value_data_size         = 0;
	size_t write_size              = 0;
	ssize_t write_count            = 0;
	uint32_t entry_type            = 0;
	uint32_t value_type            = 0;
	int number_of_recipients       = 0;
	int recipient_index            = 0;
	int result                     = 0;
	int value_index                = 0;
	int value_result               = 0;

	result = libpff_write_folder_add_message(
	          folder,
	          message,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	for( value_index = 0;
	     value_index < 35;
	     value_index++ )
	{
		value_result = pff_test_write_read_get_message_value(
		                message_index,
		                value_index,
		                &entry_type,
		                &value_type,
		                pff_test_write_read_value_data,
		                &value_data_size );

		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "value_result",
		 value_result,
		 -1 );

		if( value_result == 0 )
		{
			continue;
		}
		if( ( entry_type == 0x1000 )
		 && ( ( message_index % 10 ) == 0 ) )
		{
			/* The body of every tenth message is written as a stream
			 * in parts of 300 bytes
			 */
			result = libpff_write_item_open_entry_value_stream(
			          *message,
			          entry_type,
			          value_type,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			for( data_offset = 0;
			     data_offset < value_data_size;
			     data_offset += write_size )
			{
				write_size = value_data_size - data_offset;

				if( write_size > 300 )
				{
					write_size = 300;
				}
				write_count = libpff_write_item_write_entry_value_buffer(
				               *message,
				               &( pff_test_write_read_value_data[ data_offset ] ),
				               write_size,
				               &error );

				PFF_TEST_ASSERT_EQUAL_SSIZE(
				 "write_count",
				 write_count,
				 (ssize_t) write_size );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );
			}
			result = libpff_write_item_close_entry_value_stream(
			          *message,
			          &error );
		}
		else
		{
			result = libpff_write_item_set_entry_value(
			          *message,
			          entry_type,
			          value_type,
			          pff_test_write_read_value_data,
			          value_data_size,
			          &error );
		}
		if( result != 1 )
		{
			fprintf(
			 stdout,
			 "Unable to set value: %d 0x%04" PRIx32 " 0x%04" PRIx32 " of size: %" PRIzd " of message: %d.\n",
			 value_index,
			 entry_type,
			 value_type,
			 value_data_size,
			 message_index );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* The body prefix is maintained by the library
	 */
	result = libpff_write_item_set_entry_value_utf8_string(
	          *message,
	          0x6619,
	          (uint8_t *) "Start",
	          5,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The message status is a value of the row of the message in the contents table,
	 * the display bcc value is maintained by the library
	 */
	status_data[ 0 ] = (uint8_t) message_index;
	status_data[ 1 ] = 0;
	status_data[ 2 ] = 0;
	status_data[ 3 ] = 0;

	result = libpff_write_item_set_entry_value(
	          *message,
	          0x0e17,
	          0x0003,
	          status_data,
	          4,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_item_set_entry_value_utf8_string(
	          *message,
	          0x0e02,
	          (uint8_t *) "Nobody",
	          6,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( ( message_index % 6 ) == 4 )
	{
		result = libpff_write_message_set_associated(
		          *message,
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
	number_of_recipients = pff_test_write_read_get_number_of_recipients(
	                        message_index );

	for( recipient_index = 0;
	     recipient_index < number_of_recipients;
	     recipient_index++ )
	{
		result = libpff_write_message_add_recipient(
		          *message,
		          &recipient,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		for( value_index = 0;
		     value_index < ( 4 + PFF_TEST_WRITE_READ_NUMBER_OF_RECIPIENT_VALUES );
		     value_index++ )
		{
			value_result = pff_test_write_read_get_recipient_value(
			                message_index,
			                recipient_index,
			                value_index,
			                &entry_type,
			                &value_type,
			                pff_test_write_read_value_data,
			                &value_data_size );

			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "value_result",
			 value_result,
			 -1 );

			if( value_result == 0 )
			{
				continue;
			}
			result = libpff_write_item_set_entry_value(
			          recipient,
			          entry_type,
			          value_type,
			          pff_test_write_read_value_data,
			          value_data_size,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		/* Every seventh recipient of a message with many recipients is
		 * freed without being committed
		 */
		if( ( number_of_recipients < 100 )
		 || ( ( recipient_index % 7 ) != 6 ) )
		{
			result = libpff_write_item_commit(
			          recipient,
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
		          &recipient,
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
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
		 NULL );
	}
	if( *message != NULL )
	{
		libpff_write_item_free(
		 message,
		 NULL );
	}
	return( 0 );
}

/* The value data of an extended ASCII string as it is stored: as an Unicode string
 */
static uint8_t pff_test_write_read_string_value_data[ PFF_TEST_WRITE_READ_VALUE_BUFFER_SIZE * 2 ];

/* Compares a value of a record set with the value that was written
 * A value of the value type extended ASCII string (0x001e) or multi value
 * extended ASCII string (0x101e) is stored as an Unicode string (0x001f, 0x101f),
 * the strings of the test consist of ASCII characters
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_compare_value(
     libpff_record_set_t *record_set,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t *value_data,
     size_t value_data_size )
{
	uint8_t property_name[ 16 ];

	libcerror_error_t *error                            = NULL;
	libpff_name_to_id_map_entry_t *name_to_id_map_entry = NULL;
	libpff_record_entry_t *record_entry                 = NULL;
	size_t data_offset                                  = 0;
	size_t data_size                                    = 0;
	size_t header_size                                  = 0;
	size_t string_data_size                             = 0;
	uint32_t element_offset                             = 0;
	int result                                          = 0;

	if( ( value_type == 0x001e )
	 || ( value_type == 0x101e ) )
	{
		if( ( value_type == 0x101e )
		 && ( value_data_size >= 4 ) )
		{
			/* The number of elements and the offsets of the elements
			 */
			header_size = 4 + ( (size_t) value_data[ 0 ] * 4 );

			pff_test_write_read_string_value_data[ 0 ] = value_data[ 0 ];
			pff_test_write_read_string_value_data[ 1 ] = 0;
			pff_test_write_read_string_value_data[ 2 ] = 0;
			pff_test_write_read_string_value_data[ 3 ] = 0;

			for( data_offset = 4;
			     data_offset < header_size;
			     data_offset += 4 )
			{
				element_offset  = (uint32_t) value_data[ data_offset ] | ( (uint32_t) value_data[ data_offset + 1 ] << 8 );
				element_offset  = (uint32_t) header_size + ( ( element_offset - (uint32_t) header_size ) * 2 );

				pff_test_write_read_string_value_data[ data_offset ]     = (uint8_t) ( element_offset & 0xff );
				pff_test_write_read_string_value_data[ data_offset + 1 ] = (uint8_t) ( ( element_offset >> 8 ) & 0xff );
				pff_test_write_read_string_value_data[ data_offset + 2 ] = (uint8_t) ( ( element_offset >> 16 ) & 0xff );
				pff_test_write_read_string_value_data[ data_offset + 3 ] = 0;
			}
		}
		string_data_size = header_size;

		for( data_offset = header_size;
		     data_offset < value_data_size;
		     data_offset++ )
		{
			pff_test_write_read_string_value_data[ string_data_size++ ] = value_data[ data_offset ];
			pff_test_write_read_string_value_data[ string_data_size++ ] = 0;
		}
		value_type     += 1;
		value_data      = pff_test_write_read_string_value_data;
		value_data_size = string_data_size;
	}

	/* The entry type of a named property is that of the file,
	 * not the number of its name
	 */
	result = libpff_record_set_get_entry_by_type(
	          record_set,
	          entry_type,
	          value_type,
	          &record_entry,
	          ( entry_type >= 0x8000 ) ? LIBPFF_ENTRY_VALUE_FLAG_IGNORE_NAME_TO_ID_MAP : 0,
	          &error );

	if( result != 1 )
	{
		fprintf(
		 stdout,
		 "Missing value: 0x%04" PRIx32 " 0x%04" PRIx32 ".\n",
		 entry_type,
		 value_type );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_record_entry_get_data_size(
	          record_entry,
	          &data_size,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( data_size != value_data_size )
	{
		fprintf(
		 stdout,
		 "Mismatch in size of value: 0x%04" PRIx32 " 0x%04" PRIx32 ".\n",
		 entry_type,
		 value_type );
	}
	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "data_size",
	 data_size,
	 value_data_size );

	if( data_size > 0 )
	{
		if( data_size > PFF_TEST_WRITE_READ_VALUE_BUFFER_SIZE )
		{
			fprintf(
			 stdout,
			 "Size of value: 0x%04" PRIx32 " 0x%04" PRIx32 " exceeds maximum.\n",
			 entry_type,
			 value_type );

			goto on_error;
		}

		result = libpff_record_entry_get_data(
		          record_entry,
		          pff_test_write_read_read_value_data,
		          data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = memory_compare(
		          pff_test_write_read_read_value_data,
		          value_data,
		          data_size );

		if( result != 0 )
		{
			fprintf(
			 stdout,
			 "Mismatch in data of value: 0x%04" PRIx32 " 0x%04" PRIx32 ".\n",
			 entry_type,
			 value_type );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );
	}
	if( entry_type == pff_test_write_read_named_entry_types[ 1 ] )
	{
		/* The name of the named property
		 */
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

		result = libpff_name_to_id_map_entry_get_utf8_string(
		          name_to_id_map_entry,
		          property_name,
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
		          property_name,
		          pff_test_write_read_property_name,
		          11 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );
	}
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
	return( 0 );
}

/* Reads a message and compares its values and those of its recipients
 * with the values that were written
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_read_message(
     const char *filename,
     libpff_item_t *message,
     int folder_number,
     uint8_t is_associated,
     uint32_t *message_flags )
{
	uint8_t display_data[ 128 ];
	uint8_t value_data[ 16 ];

	libcerror_error_t *error            = NULL;
	libpff_item_t *recipients           = NULL;
	libpff_record_entry_t *record_entry = NULL;
	libpff_record_set_t *record_set     = NULL;
	size_t data_offset                  = 0;
	size_t display_data_size            = 0;
	size_t value_data_size              = 0;
	uint64_t expected_message_size      = 0;
	uint64_t values_size                = 0;
	uint32_t entry_type                 = 0;
	uint32_t message_identifier         = 0;
	uint32_t message_size               = 0;
	uint32_t value_type                 = 0;
	int entry_index                     = 0;
	int expected_number_of_entries      = 0;
	int message_index                   = 0;
	int number_of_entries               = 0;
	int number_of_recipients            = 0;
	int number_of_record_sets           = 0;
	int recipient_index                 = 0;
	int record_set_index                = 0;
	int result                          = 0;
	int value_index                     = 0;
	int value_result                    = 0;

	result = pff_test_write_functions_item_get_value(
	          message,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          0x0003,
	          value_data,
	          4,
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	message_index = (int) value_data[ 0 ] | ( (int) value_data[ 1 ] << 8 );

	PFF_TEST_ASSERT_LESS_THAN_INT(
	 "message_index",
	 message_index,
	 PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES );

	/* Every third message was freed without being committed
	 */
	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "message_index % 3",
	 message_index % 3,
	 2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "folder_number",
	 folder_number,
	 message_index % 2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "is_associated",
	 (int) is_associated,
	 (int) ( ( message_index % 6 ) == 4 ) );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "was_read",
	 pff_test_write_read_message_was_read[ message_index ],
	 0 );

	pff_test_write_read_message_was_read[ message_index ] = 1;

	result = libpff_item_get_record_set_by_index(
	          message,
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

	for( value_index = 0;
	     value_index < 35;
	     value_index++ )
	{
		value_result = pff_test_write_read_get_message_value(
		                message_index,
		                value_index,
		                &entry_type,
		                &value_type,
		                pff_test_write_read_value_data,
		                &value_data_size );

		PFF_TEST_ASSERT_NOT_EQUAL_INT(
		 "value_result",
		 value_result,
		 -1 );

		if( value_result == 0 )
		{
			continue;
		}
		if( ( entry_type == 0x0e07 )
		 && ( is_associated != 0 ) )
		{
			/* The associated flag is set by the library
			 */
			pff_test_write_read_value_data[ 0 ] |= 0x40;
		}
		if( entry_type == 0x0e07 )
		{
			*message_flags = pff_test_write_read_value_data[ 0 ];
		}
		if( ( entry_type == 0x0037 )
		 && ( ( value_data_size < 2 )
		  ||  ( pff_test_write_read_value_data[ 0 ] != 0x01 )
		  ||  ( pff_test_write_read_value_data[ 1 ] != 0 ) ) )
		{
			/* The library stores a subject without marker as U+0001,
			 * the length of the prefix plus one, of which these subjects
			 * have none, and the subject
			 */
			for( data_offset = value_data_size;
			     data_offset > 0;
			     data_offset-- )
			{
				pff_test_write_read_value_data[ data_offset + 3 ] = pff_test_write_read_value_data[ data_offset - 1 ];
			}
			pff_test_write_read_value_data[ 0 ] = 0x01;
			pff_test_write_read_value_data[ 1 ] = 0;
			pff_test_write_read_value_data[ 2 ] = 0x01;
			pff_test_write_read_value_data[ 3 ] = 0;

			value_data_size += 4;
		}
		result = pff_test_write_read_compare_value(
		          record_set,
		          entry_type,
		          value_type,
		          pff_test_write_read_value_data,
		          value_data_size );

		if( result != 1 )
		{
			fprintf(
			 stdout,
			 "Mismatch in value: %d of message: %d.\n",
			 value_index,
			 message_index );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		expected_number_of_entries++;

		if( ( entry_type == 0x1000 )
		 && ( value_type == 0x001f ) )
		{
			/* The library adds the body prefix: the first 255 characters
			 * of the body, as written by Outlook, or 254 characters if
			 * the body prefix would end within a surrogate pair
			 */
			if( value_data_size > 510 )
			{
				value_data_size = 510;

				if( ( pff_test_write_read_value_data[ 509 ] & 0xfc ) == 0xd8 )
				{
					value_data_size = 508;
				}
			}
			result = pff_test_write_read_compare_value(
			          record_set,
			          0x6619,
			          0x001f,
			          pff_test_write_read_value_data,
			          value_data_size );

			if( result != 1 )
			{
				fprintf(
				 stdout,
				 "Mismatch in body prefix of message: %d.\n",
				 message_index );
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			expected_number_of_entries++;
		}
	}
	/* The values the library adds: the message class, the message size,
	 * the creation and last modification time, the search key, the body prefix
	 * if the message has a body and the display to and cc values if the message
	 * has such recipients with a display name
	 */
	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          "IPM.Note",
	          display_data,
	          sizeof( display_data ),
	          &display_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_read_compare_value(
	          record_set,
	          0x001a,
	          0x001f,
	          display_data,
	          display_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_get_value(
	          message,
	          0x0e08,
	          0x0003,
	          value_data,
	          4,
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 (size_t) 4 );

	message_size = (uint32_t) value_data[ 0 ]
	             | ( (uint32_t) value_data[ 1 ] << 8 )
	             | ( (uint32_t) value_data[ 2 ] << 16 )
	             | ( (uint32_t) value_data[ 3 ] << 24 );

	result = pff_test_write_functions_item_get_value(
	          message,
	          0x3007,
	          0x0040,
	          value_data,
	          8,
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 (size_t) 8 );

	result = pff_test_write_functions_item_get_value(
	          message,
	          0x3008,
	          0x0040,
	          value_data,
	          8,
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 (size_t) 8 );

	result = pff_test_write_functions_item_get_value(
	          message,
	          0x300b,
	          0x0102,
	          value_data,
	          16,
	          &value_data_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "value_data_size",
	 value_data_size,
	 (size_t) 16 );

	expected_number_of_entries += 5;

	number_of_recipients = pff_test_write_read_get_number_of_recipients(
	                        message_index );

	if( ( number_of_recipients >= 1 )
	 && ( number_of_recipients < 100 ) )
	{
		/* The first recipient is a to, the second a cc and the third
		 * a bcc recipient, the display to, cc and bcc values are
		 * the display names of the recipients, as written by Outlook
		 */
		for( recipient_index = 0;
		     ( recipient_index < number_of_recipients ) && ( recipient_index < 3 );
		     recipient_index++ )
		{
			value_result = pff_test_write_read_get_recipient_value(
			                message_index,
			                recipient_index,
			                0,
			                &entry_type,
			                &value_type,
			                pff_test_write_read_value_data,
			                &value_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "value_result",
			 value_result,
			 1 );

			result = pff_test_write_read_compare_value(
			          record_set,
			          (uint32_t) ( 0x0e04 - recipient_index ),
			          0x001f,
			          pff_test_write_read_value_data,
			          value_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			expected_number_of_entries++;
		}
	}
	else if( number_of_recipients >= 100 )
	{
		expected_number_of_entries += 3;
	}
	/* The message has no other values, such as the message status
	 */
	result = libpff_record_set_get_number_of_entries(
	          record_set,
	          &number_of_entries,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 expected_number_of_entries );

	/* The message size is the size of the data of the node of the message and
	 * of the data of all its sub nodes, as written by Outlook, which is more than
	 * the sum of the sizes of the data of the values of the message and of
	 * the values of its recipients
	 */
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		result = libpff_record_set_get_entry_by_index(
		          record_set,
		          entry_index,
		          &record_entry,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_record_entry_get_entry_type(
		          record_entry,
		          &entry_type,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_record_entry_get_data_size(
		          record_entry,
		          &value_data_size,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		if( entry_type != 0x0e08 )
		{
			values_size += value_data_size;
		}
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
	}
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

	/* The recipients
	 */
	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_item_get_number_of_record_sets(
	          recipients,
	          &number_of_record_sets,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	record_set_index = 0;

	for( recipient_index = 0;
	     recipient_index < number_of_recipients;
	     recipient_index++ )
	{
		/* Every seventh recipient of a message with many recipients was
		 * freed without being committed
		 */
		if( ( number_of_recipients >= 100 )
		 && ( ( recipient_index % 7 ) == 6 ) )
		{
			continue;
		}
		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "record_set_index",
		 record_set_index,
		 number_of_record_sets );

		result = libpff_item_get_record_set_by_index(
		          recipients,
		          record_set_index,
		          &record_set,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		for( value_index = 0;
		     value_index < ( 4 + PFF_TEST_WRITE_READ_NUMBER_OF_RECIPIENT_VALUES );
		     value_index++ )
		{
			value_result = pff_test_write_read_get_recipient_value(
			                message_index,
			                recipient_index,
			                value_index,
			                &entry_type,
			                &value_type,
			                pff_test_write_read_value_data,
			                &value_data_size );

			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "value_result",
			 value_result,
			 -1 );

			if( value_result == 0 )
			{
				continue;
			}
			result = pff_test_write_read_compare_value(
			          record_set,
			          entry_type,
			          value_type,
			          pff_test_write_read_value_data,
			          value_data_size );

			values_size += value_data_size;

			if( result != 1 )
			{
				fprintf(
				 stdout,
				 "Mismatch in value: %d of recipient: %d of message: %d.\n",
				 value_index,
				 recipient_index,
				 message_index );
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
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

		record_set_index++;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_record_sets",
	 number_of_record_sets,
	 record_set_index );

	result = libpff_item_get_identifier(
	          message,
	          &message_identifier,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = pff_test_write_functions_get_node_size(
	          filename,
	          &message_identifier,
	          1,
	          &expected_message_size );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( ( (uint64_t) message_size != expected_message_size )
	 || ( expected_message_size <= values_size ) )
	{
		fprintf(
		 stdout,
		 "Mismatch in message size of message: %d.\n",
		 message_index );
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "message_size",
	 (uint64_t) message_size,
	 expected_message_size );

	PFF_TEST_ASSERT_LESS_THAN_UINT64(
	 "values_size",
	 values_size,
	 expected_message_size );

	result = libpff_item_free(
	          &recipients,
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
	if( recipients != NULL )
	{
		libpff_item_free(
		 &recipients,
		 NULL );
	}
	return( 0 );
}

/* Tests writing messages with values of every value type, recipients and
 * associated messages and reading them
 * Three messages are open at a time in two folders, every third message
 * is freed without being committed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_messages_with_encryption_type(
     uint8_t encryption_type,
     const char *name )
{
	char filename[ 1024 ];
	uint8_t value_data[ 4 ];
	int expected_number_of_messages[ 2 ]            = { 0, 0 };
	int expected_number_of_associated_messages[ 2 ] = { 0, 0 };
	int expected_number_of_unread_messages[ 2 ]     = { 0, 0 };
	int open_message_indexes[ PFF_TEST_WRITE_READ_NUMBER_OF_OPEN_MESSAGES ];
	uint32_t folder_identifiers[ 2 ]                = { 0, 0 };

	libpff_write_item_t *folders[ 2 ]               = { NULL, NULL };
	libpff_write_item_t *open_messages[ PFF_TEST_WRITE_READ_NUMBER_OF_OPEN_MESSAGES ] = { NULL, NULL, NULL };

	libcerror_error_t *error                        = NULL;
	libpff_file_t *file                             = NULL;
	libpff_item_t *read_folder                      = NULL;
	libpff_item_t *read_message                     = NULL;
	libpff_write_item_t *ipm_subtree                = NULL;
	libpff_write_item_t *message                    = NULL;
	uint32_t identifier                             = 0;
	uint32_t identifier_type                        = 0;
	uint32_t message_flags                          = 0;
	uint8_t item_type                               = 0;
	int folder_number                               = 0;
	int message_index                               = 0;
	int message_number                              = 0;
	int number_of_messages                          = 0;
	int number_of_messages_read                     = 0;
	int number_of_open_messages                     = 0;
	int number_of_unread_messages                   = 0;
	int open_message_index                          = 0;
	int result                                      = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_read_output_directory,
	          name );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	memory_set(
	 pff_test_write_read_message_was_read,
	 0,
	 sizeof( pff_test_write_read_message_was_read ) );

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

	result = libpff_file_add_named_property_by_number(
	          file,
	          pff_test_write_read_common_guid,
	          16,
	          0x8501,
	          &( pff_test_write_read_named_entry_types[ 0 ] ),
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_file_add_named_property_by_utf8_name(
	          file,
	          pff_test_write_read_public_strings_guid,
	          16,
	          pff_test_write_read_property_name,
	          10,
	          &( pff_test_write_read_named_entry_types[ 1 ] ),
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

	for( folder_number = 0;
	     folder_number < 2;
	     folder_number++ )
	{
		result = libpff_write_folder_add_sub_folder(
		          ipm_subtree,
		          &( folders[ folder_number ] ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value_utf8_string(
		          folders[ folder_number ],
		          0x3001,
		          (uint8_t *) ( ( folder_number == 0 ) ? "Even messages" : "Odd messages" ),
		          (size_t) ( ( folder_number == 0 ) ? 13 : 12 ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value_utf8_string(
		          folders[ folder_number ],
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

		result = libpff_write_item_get_identifier(
		          folders[ folder_number ],
		          &( folder_identifiers[ folder_number ] ),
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

	/* Write the messages, the last iterations only commit or free
	 * the messages that are open
	 */
	for( message_index = 0;
	     message_index < ( PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES + PFF_TEST_WRITE_READ_NUMBER_OF_OPEN_MESSAGES );
	     message_index++ )
	{
		if( ( number_of_open_messages == PFF_TEST_WRITE_READ_NUMBER_OF_OPEN_MESSAGES )
		 || ( ( message_index >= PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES )
		  &&  ( number_of_open_messages > 0 ) ) )
		{
			/* Commit or free the message that was added first
			 */
			message            = open_messages[ 0 ];
			open_message_index = open_message_indexes[ 0 ];

			if( ( open_message_index % 3 ) != 2 )
			{
				result = libpff_write_item_commit(
				          message,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_write_item_get_type(
				          message,
				          &item_type,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				result = libpff_write_item_get_identifier(
				          message,
				          &identifier,
				          &error );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "error",
				 error );

				identifier_type = identifier & 0x1f;

				if( ( open_message_index % 6 ) == 4 )
				{
					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "item_type",
					 item_type,
					 LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE );

					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "identifier type",
					 identifier_type,
					 (uint32_t) 0x08 );

					expected_number_of_associated_messages[ open_message_index % 2 ] += 1;
				}
				else
				{
					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "item_type",
					 item_type,
					 LIBPFF_WRITE_ITEM_TYPE_MESSAGE );

					PFF_TEST_ASSERT_EQUAL_UINT32(
					 "identifier type",
					 identifier_type,
					 (uint32_t) 0x04 );

					expected_number_of_messages[ open_message_index % 2 ] += 1;

					if( ( open_message_index % 2 ) == 0 )
					{
						expected_number_of_unread_messages[ open_message_index % 2 ] += 1;
					}
				}
			}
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

			for( open_message_index = 1;
			     open_message_index < number_of_open_messages;
			     open_message_index++ )
			{
				open_messages[ open_message_index - 1 ]        = open_messages[ open_message_index ];
				open_message_indexes[ open_message_index - 1 ] = open_message_indexes[ open_message_index ];
			}
			number_of_open_messages--;

			open_messages[ number_of_open_messages ] = NULL;
		}
		if( message_index < PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES )
		{
			result = pff_test_write_read_add_message(
			          folders[ message_index % 2 ],
			          message_index,
			          &( open_messages[ number_of_open_messages ] ) );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			open_message_indexes[ number_of_open_messages ] = message_index;

			number_of_open_messages++;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_open_messages",
	 number_of_open_messages,
	 0 );

	for( folder_number = 0;
	     folder_number < 2;
	     folder_number++ )
	{
		result = libpff_write_item_free(
		          &( folders[ folder_number ] ),
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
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

	/* The subjects of a part of the messages are set without marker,
	 * which the library adds
	 */
	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the file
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

	for( folder_number = 0;
	     folder_number < 2;
	     folder_number++ )
	{
		result = libpff_file_get_item_by_identifier(
		          file,
		          folder_identifiers[ folder_number ],
		          &read_folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		/* The content count and the content unread count
		 */
		value_data[ 0 ] = (uint8_t) expected_number_of_messages[ folder_number ];
		value_data[ 1 ] = 0;
		value_data[ 2 ] = 0;
		value_data[ 3 ] = 0;

		result = pff_test_write_functions_item_has_value(
		          read_folder,
		          0x3602,
		          0x0003,
		          value_data,
		          4 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		value_data[ 0 ] = (uint8_t) expected_number_of_unread_messages[ folder_number ];

		result = pff_test_write_functions_item_has_value(
		          read_folder,
		          0x3603,
		          0x0003,
		          value_data,
		          4 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_folder_get_number_of_sub_messages(
		          read_folder,
		          &number_of_messages,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_messages",
		 number_of_messages,
		 expected_number_of_messages[ folder_number ] );

		number_of_unread_messages = 0;

		for( message_number = 0;
		     message_number < number_of_messages;
		     message_number++ )
		{
			result = libpff_folder_get_sub_message(
			          read_folder,
			          message_number,
			          &read_message,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = pff_test_write_read_read_message(
			          filename,
			          read_message,
			          folder_number,
			          0,
			          &message_flags );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			if( ( message_flags & 0x01 ) == 0 )
			{
				number_of_unread_messages++;
			}
			number_of_messages_read++;

			result = libpff_item_free(
			          &read_message,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_unread_messages",
		 number_of_unread_messages,
		 expected_number_of_unread_messages[ folder_number ] );

		result = libpff_folder_get_number_of_sub_associated_contents(
		          read_folder,
		          &number_of_messages,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_messages",
		 number_of_messages,
		 expected_number_of_associated_messages[ folder_number ] );

		for( message_number = 0;
		     message_number < number_of_messages;
		     message_number++ )
		{
			result = libpff_folder_get_sub_associated_content(
			          read_folder,
			          message_number,
			          &read_message,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = pff_test_write_read_read_message(
			          filename,
			          read_message,
			          folder_number,
			          1,
			          &message_flags );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			number_of_messages_read++;

			result = libpff_item_free(
			          &read_message,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		result = libpff_item_free(
		          &read_folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	/* Every message that was committed was read
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages_read",
	 number_of_messages_read,
	 ( PFF_TEST_WRITE_READ_NUMBER_OF_MESSAGES / 3 ) * 2 );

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

	if( pff_test_write_read_output_directory == NULL )
	{
		remove(
		 filename );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( read_message != NULL )
	{
		libpff_item_free(
		 &read_message,
		 NULL );
	}
	if( read_folder != NULL )
	{
		libpff_item_free(
		 &read_folder,
		 NULL );
	}
	for( open_message_index = 0;
	     open_message_index < PFF_TEST_WRITE_READ_NUMBER_OF_OPEN_MESSAGES;
	     open_message_index++ )
	{
		if( open_messages[ open_message_index ] != NULL )
		{
			libpff_write_item_free(
			 &( open_messages[ open_message_index ] ),
			 NULL );
		}
	}
	for( folder_number = 0;
	     folder_number < 2;
	     folder_number++ )
	{
		if( folders[ folder_number ] != NULL )
		{
			libpff_write_item_free(
			 &( folders[ folder_number ] ),
			 NULL );
		}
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

/* Tests writing messages without encryption and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_messages_none(
     void )
{
	return( pff_test_write_read_messages_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE,
	         "pff_test_write_read.messages.none.pst" ) );
}

/* Tests writing messages with compressible encryption and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_messages_compressible(
     void )
{
	return( pff_test_write_read_messages_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	         "pff_test_write_read.messages.compressible.pst" ) );
}

/* The number of sizes of the data of the attachments, the size of
 * the buffers of the data of an attachment and the number of messages
 * that are embedded in each other
 */
#define PFF_TEST_WRITE_READ_NUMBER_OF_ATTACHMENT_SIZES		7
#define PFF_TEST_WRITE_READ_ATTACHMENT_BUFFER_SIZE		( 1024 * 1024 )
#define PFF_TEST_WRITE_READ_NESTING_DEPTH			3

/* The ways the data of an attachment is provided: no data, as a binary
 * data value, as a stream of binary data and as a stream of object data
 */
enum PFF_TEST_WRITE_READ_DATA_MODES
{
	PFF_TEST_WRITE_READ_DATA_MODE_NONE	= 0,
	PFF_TEST_WRITE_READ_DATA_MODE_VALUE	= 1,
	PFF_TEST_WRITE_READ_DATA_MODE_STREAM	= 2,
	PFF_TEST_WRITE_READ_DATA_MODE_OBJECT	= 3
};

#define PFF_TEST_WRITE_READ_ASSERT_RESULT( result, expected_result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, expected_result ) \
	PFF_TEST_ASSERT_IS_NULL( "error", error )

/* The sizes of the data of the attachments: no data, a single byte,
 * the largest heap allocation and one byte more, the largest block and
 * one byte more, more than a single block of data identifiers can refer to
 */
static const size_t pff_test_write_read_attachment_sizes[ PFF_TEST_WRITE_READ_NUMBER_OF_ATTACHMENT_SIZES ] = {
	0, 1, 3580, 3581, 8176, 8177, PFF_TEST_WRITE_READ_ATTACHMENT_BUFFER_SIZE };

static uint8_t pff_test_write_read_attachment_data[ PFF_TEST_WRITE_READ_ATTACHMENT_BUFFER_SIZE ];

static uint8_t pff_test_write_read_read_attachment_data[ PFF_TEST_WRITE_READ_ATTACHMENT_BUFFER_SIZE ];

/* Fills a buffer with the data of an attachment, which is determined by the seed
 */
void pff_test_write_read_fill_attachment_data(
      uint8_t *data,
      size_t data_size,
      uint32_t seed )
{
	size_t data_index = 0;

	for( data_index = 0;
	     data_index < data_size;
	     data_index++ )
	{
		data[ data_index ] = (uint8_t) ( ( data_index * 131 )
		                               + ( (size_t) seed * 17 )
		                               + ( ( data_index >> 8 ) * 7 )
		                               + ( data_index >> 16 ) );
	}
}

/* Sets a 32-bit integer value of a write item
 * Returns the result of libpff_write_item_set_entry_value
 */
int pff_test_write_read_set_integer_32bit(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_32bit,
     libcerror_error_t **error )
{
	uint8_t value_data[ 4 ];

	value_data[ 0 ] = (uint8_t) ( value_32bit & 0xff );
	value_data[ 1 ] = (uint8_t) ( ( value_32bit >> 8 ) & 0xff );
	value_data[ 2 ] = (uint8_t) ( ( value_32bit >> 16 ) & 0xff );
	value_data[ 3 ] = (uint8_t) ( ( value_32bit >> 24 ) & 0xff );

	return( libpff_write_item_set_entry_value(
	         write_item,
	         entry_type,
	         LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	         value_data,
	         4,
	         error ) );
}

/* Retrieves a 32-bit integer value of an item
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_get_integer_32bit(
     libpff_item_t *item,
     uint32_t entry_type,
     uint32_t *value_32bit )
{
	uint8_t value_data[ 4 ];

	size_t value_data_size = 0;

	if( pff_test_write_functions_item_get_value(
	     item,
	     entry_type,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     value_data,
	     4,
	     &value_data_size ) != 1 )
	{
		return( 0 );
	}
	if( value_data_size != 4 )
	{
		return( 0 );
	}
	*value_32bit = ( (uint32_t) value_data[ 3 ] << 24 )
	             | ( (uint32_t) value_data[ 2 ] << 16 )
	             | ( (uint32_t) value_data[ 1 ] << 8 )
	             | (uint32_t) value_data[ 0 ];

	return( 1 );
}

/* Adds an attachment with its seed, a filename and data to a message
 * The data of the stream is written in parts of 5000 bytes
 * If commit is 0 the attachment is freed without being committed,
 * while its stream is open if it has one
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_add_attachment(
     libpff_write_item_t *message,
     int data_mode,
     uint32_t seed,
     size_t data_size,
     int commit )
{
	libcerror_error_t *error        = NULL;
	libpff_write_item_t *attachment = NULL;
	size_t data_offset              = 0;
	size_t write_size               = 0;
	ssize_t write_count             = 0;
	int result                      = 0;

	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_set_integer_32bit(
	          attachment,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          seed,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          attachment,
	          0x3707,
	          (uint8_t *) "attachment.bin",
	          14,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	pff_test_write_read_fill_attachment_data(
	 pff_test_write_read_attachment_data,
	 data_size,
	 seed );

	if( data_mode == PFF_TEST_WRITE_READ_DATA_MODE_VALUE )
	{
		result = libpff_write_item_set_entry_value(
		          attachment,
		          0x3701,
		          LIBPFF_VALUE_TYPE_BINARY_DATA,
		          pff_test_write_read_attachment_data,
		          data_size,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
	}
	else if( data_mode != PFF_TEST_WRITE_READ_DATA_MODE_NONE )
	{
		result = libpff_write_item_open_entry_value_stream(
		          attachment,
		          0x3701,
		          ( data_mode == PFF_TEST_WRITE_READ_DATA_MODE_OBJECT ) ? LIBPFF_VALUE_TYPE_OBJECT : LIBPFF_VALUE_TYPE_BINARY_DATA,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		while( data_offset < data_size )
		{
			write_size = data_size - data_offset;

			if( write_size > 5000 )
			{
				write_size = 5000;
			}
			write_count = libpff_write_item_write_entry_value_buffer(
			               attachment,
			               &( pff_test_write_read_attachment_data[ data_offset ] ),
			               write_size,
			               &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "write_count",
			 write_count,
			 (ssize_t) write_size );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			data_offset += write_size;
		}
		if( commit != 0 )
		{
			result = libpff_write_item_close_entry_value_stream(
			          attachment,
			          &error );

			PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
		}
	}
	if( commit != 0 )
	{
		result = libpff_write_item_commit(
		          attachment,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( attachment != NULL )
	{
		libpff_write_item_free(
		 &attachment,
		 NULL );
	}
	return( 0 );
}

/* Adds the content of a message at a specific level: its level, a subject
 * with an empty prefix, also see [MS-PST] 2.5.3.1.1.1,
 * a recipient, an attachment with data and, unless the level is the nesting
 * depth, an attachment with an embedded message of the next level
 * An embedded message that is freed without being committed precedes
 * the embedded message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_add_nested_content(
     libpff_write_item_t *message,
     int level )
{
	libcerror_error_t *error              = NULL;
	libpff_write_item_t *attachment       = NULL;
	libpff_write_item_t *embedded_message = NULL;
	libpff_write_item_t *recipient        = NULL;
	int result                            = 0;

	result = pff_test_write_read_set_integer_32bit(
	          message,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          (uint32_t) level,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          message,
	          0x0037,
	          (uint8_t *) "\x01\x01Nested message",
	          16,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Recipient",
	          9,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          recipient,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_add_attachment(
	          message,
	          PFF_TEST_WRITE_READ_DATA_MODE_STREAM,
	          (uint32_t) ( 100 + level ),
	          (size_t) ( 5000 + level ),
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( level < PFF_TEST_WRITE_READ_NESTING_DEPTH )
	{
		result = libpff_write_message_add_attachment(
		          message,
		          &attachment,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = pff_test_write_read_set_integer_32bit(
		          attachment,
		          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
		          (uint32_t) ( 200 + level ),
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		/* An embedded message that is freed without being committed
		 * leaves nothing in the attachment
		 */
		result = libpff_write_attachment_add_embedded_message(
		          attachment,
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = pff_test_write_read_add_attachment(
		          embedded_message,
		          PFF_TEST_WRITE_READ_DATA_MODE_STREAM,
		          999,
		          20000,
		          1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_item_free(
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = libpff_write_attachment_add_embedded_message(
		          attachment,
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = pff_test_write_read_add_nested_content(
		          embedded_message,
		          level + 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_item_commit(
		          embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_commit(
		          attachment,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &attachment,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
		 NULL );
	}
	if( embedded_message != NULL )
	{
		libpff_write_item_free(
		 &embedded_message,
		 NULL );
	}
	if( attachment != NULL )
	{
		libpff_write_item_free(
		 &attachment,
		 NULL );
	}
	return( 0 );
}

/* Reads an attachment of a message and compares its seed, its attachment
 * method, its type, its data and its attachment size, which is at least
 * the size of its data
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_read_attachment(
     libpff_item_t *message,
     int attachment_index,
     uint32_t expected_seed,
     uint32_t expected_method,
     int expected_type,
     size_t expected_data_size,
     libpff_item_t **attachment )
{
	libcerror_error_t *error = NULL;
	size64_t data_size       = 0;
	ssize_t read_count       = 0;
	uint32_t value_32bit     = 0;
	int attachment_type      = 0;
	int result               = 0;

	result = libpff_message_get_attachment(
	          message,
	          attachment_index,
	          attachment,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_get_integer_32bit(
	          *attachment,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "seed",
	 value_32bit,
	 expected_seed );

	result = pff_test_write_read_get_integer_32bit(
	          *attachment,
	          0x3705,
	          &value_32bit );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "attachment_method",
	 value_32bit,
	 expected_method );

	result = libpff_attachment_get_type(
	          *attachment,
	          &attachment_type,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "attachment_type",
	 attachment_type,
	 expected_type );

	if( expected_type == LIBPFF_ATTACHMENT_TYPE_DATA )
	{
		result = libpff_attachment_get_data_size(
		          *attachment,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_size",
		 (uint64_t) data_size,
		 (uint64_t) expected_data_size );

		if( expected_data_size > 0 )
		{
			read_count = libpff_attachment_data_read_buffer(
			              *attachment,
			              pff_test_write_read_read_attachment_data,
			              expected_data_size,
			              &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) expected_data_size );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			pff_test_write_read_fill_attachment_data(
			 pff_test_write_read_attachment_data,
			 expected_data_size,
			 expected_seed );

			result = memory_compare(
			          pff_test_write_read_read_attachment_data,
			          pff_test_write_read_attachment_data,
			          expected_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
	}
	result = pff_test_write_read_get_integer_32bit(
	          *attachment,
	          0x0e20,
	          &value_32bit );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The attachment size is the sum of the value data sizes: of the attachment
	 * size itself, the seed, the filename, the attachment method, the rendering
	 * position and the data
	 */
	if( expected_method <= 1 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "attachment_size",
		 value_32bit,
		 (uint32_t) ( expected_data_size + 44 ) );
	}
	else
	{
		PFF_TEST_ASSERT_EQUAL_INT(
		 "attachment_size",
		 ( value_32bit > (uint32_t) expected_data_size ),
		 1 );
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

/* Reads the content of a message at a specific level and compares it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_read_nested_content(
     libpff_item_t *message,
     int level )
{
	libcerror_error_t *error           = NULL;
	libpff_item_t *attachment          = NULL;
	libpff_item_t *embedded_message    = NULL;
	libpff_item_t *recipients          = NULL;
	uint32_t value_32bit               = 0;
	uint8_t item_type                  = 0;
	int expected_number_of_attachments = 1;
	int number_of_attachments          = 0;
	int number_of_recipients           = 0;
	int result                         = 0;

	result = libpff_item_get_type(
	          message,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 (uint8_t) LIBPFF_ITEM_TYPE_EMAIL );

	result = pff_test_write_read_get_integer_32bit(
	          message,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "level",
	 value_32bit,
	 (uint32_t) level );

	result = pff_test_write_functions_item_has_value(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          (uint8_t *) "\x01\0\x01\0N\0e\0s\0t\0e\0d\0 \0m\0e\0s\0s\0a\0g\0e\0",
	          32 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The has attachments flag (mfHasAttach) is set by the library
	 */
	result = pff_test_write_read_get_integer_32bit(
	          message,
	          0x0e07,
	          &value_32bit );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	value_32bit &= 0x00000050UL;

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "message_flags",
	 value_32bit,
	 (uint32_t) 0x00000010UL );

	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_item_get_number_of_record_sets(
	          recipients,
	          &number_of_recipients,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_recipients",
	 number_of_recipients,
	 1 );

	result = libpff_item_free(
	          &recipients,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_message_get_number_of_attachments(
	          message,
	          &number_of_attachments,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	if( level < PFF_TEST_WRITE_READ_NESTING_DEPTH )
	{
		expected_number_of_attachments = 2;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_attachments",
	 number_of_attachments,
	 expected_number_of_attachments );

	result = pff_test_write_read_read_attachment(
	          message,
	          0,
	          (uint32_t) ( 100 + level ),
	          1,
	          LIBPFF_ATTACHMENT_TYPE_DATA,
	          (size_t) ( 5000 + level ),
	          &attachment );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	if( level < PFF_TEST_WRITE_READ_NESTING_DEPTH )
	{
		result = pff_test_write_read_read_attachment(
		          message,
		          1,
		          (uint32_t) ( 200 + level ),
		          5,
		          LIBPFF_ATTACHMENT_TYPE_ITEM,
		          0,
		          &attachment );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_attachment_get_item(
		          attachment,
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = pff_test_write_read_read_nested_content(
		          embedded_message,
		          level + 1 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_item_free(
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = libpff_item_free(
		          &attachment,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( recipients != NULL )
	{
		libpff_item_free(
		 &recipients,
		 NULL );
	}
	if( embedded_message != NULL )
	{
		libpff_item_free(
		 &embedded_message,
		 NULL );
	}
	if( attachment != NULL )
	{
		libpff_item_free(
		 &attachment,
		 NULL );
	}
	return( 0 );
}

/* Tests writing messages with attachments and embedded messages and
 * reading them
 * The first message has attachments with data of every size, provided as
 * a value and as a stream, an attachment with object data, an attachment
 * without data and attachments that are freed without being committed,
 * the second message contains messages that are embedded in each other,
 * the third message has no attachments, a message with attachments is
 * freed without being committed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_attachments_with_encryption_type(
     uint8_t encryption_type,
     const char *name )
{
	char filename[ 1024 ];

	libcerror_error_t *error           = NULL;
	libpff_file_t *file                = NULL;
	libpff_item_t *read_attachment     = NULL;
	libpff_item_t *read_folder         = NULL;
	libpff_item_t *read_message        = NULL;
	libpff_write_item_t *folder        = NULL;
	libpff_write_item_t *ipm_subtree   = NULL;
	libpff_write_item_t *message       = NULL;
	uint32_t expected_message_flags    = 0;
	uint32_t folder_identifier         = 0;
	uint32_t value_32bit               = 0;
	int attachment_index               = 0;
	int data_mode                      = 0;
	int expected_number_of_attachments = 0;
	int message_index                  = 0;
	int number_of_attachments          = 0;
	int number_of_messages             = 0;
	int result                         = 0;
	int size_index                     = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_read_output_directory,
	          name );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_set_encryption_type(
	          file,
	          encryption_type,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_add_sub_folder(
	          ipm_subtree,
	          &folder,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3001,
	          (uint8_t *) "Attachments",
	          11,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	/* A message with attachments that is freed without being committed
	 */
	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_add_nested_content(
	          message,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	/* The message with the attachments with data
	 */
	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_set_integer_32bit(
	          message,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          0,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	for( data_mode = PFF_TEST_WRITE_READ_DATA_MODE_VALUE;
	     data_mode <= PFF_TEST_WRITE_READ_DATA_MODE_STREAM;
	     data_mode++ )
	{
		for( size_index = 0;
		     size_index < PFF_TEST_WRITE_READ_NUMBER_OF_ATTACHMENT_SIZES;
		     size_index++ )
		{
			result = pff_test_write_read_add_attachment(
			          message,
			          data_mode,
			          (uint32_t) ( ( data_mode * 10 ) + size_index ),
			          pff_test_write_read_attachment_sizes[ size_index ],
			          1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			/* An attachment that is freed without being committed,
			 * of which the stream is open
			 */
			result = pff_test_write_read_add_attachment(
			          message,
			          PFF_TEST_WRITE_READ_DATA_MODE_STREAM + ( size_index % 2 ),
			          777,
			          pff_test_write_read_attachment_sizes[ size_index ],
			          0 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
	result = pff_test_write_read_add_attachment(
	          message,
	          PFF_TEST_WRITE_READ_DATA_MODE_OBJECT,
	          30,
	          20000,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_read_add_attachment(
	          message,
	          PFF_TEST_WRITE_READ_DATA_MODE_NONE,
	          31,
	          0,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	/* The message with the embedded messages
	 */
	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_add_nested_content(
	          message,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	/* The message without attachments
	 */
	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = pff_test_write_read_set_integer_32bit(
	          message,
	          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
	          2,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 0 )

	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the messages and their attachments
	 */
	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_number_of_sub_messages(
	          read_folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 3 );

	for( message_index = 0;
	     message_index < number_of_messages;
	     message_index++ )
	{
		result = libpff_folder_get_sub_message(
		          read_folder,
		          message_index,
		          &read_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

		result = pff_test_write_read_get_integer_32bit(
		          read_message,
		          PFF_TEST_WRITE_READ_ENTRY_TYPE_INDEX,
		          &value_32bit );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "message_index",
		 value_32bit,
		 (uint32_t) message_index );

		if( message_index == 1 )
		{
			result = pff_test_write_read_read_nested_content(
			          read_message,
			          1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		else
		{
			result = libpff_message_get_number_of_attachments(
			          read_message,
			          &number_of_attachments,
			          &error );

			PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

			expected_number_of_attachments = 0;
			expected_message_flags         = 0;

			if( message_index == 0 )
			{
				expected_number_of_attachments = ( 2 * PFF_TEST_WRITE_READ_NUMBER_OF_ATTACHMENT_SIZES ) + 2;
				expected_message_flags         = 0x00000010UL;
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_attachments",
			 number_of_attachments,
			 expected_number_of_attachments );

			result = pff_test_write_read_get_integer_32bit(
			          read_message,
			          0x0e07,
			          &value_32bit );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			value_32bit &= 0x00000010UL;

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "message_flags",
			 value_32bit,
			 expected_message_flags );
		}
		if( message_index == 0 )
		{
			attachment_index = 0;

			for( data_mode = PFF_TEST_WRITE_READ_DATA_MODE_VALUE;
			     data_mode <= PFF_TEST_WRITE_READ_DATA_MODE_STREAM;
			     data_mode++ )
			{
				for( size_index = 0;
				     size_index < PFF_TEST_WRITE_READ_NUMBER_OF_ATTACHMENT_SIZES;
				     size_index++ )
				{
					result = pff_test_write_read_read_attachment(
					          read_message,
					          attachment_index,
					          (uint32_t) ( ( data_mode * 10 ) + size_index ),
					          1,
					          LIBPFF_ATTACHMENT_TYPE_DATA,
					          pff_test_write_read_attachment_sizes[ size_index ],
					          &read_attachment );

					attachment_index++;

					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );

					result = libpff_item_free(
					          &read_attachment,
					          &error );

					PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
				}
			}
			result = pff_test_write_read_read_attachment(
			          read_message,
			          attachment_index,
			          30,
			          6,
			          LIBPFF_ATTACHMENT_TYPE_DATA,
			          20000,
			          &read_attachment );

			attachment_index++;

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libpff_item_free(
			          &read_attachment,
			          &error );

			PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

			result = pff_test_write_read_read_attachment(
			          read_message,
			          attachment_index,
			          31,
			          0,
			          LIBPFF_ATTACHMENT_TYPE_UNDEFINED,
			          0,
			          &read_attachment );

			attachment_index++;

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libpff_item_free(
			          &read_attachment,
			          &error );

			PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
		}
		result = libpff_item_free(
		          &read_message,
		          &error );

		PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_READ_ASSERT_RESULT( result, 1 )

	if( pff_test_write_read_output_directory == NULL )
	{
		remove(
		 filename );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( read_attachment != NULL )
	{
		libpff_item_free(
		 &read_attachment,
		 NULL );
	}
	if( read_message != NULL )
	{
		libpff_item_free(
		 &read_message,
		 NULL );
	}
	if( read_folder != NULL )
	{
		libpff_item_free(
		 &read_folder,
		 NULL );
	}
	if( message != NULL )
	{
		libpff_write_item_free(
		 &message,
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

/* Tests writing attachments without encryption and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_attachments_none(
     void )
{
	return( pff_test_write_read_attachments_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_NONE,
	         "pff_test_write_read.attachments.none.pst" ) );
}

/* Tests writing attachments with compressible encryption and reading them
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_read_attachments_compressible(
     void )
{
	return( pff_test_write_read_attachments_with_encryption_type(
	         LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	         "pff_test_write_read.attachments.compressible.pst" ) );
}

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
		pff_test_write_read_output_directory = argv[ 1 ];
	}
#endif
	PFF_TEST_RUN(
	 "libpff_write_folder_none",
	 pff_test_write_read_folders_none );

	PFF_TEST_RUN(
	 "libpff_write_folder_compressible",
	 pff_test_write_read_folders_compressible );

	PFF_TEST_RUN(
	 "libpff_write_folder_unnamed",
	 pff_test_write_read_unnamed_folders );

	PFF_TEST_RUN(
	 "libpff_write_message_none",
	 pff_test_write_read_messages_none );

	PFF_TEST_RUN(
	 "libpff_write_message_compressible",
	 pff_test_write_read_messages_compressible );

	PFF_TEST_RUN(
	 "libpff_write_attachment_none",
	 pff_test_write_read_attachments_none );

	PFF_TEST_RUN(
	 "libpff_write_attachment_compressible",
	 pff_test_write_read_attachments_compressible );

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}

