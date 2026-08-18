/*
 * Library write functions error path and failure test program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_functions.h"
#include "pff_test_write_sparse_io.h"

#if !defined( LIBPFF_HAVE_BFIO )

LIBPFF_EXTERN \
int libpff_file_open_file_io_handle(
     libpff_file_t *file,
     libbfio_handle_t *file_io_handle,
     int access_flags,
     libpff_error_t **error );

#endif /* !defined( LIBPFF_HAVE_BFIO ) */

/* The number of write item types
 * A write item of type LIBPFF_WRITE_ITEM_TYPE_x is stored at index x - 1
 */
#define PFF_TEST_WRITE_API_NUMBER_OF_ITEMS		7

#define PFF_TEST_WRITE_API_ITEM_MESSAGE_STORE		( LIBPFF_WRITE_ITEM_TYPE_MESSAGE_STORE - 1 )
#define PFF_TEST_WRITE_API_ITEM_FOLDER			( LIBPFF_WRITE_ITEM_TYPE_FOLDER - 1 )
#define PFF_TEST_WRITE_API_ITEM_MESSAGE			( LIBPFF_WRITE_ITEM_TYPE_MESSAGE - 1 )
#define PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE	( LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE - 1 )
#define PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE	( LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE - 1 )
#define PFF_TEST_WRITE_API_ITEM_ATTACHMENT		( LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT - 1 )
#define PFF_TEST_WRITE_API_ITEM_RECIPIENT		( LIBPFF_WRITE_ITEM_TYPE_RECIPIENT - 1 )

/* The size of the buffer the entry value streams are written with
 */
#define PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE		7000

/* The contents of the file written by pff_test_write_api_write_file
 */
#define PFF_TEST_WRITE_API_NUMBER_OF_MESSAGES		3
#define PFF_TEST_WRITE_API_NUMBER_OF_ASSOCIATED		1
#define PFF_TEST_WRITE_API_NUMBER_OF_EMBEDDED		1
#define PFF_TEST_WRITE_API_NUMBER_OF_ATTACHMENTS	3
#define PFF_TEST_WRITE_API_NUMBER_OF_RECIPIENTS		4

/* Asserts that a function fails: it returns -1 and sets the error
 * Requires the variables result and error and the label on_error
 */
#define PFF_TEST_WRITE_API_ASSERT_FAILS( call ) \
	result = (int) ( call ); \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ) \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ) \
	libcerror_error_free( &error )

/* Asserts that a function returns a specific result and does not set the error
 * Requires the variables result and error and the label on_error
 */
#define PFF_TEST_WRITE_API_ASSERT_RESULT( call, expected_result ) \
	result = (int) ( call ); \
	if( error != NULL ) \
	{ \
		PFF_TEST_FPRINT_ERROR( error ) \
	} \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, expected_result ) \
	PFF_TEST_ASSERT_IS_NULL( "error", error )

typedef struct pff_test_write_api_counts pff_test_write_api_counts_t;

struct pff_test_write_api_counts
{
	/* The number of folders
	 */
	int number_of_folders;

	/* The number of messages in folders
	 */
	int number_of_messages;

	/* The number of associated messages in folders
	 */
	int number_of_associated_messages;

	/* The number of embedded messages
	 */
	int number_of_embedded_messages;

	/* The number of attachments
	 */
	int number_of_attachments;

	/* The number of recipients
	 */
	int number_of_recipients;
};

/* The directory the files are written to, the current directory if NULL
 */
static const char *pff_test_write_api_output_directory = NULL;

static const uint8_t pff_test_write_api_record_key[ 16 ] = {
	0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87, 0x98, 0xa9, 0xba, 0xcb, 0xdc, 0xed, 0xfe, 0x0f };

/* The GUID of the named properties: PS_PUBLIC_STRINGS
 */
static const uint8_t pff_test_write_api_guid[ 16 ] = {
	0x29, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

static const uint16_t pff_test_write_api_utf16_string[ 6 ] = {
	(uint16_t) 'F', (uint16_t) 'o', (uint16_t) 'l', (uint16_t) 'd', (uint16_t) 'e', (uint16_t) 'r' };

/* An UTF-16 string that is not valid: a, a high surrogate, b and a low surrogate
 */
static const uint16_t pff_test_write_api_invalid_utf16_string[ 4 ] = {
	'a', 0xd800, 'b', 0xdc00 };

static const uint8_t pff_test_write_api_integer_data[ 4 ] = {
	0x01, 0x00, 0x00, 0x00 };

static const uint8_t pff_test_write_api_filetime_data[ 8 ] = {
	0x00, 0x40, 0x5c, 0x89, 0x1c, 0xcb, 0xdb, 0x01 };

/* Removes a test file unless a directory to keep the test files in was provided
 */
void pff_test_write_api_remove(
      const char *filename )
{
	if( pff_test_write_api_output_directory == NULL )
	{
		remove(
		 filename );
	}
}

/* Creates a file that is opened for writing with a sparse file IO handle
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_open_sparse(
     libpff_file_t **file,
     libbfio_handle_t **file_io_handle,
     int maximum_number_of_writes,
     size_t maximum_write_size )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 pff_test_write_sparse_io_initialize(
	  file_io_handle,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libbfio_handle_open(
	  *file_io_handle,
	  LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 pff_test_write_sparse_io_set_maximum_number_of_writes(
	  *file_io_handle,
	  maximum_number_of_writes,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 pff_test_write_sparse_io_set_maximum_write_size(
	  *file_io_handle,
	  maximum_write_size,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_initialize(
	  file,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_open_file_io_handle(
	  *file,
	  *file_io_handle,
	  LIBPFF_OPEN_WRITE,
	  &error ),
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *file != NULL )
	{
		libpff_file_free(
		 file,
		 NULL );
	}
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Frees a file, that was closed or not, and its sparse file IO handle
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_free_sparse(
     libpff_file_t **file,
     libbfio_handle_t **file_io_handle )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_free(
	  file,
	  &error ),
	 1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "file",
	 *file );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libbfio_handle_close(
	  *file_io_handle,
	  &error ),
	 0 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libbfio_handle_free(
	  file_io_handle,
	  &error ),
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *file != NULL )
	{
		libpff_file_free(
		 file,
		 NULL );
	}
	if( *file_io_handle != NULL )
	{
		libbfio_handle_free(
		 file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Determines if the data of a sparse file IO handle starts with the file signature
 * Returns 1 if so or 0 if not
 */
int pff_test_write_api_sparse_has_signature(
     libbfio_handle_t *file_io_handle )
{
	uint8_t signature[ 4 ] = { 0, 0, 0, 0 };

	libcerror_error_t *error = NULL;
	ssize_t read_count       = 0;

	read_count = libbfio_handle_read_buffer_at_offset(
	              file_io_handle,
	              signature,
	              4,
	              0,
	              &error );

	if( read_count != 4 )
	{
		if( error != NULL )
		{
			libcerror_error_free(
			 &error );
		}
		return( 0 );
	}
	if( ( signature[ 0 ] != (uint8_t) '!' )
	 || ( signature[ 1 ] != (uint8_t) 'B' )
	 || ( signature[ 2 ] != (uint8_t) 'D' )
	 || ( signature[ 3 ] != (uint8_t) 'N' ) )
	{
		return( 0 );
	}
	return( 1 );
}

/* Creates a write item of every type:
 * the message store, a folder, a message and an associated message in the folder,
 * an attachment and a recipient of the message and the embedded message of the attachment
 * The write items must be NULL
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_create_items(
     libpff_file_t *file,
     libpff_write_item_t **write_items )
{
	libcerror_error_t *error         = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	int result                       = 0;

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_message_store(
	  file,
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE_STORE ] ),
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	  &ipm_subtree,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_folder_add_sub_folder(
	  ipm_subtree,
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ] ),
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &ipm_subtree,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_set_entry_value_utf8_string(
	  write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  0x3001,
	  (uint8_t *) "Folder",
	  6,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_folder_add_message(
	  write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ] ),
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_folder_add_message(
	  write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ] ),
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_message_set_associated(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ],
	  1,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_message_add_attachment(
	  write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ],
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_ATTACHMENT ] ),
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_attachment_add_embedded_message(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ATTACHMENT ],
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE ] ),
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_message_add_recipient(
	  write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ],
	  &( write_items[ PFF_TEST_WRITE_API_ITEM_RECIPIENT ] ),
	  &error ),
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ipm_subtree != NULL )
	{
		libpff_write_item_free(
		 &ipm_subtree,
		 NULL );
	}
	return( 0 );
}

/* Frees the write items created by pff_test_write_api_create_items,
 * the sub items before their parent
 * Returns 1 if all write items were freed without error or 0 if not
 */
int pff_test_write_api_free_items(
     libpff_write_item_t **write_items )
{
	static int free_order[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		PFF_TEST_WRITE_API_ITEM_RECIPIENT,
		PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE,
		PFF_TEST_WRITE_API_ITEM_ATTACHMENT,
		PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE,
		PFF_TEST_WRITE_API_ITEM_MESSAGE,
		PFF_TEST_WRITE_API_ITEM_FOLDER,
		PFF_TEST_WRITE_API_ITEM_MESSAGE_STORE };

	int item_index = 0;
	int result     = 1;

	for( item_index = 0;
	     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
	     item_index++ )
	{
		if( libpff_write_item_free(
		     &( write_items[ free_order[ item_index ] ] ),
		     NULL ) != 1 )
		{
			result = 0;
		}
		if( write_items[ free_order[ item_index ] ] != NULL )
		{
			result = 0;
		}
	}
	return( result );
}

/* Tests that the functions that have a file opened for writing as their
 * first argument fail
 * The folder is used to set a receive folder and can be NULL
 * The size functions are libpff_file_get_write_size and
 * libpff_file_get_write_memory_usage, which are available after the file
 * was finalized
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_file_functions_fail(
     libpff_file_t *file,
     libpff_write_item_t *folder,
     int size_functions_result )
{
	uint8_t record_key[ 16 ];

	libcerror_error_t *error        = NULL;
	libpff_write_item_t *write_item = NULL;
	size64_t index_memory_usage     = 0;
	size64_t table_memory_usage     = 0;
	size64_t write_size             = 0;
	uint32_t entry_type             = 0;
	int result                      = 0;

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_encryption_type(
	  file,
	  LIBPFF_ENCRYPTION_TYPE_NONE,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_record_key(
	  file,
	  pff_test_write_api_record_key,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_record_key(
	  file,
	  record_key,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_message_store(
	  file,
	  &write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "write_item",
	 write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	  &write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "write_item",
	 write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder_by_identifier(
	  file,
	  0x8022,
	  &write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "write_item",
	 write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_number(
	  file,
	  pff_test_write_api_guid,
	  16,
	  0x8501,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  (uint8_t *) "Name",
	  4,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  pff_test_write_api_utf16_string,
	  6,
	  &entry_type,
	  &error ) );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 entry_type,
	 (uint32_t) 0 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_receive_folder(
	  file,
	  (uint8_t *) "IPM.Note",
	  8,
	  folder,
	  &error ) );

	if( size_functions_result == -1 )
	{
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_file_get_write_size(
		  file,
		  &write_size,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_file_get_write_memory_usage(
		  file,
		  &index_memory_usage,
		  &table_memory_usage,
		  &error ) );
	}
	else
	{
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_file_get_write_size(
		  file,
		  &write_size,
		  &error ),
		 size_functions_result );

		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_file_get_write_memory_usage(
		  file,
		  &index_memory_usage,
		  &table_memory_usage,
		  &error ),
		 size_functions_result );
	}
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_write_finalize(
	  file,
	  &error ) );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( write_item != NULL )
	{
		libpff_write_item_free(
		 &write_item,
		 NULL );
	}
	return( 0 );
}

/* Tests that the functions that have a write item as their first argument fail,
 * except for libpff_write_item_free
 * The functions that retrieve the type and the identifiers of a write item
 * only fail if the write item is no longer part of a file (is detached)
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_item_functions_fail(
     libpff_write_item_t *write_item,
     int is_detached )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t buffer[ 16 ];

	const uint8_t *values_data[ 2 ]     = { pff_test_write_api_integer_data, pff_test_write_api_integer_data };
	size_t values_data_sizes[ 2 ]       = { 4, 4 };
	libcerror_error_t *error            = NULL;
	libpff_write_item_t *sub_write_item = NULL;
	uint32_t identifier                 = 0;
	uint8_t item_type                   = 0;
	int result                          = 0;

	memory_set(
	 buffer,
	 0,
	 16 );

	if( is_detached != 0 )
	{
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_type(
		  write_item,
		  &item_type,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_identifier(
		  write_item,
		  &identifier,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_entry_identifier(
		  write_item,
		  entry_identifier,
		  LIBPFF_ENTRY_IDENTIFIER_SIZE,
		  &error ) );
	}
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value(
	  write_item,
	  0x3001,
	  LIBPFF_VALUE_TYPE_STRING_UNICODE,
	  buffer,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf8_string(
	  write_item,
	  0x3001,
	  (uint8_t *) "Name",
	  4,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf16_string(
	  write_item,
	  0x3001,
	  pff_test_write_api_utf16_string,
	  6,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_multi_value(
	  write_item,
	  0x7c00,
	  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
	  values_data,
	  values_data_sizes,
	  2,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_open_entry_value_stream(
	  write_item,
	  0x7c01,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_write_entry_value_buffer(
	  write_item,
	  buffer,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_close_entry_value_stream(
	  write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_sub_folder(
	  write_item,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_can_add_message(
	  write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_message(
	  write_item,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_seal_contents(
	  write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_set_associated(
	  write_item,
	  1,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_recipient(
	  write_item,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_attachment(
	  write_item,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_attachment_add_embedded_message(
	  write_item,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( sub_write_item != NULL )
	{
		libpff_write_item_free(
		 &sub_write_item,
		 NULL );
	}
	return( 0 );
}

/* Writes an entry value of a message or an attachment as a stream
 * The data of a string consists of the characters a to z, other data
 * of the byte values 0 to 250, both restart with every stream buffer
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_write_stream(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_type,
     size_t data_size )
{
	uint8_t buffer[ PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE ];

	size_t buffer_offset = 0;
	size_t data_offset   = 0;
	size_t write_size    = 0;

	for( buffer_offset = 0;
	     buffer_offset < PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE;
	     buffer_offset++ )
	{
		if( value_type != LIBPFF_VALUE_TYPE_STRING_UNICODE )
		{
			buffer[ buffer_offset ] = (uint8_t) ( buffer_offset % 251 );
		}
		else if( ( buffer_offset % 2 ) == 0 )
		{
			buffer[ buffer_offset ] = (uint8_t) ( 'a' + ( ( buffer_offset / 2 ) % 26 ) );
		}
		else
		{
			buffer[ buffer_offset ] = 0;
		}
	}
	if( libpff_write_item_open_entry_value_stream(
	     write_item,
	     entry_type,
	     value_type,
	     NULL ) != 1 )
	{
		return( 0 );
	}
	while( data_offset < data_size )
	{
		write_size = data_size - data_offset;

		if( write_size > PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE )
		{
			write_size = PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE;
		}
		if( libpff_write_item_write_entry_value_buffer(
		     write_item,
		     buffer,
		     write_size,
		     NULL ) != (ssize_t) write_size )
		{
			return( 0 );
		}
		data_offset += write_size;
	}
	if( libpff_write_item_close_entry_value_stream(
	     write_item,
	     NULL ) != 1 )
	{
		return( 0 );
	}
	return( 1 );
}

/* Adds a recipient to a message and commits it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_write_recipient(
     libpff_write_item_t *message )
{
	libpff_write_item_t *recipient = NULL;
	uint32_t identifier            = 0;
	int result                     = 0;

	if( libpff_write_message_add_recipient(
	     message,
	     &recipient,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     recipient,
	     0x3001,
	     (uint8_t *) "Recipient",
	     9,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     recipient,
	     0x3003,
	     (uint8_t *) "recipient@example.com",
	     21,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value(
	     recipient,
	     0x0c15,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     pff_test_write_api_integer_data,
	     4,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_commit(
	     recipient,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_get_identifier(
	     recipient,
	     &identifier,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	result = 1;

on_error:
	if( libpff_write_item_free(
	     &recipient,
	     NULL ) != 1 )
	{
		result = 0;
	}
	return( result );
}

/* Adds an attachment to a message
 * The attachment has data if the data size is not 0, written as a value
 * if smaller than 4096 bytes and as a stream otherwise, or an embedded
 * message with a recipient and an attachment
 * The attachment is committed or freed with an open stream or
 * with an uncommitted embedded message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_write_attachment(
     libpff_write_item_t *message,
     size_t data_size,
     int commit )
{
	uint8_t value_data[ 4096 ];

	libpff_write_item_t *attachment       = NULL;
	libpff_write_item_t *embedded_message = NULL;
	size_t value_data_offset              = 0;
	uint8_t item_type                     = 0;
	int result                            = 0;

	if( libpff_write_message_add_attachment(
	     message,
	     &attachment,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     attachment,
	     0x3707,
	     (uint8_t *) "attachment.bin",
	     14,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( data_size == 0 )
	{
		if( libpff_write_attachment_add_embedded_message(
		     attachment,
		     &embedded_message,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_get_type(
		     embedded_message,
		     &item_type,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( item_type != LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE )
		{
			goto on_error;
		}
		if( libpff_write_item_set_entry_value_utf8_string(
		     embedded_message,
		     0x0037,
		     (uint8_t *) "\x01\x01" "Embedded message",
		     18,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_write_recipient(
		     embedded_message ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_write_attachment(
		     embedded_message,
		     100,
		     1 ) != 1 )
		{
			goto on_error;
		}
		if( commit != 0 )
		{
			if( libpff_write_item_commit(
			     embedded_message,
			     NULL ) != 1 )
			{
				goto on_error;
			}
		}
	}
	else if( data_size < 4096 )
	{
		for( value_data_offset = 0;
		     value_data_offset < data_size;
		     value_data_offset++ )
		{
			value_data[ value_data_offset ] = (uint8_t) ( value_data_offset % 251 );
		}
		if( libpff_write_item_set_entry_value(
		     attachment,
		     0x3701,
		     LIBPFF_VALUE_TYPE_BINARY_DATA,
		     value_data,
		     data_size,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	else if( commit != 0 )
	{
		if( pff_test_write_api_write_stream(
		     attachment,
		     0x3701,
		     LIBPFF_VALUE_TYPE_BINARY_DATA,
		     data_size ) != 1 )
		{
			goto on_error;
		}
	}
	else
	{
		if( libpff_write_item_open_entry_value_stream(
		     attachment,
		     0x3701,
		     LIBPFF_VALUE_TYPE_BINARY_DATA,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_write_entry_value_buffer(
		     attachment,
		     value_data,
		     4096,
		     NULL ) != (ssize_t) 4096 )
		{
			goto on_error;
		}
	}
	if( commit != 0 )
	{
		if( libpff_write_item_commit(
		     attachment,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	result = 1;

on_error:
	if( libpff_write_item_free(
	     &embedded_message,
	     NULL ) != 1 )
	{
		result = 0;
	}
	if( libpff_write_item_free(
	     &attachment,
	     NULL ) != 1 )
	{
		result = 0;
	}
	return( result );
}

/* Adds a message to a folder
 * Message 0 has a recipient, an attachment with data written as a stream,
 * an attachment with an embedded message and discarded attachments,
 * message 1 is an associated message, message 2 has a recipient and
 * an attachment and is discarded, message 3 has a body written as a stream,
 * a multi value and a recipient
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_write_message(
     libpff_write_item_t *folder,
     int message_index,
     uint32_t number_entry_type,
     uint32_t string_entry_type,
     size_t stream_data_size )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];

	const uint8_t *values_data[ 2 ] = { (uint8_t *) "R\0e\0d\0", (uint8_t *) "B\0l\0u\0e\0" };
	size_t values_data_sizes[ 2 ]   = { 6, 8 };
	libpff_write_item_t *message    = NULL;
	uint32_t identifier             = 0;
	uint8_t item_type               = 0;
	int result                      = 0;

	if( libpff_write_folder_can_add_message(
	     folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_folder_add_message(
	     folder,
	     &message,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     message,
	     0x0037,
	     (uint8_t *) "\x01\x01" "Message",
	     9,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value(
	     message,
	     0x0e06,
	     LIBPFF_VALUE_TYPE_FILETIME,
	     pff_test_write_api_filetime_data,
	     8,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value(
	     message,
	     number_entry_type,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     pff_test_write_api_integer_data,
	     4,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( message_index == 1 )
	{
		if( libpff_write_message_set_associated(
		     message,
		     1,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_set_entry_value_utf8_string(
		     message,
		     0x001a,
		     (uint8_t *) "IPM.Configuration.Test",
		     22,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	else
	{
		if( libpff_write_item_set_entry_value_utf8_string(
		     message,
		     0x001a,
		     (uint8_t *) "IPM.Note",
		     8,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_write_recipient(
		     message ) != 1 )
		{
			goto on_error;
		}
	}
	if( message_index == 0 )
	{
		if( pff_test_write_api_write_attachment(
		     message,
		     stream_data_size,
		     1 ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_write_attachment(
		     message,
		     stream_data_size,
		     0 ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_write_attachment(
		     message,
		     0,
		     1 ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_write_attachment(
		     message,
		     0,
		     0 ) != 1 )
		{
			goto on_error;
		}
	}
	else if( message_index == 2 )
	{
		if( pff_test_write_api_write_attachment(
		     message,
		     8192,
		     1 ) != 1 )
		{
			goto on_error;
		}
	}
	else if( message_index == 3 )
	{
		if( pff_test_write_api_write_stream(
		     message,
		     0x1000,
		     LIBPFF_VALUE_TYPE_STRING_UNICODE,
		     stream_data_size & ~( (size_t) 1 ) ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_set_entry_multi_value(
		     message,
		     string_entry_type,
		     LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE,
		     values_data,
		     values_data_sizes,
		     2,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	if( message_index != 2 )
	{
		if( libpff_write_item_commit(
		     message,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_get_type(
		     message,
		     &item_type,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( item_type != ( ( message_index == 1 ) ? LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE : LIBPFF_WRITE_ITEM_TYPE_MESSAGE ) )
		{
			goto on_error;
		}
		if( libpff_write_item_get_identifier(
		     message,
		     &identifier,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_write_item_get_entry_identifier(
		     message,
		     entry_identifier,
		     LIBPFF_ENTRY_IDENTIFIER_SIZE,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	result = 1;

on_error:
	if( libpff_write_item_free(
	     &message,
	     NULL ) != 1 )
	{
		result = 0;
	}
	return( result );
}

/* Writes a file with every public write function:
 * a folder with 2 messages, an associated message and a discarded message,
 * and a folder with 1 message of which the contents are sealed
 * Stops at the first function that fails and frees all write items
 * Returns 1 if successful, which includes that the file was finalized, or 0 if not
 */
int pff_test_write_api_write_file(
     libpff_file_t *file,
     size_t stream_data_size )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t record_key[ 16 ];

	libpff_write_item_t *folder        = NULL;
	libpff_write_item_t *ipm_subtree   = NULL;
	libpff_write_item_t *message_store = NULL;
	libpff_write_item_t *same_folder   = NULL;
	size64_t index_memory_usage        = 0;
	size64_t table_memory_usage        = 0;
	size64_t write_size                = 0;
	uint32_t identifier                = 0;
	uint32_t number_entry_type         = 0;
	uint32_t string_entry_type         = 0;
	uint32_t utf16_string_entry_type   = 0;
	int message_index                  = 0;
	int result                         = 0;

	if( libpff_file_set_encryption_type(
	     file,
	     LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_set_record_key(
	     file,
	     pff_test_write_api_record_key,
	     16,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_get_write_message_store(
	     file,
	     &message_store,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_get_record_key(
	     file,
	     record_key,
	     16,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( memory_compare(
	     record_key,
	     pff_test_write_api_record_key,
	     16 ) != 0 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     message_store,
	     0x3001,
	     (uint8_t *) "Test file",
	     9,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_commit(
	     message_store,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_add_named_property_by_number(
	     file,
	     pff_test_write_api_guid,
	     16,
	     0x8501,
	     &number_entry_type,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_add_named_property_by_utf8_name(
	     file,
	     pff_test_write_api_guid,
	     16,
	     (uint8_t *) "Colors",
	     6,
	     &string_entry_type,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_add_named_property_by_utf16_name(
	     file,
	     pff_test_write_api_guid,
	     16,
	     pff_test_write_api_utf16_string,
	     6,
	     &utf16_string_entry_type,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_get_write_folder(
	     file,
	     LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	     &ipm_subtree,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	/* The first folder
	 */
	if( libpff_write_folder_add_sub_folder(
	     ipm_subtree,
	     &folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf16_string(
	     folder,
	     0x3001,
	     pff_test_write_api_utf16_string,
	     6,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     folder,
	     0x3613,
	     (uint8_t *) "IPF.Note",
	     8,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value(
	     folder,
	     utf16_string_entry_type,
	     LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	     pff_test_write_api_integer_data,
	     4,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_get_identifier(
	     folder,
	     &identifier,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_get_entry_identifier(
	     folder,
	     entry_identifier,
	     LIBPFF_ENTRY_IDENTIFIER_SIZE,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_get_write_folder_by_identifier(
	     file,
	     identifier,
	     &same_folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_set_receive_folder(
	     file,
	     (uint8_t *) "IPM.Note",
	     8,
	     same_folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_free(
	     &same_folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	for( message_index = 0;
	     message_index < 4;
	     message_index++ )
	{
		if( pff_test_write_api_write_message(
		     folder,
		     message_index,
		     number_entry_type,
		     string_entry_type,
		     stream_data_size ) != 1 )
		{
			goto on_error;
		}
	}
	if( libpff_write_item_commit(
	     folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_free(
	     &folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	/* The second folder
	 */
	if( libpff_write_folder_add_sub_folder(
	     ipm_subtree,
	     &folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_set_entry_value_utf8_string(
	     folder,
	     0x3001,
	     (uint8_t *) "Sealed",
	     6,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( pff_test_write_api_write_message(
	     folder,
	     4,
	     number_entry_type,
	     string_entry_type,
	     stream_data_size ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_folder_seal_contents(
	     folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_folder_can_add_message(
	     folder,
	     NULL ) != 0 )
	{
		goto on_error;
	}
	if( libpff_file_get_write_size(
	     file,
	     &write_size,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_get_write_memory_usage(
	     file,
	     &index_memory_usage,
	     &table_memory_usage,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_free(
	     &folder,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_free(
	     &ipm_subtree,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_write_item_free(
	     &message_store,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	if( libpff_file_write_finalize(
	     file,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	result = 1;

on_error:
	if( libpff_write_item_free(
	     &same_folder,
	     NULL ) != 1 )
	{
		result = 0;
	}
	if( libpff_write_item_free(
	     &folder,
	     NULL ) != 1 )
	{
		result = 0;
	}
	if( libpff_write_item_free(
	     &ipm_subtree,
	     NULL ) != 1 )
	{
		result = 0;
	}
	if( libpff_write_item_free(
	     &message_store,
	     NULL ) != 1 )
	{
		result = 0;
	}
	return( result );
}

/* Reads a message: its recipients and its attachments
 * The data of an attachment must be the data written by
 * pff_test_write_api_write_attachment
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_read_message(
     libpff_item_t *message,
     pff_test_write_api_counts_t *counts,
     int recursion_depth )
{
	uint8_t buffer[ PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE ];

	libpff_item_t *attachment       = NULL;
	libpff_item_t *embedded_message = NULL;
	libpff_item_t *recipients       = NULL;
	size64_t data_offset            = 0;
	size64_t data_size              = 0;
	size_t buffer_offset            = 0;
	size_t read_size                = 0;
	ssize_t read_count              = 0;
	int attachment_index            = 0;
	int attachment_type             = 0;
	int number_of_attachments       = 0;
	int number_of_record_sets       = 0;
	int result                      = 0;

	if( recursion_depth > 8 )
	{
		return( 0 );
	}
	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          NULL );

	if( result == -1 )
	{
		goto on_error;
	}
	else if( result != 0 )
	{
		if( libpff_item_get_number_of_record_sets(
		     recipients,
		     &number_of_record_sets,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		counts->number_of_recipients += number_of_record_sets;

		if( libpff_item_free(
		     &recipients,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	if( libpff_message_get_number_of_attachments(
	     message,
	     &number_of_attachments,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	for( attachment_index = 0;
	     attachment_index < number_of_attachments;
	     attachment_index++ )
	{
		if( libpff_message_get_attachment(
		     message,
		     attachment_index,
		     &attachment,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( libpff_attachment_get_type(
		     attachment,
		     &attachment_type,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( attachment_type == LIBPFF_ATTACHMENT_TYPE_ITEM )
		{
			if( libpff_attachment_get_item(
			     attachment,
			     &embedded_message,
			     NULL ) != 1 )
			{
				goto on_error;
			}
			counts->number_of_embedded_messages += 1;

			if( pff_test_write_api_read_message(
			     embedded_message,
			     counts,
			     recursion_depth + 1 ) != 1 )
			{
				goto on_error;
			}
			if( libpff_item_free(
			     &embedded_message,
			     NULL ) != 1 )
			{
				goto on_error;
			}
		}
		else if( attachment_type == LIBPFF_ATTACHMENT_TYPE_DATA )
		{
			if( libpff_attachment_get_data_size(
			     attachment,
			     &data_size,
			     NULL ) != 1 )
			{
				goto on_error;
			}
			data_offset = 0;

			while( data_offset < data_size )
			{
				read_size = PFF_TEST_WRITE_API_STREAM_BUFFER_SIZE;

				if( (size64_t) read_size > ( data_size - data_offset ) )
				{
					read_size = (size_t) ( data_size - data_offset );
				}
				read_count = libpff_attachment_data_read_buffer(
				              attachment,
				              buffer,
				              read_size,
				              NULL );

				if( read_count != (ssize_t) read_size )
				{
					goto on_error;
				}
				for( buffer_offset = 0;
				     buffer_offset < read_size;
				     buffer_offset++ )
				{
					if( buffer[ buffer_offset ] != (uint8_t) ( buffer_offset % 251 ) )
					{
						goto on_error;
					}
				}
				data_offset += read_size;
			}
		}
		else
		{
			goto on_error;
		}
		counts->number_of_attachments += 1;

		if( libpff_item_free(
		     &attachment,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	return( 1 );

on_error:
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
	if( recipients != NULL )
	{
		libpff_item_free(
		 &recipients,
		 NULL );
	}
	return( 0 );
}

/* Reads a folder: its messages, associated messages and sub folders
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_read_folder(
     libpff_item_t *folder,
     pff_test_write_api_counts_t *counts,
     int recursion_depth )
{
	libpff_item_t *sub_item = NULL;
	int number_of_sub_items = 0;
	int sub_item_index      = 0;

	if( recursion_depth > 8 )
	{
		return( 0 );
	}
	counts->number_of_folders += 1;

	if( libpff_folder_get_number_of_sub_messages(
	     folder,
	     &number_of_sub_items,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	for( sub_item_index = 0;
	     sub_item_index < number_of_sub_items;
	     sub_item_index++ )
	{
		if( libpff_folder_get_sub_message(
		     folder,
		     sub_item_index,
		     &sub_item,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		counts->number_of_messages += 1;

		if( pff_test_write_api_read_message(
		     sub_item,
		     counts,
		     recursion_depth + 1 ) != 1 )
		{
			goto on_error;
		}
		if( libpff_item_free(
		     &sub_item,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	if( libpff_folder_get_number_of_sub_associated_contents(
	     folder,
	     &number_of_sub_items,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	for( sub_item_index = 0;
	     sub_item_index < number_of_sub_items;
	     sub_item_index++ )
	{
		if( libpff_folder_get_sub_associated_content(
		     folder,
		     sub_item_index,
		     &sub_item,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		counts->number_of_associated_messages += 1;

		if( pff_test_write_api_read_message(
		     sub_item,
		     counts,
		     recursion_depth + 1 ) != 1 )
		{
			goto on_error;
		}
		if( libpff_item_free(
		     &sub_item,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	if( libpff_folder_get_number_of_sub_folders(
	     folder,
	     &number_of_sub_items,
	     NULL ) != 1 )
	{
		goto on_error;
	}
	for( sub_item_index = 0;
	     sub_item_index < number_of_sub_items;
	     sub_item_index++ )
	{
		if( libpff_folder_get_sub_folder(
		     folder,
		     sub_item_index,
		     &sub_item,
		     NULL ) != 1 )
		{
			goto on_error;
		}
		if( pff_test_write_api_read_folder(
		     sub_item,
		     counts,
		     recursion_depth + 1 ) != 1 )
		{
			goto on_error;
		}
		if( libpff_item_free(
		     &sub_item,
		     NULL ) != 1 )
		{
			goto on_error;
		}
	}
	return( 1 );

on_error:
	if( sub_item != NULL )
	{
		libpff_item_free(
		 &sub_item,
		 NULL );
	}
	return( 0 );
}

/* Reads all folders, messages, recipients and attachments of a file opened for reading
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_read_file(
     libpff_file_t *file,
     pff_test_write_api_counts_t *counts )
{
	libpff_item_t *root_folder = NULL;
	int result                 = 0;

	counts->number_of_folders             = 0;
	counts->number_of_messages            = 0;
	counts->number_of_associated_messages = 0;
	counts->number_of_embedded_messages   = 0;
	counts->number_of_attachments         = 0;
	counts->number_of_recipients          = 0;

	if( libpff_file_is_corrupted(
	     file,
	     NULL ) != 0 )
	{
		return( 0 );
	}
	if( libpff_file_get_root_folder(
	     file,
	     &root_folder,
	     NULL ) != 1 )
	{
		return( 0 );
	}
	result = pff_test_write_api_read_folder(
	          root_folder,
	          counts,
	          0 );

	if( libpff_item_free(
	     &root_folder,
	     NULL ) != 1 )
	{
		result = 0;
	}
	return( result );
}

/* Determines if the counts are those of a file written by pff_test_write_api_write_file
 * or, if not complete, those of a part of it
 * Returns 1 if so or 0 if not
 */
int pff_test_write_api_check_counts(
     const pff_test_write_api_counts_t *counts,
     int is_complete )
{
	int result = 1;

	if( is_complete != 0 )
	{
		if( ( counts->number_of_messages != PFF_TEST_WRITE_API_NUMBER_OF_MESSAGES )
		 || ( counts->number_of_associated_messages != PFF_TEST_WRITE_API_NUMBER_OF_ASSOCIATED )
		 || ( counts->number_of_embedded_messages != PFF_TEST_WRITE_API_NUMBER_OF_EMBEDDED )
		 || ( counts->number_of_attachments != PFF_TEST_WRITE_API_NUMBER_OF_ATTACHMENTS )
		 || ( counts->number_of_recipients != PFF_TEST_WRITE_API_NUMBER_OF_RECIPIENTS ) )
		{
			result = 0;
		}
	}
	else if( ( counts->number_of_messages > PFF_TEST_WRITE_API_NUMBER_OF_MESSAGES )
	      || ( counts->number_of_associated_messages > PFF_TEST_WRITE_API_NUMBER_OF_ASSOCIATED )
	      || ( counts->number_of_embedded_messages > PFF_TEST_WRITE_API_NUMBER_OF_EMBEDDED )
	      || ( counts->number_of_attachments > PFF_TEST_WRITE_API_NUMBER_OF_ATTACHMENTS )
	      || ( counts->number_of_recipients > PFF_TEST_WRITE_API_NUMBER_OF_RECIPIENTS ) )
	{
		result = 0;
	}
	if( result == 0 )
	{
		fprintf(
		 stdout,
		 "Unexpected number of messages: %d, associated messages: %d, embedded messages: %d, attachments: %d, recipients: %d\n",
		 counts->number_of_messages,
		 counts->number_of_associated_messages,
		 counts->number_of_embedded_messages,
		 counts->number_of_attachments,
		 counts->number_of_recipients );
	}
	return( result );
}

/* Tests the functions that have a file as their first argument
 * with invalid arguments
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_file_arguments(
     void )
{
	uint8_t record_key[ 16 ];

	libpff_write_item_t *write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	libpff_write_item_t *other_write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	libbfio_handle_t *file_io_handle       = NULL;
	libbfio_handle_t *other_file_io_handle = NULL;
	libcerror_error_t *error               = NULL;
	libpff_file_t *file                    = NULL;
	libpff_file_t *other_file              = NULL;
	libpff_write_item_t *write_item        = NULL;
	size64_t index_memory_usage            = 0;
	size64_t table_memory_usage            = 0;
	size64_t write_size                    = 0;
	uint32_t entry_type                    = 0;
	int item_index                         = 0;
	int result                             = 0;

	result = pff_test_write_api_open_sparse(
	          &file,
	          &file_io_handle,
	          -1,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test the functions of a file without a file
	 */
	result = pff_test_write_api_file_functions_fail(
	          NULL,
	          NULL,
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libpff_file_set_encryption_type
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_encryption_type(
	  file,
	  LIBPFF_ENCRYPTION_TYPE_HIGH,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_encryption_type(
	  file,
	  0xff,
	  &error ) );

	/* Test libpff_file_set_record_key
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_record_key(
	  file,
	  NULL,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_record_key(
	  file,
	  pff_test_write_api_record_key,
	  0,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_record_key(
	  file,
	  pff_test_write_api_record_key,
	  15,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_record_key(
	  file,
	  pff_test_write_api_record_key,
	  17,
	  &error ) );

	/* Test libpff_file_get_write_message_store
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_message_store(
	  file,
	  NULL,
	  &error ) );

	write_item = (libpff_write_item_t *) 0x12345678UL;

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_message_store(
	  file,
	  &write_item,
	  &error ) );

	/* Test libpff_file_get_write_folder
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_ROOT,
	  &write_item,
	  &error ) );

	write_item = NULL;

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_ROOT,
	  NULL,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder(
	  file,
	  0,
	  &write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_DELETED_ITEMS + 1,
	  &write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder(
	  file,
	  -1,
	  &write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "write_item",
	 write_item );

	/* Test libpff_file_get_write_folder_by_identifier
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder_by_identifier(
	  file,
	  0x8022,
	  NULL,
	  &error ) );

	write_item = (libpff_write_item_t *) 0x12345678UL;

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_folder_by_identifier(
	  file,
	  0x8022,
	  &write_item,
	  &error ) );

	write_item = NULL;

	/* Test libpff_file_add_named_property_by_number
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_number(
	  file,
	  NULL,
	  16,
	  0x8501,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_number(
	  file,
	  pff_test_write_api_guid,
	  15,
	  0x8501,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_number(
	  file,
	  pff_test_write_api_guid,
	  17,
	  0x8501,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_number(
	  file,
	  pff_test_write_api_guid,
	  16,
	  0x8501,
	  NULL,
	  &error ) );

	/* Test libpff_file_add_named_property_by_utf8_name
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  NULL,
	  16,
	  (uint8_t *) "Name",
	  4,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  pff_test_write_api_guid,
	  15,
	  (uint8_t *) "Name",
	  4,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  NULL,
	  4,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  (uint8_t *) "Name",
	  0,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  (uint8_t *) "\xff\xfe\xfd\xfc",
	  4,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf8_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  (uint8_t *) "Name",
	  4,
	  NULL,
	  &error ) );

	/* Test libpff_file_add_named_property_by_utf16_name
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  NULL,
	  16,
	  pff_test_write_api_utf16_string,
	  6,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  pff_test_write_api_guid,
	  15,
	  pff_test_write_api_utf16_string,
	  6,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  NULL,
	  6,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  pff_test_write_api_utf16_string,
	  0,
	  &entry_type,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  pff_test_write_api_utf16_string,
	  6,
	  NULL,
	  &error ) );

	/* A surrogate that is not part of a surrogate pair is not valid
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_add_named_property_by_utf16_name(
	  file,
	  pff_test_write_api_guid,
	  16,
	  pff_test_write_api_invalid_utf16_string,
	  4,
	  &entry_type,
	  &error ) );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry_type",
	 entry_type,
	 (uint32_t) 0 );

	/* Test libpff_file_get_write_size
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_size(
	  file,
	  NULL,
	  &error ) );

	/* Test libpff_file_get_write_memory_usage
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_memory_usage(
	  file,
	  NULL,
	  &table_memory_usage,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_write_memory_usage(
	  file,
	  &index_memory_usage,
	  NULL,
	  &error ) );

	/* None of the calls with invalid arguments changed the state of the file:
	 * the encryption type and the record key can still be set
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_set_encryption_type(
	  file,
	  LIBPFF_ENCRYPTION_TYPE_NONE,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_set_record_key(
	  file,
	  pff_test_write_api_record_key,
	  16,
	  &error ),
	 1 );

	result = pff_test_write_api_create_items(
	          file,
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The encryption type and the record key cannot be set after
	 * a write item was retrieved
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_encryption_type(
	  file,
	  LIBPFF_ENCRYPTION_TYPE_NONE,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_record_key(
	  file,
	  pff_test_write_api_record_key,
	  16,
	  &error ) );

	/* Test libpff_file_get_record_key
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_record_key(
	  file,
	  NULL,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_record_key(
	  file,
	  record_key,
	  15,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_get_record_key(
	  file,
	  record_key,
	  (size_t) SSIZE_MAX + 1,
	  &error ) );

	/* Test libpff_file_get_write_folder_by_identifier with
	 * identifiers that are not those of a folder
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_folder_by_identifier(
	  file,
	  0,
	  &write_item,
	  &error ),
	 0 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_folder_by_identifier(
	  file,
	  0x21,
	  &write_item,
	  &error ),
	 0 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_folder_by_identifier(
	  file,
	  0x00200002UL,
	  &write_item,
	  &error ),
	 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "write_item",
	 write_item );

	/* Test libpff_file_set_receive_folder
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_receive_folder(
	  file,
	  NULL,
	  8,
	  write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_receive_folder(
	  file,
	  (uint8_t *) "\xff\xfe\xfd\xfc",
	  4,
	  write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_receive_folder(
	  file,
	  (uint8_t *) "IPM.Note",
	  8,
	  NULL,
	  &error ) );

	for( item_index = 0;
	     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
	     item_index++ )
	{
		if( item_index == PFF_TEST_WRITE_API_ITEM_FOLDER )
		{
			continue;
		}
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_file_set_receive_folder(
		  file,
		  (uint8_t *) "IPM.Note",
		  8,
		  write_items[ item_index ],
		  &error ) );
	}
	/* Test libpff_file_set_receive_folder with a folder of another file
	 */
	result = pff_test_write_api_open_sparse(
	          &other_file,
	          &other_file_io_handle,
	          -1,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_create_items(
	          other_file,
	          other_write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_set_receive_folder(
	  file,
	  (uint8_t *) "IPM.Note",
	  8,
	  other_write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  &error ) );

	result = pff_test_write_api_free_items(
	          other_write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_close(
	  other_file,
	  &error ) );

	result = pff_test_write_api_free_sparse(
	          &other_file,
	          &other_file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The file is still writable
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_set_receive_folder(
	  file,
	  (uint8_t *) "IPM.Note",
	  8,
	  write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_size(
	  file,
	  &write_size,
	  &error ),
	 1 );

	/* A file with write items that are not committed cannot be finalized,
	 * which does not change the state of the file
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_write_finalize(
	  file,
	  &error ) );

	result = pff_test_write_api_free_items(
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_write_finalize(
	  file,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	result = pff_test_write_api_sparse_has_signature(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_free_sparse(
	          &file,
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_write_api_free_items(
	 other_write_items );

	pff_test_write_api_free_items(
	 write_items );

	if( other_file != NULL )
	{
		libpff_file_free(
		 &other_file,
		 NULL );
	}
	if( other_file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &other_file_io_handle,
		 NULL );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the functions that have a file as their first argument
 * with a file that is not opened, is opened for reading, was finalized,
 * was aborted and was closed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_file_states(
     void )
{
	char aborted_filename[ 1024 ];
	char filename[ 1024 ];

	pff_test_write_api_counts_t counts;

	libcerror_error_t *error    = NULL;
	libpff_file_t *file         = NULL;
	libpff_write_item_t *folder = NULL;
	int result                  = 0;

	aborted_filename[ 0 ] = 0;
	filename[ 0 ]         = 0;

	result = pff_test_write_functions_get_filename(
	          aborted_filename,
	          sizeof( aborted_filename ),
	          pff_test_write_api_output_directory,
	          "pff_test_write_api.aborted.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_api_output_directory,
	          "pff_test_write_api.file_states.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_initialize(
	  &file,
	  &error ),
	 1 );

	/* Test a file that is not opened
	 */
	result = pff_test_write_api_file_functions_fail(
	          file,
	          NULL,
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a file that was finalized
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_open(
	  file,
	  filename,
	  LIBPFF_OPEN_WRITE,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	  &folder,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &folder,
	  &error ),
	 1 );

	result = pff_test_write_api_write_file(
	          file,
	          20000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* The encryption type could not be set after a write item was
	 * retrieved, which did not change the state of the file
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_close(
	  file,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_open(
	  file,
	  filename,
	  LIBPFF_OPEN_WRITE,
	  &error ),
	 1 );

	result = pff_test_write_api_write_file(
	          file,
	          20000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_file_functions_fail(
	          file,
	          NULL,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	/* Test a file that was closed
	 */
	result = pff_test_write_api_file_functions_fail(
	          file,
	          NULL,
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test a file that is opened for reading
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_open(
	  file,
	  filename,
	  LIBPFF_OPEN_READ,
	  &error ),
	 1 );

	result = pff_test_write_api_file_functions_fail(
	          file,
	          NULL,
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_read_file(
	          file,
	          &counts );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_check_counts(
	          &counts,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	/* Test a file that was aborted
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_open(
	  file,
	  aborted_filename,
	  LIBPFF_OPEN_WRITE,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_get_write_folder(
	  file,
	  LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	  &folder,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_signal_abort(
	  file,
	  &error ),
	 1 );

	result = pff_test_write_api_file_functions_fail(
	          file,
	          folder,
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_item_functions_fail(
	          folder,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	result = pff_test_write_api_item_functions_fail(
	          folder,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &folder,
	  &error ),
	 1 );

	/* The file that was aborted has no signature
	 */
	result = pff_test_write_functions_file_has_signature(
	          aborted_filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_free(
	  &file,
	  &error ),
	 1 );

	remove(
	 aborted_filename );

	pff_test_write_api_remove(
	 filename );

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
	if( aborted_filename[ 0 ] != 0 )
	{
		remove(
		 aborted_filename );
	}
	if( filename[ 0 ] != 0 )
	{
		pff_test_write_api_remove(
		 filename );
	}
	return( 0 );
}

/* Tests the functions that have a write item as their first argument
 * with invalid arguments
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_item_arguments(
     void )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t buffer[ 16 ];

	libpff_write_item_t *write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	const uint8_t *values_data[ 2 ]  = { pff_test_write_api_integer_data, pff_test_write_api_integer_data };
	const uint8_t *invalid_data[ 2 ] = { pff_test_write_api_integer_data, NULL };
	size_t values_data_sizes[ 2 ]    = { 4, 4 };
	size_t invalid_data_sizes[ 2 ]   = { 4, 3 };
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *message     = NULL;
	libpff_write_item_t *write_item  = NULL;
	uint32_t identifier              = 0;
	uint8_t item_type                = 0;
	int item_index                   = 0;
	int result                       = 0;

	memory_set(
	 buffer,
	 0,
	 16 );

	result = pff_test_write_api_open_sparse(
	          &file,
	          &file_io_handle,
	          -1,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_create_items(
	          file,
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	folder  = write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ];
	message = write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ];

	/* Test the functions of a write item without a write item
	 */
	result = pff_test_write_api_item_functions_fail(
	          NULL,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test libpff_write_item_free
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_free(
	  NULL,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &write_item,
	  &error ),
	 1 );

	for( item_index = 0;
	     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
	     item_index++ )
	{
		/* Test libpff_write_item_get_type
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_type(
		  write_items[ item_index ],
		  NULL,
		  &error ) );

		/* Test libpff_write_item_get_identifier
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_identifier(
		  write_items[ item_index ],
		  NULL,
		  &error ) );

		/* Test libpff_write_item_get_entry_identifier
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_entry_identifier(
		  write_items[ item_index ],
		  NULL,
		  LIBPFF_ENTRY_IDENTIFIER_SIZE,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_entry_identifier(
		  write_items[ item_index ],
		  entry_identifier,
		  LIBPFF_ENTRY_IDENTIFIER_SIZE - 1,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_get_entry_identifier(
		  write_items[ item_index ],
		  entry_identifier,
		  (size_t) SSIZE_MAX + 1,
		  &error ) );

		/* Test libpff_write_item_set_entry_value
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  pff_test_write_api_integer_data,
		  4,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0xffff,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  pff_test_write_api_integer_data,
		  4,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x00010000UL,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  pff_test_write_api_integer_data,
		  4,
		  &error ) );

		/* An entry type of a named property that is not part of the name to id map
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x9000,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  pff_test_write_api_integer_data,
		  4,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x7c00,
		  0x00010003UL,
		  pff_test_write_api_integer_data,
		  4,
		  &error ) );

		/* An unsupported value type
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x7c00,
		  0x0001,
		  pff_test_write_api_integer_data,
		  4,
		  &error ) );

		/* A value data size that does not match the value type
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  pff_test_write_api_integer_data,
		  3,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_STRING_UNICODE,
		  buffer,
		  3,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_BINARY_DATA,
		  NULL,
		  4,
		  &error ) );

		/* Test libpff_write_item_set_entry_value_utf8_string
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf8_string(
		  write_items[ item_index ],
		  0x7c00,
		  NULL,
		  4,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf8_string(
		  write_items[ item_index ],
		  0x7c00,
		  (uint8_t *) "\xff\xfe\xfd\xfc",
		  4,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf8_string(
		  write_items[ item_index ],
		  0,
		  (uint8_t *) "Name",
		  4,
		  &error ) );

		/* Test libpff_write_item_set_entry_value_utf16_string
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf16_string(
		  write_items[ item_index ],
		  0x7c00,
		  NULL,
		  6,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf16_string(
		  write_items[ item_index ],
		  0,
		  pff_test_write_api_utf16_string,
		  6,
		  &error ) );

		/* A surrogate that is not part of a surrogate pair is not valid:
		 * a high surrogate without low surrogate, a low surrogate without
		 * high surrogate and a high surrogate at the end of the string
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf16_string(
		  write_items[ item_index ],
		  0x7c00,
		  pff_test_write_api_invalid_utf16_string,
		  4,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf16_string(
		  write_items[ item_index ],
		  0x7c00,
		  &( pff_test_write_api_invalid_utf16_string[ 2 ] ),
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_value_utf16_string(
		  write_items[ item_index ],
		  0x7c00,
		  pff_test_write_api_invalid_utf16_string,
		  2,
		  &error ) );

		/* Test libpff_write_item_set_entry_multi_value
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  values_data,
		  values_data_sizes,
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  0x00011003UL,
		  values_data,
		  values_data_sizes,
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
		  NULL,
		  values_data_sizes,
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
		  values_data,
		  NULL,
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
		  values_data,
		  values_data_sizes,
		  -1,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
		  invalid_data,
		  values_data_sizes,
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
		  values_data,
		  invalid_data_sizes,
		  2,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_set_entry_multi_value(
		  write_items[ item_index ],
		  0,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_INTEGER_32BIT_SIGNED,
		  values_data,
		  values_data_sizes,
		  2,
		  &error ) );

		/* Test libpff_write_item_open_entry_value_stream
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_open_entry_value_stream(
		  write_items[ item_index ],
		  0,
		  LIBPFF_VALUE_TYPE_BINARY_DATA,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_open_entry_value_stream(
		  write_items[ item_index ],
		  0x00010000UL,
		  LIBPFF_VALUE_TYPE_BINARY_DATA,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_open_entry_value_stream(
		  write_items[ item_index ],
		  0x9000,
		  LIBPFF_VALUE_TYPE_BINARY_DATA,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_open_entry_value_stream(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_open_entry_value_stream(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_MULTI_VALUE_BINARY_DATA,
		  &error ) );

		/* Object data is supported for the entry type 0x3701 of an attachment only
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_open_entry_value_stream(
		  write_items[ item_index ],
		  0x7c00,
		  LIBPFF_VALUE_TYPE_OBJECT,
		  &error ) );

		if( item_index != PFF_TEST_WRITE_API_ITEM_ATTACHMENT )
		{
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_item_open_entry_value_stream(
			  write_items[ item_index ],
			  0x3701,
			  LIBPFF_VALUE_TYPE_OBJECT,
			  &error ) );
		}
		/* Test libpff_write_item_write_entry_value_buffer and
		 * libpff_write_item_close_entry_value_stream without an open stream
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_write_entry_value_buffer(
		  write_items[ item_index ],
		  buffer,
		  16,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_close_entry_value_stream(
		  write_items[ item_index ],
		  &error ) );
	}
	/* Test libpff_write_item_write_entry_value_buffer with an open stream
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_open_entry_value_stream(
	  message,
	  0x7c00,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_write_entry_value_buffer(
	  message,
	  NULL,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_write_entry_value_buffer(
	  message,
	  buffer,
	  (size_t) SSIZE_MAX + 1,
	  &error ) );

	/* The invalid arguments did not close the stream
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_write_entry_value_buffer(
	  message,
	  buffer,
	  16,
	  &error ),
	 16 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_close_entry_value_stream(
	  message,
	  &error ),
	 1 );

	/* Test libpff_write_folder_add_sub_folder
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_sub_folder(
	  folder,
	  NULL,
	  &error ) );

	write_item = (libpff_write_item_t *) 0x12345678UL;

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_sub_folder(
	  folder,
	  &write_item,
	  &error ) );

	/* Test libpff_write_folder_add_message
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_message(
	  folder,
	  &write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_message(
	  folder,
	  NULL,
	  &error ) );

	/* Test libpff_write_message_set_associated
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_set_associated(
	  message,
	  2,
	  &error ) );

	/* Test libpff_write_message_add_recipient
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_recipient(
	  message,
	  NULL,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_recipient(
	  message,
	  &write_item,
	  &error ) );

	/* Test libpff_write_message_add_attachment
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_attachment(
	  message,
	  NULL,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_attachment(
	  message,
	  &write_item,
	  &error ) );

	write_item = NULL;

	/* Test libpff_write_attachment_add_embedded_message
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_message_add_attachment(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ],
	  &write_item,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_attachment_add_embedded_message(
	  write_item,
	  NULL,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_attachment_add_embedded_message(
	  write_item,
	  &folder,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &write_item,
	  &error ),
	 1 );

	/* None of the calls with invalid arguments changed the write items
	 */
	for( item_index = 0;
	     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
	     item_index++ )
	{
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_get_type(
		  write_items[ item_index ],
		  &item_type,
		  &error ),
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "item_type",
		 item_type,
		 (uint8_t) ( item_index + 1 ) );
	}
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_identifier(
	  folder,
	  &identifier,
	  &error ),
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 ( identifier & 0x1f ),
	 (uint32_t) 0x02 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_RECIPIENT ],
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE ],
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ATTACHMENT ],
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ],
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ],
	  &error ),
	 1 );

	result = pff_test_write_api_free_items(
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_write_finalize(
	  file,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	result = pff_test_write_api_free_sparse(
	          &file,
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( ( write_item != NULL )
	 && ( write_item != (libpff_write_item_t *) 0x12345678UL ) )
	{
		libpff_write_item_free(
		 &write_item,
		 NULL );
	}
	pff_test_write_api_free_items(
	 write_items );

	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the functions that have a write item as their first argument
 * with every type of write item
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_item_types(
     void )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t buffer[ 16 ];

	libpff_write_item_t *write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	libbfio_handle_t *file_io_handle    = NULL;
	libcerror_error_t *error            = NULL;
	libpff_file_t *file                 = NULL;
	libpff_write_item_t *sub_write_item = NULL;
	libpff_write_item_t *write_item     = NULL;
	uint32_t identifier                 = 0;
	uint8_t item_type                   = 0;
	int is_folder                       = 0;
	int is_message                      = 0;
	int item_index                      = 0;
	int result                          = 0;

	memory_set(
	 buffer,
	 0,
	 16 );

	result = pff_test_write_api_open_sparse(
	          &file,
	          &file_io_handle,
	          -1,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_create_items(
	          file,
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( item_index = 0;
	     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
	     item_index++ )
	{
		write_item = write_items[ item_index ];
		is_folder  = ( item_index == PFF_TEST_WRITE_API_ITEM_FOLDER );
		is_message = ( ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE )
		            || ( item_index == PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE )
		            || ( item_index == PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE ) );

		/* Every write item has a type
		 */
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_get_type(
		  write_item,
		  &item_type,
		  &error ),
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "item_type",
		 item_type,
		 (uint8_t) ( item_index + 1 ) );

		/* The message store and a folder have an identifier,
		 * a message, an attachment and a recipient have none before they are committed
		 */
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_get_identifier(
		  write_item,
		  &identifier,
		  &error ),
		 ( ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE_STORE ) || ( is_folder != 0 ) ) ? 1 : 0 );

		/* Only a folder and a committed message have an entry identifier
		 */
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_get_entry_identifier(
		  write_item,
		  entry_identifier,
		  LIBPFF_ENTRY_IDENTIFIER_SIZE,
		  &error ),
		 ( is_folder != 0 ) ? 1 : 0 );

		/* Every write item has entry values
		 */
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_set_entry_value_utf8_string(
		  write_item,
		  0x3001,
		  (uint8_t *) "Name",
		  4,
		  &error ),
		 1 );

		/* The entries maintained by the library are not stored
		 */
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_set_entry_value(
		  write_item,
		  0x0ff8,
		  LIBPFF_VALUE_TYPE_BINARY_DATA,
		  buffer,
		  16,
		  &error ),
		 0 );

		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_set_entry_value(
		  write_item,
		  0x6610,
		  LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		  pff_test_write_api_integer_data,
		  4,
		  &error ),
		 0 );

		/* Only messages and attachments have entry value streams
		 */
		if( ( is_message != 0 )
		 || ( item_index == PFF_TEST_WRITE_API_ITEM_ATTACHMENT ) )
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_open_entry_value_stream(
			  write_item,
			  0x0ff8,
			  LIBPFF_VALUE_TYPE_BINARY_DATA,
			  &error ),
			 0 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_open_entry_value_stream(
			  write_item,
			  0x7c00,
			  LIBPFF_VALUE_TYPE_BINARY_DATA,
			  &error ),
			 1 );

			/* Only one stream can be open
			 */
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_item_open_entry_value_stream(
			  write_item,
			  0x7c01,
			  LIBPFF_VALUE_TYPE_BINARY_DATA,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_write_entry_value_buffer(
			  write_item,
			  buffer,
			  16,
			  &error ),
			 16 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_close_entry_value_stream(
			  write_item,
			  &error ),
			 1 );
		}
		else
		{
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_item_open_entry_value_stream(
			  write_item,
			  0x7c00,
			  LIBPFF_VALUE_TYPE_BINARY_DATA,
			  &error ) );
		}
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_write_entry_value_buffer(
		  write_item,
		  buffer,
		  16,
		  &error ) );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_item_close_entry_value_stream(
		  write_item,
		  &error ) );

		/* Only folders have sub folders and messages
		 */
		if( is_folder != 0 )
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_folder_add_sub_folder(
			  write_item,
			  &sub_write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_free(
			  &sub_write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_folder_can_add_message(
			  write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_folder_add_message(
			  write_item,
			  &sub_write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_free(
			  &sub_write_item,
			  &error ),
			 1 );

			/* The contents of a folder with messages that are not
			 * committed cannot be sealed
			 */
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_folder_seal_contents(
			  write_item,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_folder_can_add_message(
			  write_item,
			  &error ),
			 1 );
		}
		else
		{
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_folder_add_sub_folder(
			  write_item,
			  &sub_write_item,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_folder_can_add_message(
			  write_item,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_folder_add_message(
			  write_item,
			  &sub_write_item,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_folder_seal_contents(
			  write_item,
			  &error ) );
		}
		/* Only a message in a folder can be an associated message
		 */
		if( ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE )
		 || ( item_index == PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ) )
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_message_set_associated(
			  write_item,
			  ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE ) ? 1 : 0,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_get_type(
			  write_item,
			  &item_type,
			  &error ),
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "item_type",
			 item_type,
			 (uint8_t) ( ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE ) ? LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE : LIBPFF_WRITE_ITEM_TYPE_MESSAGE ) );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_message_set_associated(
			  write_item,
			  ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE ) ? 0 : 1,
			  &error ),
			 1 );
		}
		else
		{
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_message_set_associated(
			  write_item,
			  1,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_message_set_associated(
			  write_item,
			  0,
			  &error ) );
		}
		/* Only messages have recipients and attachments
		 */
		if( is_message != 0 )
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_message_add_recipient(
			  write_item,
			  &sub_write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_free(
			  &sub_write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_message_add_attachment(
			  write_item,
			  &sub_write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_free(
			  &sub_write_item,
			  &error ),
			 1 );
		}
		else
		{
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_message_add_recipient(
			  write_item,
			  &sub_write_item,
			  &error ) );

			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_write_message_add_attachment(
			  write_item,
			  &sub_write_item,
			  &error ) );
		}
		/* Only an attachment has an embedded message, and only one
		 */
		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_write_attachment_add_embedded_message(
		  write_item,
		  &sub_write_item,
		  &error ) );

		PFF_TEST_ASSERT_IS_NULL(
		 "sub_write_item",
		 sub_write_item );

		/* Committing the message store or a folder has no effect
		 */
		if( ( item_index == PFF_TEST_WRITE_API_ITEM_MESSAGE_STORE )
		 || ( is_folder != 0 ) )
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_item,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_set_entry_value_utf8_string(
			  write_item,
			  0x3001,
			  (uint8_t *) "Other name",
			  10,
			  &error ),
			 1 );
		}
	}
	write_item = NULL;

	result = pff_test_write_api_free_items(
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_write_finalize(
	  file,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	result = pff_test_write_api_free_sparse(
	          &file,
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( sub_write_item != NULL )
	{
		libpff_write_item_free(
		 &sub_write_item,
		 NULL );
	}
	pff_test_write_api_free_items(
	 write_items );

	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the functions that have a write item as their first argument
 * with write items in a state that does not support the function:
 * committed write items, write items with sub items that are not committed,
 * write items with an open stream and a folder with sealed contents
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_item_states(
     void )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t buffer[ 16 ];

	libpff_write_item_t *write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	libbfio_handle_t *file_io_handle       = NULL;
	libcerror_error_t *error               = NULL;
	libpff_file_t *file                    = NULL;
	libpff_write_item_t *attachment        = NULL;
	libpff_write_item_t *embedded_message  = NULL;
	libpff_write_item_t *folder            = NULL;
	libpff_write_item_t *message           = NULL;
	libpff_write_item_t *recipient         = NULL;
	libpff_write_item_t *sub_write_item    = NULL;
	uint32_t identifier                    = 0;
	int result                             = 0;

	memory_set(
	 buffer,
	 0,
	 16 );

	result = pff_test_write_api_open_sparse(
	          &file,
	          &file_io_handle,
	          -1,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_create_items(
	          file,
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	folder           = write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ];
	message          = write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ];
	attachment       = write_items[ PFF_TEST_WRITE_API_ITEM_ATTACHMENT ];
	embedded_message = write_items[ PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE ];
	recipient        = write_items[ PFF_TEST_WRITE_API_ITEM_RECIPIENT ];

	/* A write item with sub items that are not committed cannot be committed
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  message,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  attachment,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_seal_contents(
	  folder,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_write_finalize(
	  file,
	  &error ) );

	/* An attachment with an embedded message cannot have data
	 * or another embedded message
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value(
	  attachment,
	  0x3701,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  buffer,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_open_entry_value_stream(
	  attachment,
	  0x3701,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_open_entry_value_stream(
	  attachment,
	  0x3701,
	  LIBPFF_VALUE_TYPE_OBJECT,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_attachment_add_embedded_message(
	  attachment,
	  &sub_write_item,
	  &error ) );

	/* A write item with an open stream cannot be committed
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_open_entry_value_stream(
	  embedded_message,
	  0x1000,
	  LIBPFF_VALUE_TYPE_STRING_UNICODE,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  embedded_message,
	  &error ) );

	/* The value of a string must consist of UTF-16 characters
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_write_entry_value_buffer(
	  embedded_message,
	  buffer,
	  15,
	  &error ),
	 15 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_close_entry_value_stream(
	  embedded_message,
	  &error ) );

	/* The stream was closed and its value discarded
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_write_entry_value_buffer(
	  embedded_message,
	  buffer,
	  16,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_close_entry_value_stream(
	  embedded_message,
	  &error ) );

	/* Commit the recipient
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_identifier(
	  recipient,
	  &identifier,
	  &error ),
	 0 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  recipient,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_identifier(
	  recipient,
	  &identifier,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  recipient,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf8_string(
	  recipient,
	  0x3001,
	  (uint8_t *) "Name",
	  4,
	  &error ) );

	/* Commit the embedded message
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  embedded_message,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  embedded_message,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf8_string(
	  embedded_message,
	  0x0037,
	  (uint8_t *) "Name",
	  4,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_open_entry_value_stream(
	  embedded_message,
	  0x1000,
	  LIBPFF_VALUE_TYPE_STRING_UNICODE,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_recipient(
	  embedded_message,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_attachment(
	  embedded_message,
	  &sub_write_item,
	  &error ) );

	/* An embedded message has no entry identifier
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_entry_identifier(
	  embedded_message,
	  entry_identifier,
	  LIBPFF_ENTRY_IDENTIFIER_SIZE,
	  &error ),
	 0 );

	/* Commit the attachment
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  attachment,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_identifier(
	  attachment,
	  &identifier,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  attachment,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf8_string(
	  attachment,
	  0x3707,
	  (uint8_t *) "Name",
	  4,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_open_entry_value_stream(
	  attachment,
	  0x7c00,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_attachment_add_embedded_message(
	  attachment,
	  &sub_write_item,
	  &error ) );

	/* An attachment with data cannot have an embedded message
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_message_add_attachment(
	  message,
	  &sub_write_item,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_set_entry_value(
	  sub_write_item,
	  0x3701,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  buffer,
	  16,
	  &error ),
	 1 );

	embedded_message = NULL;

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_attachment_add_embedded_message(
	  sub_write_item,
	  &embedded_message,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "embedded_message",
	 embedded_message );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &sub_write_item,
	  &error ),
	 1 );

	/* Commit the message
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_entry_identifier(
	  message,
	  entry_identifier,
	  LIBPFF_ENTRY_IDENTIFIER_SIZE,
	  &error ),
	 0 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  message,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_identifier(
	  message,
	  &identifier,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_get_entry_identifier(
	  message,
	  entry_identifier,
	  LIBPFF_ENTRY_IDENTIFIER_SIZE,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  message,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf8_string(
	  message,
	  0x0037,
	  (uint8_t *) "Name",
	  4,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_set_entry_value_utf16_string(
	  message,
	  0x0037,
	  pff_test_write_api_utf16_string,
	  6,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_open_entry_value_stream(
	  message,
	  0x1000,
	  LIBPFF_VALUE_TYPE_STRING_UNICODE,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_set_associated(
	  message,
	  1,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_recipient(
	  message,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_message_add_attachment(
	  message,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	/* The sub items of a committed message remain committed
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  recipient,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  attachment,
	  &error ) );

	/* The contents of a folder with a message that is not committed cannot be sealed
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_seal_contents(
	  folder,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ],
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_item_commit(
	  write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ],
	  &error ) );

	/* No message can be added to a folder with sealed contents
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_folder_seal_contents(
	  folder,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_folder_can_add_message(
	  folder,
	  &error ),
	 0 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_write_folder_add_message(
	  folder,
	  &sub_write_item,
	  &error ) );

	PFF_TEST_ASSERT_IS_NULL(
	 "sub_write_item",
	 sub_write_item );

	/* Sub folders and entry values remain possible
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_folder_add_sub_folder(
	  folder,
	  &sub_write_item,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &sub_write_item,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_set_entry_value_utf8_string(
	  folder,
	  0x3001,
	  (uint8_t *) "Sealed",
	  6,
	  &error ),
	 1 );

	result = pff_test_write_api_free_items(
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_write_finalize(
	  file,
	  &error ),
	 1 );

	/* A file cannot be finalized twice
	 */
	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_write_finalize(
	  file,
	  &error ) );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	result = pff_test_write_api_sparse_has_signature(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_free_sparse(
	          &file,
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( sub_write_item != NULL )
	{
		libpff_write_item_free(
		 &sub_write_item,
		 NULL );
	}
	pff_test_write_api_free_items(
	 write_items );

	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the functions that have a write item as their first argument
 * with write items that are no longer part of a file (are detached):
 * after the file was finalized, closed or freed or after the parent of
 * the write item was freed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_detached_items(
     void )
{
	libpff_write_item_t *write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	uint8_t item_type                = 0;
	int item_index                   = 0;
	int result                       = 0;
	int test_index                   = 0;

	for( test_index = 0;
	     test_index < 6;
	     test_index++ )
	{
		result = pff_test_write_api_open_sparse(
		          &file,
		          &file_io_handle,
		          -1,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_api_create_items(
		          file,
		          write_items );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_index == 0 )
		{
			/* The file is finalized
			 */
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_items[ PFF_TEST_WRITE_API_ITEM_RECIPIENT ],
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_items[ PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE ],
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_items[ PFF_TEST_WRITE_API_ITEM_ATTACHMENT ],
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ],
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_commit(
			  write_items[ PFF_TEST_WRITE_API_ITEM_ASSOCIATED_MESSAGE ],
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_write_finalize(
			  file,
			  &error ),
			 1 );
		}
		else if( test_index == 1 )
		{
			/* The file is closed without being finalized
			 */
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_file_close(
			  file,
			  &error ) );
		}
		else if( test_index == 2 )
		{
			/* The file is freed without being finalized or closed
			 */
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_file_free(
			  &file,
			  &error ) );

			PFF_TEST_ASSERT_IS_NULL(
			 "file",
			 file );
		}
		else if( test_index == 3 )
		{
			/* The file is aborted and closed
			 */
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_signal_abort(
			  file,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_close(
			  file,
			  &error ),
			 0 );
		}
		else if( test_index == 4 )
		{
			/* The message is freed without being committed, which
			 * detaches its recipient, its attachment and the embedded message
			 */
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_free(
			  &( write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ] ),
			  &error ),
			 1 );
		}
		else
		{
			/* The attachment is freed without being committed, which
			 * detaches the embedded message
			 */
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_write_item_free(
			  &( write_items[ PFF_TEST_WRITE_API_ITEM_ATTACHMENT ] ),
			  &error ),
			 1 );
		}
		for( item_index = 0;
		     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
		     item_index++ )
		{
			if( write_items[ item_index ] == NULL )
			{
				continue;
			}
			if( ( test_index < 4 )
			 || ( item_index == PFF_TEST_WRITE_API_ITEM_EMBEDDED_MESSAGE )
			 || ( ( test_index == 4 )
			  &&  ( ( item_index == PFF_TEST_WRITE_API_ITEM_ATTACHMENT )
			   ||   ( item_index == PFF_TEST_WRITE_API_ITEM_RECIPIENT ) ) ) )
			{
				result = pff_test_write_api_item_functions_fail(
				          write_items[ item_index ],
				          1 );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				/* A write item that is detached can only be freed
				 */
				PFF_TEST_WRITE_API_ASSERT_RESULT(
				 libpff_write_item_free(
				  &( write_items[ item_index ] ),
				  &error ),
				 1 );

				PFF_TEST_ASSERT_IS_NULL(
				 "write_items[ item_index ]",
				 write_items[ item_index ] );
			}
			else
			{
				/* The other write items remain part of the file
				 */
				PFF_TEST_WRITE_API_ASSERT_RESULT(
				 libpff_write_item_get_type(
				  write_items[ item_index ],
				  &item_type,
				  &error ),
				 1 );

				PFF_TEST_WRITE_API_ASSERT_RESULT(
				 libpff_write_item_set_entry_value_utf8_string(
				  write_items[ item_index ],
				  0x3001,
				  (uint8_t *) "Name",
				  4,
				  &error ),
				 1 );
			}
		}
		if( test_index >= 4 )
		{
			/* The file can be finalized after the remaining write items
			 * that are not committed were freed
			 */
			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_file_write_finalize(
			  file,
			  &error ) );

			result = pff_test_write_api_free_items(
			          write_items );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_write_finalize(
			  file,
			  &error ),
			 1 );
		}
		if( test_index != 2 )
		{
			result = pff_test_write_api_file_functions_fail(
			          file,
			          NULL,
			          ( ( test_index == 0 ) || ( test_index >= 4 ) ) ? 1 : -1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		result = pff_test_write_api_sparse_has_signature(
		          file_io_handle );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 ( ( test_index == 0 ) || ( test_index >= 4 ) ) ? 1 : 0 );

		result = pff_test_write_api_free_sparse(
		          &file,
		          &file_io_handle );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	pff_test_write_api_free_items(
	 write_items );

	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests the functions with a file of which a write failed
 * No function succeeds, the write items can be freed and the file has no signature
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_failed_file(
     void )
{
	uint8_t buffer[ 4096 ];

	libpff_write_item_t *write_items[ PFF_TEST_WRITE_API_NUMBER_OF_ITEMS ] = {
		NULL, NULL, NULL, NULL, NULL, NULL, NULL };

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *attachment  = NULL;
	ssize_t write_count              = 0;
	uint8_t item_type                = 0;
	int item_index                   = 0;
	int number_of_writes             = 0;
	int result                       = 0;

	memory_set(
	 buffer,
	 0x5a,
	 4096 );

	result = pff_test_write_api_open_sparse(
	          &file,
	          &file_io_handle,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_create_items(
	          file,
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Write the data of an attachment until the first write of the file IO handle,
	 * which fails
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_message_add_attachment(
	  write_items[ PFF_TEST_WRITE_API_ITEM_MESSAGE ],
	  &attachment,
	  &error ),
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_open_entry_value_stream(
	  attachment,
	  0x3701,
	  LIBPFF_VALUE_TYPE_BINARY_DATA,
	  &error ),
	 1 );

	for( number_of_writes = 0;
	     number_of_writes < 4096;
	     number_of_writes++ )
	{
		write_count = libpff_write_item_write_entry_value_buffer(
		               attachment,
		               buffer,
		               4096,
		               &error );

		if( write_count != (ssize_t) 4096 )
		{
			break;
		}
		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	libcerror_error_free(
	 &error );

	/* The buffer of the write support was filled before the write failed
	 */
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_writes",
	 number_of_writes,
	 16 );

	result = pff_test_write_api_item_functions_fail(
	          attachment,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( item_index = 0;
	     item_index < PFF_TEST_WRITE_API_NUMBER_OF_ITEMS;
	     item_index++ )
	{
		result = pff_test_write_api_item_functions_fail(
		          write_items[ item_index ],
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* The write items remain part of the file
		 */
		PFF_TEST_WRITE_API_ASSERT_RESULT(
		 libpff_write_item_get_type(
		  write_items[ item_index ],
		  &item_type,
		  &error ),
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "item_type",
		 item_type,
		 (uint8_t) ( item_index + 1 ) );
	}
	result = pff_test_write_api_file_functions_fail(
	          file,
	          write_items[ PFF_TEST_WRITE_API_ITEM_FOLDER ],
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The write items can be freed
	 */
	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_write_item_free(
	  &attachment,
	  &error ),
	 1 );

	result = pff_test_write_api_free_items(
	          write_items );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_api_file_functions_fail(
	          file,
	          NULL,
	          -1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_FAILS(
	 libpff_file_close(
	  file,
	  &error ) );

	result = pff_test_write_api_sparse_has_signature(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = pff_test_write_api_free_sparse(
	          &file,
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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
	pff_test_write_api_free_items(
	 write_items );

	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests writing a file with messages, recipients and attachments
 * with a file IO handle of which the n-th write fails, for every n
 * After the failure no function succeeds and the file has no signature
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_write_failure(
     void )
{
	pff_test_write_api_counts_t counts;

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	int maximum_number_of_writes     = 0;
	int number_of_failures           = 0;
	int result                       = 0;
	int was_written                  = 0;

	for( maximum_number_of_writes = 0;
	     maximum_number_of_writes < 1024;
	     maximum_number_of_writes++ )
	{
		/* The size of a write is limited to increase the number of writes
		 */
		result = pff_test_write_api_open_sparse(
		          &file,
		          &file_io_handle,
		          maximum_number_of_writes,
		          32768 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		was_written = pff_test_write_api_write_file(
		               file,
		               1200000 );

		if( was_written == 0 )
		{
			number_of_failures++;

			result = pff_test_write_api_file_functions_fail(
			          file,
			          NULL,
			          -1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_WRITE_API_ASSERT_FAILS(
			 libpff_file_close(
			  file,
			  &error ) );

			result = pff_test_write_api_sparse_has_signature(
			          file_io_handle );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_close(
			  file,
			  &error ),
			 0 );

			result = pff_test_write_api_sparse_has_signature(
			          file_io_handle );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			/* Read the file from the file IO handle
			 */
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 pff_test_write_sparse_io_set_maximum_number_of_writes(
			  file_io_handle,
			  -1,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_open_file_io_handle(
			  file,
			  file_io_handle,
			  LIBPFF_OPEN_READ,
			  &error ),
			 1 );

			result = pff_test_write_api_read_file(
			          file,
			          &counts );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = pff_test_write_api_check_counts(
			          &counts,
			          1 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_close(
			  file,
			  &error ),
			 0 );
		}
		result = pff_test_write_api_free_sparse(
		          &file,
		          &file_io_handle );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( was_written != 0 )
		{
			break;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "was_written",
	 was_written,
	 1 );

	/* The data of the messages, the index pages, the allocation maps and
	 * the file header are written with separate writes
	 */
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 64 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests writing a file with a file IO handle that writes at most 300 bytes
 * at once and of which one of the last writes fails
 * The last writes are those of the file header, which consists of 564 bytes
 * and of which the signature is written last: after the failure the file has
 * no signature
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_file_header_write_failure(
     void )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	int number_of_writes             = 0;
	int result                       = 0;
	int test_index                   = 0;
	int was_written                  = 0;

	/* Determine the number of writes
	 */
	result = pff_test_write_api_open_sparse(
	          &file,
	          &file_io_handle,
	          -1,
	          300 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	was_written = pff_test_write_api_write_file(
	               file,
	               20000 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "was_written",
	 was_written,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 libpff_file_close(
	  file,
	  &error ),
	 0 );

	result = pff_test_write_api_sparse_has_signature(
	          file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_WRITE_API_ASSERT_RESULT(
	 pff_test_write_sparse_io_get_number_of_writes(
	  file_io_handle,
	  &number_of_writes,
	  &error ),
	 1 );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_writes",
	 number_of_writes,
	 8 );

	result = pff_test_write_api_free_sparse(
	          &file,
	          &file_io_handle );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The file header without its signature is written by the 2 writes before
	 * the last write, the last write is that of the signature
	 */
	for( test_index = 1;
	     test_index <= 8;
	     test_index++ )
	{
		result = pff_test_write_api_open_sparse(
		          &file,
		          &file_io_handle,
		          number_of_writes - test_index,
		          300 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		was_written = pff_test_write_api_write_file(
		               file,
		               20000 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "was_written",
		 was_written,
		 0 );

		PFF_TEST_WRITE_API_ASSERT_FAILS(
		 libpff_file_close(
		  file,
		  &error ) );

		result = pff_test_write_api_sparse_has_signature(
		          file_io_handle );

		if( result != 0 )
		{
			fprintf(
			 stdout,
			 "File has a signature although write: %d of %d failed.\n",
			 number_of_writes - test_index + 1,
			 number_of_writes );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = pff_test_write_api_free_sparse(
		          &file,
		          &file_io_handle );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests writing a file with messages, recipients and attachments
 * while the n-th memory allocation fails, for every n
 * After the failure the file either can be finalized, and is valid
 * and read without error, or cannot be finalized and has no signature
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_api_memory_failure(
     void )
{
	char filename[ 1024 ];

	pff_test_write_api_counts_t counts;

	libcerror_error_t *error  = NULL;
	libpff_file_t *file       = NULL;
	int *attempts_before_fail = NULL;
	int number_of_attempts    = 0;
	int number_of_failures    = 0;
	int number_of_recoveries  = 0;
	int result                = 0;
	int test_index            = 0;
	int was_finalized         = 0;
	int was_written           = 0;

	filename[ 0 ] = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          sizeof( filename ),
	          pff_test_write_api_output_directory,
	          "pff_test_write_api.memory_failure.pst" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_index = 0;
	     test_index < 2;
	     test_index++ )
	{
		if( test_index == 0 )
		{
			attempts_before_fail = &pff_test_malloc_attempts_before_fail;
		}
		else
		{
			attempts_before_fail = &pff_test_realloc_attempts_before_fail;
		}
		for( number_of_attempts = 0;
		     number_of_attempts < 1000000;
		     number_of_attempts++ )
		{
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_initialize(
			  &file,
			  &error ),
			 1 );

			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_open(
			  file,
			  filename,
			  LIBPFF_OPEN_WRITE,
			  &error ),
			 1 );

			*attempts_before_fail = number_of_attempts;

			was_written = pff_test_write_api_write_file(
			               file,
			               20000 );

			if( *attempts_before_fail != -1 )
			{
				/* No memory allocation failed
				 */
				*attempts_before_fail = -1;

				PFF_TEST_ASSERT_EQUAL_INT(
				 "was_written",
				 was_written,
				 1 );
			}
			was_finalized = was_written;

			if( was_written == 0 )
			{
				number_of_failures++;

				/* The file can be finalized unless the failure left it without valid state
				 */
				was_finalized = libpff_file_write_finalize(
				                 file,
				                 NULL );

				if( was_finalized == 1 )
				{
					number_of_recoveries++;
				}
			}
			if( was_finalized == 1 )
			{
				PFF_TEST_WRITE_API_ASSERT_RESULT(
				 libpff_file_close(
				  file,
				  &error ),
				 0 );
			}
			else
			{
				PFF_TEST_WRITE_API_ASSERT_FAILS(
				 libpff_file_close(
				  file,
				  &error ) );
			}
			result = pff_test_write_functions_file_has_signature(
			          filename );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 ( was_finalized == 1 ) ? 1 : 0 );

			if( was_finalized == 1 )
			{
				result = pff_test_write_functions_run_validator(
				          filename,
				          "" );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_WRITE_API_ASSERT_RESULT(
				 libpff_file_open(
				  file,
				  filename,
				  LIBPFF_OPEN_READ,
				  &error ),
				 1 );

				result = pff_test_write_api_read_file(
				          file,
				          &counts );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				result = pff_test_write_api_check_counts(
				          &counts,
				          was_written );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				PFF_TEST_WRITE_API_ASSERT_RESULT(
				 libpff_file_close(
				  file,
				  &error ),
				 0 );
			}
			PFF_TEST_WRITE_API_ASSERT_RESULT(
			 libpff_file_free(
			  &file,
			  &error ),
			 1 );

			if( was_written != 0 )
			{
				break;
			}
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "was_written",
		 was_written,
		 1 );
	}
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 100 );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_recoveries",
	 number_of_recoveries,
	 10 );

	pff_test_write_api_remove(
	 filename );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail  = -1;
	pff_test_realloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( filename[ 0 ] != 0 )
	{
		pff_test_write_api_remove(
		 filename );
	}
	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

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
		pff_test_write_api_output_directory = argv[ 1 ];
	}
#endif

	PFF_TEST_RUN(
	 "libpff_write_api_file_arguments",
	 pff_test_write_api_file_arguments );

	PFF_TEST_RUN(
	 "libpff_write_api_file_states",
	 pff_test_write_api_file_states );

	PFF_TEST_RUN(
	 "libpff_write_api_item_arguments",
	 pff_test_write_api_item_arguments );

	PFF_TEST_RUN(
	 "libpff_write_api_item_types",
	 pff_test_write_api_item_types );

	PFF_TEST_RUN(
	 "libpff_write_api_item_states",
	 pff_test_write_api_item_states );

	PFF_TEST_RUN(
	 "libpff_write_api_detached_items",
	 pff_test_write_api_detached_items );

	PFF_TEST_RUN(
	 "libpff_write_api_failed_file",
	 pff_test_write_api_failed_file );

	PFF_TEST_RUN(
	 "libpff_write_api_write_failure",
	 pff_test_write_api_write_failure );

	PFF_TEST_RUN(
	 "libpff_write_api_file_header_write_failure",
	 pff_test_write_api_file_header_write_failure );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_api_memory_failure",
	 pff_test_write_api_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

	return( EXIT_SUCCESS );

on_error:
	return( EXIT_FAILURE );
}

