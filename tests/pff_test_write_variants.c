/*
 * Library write variants test program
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

#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_file.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The number of folders that are added to a variant
 */
#define PFF_TEST_WRITE_VARIANTS_NUMBER_OF_FOLDERS	40

/* The directory to keep the test files in or NULL if the test files should be removed
 * The files of the variants are used for the acceptance by other implementations
 */
static const char *pff_test_write_variants_output_directory = NULL;

/* Tests the libpff_internal_file_set_write_options function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_variants_set_write_options(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error    = NULL;
	libpff_file_t *file         = NULL;
	libpff_write_item_t *folder = NULL;
	int result                  = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_variants_output_directory,
	          "pff_test_write_variants.options.pst" );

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

	/* Test error cases
	 */
	result = libpff_internal_file_set_write_options(
	          NULL,
	          0,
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

	result = libpff_internal_file_set_write_options(
	          file,
	          0,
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

	/* Test regular cases
	 */
	result = libpff_internal_file_set_write_options(
	          file,
	          LIBPFF_WRITE_OPTION_INDEX_FULL_PAGES,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_internal_file_set_write_options(
	          file,
	          0,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* Test that the options can no longer be set
	 */
	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
	          &folder,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_internal_file_set_write_options(
	          file,
	          0,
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

	result = libpff_internal_file_set_write_options(
	          file,
	          0,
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

	if( pff_test_write_variants_output_directory == NULL )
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
	if( folder != NULL )
	{
		libpff_write_item_free(
		 &folder,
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

/* Tests writing a variant of a file and reading it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_variants_file(
     uint32_t write_options,
     const char *name,
     const char *validator_arguments )
{
	char filename[ 1024 ];
	char folder_name[ 32 ];
	uint32_t identifiers[ 512 ];
	uint32_t parent_identifiers[ 512 ];
	uint8_t value_data[ 4 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *item              = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *sub_folder  = NULL;
	int expected_number              = 0;
	int folder_index                 = 0;
	int identifier_index             = 0;
	int number_of_identifiers        = 0;
	int number_of_required_nodes     = 0;
	int number_of_sub_folders        = 0;
	int print_count                  = 0;
	int result                       = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_variants_output_directory,
	          name );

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

	result = libpff_internal_file_set_write_options(
	          file,
	          write_options,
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

	for( folder_index = 0;
	     folder_index < PFF_TEST_WRITE_VARIANTS_NUMBER_OF_FOLDERS;
	     folder_index++ )
	{
		print_count = narrow_string_snprintf(
		               folder_name,
		               sizeof( folder_name ),
		               ( folder_index == 0 ) ? "Inbox" : "Folder %d",
		               folder_index );

		result = libpff_write_folder_add_sub_folder(
		          ipm_subtree,
		          &folder,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value_utf8_string(
		          folder,
		          0x3001,
		          (uint8_t *) folder_name,
		          (size_t) print_count,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		result = libpff_write_item_set_entry_value_utf8_string(
		          folder,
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

		if( folder_index == 0 )
		{
			result = libpff_file_set_receive_folder(
			          file,
			          (uint8_t *) "",
			          0,
			          folder,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_file_set_receive_folder(
			          file,
			          (uint8_t *) "IPM.Note",
			          8,
			          folder,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );
		}
		else if( ( folder_index % 8 ) == 0 )
		{
			result = libpff_write_folder_add_sub_folder(
			          folder,
			          &sub_folder,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_write_item_set_entry_value_utf8_string(
			          sub_folder,
			          0x3001,
			          (uint8_t *) "Sub folder",
			          10,
			          &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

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
	          validator_arguments );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test the nodes: 11 fixed nodes, 11 that are not part of the minimal skeleton,
	 * the 4 folders every file contains and the folders that were added with 4 nodes each
	 */
	result = pff_test_write_functions_get_node_identifiers(
	          filename,
	          identifiers,
	          parent_identifiers,
	          512,
	          &number_of_identifiers );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The nodes of [MS-PST] 2.7.1 and the 11 nodes the Inbox Repair Tool
	 * of Outlook demands as well: 0x0261, 0x062b, 0x064c, 0x06b6, 0x06d7,
	 * 0x06f8, 0x0c01, 0x0ec1, 0x2226, 0x2227 and 0x2230
	 */
	expected_number = 22 + ( ( 4 + PFF_TEST_WRITE_VARIANTS_NUMBER_OF_FOLDERS + ( ( PFF_TEST_WRITE_VARIANTS_NUMBER_OF_FOLDERS - 1 ) / 8 ) ) * 4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_identifiers",
	 number_of_identifiers,
	 expected_number );

	number_of_required_nodes = 0;

	for( identifier_index = 0;
	     identifier_index < number_of_identifiers;
	     identifier_index++ )
	{
		switch( identifiers[ identifier_index ] )
		{
			case 0x0261:
			case 0x062b:
			case 0x064c:
			case 0x06b6:
			case 0x06d7:
			case 0x06f8:
			case 0x0c01:
			case 0x0ec1:
			case 0x2226:
			case 0x2227:
			case 0x2230:
				number_of_required_nodes++;

				break;

			default:
				break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_required_nodes",
	 number_of_required_nodes,
	 11 );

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

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 PFF_TEST_WRITE_VARIANTS_NUMBER_OF_FOLDERS + 1 );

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

	result = libpff_file_get_message_store(
	          file,
	          &item,
	          &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	/* The replication values of the message store
	 */
	value_data[ 0 ] = 0x11;
	value_data[ 1 ] = 0x00;
	value_data[ 2 ] = 0x0e;
	value_data[ 3 ] = 0x00;

	result = pff_test_write_functions_item_has_value(
	          item,
	          0x66fa,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 ( ( write_options & LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES ) != 0 ) ? 1 : 0 );

	value_data[ 0 ] = 1;

	result = pff_test_write_functions_item_has_value(
	          item,
	          0x6633,
	          0x000b,
	          value_data,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 ( ( write_options & LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES ) != 0 ) ? 1 : 0 );

	memory_set(
	 value_data,
	 0,
	 4 );

	result = pff_test_write_functions_item_has_value(
	          item,
	          0x0e38,
	          0x0003,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 ( ( write_options & LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES ) != 0 ) ? 1 : 0 );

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

	if( pff_test_write_variants_output_directory == NULL )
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

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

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
#endif

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

#if !defined( HAVE_WIDE_SYSTEM_CHARACTER )
	if( argc > 1 )
	{
		pff_test_write_variants_output_directory = argv[ 1 ];
	}
#endif
	PFF_TEST_RUN(
	 "libpff_internal_file_set_write_options",
	 pff_test_write_variants_set_write_options );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_file_write_finalize_default",
	 pff_test_write_variants_file,
	 0,
	 "pff_test_write_variants.default.pst",
	 "" );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_file_write_finalize_store_replication_values",
	 pff_test_write_variants_file,
	 LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES,
	 "pff_test_write_variants.store_replication_values.pst",
	 "" );

	/* The file consists of a single section: its density list has no entries,
	 * the density list without entries of a file of more than one section
	 * is tested by pff_test_write_allocation_maps
	 */
	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_file_write_finalize_index_full_pages",
	 pff_test_write_variants_file,
	 LIBPFF_WRITE_OPTION_INDEX_FULL_PAGES,
	 "pff_test_write_variants.index_full_pages.pst",
	 "" );

	PFF_TEST_RUN_WITH_ARGS(
	 "libpff_file_write_finalize_combined",
	 pff_test_write_variants_file,
	 LIBPFF_WRITE_OPTION_STORE_REPLICATION_VALUES | LIBPFF_WRITE_OPTION_INDEX_FULL_PAGES,
	 "pff_test_write_variants.combined.pst",
	 "" );

#elif !defined( HAVE_WIDE_SYSTEM_CHARACTER )

	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

