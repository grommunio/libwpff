/*
 * Library write message functions test program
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

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_unused.h"
#include "pff_test_write_functions.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_file.h"
#include "../libpff/libpff_write_columns.h"
#include "../libpff/libpff_write_conversation.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_file.h"
#include "../libpff/libpff_write_folder_builder.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_handle.h"
#include "../libpff/libpff_write_item.h"
#include "../libpff/libpff_write_message_builder.h"
#include "../libpff/libpff_write_property_set.h"
#include "../libpff/libpff_write_table_context.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The number of messages of the large folder
 * Which needs a row index of more than one level, heap pages with a fill
 * level map and a row matrix data tree of more than one level
 */
#define PFF_TEST_WRITE_MESSAGE_LARGE_FOLDER_NUMBER_OF_MESSAGES	300000

/* The entry type of the value that contains the index of a message
 */
#define PFF_TEST_WRITE_MESSAGE_ENTRY_TYPE_INDEX			0x4001

/* The size of the buffer used to read values
 */
#define PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE		1048576

#define PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, expected_result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, expected_result ) \
	PFF_TEST_ASSERT_IS_NULL( "error", error )

#define PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ) \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ) \
	libcerror_error_free( &error );

/* The directory to keep the test files in or NULL if the test files should be removed
 */
static const char *pff_test_write_message_output_directory = NULL;

static const uint8_t pff_test_write_message_record_key[ 16 ] = {
	0x31, 0x42, 0x53, 0x64, 0x75, 0x86, 0x97, 0xa8, 0xb9, 0xca, 0xdb, 0xec, 0xfd, 0x0e, 0x1f, 0x20 };

static uint8_t pff_test_write_message_value_buffer[ PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE ];

/* The buffers used to compare the values of a row of a contents table
 * with the values of its message
 */
static uint8_t pff_test_write_message_row_value_buffer[ PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE ];

static uint8_t pff_test_write_message_message_value_buffer[ PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE ];

/* Creates a file and a folder in the IPM sub tree
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_create_file(
     const char *name,
     uint32_t write_options,
     char *filename,
     size_t filename_size,
     libpff_file_t **file,
     libpff_write_item_t **folder )
{
	libcerror_error_t *error         = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	int result                       = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          filename_size,
	          pff_test_write_message_output_directory,
	          name );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_file_initialize(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          *file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_set_record_key(
	          *file,
	          pff_test_write_message_record_key,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( write_options != 0 )
	{
		result = libpff_internal_file_set_write_options(
		          *file,
		          write_options,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_file_get_write_folder(
	          *file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_add_sub_folder(
	          ipm_subtree,
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *folder,
	          0x3001,
	          (uint8_t *) "Messages",
	          8,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *folder,
	          0x3613,
	          (uint8_t *) "IPF.Note",
	          8,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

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

/* Finalizes, closes and frees a file and validates it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_close_file(
     libpff_file_t **file,
     const char *filename,
     const char *validator_arguments )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_file_write_finalize(
	          *file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          *file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_functions_run_validator(
	          filename,
	          validator_arguments );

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
	return( 0 );
}

/* Sets a 32-bit integer value
 * Returns the result of libpff_write_item_set_entry_value
 */
int pff_test_write_message_set_integer_32bit(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     uint32_t value_32bit,
     libcerror_error_t **error )
{
	uint8_t value_data[ 4 ];

	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 value_32bit );

	return( libpff_write_item_set_entry_value(
	         write_item,
	         entry_type,
	         LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	         value_data,
	         4,
	         error ) );
}

/* Adds a message with its index, a subject and message flags to a folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_add_message(
     libpff_write_item_t *folder,
     int message_index,
     uint32_t message_flags,
     libpff_write_item_t **message )
{
	char subject[ 64 ];

	libcerror_error_t *error = NULL;
	int print_count          = 0;
	int result               = 0;

	result = libpff_write_folder_add_message(
	          folder,
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_set_integer_32bit(
	          *message,
	          PFF_TEST_WRITE_MESSAGE_ENTRY_TYPE_INDEX,
	          (uint32_t) message_index,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_set_integer_32bit(
	          *message,
	          0x0e07,
	          message_flags,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The subject starts with the marker of a subject without prefix,
	 * also see [MS-PST] 2.5.3.1.1
	 */
	print_count = narrow_string_snprintf(
	               subject,
	               sizeof( subject ),
	               "\x01\x01Message %d",
	               message_index );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	result = libpff_write_item_set_entry_value_utf8_string(
	          *message,
	          0x0037,
	          (uint8_t *) subject,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *message != NULL )
	{
		libpff_write_item_free(
		 message,
		 NULL );
	}
	return( 0 );
}

/* Adds a message to a folder, commits and frees it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_add_committed_message(
     libpff_write_item_t *folder,
     int message_index,
     uint32_t message_flags,
     uint8_t is_associated )
{
	libcerror_error_t *error     = NULL;
	libpff_write_item_t *message = NULL;
	int result                   = 0;

	result = pff_test_write_message_add_message(
	          folder,
	          message_index,
	          message_flags,
	          &message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( is_associated != 0 )
	{
		result = libpff_write_message_set_associated(
		          message,
		          1,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( message != NULL )
	{
		libpff_write_item_free(
		 &message,
		 NULL );
	}
	return( 0 );
}

/* Retrieves the number of blocks that were written and not deleted
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_get_number_of_blocks(
     libpff_file_t *file,
     uint64_t *number_of_blocks )
{
	libpff_write_handle_t *write_handle = NULL;

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	if( ( write_handle == NULL )
	 || ( write_handle->ndb == NULL )
	 || ( write_handle->ndb->block_index == NULL ) )
	{
		return( 0 );
	}
	*number_of_blocks = write_handle->ndb->block_index->number_of_entries
	                  - write_handle->ndb->block_index->number_of_deleted_entries;

	return( 1 );
}

/* Retrieves the folder (builder) of a folder write item
 * Returns the folder or NULL on error
 */
libpff_write_folder_builder_t *pff_test_write_message_get_folder_builder(
                                libpff_file_t *file,
                                libpff_write_item_t *folder )
{
	libpff_write_handle_t *write_handle = NULL;
	int folder_index                    = 0;

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;
	folder_index = ( (libpff_internal_write_item_t *) folder )->folder_index;

	if( ( write_handle == NULL )
	 || ( folder_index < 0 )
	 || ( folder_index >= write_handle->number_of_folders ) )
	{
		return( NULL );
	}
	return( write_handle->folders[ folder_index ] );
}

/* Compares a row of a contents table or of an associated contents table
 * with its message, also see [MS-PST] 2.4.4.5
 * The row identifier is the (node) identifier of the message. A value of
 * the row, except the row version, is the value of the message of the same
 * entry and value type. A value the message does not have, except the
 * message status, and a value of one of the columns that are never filled
 * have no data or data that consists of 0-byte values, the library does not
 * read which values of a row exist
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_compare_row(
     libpff_item_t *table,
     int row_index,
     libpff_item_t *message )
{
	libcerror_error_t *error                    = NULL;
	libpff_record_entry_t *message_record_entry = NULL;
	libpff_record_entry_t *record_entry         = NULL;
	libpff_record_set_t *message_record_set     = NULL;
	libpff_record_set_t *record_set             = NULL;
	size_t data_offset                          = 0;
	size_t data_size                            = 0;
	size_t message_data_size                    = 0;
	uint32_t entry_type                         = 0;
	uint32_t message_identifier                 = 0;
	uint32_t row_identifier                     = 0;
	uint32_t value_type                         = 0;
	int entry_index                             = 0;
	int has_row_identifier                      = 0;
	int has_value                               = 0;
	int lookup_value                            = 0;
	int number_of_compared_values               = 0;
	int number_of_entries                       = 0;
	int result                                  = 0;

	result = libpff_item_get_identifier(
	          message,
	          &message_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_item_get_record_set_by_index(
	          message,
	          0,
	          &message_record_set,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_item_get_record_set_by_index(
	          table,
	          row_index,
	          &record_set,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_record_set_get_number_of_entries(
	          record_set,
	          &number_of_entries,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		result = libpff_record_set_get_entry_by_index(
		          record_set,
		          entry_index,
		          &record_entry,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_record_entry_get_entry_type(
		          record_entry,
		          &entry_type,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_record_entry_get_value_type(
		          record_entry,
		          &value_type,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_record_entry_get_data_size(
		          record_entry,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		if( data_size > (size_t) PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE )
		{
			fprintf(
			 stdout,
			 "Size of value: 0x%04" PRIx32 " 0x%04" PRIx32 " of row: %d exceeds maximum.\n",
			 entry_type,
			 value_type,
			 row_index );

			goto on_error;
		}
		if( data_size > 0 )
		{
			result = libpff_record_entry_get_data(
			          record_entry,
			          pff_test_write_message_row_value_buffer,
			          data_size,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		has_value    = 0;
		lookup_value = 0;

		switch( entry_type )
		{
			case 0x67f2:
				/* The row identifier
				 */
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "data_size",
				 data_size,
				 (size_t) 4 );

				byte_stream_copy_to_uint32_little_endian(
				 pff_test_write_message_row_value_buffer,
				 row_identifier );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "row_identifier",
				 row_identifier,
				 message_identifier );

				has_row_identifier = 1;
				has_value          = 1;

				break;

			case 0x67f3:
				/* The row version
				 */
				has_value = 1;

				break;

			case 0x0e30:
			case 0x0e33:
			case 0x0e34:
			case 0x0e38:
			case 0x0e3c:
			case 0x0e3d:
			case 0x65c6:
				/* The columns that are never filled
				 */
				break;

			default:
				lookup_value = 1;

				break;
		}
		if( lookup_value != 0 )
		{
			result = libpff_record_set_get_entry_by_type(
			          message_record_set,
			          entry_type,
			          value_type,
			          &message_record_entry,
			          LIBPFF_ENTRY_VALUE_FLAG_IGNORE_NAME_TO_ID_MAP,
			          &error );

			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 -1 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			if( result != 0 )
			{
				result = libpff_record_entry_get_data_size(
				          message_record_entry,
				          &message_data_size,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				if( message_data_size != data_size )
				{
					fprintf(
					 stdout,
					 "Mismatch in size of value: 0x%04" PRIx32 " 0x%04" PRIx32 " of row: %d.\n",
					 entry_type,
					 value_type,
					 row_index );
				}
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "data_size",
				 data_size,
				 message_data_size );

				if( data_size > 0 )
				{
					result = libpff_record_entry_get_data(
					          message_record_entry,
					          pff_test_write_message_message_value_buffer,
					          data_size,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

					result = memory_compare(
					          pff_test_write_message_row_value_buffer,
					          pff_test_write_message_message_value_buffer,
					          data_size );

					if( result != 0 )
					{
						fprintf(
						 stdout,
						 "Mismatch in data of value: 0x%04" PRIx32 " 0x%04" PRIx32 " of row: %d.\n",
						 entry_type,
						 value_type,
						 row_index );
					}
					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 0 );
				}
				result = libpff_record_entry_free(
				          &message_record_entry,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				number_of_compared_values++;

				has_value = 1;
			}
			else if( entry_type == 0x0e17 )
			{
				/* The message status is a value of the row, it is only a value of
				 * the message if the file has the message status in PC option
				 */
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "data_size",
				 data_size,
				 (size_t) 4 );

				has_value = 1;
			}
			else if( ( entry_type == 0x3013 )
			      && ( data_size != 0 ) )
			{
				/* The conversation identifier is a value of the row only,
				 * which the library calculates for a message with a conversation topic
				 */
				PFF_TEST_ASSERT_EQUAL_SIZE(
				 "data_size",
				 data_size,
				 (size_t) 16 );

				has_value = 1;
			}
		}
		if( has_value == 0 )
		{
			for( data_offset = 0;
			     data_offset < data_size;
			     data_offset++ )
			{
				if( pff_test_write_message_row_value_buffer[ data_offset ] != 0 )
				{
					fprintf(
					 stdout,
					 "Value: 0x%04" PRIx32 " 0x%04" PRIx32 " of row: %d is not a value of the message.\n",
					 entry_type,
					 value_type,
					 row_index );
				}
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "row_value_buffer[ data_offset ]",
				 pff_test_write_message_row_value_buffer[ data_offset ],
				 0 );
			}
		}
		result = libpff_record_entry_free(
		          &record_entry,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "has_row_identifier",
	 has_row_identifier,
	 1 );

	/* A message has at least a message class and message flags,
	 * which are values of a row of both tables
	 */
	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_compared_values",
	 number_of_compared_values,
	 1 );

	result = libpff_record_set_free(
	          &record_set,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_record_set_free(
	          &message_record_set,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( message_record_entry != NULL )
	{
		libpff_record_entry_free(
		 &message_record_entry,
		 NULL );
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
	if( message_record_set != NULL )
	{
		libpff_record_set_free(
		 &message_record_set,
		 NULL );
	}
	return( 0 );
}

/* Reads the number of messages and associated messages of a folder and its
 * content count and content unread count
 * If compare messages is 1 the message flags of every message are compared with
 * those of the messages that were written: a message with index i has the message
 * flags i modulo 2
 * If compare messages is 2 the message flags and the index of the first and
 * the last 130 messages and of every 997th message in between are compared,
 * the index of a message must be its position in the folder
 * If compare messages is 3 the message flags are not compared
 * Unless compare messages is 0 the row of every message that is read is compared
 * with the message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_read_folder(
     const char *filename,
     uint32_t folder_identifier,
     int expected_number_of_messages,
     int expected_number_of_associated_messages,
     uint32_t expected_number_of_unread_messages,
     uint8_t compare_messages )
{
	uint8_t value_data[ 4 ];

	libcerror_error_t *error  = NULL;
	libpff_file_t *file       = NULL;
	libpff_item_t *folder     = NULL;
	libpff_item_t *message    = NULL;
	libpff_item_t *table      = NULL;
	size_t value_data_size    = 0;
	uint32_t message_flags    = 0;
	uint32_t message_index    = 0;
	int message_number        = 0;
	int number_of_messages    = 0;
	int result                = 0;

	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_number_of_sub_messages(
	          folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 expected_number_of_messages );

	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 (uint32_t) expected_number_of_messages );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3602,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	byte_stream_copy_from_uint32_little_endian(
	 value_data,
	 expected_number_of_unread_messages );

	result = pff_test_write_functions_item_has_value(
	          folder,
	          0x3603,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	          value_data,
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( ( compare_messages != 0 )
	 && ( number_of_messages > 0 ) )
	{
		result = libpff_folder_get_sub_messages(
		          folder,
		          &table,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		message_number = 0;

		while( message_number < number_of_messages )
		{
			result = libpff_folder_get_sub_message(
			          folder,
			          message_number,
			          &message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			/* The row of the message in the contents table
			 */
			result = pff_test_write_message_compare_row(
			          table,
			          message_number,
			          message );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = pff_test_write_functions_item_get_value(
			          message,
			          PFF_TEST_WRITE_MESSAGE_ENTRY_TYPE_INDEX,
			          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
			          value_data,
			          4,
			          &value_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			byte_stream_copy_to_uint32_little_endian(
			 value_data,
			 message_index );

			result = pff_test_write_functions_item_get_value(
			          message,
			          0x0e07,
			          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
			          value_data,
			          4,
			          &value_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			byte_stream_copy_to_uint32_little_endian(
			 value_data,
			 message_flags );

			if( compare_messages != 3 )
			{
				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "message_flags",
				 message_flags,
				 (uint32_t) ( message_index % 2 ) );
			}

			result = libpff_item_free(
			          &message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			if( compare_messages == 2 )
			{
				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "message_index",
				 message_index,
				 (uint32_t) message_number );
			}
			if( ( compare_messages != 2 )
			 || ( message_number < 130 )
			 || ( message_number >= ( number_of_messages - 131 ) ) )
			{
				message_number += 1;
			}
			else if( ( message_number + 997 ) < ( number_of_messages - 131 ) )
			{
				message_number += 997;
			}
			else
			{
				message_number = number_of_messages - 131;
			}
		}
		result = libpff_item_free(
		          &table,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_folder_get_number_of_sub_associated_contents(
	          folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 expected_number_of_associated_messages );

	if( ( compare_messages != 0 )
	 && ( number_of_messages > 0 ) )
	{
		/* The rows of the associated contents table
		 */
		result = libpff_folder_get_sub_associated_contents(
		          folder,
		          &table,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		for( message_number = 0;
		     message_number < number_of_messages;
		     message_number++ )
		{
			result = libpff_folder_get_sub_associated_content(
			          folder,
			          message_number,
			          &message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = pff_test_write_message_compare_row(
			          table,
			          message_number,
			          message );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = libpff_item_free(
			          &message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_item_free(
		          &table,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	if( table != NULL )
	{
		libpff_item_free(
		 &table,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_item_free(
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

/* Tests the mirror properties of a message and the properties of a recipient
 * against the columns of the table templates
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_builder_properties(
     void )
{
	int number_of_matches[ 3 ]                       = { 0, 0, 0 };

	libcerror_error_t *error                         = NULL;
	libpff_write_column_set_t *column_set            = NULL;
	const libpff_write_mirror_property_t *properties = NULL;
	uint32_t tag                                     = 0;
	uint16_t entry_type                              = 0;
	int column_index                                 = 0;
	int number_of_columns                            = 0;
	int number_of_properties                         = 0;
	int property_index                               = 0;
	int result                                       = 0;
	int tag_index                                    = 0;
	int template_index                               = 0;

	/* Every mirror property is a column of the contents table with the extended set
	 * of columns or of the associated contents table and every column of which
	 * the value is copied from the message is a mirror property
	 */
	for( property_index = 1;
	     property_index < LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES;
	     property_index++ )
	{
		PFF_TEST_ASSERT_LESS_THAN_UINT16(
		 "entry_type",
		 libpff_write_message_builder_extended_mirror_properties[ property_index - 1 ].entry_type,
		 libpff_write_message_builder_extended_mirror_properties[ property_index ].entry_type );
	}
	for( template_index = 0;
	     template_index < 3;
	     template_index++ )
	{
		result = libpff_write_column_set_initialize_from_template(
		          &column_set,
		          ( template_index == 0 ) ? LIBPFF_WRITE_TABLE_TEMPLATE_CONTENTS :
		          ( template_index == 1 ) ? LIBPFF_WRITE_TABLE_TEMPLATE_ASSOCIATED_CONTENTS : LIBPFF_WRITE_TABLE_TEMPLATE_RECIPIENTS,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		if( template_index == 0 )
		{
			for( tag_index = 0;
			     tag_index < LIBPFF_WRITE_COLUMNS_NUMBER_OF_EXTENDED_CONTENTS_TAGS;
			     tag_index++ )
			{
				result = libpff_write_column_set_add_column(
				          column_set,
				          libpff_write_columns_extended_contents_tags[ tag_index ],
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
			}
		}
		if( template_index == 2 )
		{
			properties           = libpff_write_message_builder_recipient_properties;
			number_of_properties = LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES;
		}
		else
		{
			properties           = libpff_write_message_builder_extended_mirror_properties;
			number_of_properties = LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES;
		}
		number_of_columns = 0;

		for( column_index = 0;
		     column_index < column_set->number_of_columns;
		     column_index++ )
		{
			tag        = column_set->columns[ column_index ].tag;
			entry_type = (uint16_t) ( tag >> 16 );

			/* The row identifier and version, the replication values, the message status,
			 * the conversation identifier, the secure submit flags and the values
			 * that are private to the message store provider, except for the body prefix
			 */
			if( ( ( entry_type >= 0x6600 )
			  &&  ( entry_type <= 0x67ff )
			  &&  ( entry_type != 0x6619 ) )
			 || ( entry_type == 0x65c6 )
			 || ( entry_type == 0x3013 )
			 || ( entry_type == 0x0e17 )
			 || ( entry_type == 0x0e30 )
			 || ( entry_type == 0x0e33 )
			 || ( entry_type == 0x0e34 )
			 || ( entry_type == 0x0e38 )
			 || ( entry_type == 0x0e3c )
			 || ( entry_type == 0x0e3d ) )
			{
				continue;
			}
			for( property_index = 0;
			     property_index < number_of_properties;
			     property_index++ )
			{
				if( properties[ property_index ].entry_type == entry_type )
				{
					break;
				}
			}
			if( property_index >= number_of_properties )
			{
				fprintf(
				 stdout,
				 "%s:%d column: 0x%08" PRIx32 " of template: %d is not a property\n",
				 __FILE__,
				 __LINE__,
				 tag,
				 template_index );

				goto on_error;
			}

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "value_type",
			 properties[ property_index ].value_type,
			 (uint16_t) ( tag & 0xffff ) );

			number_of_columns++;
		}
		number_of_matches[ template_index ] = number_of_columns;

		result = libpff_write_column_set_free(
		          &column_set,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	/* The contents table and the associated contents table share
	 * the message class and the message flags
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_matches",
	 number_of_matches[ 0 ] + number_of_matches[ 1 ] - 2,
	 LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_EXTENDED_MIRROR_PROPERTIES );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_matches",
	 number_of_matches[ 2 ],
	 LIBPFF_WRITE_MESSAGE_BUILDER_NUMBER_OF_RECIPIENT_PROPERTIES );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( column_set != NULL )
	{
		libpff_write_column_set_free(
		 &column_set,
		 NULL );
	}
	return( 0 );
}

/* Tests the states of a message and of a recipient and the values
 * that are not stored
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_states(
     void )
{
	char filename[ 1024 ];
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t value_data[ 16 ];

	libcerror_error_t *error              = NULL;
	libpff_file_t *file                   = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle   = NULL;
	libpff_write_item_t *folder           = NULL;
	libpff_write_item_t *message          = NULL;
	libpff_write_item_t *recipient        = NULL;
	const libpff_write_column_t *column   = NULL;
	static const uint16_t entry_types[ 13 ] = {
		0x003d, 0x0e02, 0x0e03, 0x0e04, 0x0e08, 0x0e12, 0x0e13, 0x0e1b, 0x0e1d, 0x0e30, 0x0ff9, 0x65c6, 0x67f2 };
	uint32_t folder_identifier            = 0;
	uint32_t identifier                   = 0;
	uint32_t value_32bit                  = 0;
	uint32_t value_type                   = 0;
	uint8_t item_type                     = 0;
	int column_index                      = 0;
	int entry_type_index                  = 0;
	int result                            = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.states.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_add_message(
	          folder,
	          0,
	          0,
	          &message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_open_messages",
	 folder_builder->number_of_open_messages,
	 (uint32_t) 1 );

	result = libpff_write_item_get_type(
	          message,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 LIBPFF_WRITE_ITEM_TYPE_MESSAGE );

	/* A message has no identifier until it is committed
	 */
	result = libpff_write_item_get_identifier(
	          message,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_get_entry_identifier(
	          message,
	          entry_identifier,
	          LIBPFF_ENTRY_IDENTIFIER_SIZE,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	/* The values the library or a message store provider maintains are not stored
	 */
	memory_set(
	 value_data,
	 0,
	 16 );

	for( entry_type_index = 0;
	     entry_type_index < 13;
	     entry_type_index++ )
	{
		result = libpff_write_item_set_entry_value(
		          message,
		          entry_types[ entry_type_index ],
		          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		          value_data,
		          4,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )
	}
	/* A value that is a column of the contents table must have the value type of the column
	 */
	result = libpff_write_item_set_entry_value(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          (uint8_t *) "Subject",
	          7,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x0e07,
	          LIBPFF_VALUE_TYPE_INTEGER_16BIT_SIGNED,
	          value_data,
	          2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	/* A named property must be part of the name to id map
	 */
	result = pff_test_write_message_set_integer_32bit(
	          message,
	          0x9000,
	          1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	/* The message status is a value of the row of the contents table
	 */
	result = libpff_write_item_set_entry_value(
	          message,
	          0x0e17,
	          LIBPFF_VALUE_TYPE_INTEGER_16BIT_SIGNED,
	          value_data,
	          2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = pff_test_write_message_set_integer_32bit(
	          message,
	          0x0e17,
	          0x12345678UL,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* A message of a folder can be changed into an associated message until it is committed
	 */
	result = libpff_write_message_set_associated(
	          message,
	          2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_message_set_associated(
	          message,
	          1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_get_type(
	          message,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 LIBPFF_WRITE_ITEM_TYPE_ASSOCIATED_MESSAGE );

	result = libpff_write_message_set_associated(
	          message,
	          0,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* A recipient
	 */
	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 2 );

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_get_type(
	          recipient,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 LIBPFF_WRITE_ITEM_TYPE_RECIPIENT );

	result = libpff_write_item_get_identifier(
	          recipient,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_get_entry_identifier(
	          recipient,
	          entry_identifier,
	          LIBPFF_ENTRY_IDENTIFIER_SIZE,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	/* A value that is a column of the recipient table template must have
	 * the value type of the column, an object cannot be a value of a recipient
	 */
	result = libpff_write_item_set_entry_value(
	          recipient,
	          0x3001,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          (uint8_t *) "Name",
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          recipient,
	          0x5000,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	/* A value of a recipient is a cell of the recipient table: the 32-bit
	 * floating point value type cannot be the value type of a column,
	 * the Inbox Repair Tool reports "cell failed addref", a message can
	 * have such a value
	 * The error, server identifier, restriction and rule action value types
	 * cannot be written at all: Outlook stores no property of the error value
	 * type and the Inbox Repair Tool repairs a folder or a message that has one
	 * A multi value of elements of variable size consists of the number
	 * of values at least
	 */
	result = libpff_write_item_set_entry_value(
	          recipient,
	          0x5000,
	          LIBPFF_VALUE_TYPE_ERROR,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x5000,
	          LIBPFF_VALUE_TYPE_ERROR,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          folder,
	          0x5000,
	          LIBPFF_VALUE_TYPE_ERROR,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          recipient,
	          0x5003,
	          LIBPFF_VALUE_TYPE_FLOAT_32BIT,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x5003,
	          LIBPFF_VALUE_TYPE_FLOAT_32BIT,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( value_type = 0x00fb;
	     value_type <= 0x00fe;
	     value_type++ )
	{
		result = libpff_write_item_set_entry_value(
		          recipient,
		          0x5001,
		          value_type,
		          value_data,
		          4,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		result = libpff_write_item_set_entry_value(
		          message,
		          0x5001,
		          value_type,
		          value_data,
		          4,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )
	}
	for( value_type = 0;
	     value_type < 3;
	     value_type++ )
	{
		result = libpff_write_item_set_entry_value(
		          ( value_type == 0 ) ? recipient : message,
		          0x5002,
		          ( value_type == 2 ) ? LIBPFF_VALUE_TYPE_MULTI_VALUE_BINARY_DATA : LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE,
		          value_data,
		          0,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )
	}
	result = libpff_write_item_set_entry_multi_value(
	          recipient,
	          0x5002,
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE,
	          NULL,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_multi_value(
	          message,
	          0x5002,
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_BINARY_DATA,
	          NULL,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Name",
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The entry identifier and the object type are values of a recipient,
	 * the values that are private to the message store provider are not stored
	 */
	result = libpff_write_item_set_entry_value(
	          recipient,
	          0x0fff,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_set_integer_32bit(
	          recipient,
	          0x0ffe,
	          6,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_set_integer_32bit(
	          recipient,
	          0x67f2,
	          1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	/* A message cannot be committed while it has a recipient that is
	 * neither committed nor freed, nor can the file be finalized
	 */
	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_folder_seal_contents(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 1 );

	identifier = 0;

	result = libpff_write_item_get_identifier(
	          recipient,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "identifier",
	 (int) identifier,
	 0 );

	/* After a recipient was committed it cannot be changed
	 */
	result = libpff_write_item_commit(
	          recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Other",
	          5,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* A recipient that is freed without being committed is discarded
	 */
	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Discarded",
	          9,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 1 );

	/* The message is still open
	 */
	result = libpff_write_item_set_entry_value_utf8_string(
	          message,
	          0x1000,
	          (uint8_t *) "Body",
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_open_messages",
	 folder_builder->number_of_open_messages,
	 (uint32_t) 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_messages",
	 folder_builder->number_of_messages,
	 (uint32_t) 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_unread_messages",
	 folder_builder->number_of_unread_messages,
	 (uint32_t) 1 );

	/* The first message has the identifier 0x200024, also see [MS-PST] 2.2.2.1
	 */
	result = libpff_write_item_get_identifier(
	          message,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier",
	 identifier,
	 (uint32_t) 0x00200024UL );

	result = libpff_write_item_get_entry_identifier(
	          message,
	          entry_identifier,
	          LIBPFF_ENTRY_IDENTIFIER_SIZE,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	byte_stream_copy_to_uint32_little_endian(
	 entry_identifier,
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_32bit",
	 value_32bit,
	 (uint32_t) 0 );

	result = memory_compare(
	          &( entry_identifier[ 4 ] ),
	          pff_test_write_message_record_key,
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	byte_stream_copy_to_uint32_little_endian(
	 &( entry_identifier[ 20 ] ),
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_32bit",
	 value_32bit,
	 (uint32_t) 0x00200024UL );

	/* The row of the message in the contents table contains the message status
	 */
	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder->contents_table",
	 folder_builder->contents_table );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "folder_builder->contents_table->state",
	 folder_builder->contents_table->state,
	 LIBPFF_WRITE_TABLE_STATE_STAGED );

	result = libpff_write_column_set_get_column_index_by_tag(
	          folder_builder->contents_table->column_set,
	          0x0e170003UL,
	          &column_index,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	column = &( folder_builder->contents_table->column_set->columns[ column_index ] );

	byte_stream_copy_to_uint32_little_endian(
	 &( folder_builder->contents_table->staged_rows[ column->offset ] ),
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_32bit",
	 value_32bit,
	 (uint32_t) 0x12345678UL );

	byte_stream_copy_to_uint32_little_endian(
	 folder_builder->contents_table->staged_rows,
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "value_32bit",
	 value_32bit,
	 (uint32_t) 0x00200024UL );

	/* After a message was committed it cannot be changed
	 */
	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value_utf8_string(
	          message,
	          0x1000,
	          (uint8_t *) "Other",
	          5,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_message_set_associated(
	          message,
	          1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* Freeing a message that was not committed detaches its recipients
	 */
	result = pff_test_write_message_add_message(
	          folder,
	          1,
	          1,
	          &message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 2 );

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_open_messages",
	 folder_builder->number_of_open_messages,
	 (uint32_t) 0 );

	result = libpff_write_item_get_type(
	          recipient,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Name",
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* Committing a folder has no effect
	 */
	result = libpff_write_item_commit(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* A message that is open when the file is closed can still be freed
	 */
	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          1,
	          0,
	          1,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_message_output_directory == NULL )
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
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests freeing messages that were not committed, when the file is closed
 * without being finalized: the write items can still be freed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_close_with_open_items(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error       = NULL;
	libpff_file_t *file            = NULL;
	libpff_write_item_t *folder    = NULL;
	libpff_write_item_t *message1  = NULL;
	libpff_write_item_t *message2  = NULL;
	libpff_write_item_t *recipient = NULL;
	uint8_t item_type              = 0;
	int result                     = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.open_items.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_add_message(
	          folder,
	          0,
	          0,
	          &message1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_commit(
	          message1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_add_message(
	          folder,
	          1,
	          0,
	          &message2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A value that is stored as the data of a sub node
	 */
	memory_set(
	 pff_test_write_message_value_buffer,
	 'b',
	 20000 );

	result = libpff_write_item_set_entry_value(
	          message2,
	          0x1000,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_write_message_value_buffer,
	          20000,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_message_add_recipient(
	          message2,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Name",
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The file cannot be finalized, closing it fails and frees the write support
	 */
	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = pff_test_write_functions_file_has_signature(
	          filename );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_item_get_type(
	          message2,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          message2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &message2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	remove(
	 filename );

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
	if( message2 != NULL )
	{
		libpff_write_item_free(
		 &message2,
		 NULL );
	}
	if( message1 != NULL )
	{
		libpff_write_item_free(
		 &message1,
		 NULL );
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

/* Adds a recipient with a number of values with the entry types 0x5000 and up
 * to a message and commits it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_add_recipient(
     libpff_write_item_t *message,
     int recipient_index,
     int number_of_values,
     uint32_t value_type )
{
	char name[ 64 ];

	libcerror_error_t *error       = NULL;
	libpff_write_item_t *recipient = NULL;
	int print_count                = 0;
	int result                     = 0;
	int value_index                = 0;

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	print_count = narrow_string_snprintf(
	               name,
	               sizeof( name ),
	               "Recipient %d",
	               recipient_index );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) name,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_set_integer_32bit(
	          recipient,
	          0x0c15,
	          (uint32_t) ( 1 + ( recipient_index % 3 ) ),
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( value_index = 0;
	     value_index < number_of_values;
	     value_index++ )
	{
		if( value_type == LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED )
		{
			result = pff_test_write_message_set_integer_32bit(
			          recipient,
			          (uint32_t) ( 0x5000 + value_index ),
			          (uint32_t) ( ( recipient_index << 16 ) | value_index ),
			          &error );
		}
		else
		{
			result = libpff_write_item_set_entry_value_utf8_string(
			          recipient,
			          (uint32_t) ( 0x5000 + value_index ),
			          (uint8_t *) name,
			          (size_t) print_count,
			          &error );
		}
		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_commit(
	          recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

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
	return( 0 );
}

/* Tests discarding messages and commits that fail
 * Nothing of a message that was freed without being committed or
 * of which the commit failed remains in the file
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_discard(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	libpff_write_item_t *recipient                = NULL;
	libpff_write_message_builder_t *builder       = NULL;
	uint64_t initial_number_of_blocks             = 0;
	uint64_t number_of_blocks                     = 0;
	uint32_t folder_identifier                    = 0;
	int result                                    = 0;
	int test_index                                = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.discard.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_add_committed_message(
	          folder,
	          0,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_get_number_of_blocks(
	          file,
	          &initial_number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test 0: a message with values that are stored as the data of sub nodes,
	 *         one of which is also a column of a contents table, and recipients,
	 *         that is freed without being committed
	 * Test 1: a message with a recipient table of 256 columns
	 * Test 2: a message with recipients that have values of the same entry type
	 *         and different value types
	 *         Such a recipient cannot be committed, hence the tests 1 and 2
	 *         change a recipient that was committed
	 * Test 3: a message with a recipient table of 255 columns, which is committed
	 */
	for( test_index = 0;
	     test_index < 4;
	     test_index++ )
	{
		result = pff_test_write_message_add_message(
		          folder,
		          1,
		          1,
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		memory_set(
		 pff_test_write_message_value_buffer,
		 'd',
		 100000 );

		result = libpff_write_item_set_entry_value(
		          message,
		          0x1000,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          100000,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* A value that is a column of the associated contents table: its data
		 * is written as a sub node and the library keeps a copy for the row
		 * The Inbox Repair Tool reports a message with a value of 2048 bytes
		 * or more that is a column of the contents table of its folder
		 */
		result = libpff_write_item_set_entry_value(
		          message,
		          0x3001,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          6000,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* A value that is replaced
		 */
		result = libpff_write_item_set_entry_value(
		          message,
		          0x1000,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          30000,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_blocks",
		 number_of_blocks,
		 initial_number_of_blocks + 6 );

		switch( test_index )
		{
			case 0:
				result = pff_test_write_message_add_recipient(
				          message,
				          0,
				          40,
				          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED );
				break;

			case 1:
				result = pff_test_write_message_add_recipient(
				          message,
				          0,
				          241,
				          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				/* A recipient with a value that would be column 256 of
				 * the recipient table cannot be committed
				 */
				result = libpff_write_message_add_recipient(
				          message,
				          &recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = pff_test_write_message_set_integer_32bit(
				          recipient,
				          0x6000,
				          1,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_commit(
				          recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

				result = libpff_write_item_free(
				          &recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				/* The value is added to the recipient that was committed
				 */
				builder = ( (libpff_internal_write_item_t *) message )->message;

				result = libpff_write_property_set_set_value(
				          builder->recipients[ 0 ],
				          NULL,
				          0x6000,
				          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
				          pff_test_write_message_record_key,
				          4,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				break;

			case 2:
				result = pff_test_write_message_add_recipient(
				          message,
				          0,
				          4,
				          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );

				/* A recipient with a value of the entry type and not of
				 * the value type of a value of a recipient that was committed
				 * cannot be committed until the value is replaced
				 */
				result = libpff_write_message_add_recipient(
				          message,
				          &recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_set_entry_value_utf8_string(
				          recipient,
				          0x5001,
				          (uint8_t *) "Recipient",
				          9,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_commit(
				          recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

				result = pff_test_write_message_set_integer_32bit(
				          recipient,
				          0x5001,
				          1,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_commit(
				          recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_free(
				          &recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				/* The value of the recipient that was committed is replaced
				 */
				builder = ( (libpff_internal_write_item_t *) message )->message;

				result = libpff_write_property_set_set_value(
				          builder->recipients[ 1 ],
				          NULL,
				          0x5001,
				          LIBPFF_VALUE_TYPE_STRING_UNICODE,
				          pff_test_write_message_record_key,
				          4,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				break;

			default:
				result = pff_test_write_message_add_recipient(
				          message,
				          0,
				          241,
				          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED );
				break;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( ( test_index == 1 )
		 || ( test_index == 2 ) )
		{
			result = libpff_write_item_commit(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			/* The message is invalid, the file is not
			 */
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "write_handle->state",
			 write_handle->state,
			 LIBPFF_WRITE_STATE_WRITING );

			result = libpff_write_item_commit(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			result = libpff_write_item_set_entry_value_utf8_string(
			          message,
			          0x0070,
			          (uint8_t *) "Topic",
			          5,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			result = libpff_write_message_add_recipient(
			          message,
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "number_of_open_messages",
			 folder_builder->number_of_open_messages,
			 (uint32_t) 1 );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "number_of_messages",
			 folder_builder->number_of_messages,
			 (uint32_t) 1 );

			/* The file cannot be finalized until the message is freed
			 */
			result = libpff_file_write_finalize(
			          file,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )
		}
		else if( test_index == 3 )
		{
			result = libpff_write_item_commit(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_uncommitted_items",
		 write_handle->number_of_uncommitted_items,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "number_of_open_messages",
		 folder_builder->number_of_open_messages,
		 (uint32_t) 0 );

		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_index < 3 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "number_of_blocks",
			 number_of_blocks,
			 initial_number_of_blocks );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "number_of_messages",
			 folder_builder->number_of_messages,
			 (uint32_t) 1 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "number_of_messages",
			 folder_builder->number_of_messages,
			 (uint32_t) 2 );
		}
	}
	/* The folder can still be used
	 */
	result = pff_test_write_message_add_committed_message(
	          folder,
	          2,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          3,
	          0,
	          2,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_message_output_directory == NULL )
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
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests an abort that is signalled while a function of the write handle
 * changes the state: the abort value is only read, hence the abort is not lost
 * Test 0: the abort is signalled while the write handle is started
 * Test 1: the abort is signalled before the write handle is finalized
 * Test 2: the abort is signalled after the write handle was finalized,
 *         which changes nothing
 * Test 3: the abort is signalled after a function of the write handle failed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_write_handle_abort(
     void )
{
	uint8_t signature[ 4 ];

	libbfio_handle_t *file_io_handle    = NULL;
	libcerror_error_t *error            = NULL;
	libpff_write_handle_t *write_handle = NULL;
	ssize_t read_count                  = 0;
	int abort_value                     = 0;
	int expected_result                 = 0;
	int has_signature                   = 0;
	int result                          = 0;
	int test_index                      = 0;

	for( test_index = 0;
	     test_index < 4;
	     test_index++ )
	{
		abort_value = 0;

		result = pff_test_write_sparse_io_initialize(
		          &file_io_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libbfio_handle_open(
		          file_io_handle,
		          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_handle_initialize(
		          &write_handle,
		          file_io_handle,
		          &abort_value,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_handle_check_abort(
		          write_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		if( test_index == 0 )
		{
			/* The function that starts the write handle changes the state
			 */
			abort_value = 1;

			result = libpff_write_handle_start(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "write_handle->state",
			 write_handle->state,
			 LIBPFF_WRITE_STATE_WRITING );

			result = libpff_write_handle_require_writing(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		}
		else
		{
			result = libpff_write_handle_require_writing(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		}
		if( test_index == 1 )
		{
			abort_value = 1;

			result = libpff_write_handle_finalize(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		}
		else if( test_index == 2 )
		{
			result = libpff_write_handle_finalize(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			abort_value = 1;

			result = libpff_write_handle_check_abort(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "write_handle->state",
			 write_handle->state,
			 LIBPFF_WRITE_STATE_FINALIZED );
		}
		else if( test_index == 3 )
		{
			/* A function that fails changes the state into failed
			 */
			write_handle->state = LIBPFF_WRITE_STATE_FAILED;

			abort_value = 1;
		}
		if( test_index != 2 )
		{
			result = libpff_write_handle_check_abort(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "write_handle->state",
			 write_handle->state,
			 LIBPFF_WRITE_STATE_ABORTED );

			result = libpff_write_handle_require_writing(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			result = libpff_write_handle_finalize(
			          write_handle,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		}
		/* A file that was finalized or aborted can be closed without error
		 */
		result = libpff_write_handle_close(
		          write_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		result = libpff_write_handle_free(
		          &write_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* Only the file that was finalized has a signature
		 */
		signature[ 0 ] = 0;

		read_count = libbfio_handle_read_buffer_at_offset(
		              file_io_handle,
		              signature,
		              4,
		              0,
		              &error );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		has_signature = 0;

		if( ( read_count == 4 )
		 && ( signature[ 0 ] == (uint8_t) '!' ) )
		{
			has_signature = 1;
		}
		expected_result = 0;

		if( test_index == 2 )
		{
			expected_result = 1;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "has_signature",
		 has_signature,
		 expected_result );

		result = libbfio_handle_close(
		          file_io_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	}
	/* A write handle without abort value cannot be aborted
	 */
	result = pff_test_write_sparse_io_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_handle_initialize(
	          &write_handle,
	          file_io_handle,
	          NULL,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_handle_check_abort(
	          write_handle,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_handle_check_abort(
	          NULL,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_handle_free(
	          &write_handle,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( write_handle != NULL )
	{
		libpff_write_handle_free(
		 &write_handle,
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

/* Tests the values of the value types extended ASCII string (0x001e) and
 * multi value extended ASCII string (0x101e), which are stored as Unicode
 * strings (0x001f, 0x101f): a Unicode file stores no extended ASCII strings,
 * also see [MS-PST] 2.5
 * The strings are converted with the ASCII codepage of the file
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_string_values(
     void )
{
	char filename[ 1024 ];

	/* 2 strings in the codepage Windows 1251: ab and the Cyrillic letters pe and er,
	 * and the value data of the multi value of both
	 */
	const uint8_t *strings[ 2 ] = {
		(uint8_t *) "ab",
		(uint8_t *) "\xef\xf0" };

	const size_t string_sizes[ 2 ] = {
		2, 2 };

	const uint8_t multi_value_data[ 20 ] = {
		0x02, 0x00, 0x00, 0x00, 0x0c, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00,
		'a', 0x00, 'b', 0x00, 0x3f, 0x04, 0x40, 0x04 };

	libcerror_error_t *error      = NULL;
	libpff_file_t *file           = NULL;
	libpff_item_t *read_folder    = NULL;
	libpff_item_t *read_message   = NULL;
	libpff_write_item_t *folder   = NULL;
	libpff_write_item_t *message  = NULL;
	uint8_t *utf16_value_data     = NULL;
	size_t utf16_value_data_size  = 0;
	uint32_t folder_identifier    = 0;
	int ascii_codepage            = 0;
	int result                    = 0;

	filename[ 0 ] = 0;

	/* Test libpff_write_item_copy_string_value_data_to_utf16
	 */
	result = libpff_write_item_copy_string_value_data_to_utf16(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          strings[ 1 ],
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &utf16_value_data,
	          &utf16_value_data_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_SIZE(
	 "utf16_value_data_size",
	 utf16_value_data_size,
	 (size_t) 4 );

	result = memory_compare(
	          utf16_value_data,
	          &( multi_value_data[ 16 ] ),
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	memory_free(
	 utf16_value_data );

	utf16_value_data = NULL;

	/* A string without data
	 */
	result = libpff_write_item_copy_string_value_data_to_utf16(
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          NULL,
	          0,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &utf16_value_data,
	          &utf16_value_data_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_IS_NULL(
	 "utf16_value_data",
	 utf16_value_data );

	/* Test error cases: another value type and a multi value of which
	 * the number of values and an offset are out of bounds
	 */
	result = libpff_write_item_copy_string_value_data_to_utf16(
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          strings[ 0 ],
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &utf16_value_data,
	          &utf16_value_data_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_copy_string_value_data_to_utf16(
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII,
	          (uint8_t *) "\x02\x00\x00\x00\x08\x00\x00\x00",
	          8,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &utf16_value_data,
	          &utf16_value_data_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_copy_string_value_data_to_utf16(
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII,
	          (uint8_t *) "\x01\x00\x00\x00\x09\x00\x00\x00",
	          8,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &utf16_value_data,
	          &utf16_value_data_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_copy_string_value_data_to_utf16(
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII,
	          (uint8_t *) "\x01\x00",
	          2,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &utf16_value_data,
	          &utf16_value_data_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_IS_NULL(
	 "utf16_value_data",
	 utf16_value_data );

	/* Test the values of a message
	 */
	result = pff_test_write_message_create_file(
	          "pff_test_write_message.string_values.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_set_ascii_codepage(
	          file,
	          LIBPFF_CODEPAGE_WINDOWS_1251,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The subject is a column of the contents table, of the value type Unicode string
	 */
	result = libpff_write_item_set_entry_value(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          (uint8_t *) "\x01\x01\xef\xf0",
	          4,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x007d,
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          strings[ 1 ],
	          2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x7c00,
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_multi_value(
	          message,
	          0x7c01,
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_ASCII,
	          strings,
	          string_sizes,
	          2,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* An extended ASCII string cannot be set in parts
	 */
	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x1000,
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the file
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The ASCII codepage that was set does not apply to the next use of the file
	 */
	result = libpff_file_get_ascii_codepage(
	          file,
	          &ascii_codepage,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "ascii_codepage",
	 ascii_codepage,
	 LIBPFF_CODEPAGE_WINDOWS_1252 );

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_functions_item_has_value(
	          read_message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          (uint8_t *) "\x01\x00\x01\x00\x3f\x04\x40\x04",
	          8 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          read_message,
	          0x007d,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &( multi_value_data[ 16 ] ),
	          4 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          read_message,
	          0x7c00,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          NULL,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_functions_item_has_value(
	          read_message,
	          0x7c01,
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_STRING_UNICODE,
	          multi_value_data,
	          20 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The message has no extended ASCII strings
	 */
	result = pff_test_write_functions_item_has_value(
	          read_message,
	          0x007d,
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          strings[ 1 ],
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( pff_test_write_message_output_directory == NULL )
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
	if( utf16_value_data != NULL )
	{
		memory_free(
		 utf16_value_data );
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
	if( file != NULL )
	{
		libpff_file_close(
		 file,
		 NULL );
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( ( pff_test_write_message_output_directory == NULL )
	 && ( filename[ 0 ] != 0 ) )
	{
		remove(
		 filename );
	}
	return( 0 );
}

/* Determines if a file contains specific data
 * Returns 1 if the file contains the data, 0 if not or -1 on error
 */
int pff_test_write_message_file_contains_data(
     const char *filename,
     const uint8_t *data,
     size_t data_size )
{
	FILE *file_stream    = NULL;
	uint8_t *file_data   = NULL;
	size_t data_offset   = 0;
	size_t file_size     = 0;
	size_t read_count    = 0;
	int result           = 0;

	file_stream = file_stream_open(
	               filename,
	               FILE_STREAM_BINARY_OPEN_READ );

	if( file_stream == NULL )
	{
		return( -1 );
	}
	file_data = (uint8_t *) memory_allocate(
	                         sizeof( uint8_t ) * PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE * 4 );

	if( file_data == NULL )
	{
		file_stream_close(
		 file_stream );

		return( -1 );
	}
	file_size = 0;

	do
	{
		read_count = file_stream_read(
		              file_stream,
		              &( file_data[ file_size ] ),
		              ( PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE * 4 ) - file_size );

		file_size += read_count;
	}
	while( ( read_count > 0 )
	    && ( file_size < ( PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE * 4 ) ) );

	file_stream_close(
	 file_stream );

	/* The file must fit the buffer
	 */
	if( file_size >= ( PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE * 4 ) )
	{
		result = -1;
	}
	else if( file_size >= data_size )
	{
		for( data_offset = 0;
		     data_offset <= ( file_size - data_size );
		     data_offset++ )
		{
			if( ( file_data[ data_offset ] == data[ 0 ] )
			 && ( memory_compare(
			       &( file_data[ data_offset ] ),
			       data,
			       data_size ) == 0 ) )
			{
				result = 1;

				break;
			}
		}
	}
	memory_free(
	 file_data );

	return( result );
}

/* Tests that nothing of a message that was discarded and of a value that
 * was replaced remains in the file
 * Test 0: a message with a large value and an attachment is discarded
 *         last, the blocks at the end of the file are removed: the file
 *         space is used again, the file is as large as without the message
 * Test 1: a message is discarded after another message was committed,
 *         the data of its blocks is overwritten
 * Test 2: a value and a value that was set by a stream are replaced
 * The file is written without encryption and must not contain the data
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_discard_data(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *attachment  = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *message     = NULL;
	uint8_t *data                    = pff_test_write_message_value_buffer;
	size64_t size_after_discard      = 0;
	size64_t size_before_message     = 0;
	size_t data_offset               = 0;
	ssize_t write_count              = 0;
	int result                       = 0;
	int test_index                   = 0;

	filename[ 0 ] = 0;

	for( data_offset = 0;
	     data_offset < 600000;
	     data_offset += 16 )
	{
		memory_copy(
		 &( data[ data_offset ] ),
		 "DISCARDED-DATA!!",
		 16 );
	}
	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		result = pff_test_write_functions_get_filename(
		          filename,
		          sizeof( filename ),
		          pff_test_write_message_output_directory,
		          "pff_test_write_message.discard_data.pst" );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_file_initialize(
		          &file,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_open(
		          file,
		          filename,
		          LIBPFF_OPEN_WRITE,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_set_encryption_type(
		          file,
		          LIBPFF_ENCRYPTION_TYPE_NONE,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_get_write_folder(
		          file,
		          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
		          &ipm_subtree,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_folder_add_sub_folder(
		          ipm_subtree,
		          &folder,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value_utf8_string(
		          folder,
		          0x3001,
		          (uint8_t *) "Messages",
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &ipm_subtree,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_get_write_size(
		          file,
		          &size_before_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_add_message(
		          folder,
		          0,
		          1,
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = libpff_write_item_set_entry_value(
		          message,
		          0x1013,
		          0x0102,
		          data,
		          200000,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		if( test_index == 2 )
		{
			/* Replace the value and the value of a stream
			 */
			result = libpff_write_item_set_entry_value(
			          message,
			          0x1013,
			          0x0102,
			          (uint8_t *) "<p>kept</p>",
			          11,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_open_entry_value_stream(
			          message,
			          0x1009,
			          0x0102,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			write_count = libpff_write_item_write_entry_value_buffer(
			               message,
			               data,
			               600000,
			               &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "write_count",
			 write_count,
			 (ssize_t) 600000 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_write_item_close_entry_value_stream(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_set_entry_value(
			          message,
			          0x1009,
			          0x0102,
			          (uint8_t *) "{kept}",
			          6,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_commit(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		else
		{
			result = libpff_write_message_add_attachment(
			          message,
			          &attachment,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_open_entry_value_stream(
			          attachment,
			          0x3701,
			          0x0102,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			write_count = libpff_write_item_write_entry_value_buffer(
			               attachment,
			               data,
			               600000,
			               &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "write_count",
			 write_count,
			 (ssize_t) 600000 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			result = libpff_write_item_close_entry_value_stream(
			          attachment,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_commit(
			          attachment,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_free(
			          &attachment,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			if( test_index == 1 )
			{
				/* Blocks that follow those of the message that is discarded
				 */
				result = pff_test_write_message_add_committed_message(
				          folder,
				          1,
				          1,
				          0 );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );
			}
		}
		/* A message that was not committed is discarded
		 */
		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_get_write_size(
		          file,
		          &size_after_discard,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The file IO handle is not truncated: the file is not smaller than
		 * the largest size it had
		 */
		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "size_before_message",
		 (uint64_t) size_before_message,
		 (uint64_t) size_after_discard );

		result = pff_test_write_message_add_committed_message(
		          folder,
		          2,
		          1,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_index == 0 )
		{
			/* The file space of the message that was discarded is used again
			 */
			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "file->write_handle",
			 ( (libpff_internal_file_t *) file )->write_handle );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "file->write_handle->ndb",
			 ( (libpff_internal_file_t *) file )->write_handle->ndb );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "file->write_handle->ndb->block_index->number_of_deleted_entries",
			 ( (libpff_internal_file_t *) file )->write_handle->ndb->block_index->number_of_deleted_entries,
			 (uint64_t) 0 );

			PFF_TEST_ASSERT_LESS_THAN_UINT64(
			 "file->write_handle->ndb->allocator->cursor",
			 (uint64_t) ( (libpff_internal_file_t *) file )->write_handle->ndb->allocator->cursor,
			 (uint64_t) 271360 );
		}
		result = libpff_write_item_free(
		          &folder,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_close_file(
		          &file,
		          filename,
		          "" );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_message_file_contains_data(
		          filename,
		          (uint8_t *) "DISCARDED-DATA!!",
		          16 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		/* The data that was not discarded is in the file
		 */
		if( test_index == 2 )
		{
			result = pff_test_write_message_file_contains_data(
			          filename,
			          (uint8_t *) "<p>kept</p>",
			          11 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		result = pff_test_write_message_read_folder(
		          filename,
		          0x00008082UL,
		          ( test_index == 0 ) ? 1 : 2,
		          0,
		          0,
		          3 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( pff_test_write_message_output_directory == NULL )
		{
			remove(
			 filename );
		}
	}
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
		libpff_file_close(
		 file,
		 NULL );
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( ( pff_test_write_message_output_directory == NULL )
	 && ( filename[ 0 ] != 0 ) )
	{
		remove(
		 filename );
	}
	return( 0 );
}

/* Reads the index, the message flags and the message size of a message of
 * a folder and the row identifiers and row versions of its recipients
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_read_message(
     const char *filename,
     uint32_t folder_identifier,
     uint8_t is_associated,
     int message_number,
     uint32_t *message_index,
     uint32_t *message_flags,
     uint32_t *message_size,
     uint32_t *recipient_row_identifiers,
     uint32_t *recipient_row_versions,
     int maximum_number_of_recipients,
     int *number_of_recipients )
{
	uint8_t value_data[ 4 ];

	libcerror_error_t *error            = NULL;
	libpff_file_t *file                 = NULL;
	libpff_item_t *folder               = NULL;
	libpff_item_t *message              = NULL;
	libpff_item_t *recipients           = NULL;
	libpff_record_entry_t *record_entry = NULL;
	libpff_record_set_t *record_set     = NULL;
	size_t value_data_size              = 0;
	int recipient_index                 = 0;
	int result                          = 0;

	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( is_associated == 0 )
	{
		result = libpff_folder_get_sub_message(
		          folder,
		          message_number,
		          &message,
		          &error );
	}
	else
	{
		result = libpff_folder_get_sub_associated_content(
		          folder,
		          message_number,
		          &message,
		          &error );
	}
	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_functions_item_get_value(
	          message,
	          PFF_TEST_WRITE_MESSAGE_ENTRY_TYPE_INDEX,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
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

	byte_stream_copy_to_uint32_little_endian(
	 value_data,
	 *message_index );

	result = pff_test_write_functions_item_get_value(
	          message,
	          0x0e07,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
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

	byte_stream_copy_to_uint32_little_endian(
	 value_data,
	 *message_flags );

	result = pff_test_write_functions_item_get_value(
	          message,
	          0x0e08,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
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

	byte_stream_copy_to_uint32_little_endian(
	 value_data,
	 *message_size );

	*number_of_recipients = 0;

	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          &error );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( result != 0 )
	{
		result = libpff_item_get_number_of_record_sets(
		          recipients,
		          number_of_recipients,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_LESS_THAN_INT(
		 "number_of_recipients",
		 *number_of_recipients,
		 maximum_number_of_recipients + 1 );

		for( recipient_index = 0;
		     recipient_index < *number_of_recipients;
		     recipient_index++ )
		{
			result = libpff_item_get_record_set_by_index(
			          recipients,
			          recipient_index,
			          &record_set,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			/* The row identifier, also see [MS-PST] 2.3.4.4.1
			 */
			result = libpff_record_set_get_entry_by_type(
			          record_set,
			          0x67f2,
			          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
			          &record_entry,
			          0,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_record_entry_get_data_as_32bit_integer(
			          record_entry,
			          &( recipient_row_identifiers[ recipient_index ] ),
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_record_entry_free(
			          &record_entry,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			/* The row version
			 */
			result = libpff_record_set_get_entry_by_type(
			          record_set,
			          0x67f3,
			          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
			          &record_entry,
			          0,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_record_entry_get_data_as_32bit_integer(
			          record_entry,
			          &( recipient_row_versions[ recipient_index ] ),
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_record_entry_free(
			          &record_entry,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_record_set_free(
			          &record_set,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_item_free(
		          &recipients,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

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
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	if( folder != NULL )
	{
		libpff_item_free(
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

/* Tests the message flags and the message size of a message
 * The has attachments (0x10) and associated (0x40) message flags are set by
 * the library, whatever the value of the message flags that was set.
 * The message size is the size of the data of the node of the message:
 * its property context, and of the data of its sub nodes: the recipient table,
 * the attachment table and the attachments, as written by Outlook,
 * of a size of 4 GiB and more the lower 32 bits are stored
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_flags_and_size(
     void )
{
	char filename[ 1024 ];
	uint32_t recipient_row_identifiers[ 4 ];
	uint32_t recipient_row_versions[ 4 ];

	/* The message flags that are set, if the message is an associated message,
	 * the message flags and the message size of the message in the file
	 *
	 * A message has an index (4), message flags (4), a subject (22),
	 * a message class (16), a creation and a last modification time (8 each)
	 * and a search key (16): a property context of 174 bytes, and
	 * a recipient table without rows of 164 bytes
	 * Message 1 has a body of 600 bytes and hence a body prefix of 510 bytes
	 * Message 2 has 3 recipients with a display name (22), a recipient type (4) and
	 * 2 values (4 each), a display to, a display cc and a display bcc value
	 * (22 each)
	 * Message 3 has a recipient with a display name (22), a recipient type (4) and
	 * a value of 8000 bytes and a display to value (22)
	 * Message 6 has an attachment of which the size is set to 6 GiB, its message
	 * size are the lower 32 bits of that of message 0 with an attachment table
	 * of 138 bytes and 6 GiB
	 */
	static const uint32_t messages[ 7 ][ 4 ] = {
		{ 0x00000000UL, 0, 0x00000000UL, 338 },
		{ 0x00000051UL, 0, 0x00000001UL, 1468 },
		{ 0x00000010UL, 1, 0x00000040UL, 730 },
		{ 0x00000041UL, 1, 0x00000041UL, 8470 },
		{ 0x00000050UL, 0, 0x00000000UL, 338 },
		{ 0x00000409UL, 0, 0x00000409UL, 338 },
		{ 0x00000001UL, 0, 0x00000011UL, 0x800001dcUL } };

	libcerror_error_t *error       = NULL;
	libpff_file_t *file            = NULL;
	libpff_write_item_t *attachment = NULL;
	libpff_write_item_t *folder     = NULL;
	libpff_write_item_t *message    = NULL;
	libpff_write_item_t *recipient  = NULL;
	uint32_t folder_identifier      = 0;
	uint32_t message_flags          = 0;
	uint32_t message_index          = 0;
	uint32_t message_size           = 0;
	int associated_message_number   = 0;
	int message_number              = 0;
	int number_of_recipients        = 0;
	int recipient_index             = 0;
	int result                      = 0;
	int test_index                  = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.flags_and_size.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( test_index = 0;
	     test_index < 7;
	     test_index++ )
	{
		result = pff_test_write_message_add_message(
		          folder,
		          test_index,
		          messages[ test_index ][ 0 ],
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( messages[ test_index ][ 1 ] != 0 )
		{
			result = libpff_write_message_set_associated(
			          message,
			          1,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		/* The message size cannot be set
		 */
		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x0e08,
		          12345,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		switch( test_index )
		{
			case 1:
				/* A value that is replaced counts once
				 */
				memory_set(
				 pff_test_write_message_value_buffer,
				 'b',
				 1000 );

				result = libpff_write_item_set_entry_value(
				          message,
				          0x1000,
				          LIBPFF_VALUE_TYPE_STRING_UNICODE,
				          pff_test_write_message_value_buffer,
				          1000,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_set_entry_value(
				          message,
				          0x1000,
				          LIBPFF_VALUE_TYPE_STRING_UNICODE,
				          pff_test_write_message_value_buffer,
				          600,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				break;

			case 2:
				for( recipient_index = 0;
				     recipient_index < 3;
				     recipient_index++ )
				{
					result = pff_test_write_message_add_recipient(
					          message,
					          recipient_index,
					          2,
					          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED );

					PFF_TEST_ASSERT_EQUAL_INT(
					 "result",
					 result,
					 1 );
				}
				break;

			case 3:
				/* A recipient that is freed without being committed does not count
				 */
				for( recipient_index = 0;
				     recipient_index < 2;
				     recipient_index++ )
				{
					result = libpff_write_message_add_recipient(
					          message,
					          &recipient,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

					result = libpff_write_item_set_entry_value_utf8_string(
					          recipient,
					          0x3001,
					          (uint8_t *) "Recipient 0",
					          11,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

					memory_set(
					 pff_test_write_message_value_buffer,
					 'r',
					 8000 );

					result = libpff_write_item_set_entry_value(
					          recipient,
					          0x5000,
					          LIBPFF_VALUE_TYPE_BINARY_DATA,
					          pff_test_write_message_value_buffer,
					          8000,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

					if( recipient_index == 1 )
					{
						result = libpff_write_item_commit(
						          recipient,
						          &error );

						PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
					}
					result = libpff_write_item_free(
					          &recipient,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
				}
				break;

			case 6:
				/* An attachment with 4 GiB of data and more cannot be created
				 * in a test, hence the data size of its sub node is set
				 */
				result = libpff_write_message_add_attachment(
				          message,
				          &attachment,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_commit(
				          attachment,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_free(
				          &attachment,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "message->message",
				 ( (libpff_internal_write_item_t *) message )->message );

				PFF_TEST_ASSERT_IS_NOT_NULL(
				 "message->message->sub_node_tree",
				 ( (libpff_internal_write_item_t *) message )->message->sub_node_tree );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "message->message->sub_node_tree->number_of_entries",
				 ( (libpff_internal_write_item_t *) message )->message->sub_node_tree->number_of_entries,
				 1 );

				( (libpff_internal_write_item_t *) message )->message->sub_node_tree->entries[ 0 ].data_size = ( (uint64_t) 1 << 32 ) + 0x80000000UL;

				break;

			default:
				break;
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The message size of message 6 is not that of its data
	 */
	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "--allow MESSAGE.SIZE" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A message with the associated message flag that was not made an associated
	 * message is part of the contents table, the messages 0 and 4 are unread
	 */
	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          5,
	          2,
	          2,
	          3 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( test_index = 0;
	     test_index < 7;
	     test_index++ )
	{
		if( messages[ test_index ][ 1 ] == 0 )
		{
			result = pff_test_write_message_read_message(
			          filename,
			          folder_identifier,
			          0,
			          message_number,
			          &message_index,
			          &message_flags,
			          &message_size,
			          recipient_row_identifiers,
			          recipient_row_versions,
			          4,
			          &number_of_recipients );

			message_number++;
		}
		else
		{
			result = pff_test_write_message_read_message(
			          filename,
			          folder_identifier,
			          1,
			          associated_message_number,
			          &message_index,
			          &message_flags,
			          &message_size,
			          recipient_row_identifiers,
			          recipient_row_versions,
			          4,
			          &number_of_recipients );

			associated_message_number++;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "message_index",
		 message_index,
		 (uint32_t) test_index );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "message_flags",
		 message_flags,
		 messages[ test_index ][ 2 ] );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "message_size",
		 message_size,
		 messages[ test_index ][ 3 ] );
	}
	if( pff_test_write_message_output_directory == NULL )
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
	if( attachment != NULL )
	{
		libpff_write_item_free(
		 &attachment,
		 NULL );
	}
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* The MD5 of an empty string, of abc and of 55, 56, 64, 119 and 510 times the character a,
 * also see RFC 1321
 */
static const uint8_t pff_test_write_message_md5_hashes[ 7 ][ 16 ] = {
	{ 0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04, 0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e },
	{ 0x90, 0x01, 0x50, 0x98, 0x3c, 0xd2, 0x4f, 0xb0, 0xd6, 0x96, 0x3f, 0x7d, 0x28, 0xe1, 0x7f, 0x72 },
	{ 0xef, 0x17, 0x72, 0xb6, 0xdf, 0xf9, 0xa1, 0x22, 0x35, 0x85, 0x52, 0x95, 0x4a, 0xd0, 0xdf, 0x65 },
	{ 0x3b, 0x0c, 0x8a, 0xc7, 0x03, 0xf8, 0x28, 0xb0, 0x4c, 0x6c, 0x19, 0x70, 0x06, 0xd1, 0x72, 0x18 },
	{ 0x01, 0x48, 0x42, 0xd4, 0x80, 0xb5, 0x71, 0x49, 0x5a, 0x4a, 0x03, 0x63, 0x79, 0x3f, 0x73, 0x67 },
	{ 0x8a, 0x7b, 0xd0, 0x73, 0x2e, 0xd6, 0xa2, 0x8c, 0xe7, 0x5f, 0x6d, 0xab, 0xc9, 0x0e, 0x16, 0x13 },
	{ 0x2c, 0x4e, 0x35, 0x0d, 0x8e, 0x0c, 0x7b, 0x60, 0x4d, 0x71, 0x43, 0x15, 0x62, 0xde, 0xf2, 0x87 } };

/* A conversation topic in UTF-16 little-endian with characters of which
 * the upper case of Outlook is not that of Unicode: the sharp s, the micro
 * sign, the dotless i and the final sigma are unchanged, and its upper case
 */
static const uint8_t pff_test_write_message_topic[ 66 ] = {
	0x73, 0x00, 0x74, 0x00, 0x72, 0x00, 0x61, 0x00, 0xdf, 0x00, 0x65, 0x00,
	0x20, 0x00, 0xfc, 0x00, 0x62, 0x00, 0x65, 0x00, 0x72, 0x00, 0x20, 0x00,
	0xff, 0x00, 0x20, 0x00, 0xb5, 0x00, 0x20, 0x00, 0x31, 0x01, 0x20, 0x00,
	0xc2, 0x03, 0xc3, 0x03, 0x20, 0x00, 0x3f, 0x04, 0x40, 0x04, 0x20, 0x00,
	0x41, 0xff, 0x20, 0x00, 0x3d, 0xd8, 0x00, 0xde, 0x20, 0x00, 0x42, 0x01,
	0x7c, 0x01, 0x20, 0x00, 0xa1, 0x1e };

static const uint8_t pff_test_write_message_upper_case_topic[ 66 ] = {
	0x53, 0x00, 0x54, 0x00, 0x52, 0x00, 0x41, 0x00, 0xdf, 0x00, 0x45, 0x00,
	0x20, 0x00, 0xdc, 0x00, 0x42, 0x00, 0x45, 0x00, 0x52, 0x00, 0x20, 0x00,
	0x78, 0x01, 0x20, 0x00, 0xb5, 0x00, 0x20, 0x00, 0x31, 0x01, 0x20, 0x00,
	0xc2, 0x03, 0xa3, 0x03, 0x20, 0x00, 0x1f, 0x04, 0x20, 0x04, 0x20, 0x00,
	0x21, 0xff, 0x20, 0x00, 0x3d, 0xd8, 0x00, 0xde, 0x20, 0x00, 0x41, 0x01,
	0x7b, 0x01, 0x20, 0x00, 0xa0, 0x1e };

/* The conversation identifiers of the conversation topics: Mixed Case Topic,
 * strasse ueber with a sharp s and an u with diaeresis, 255 times
 * the character a and of an empty conversation topic
 * Which are those Outlook calculates and its Inbox Repair Tool accepts
 */
static const uint8_t pff_test_write_message_conversation_identifiers[ 4 ][ 16 ] = {
	{ 0x9d, 0x14, 0xaa, 0xe8, 0x47, 0x47, 0x93, 0x28, 0x1a, 0xbe, 0xc3, 0x95, 0x7d, 0x04, 0x1b, 0xef },
	{ 0x7f, 0x74, 0xcd, 0x69, 0x5f, 0xd1, 0x51, 0x7f, 0x5b, 0xe2, 0xf6, 0xc4, 0x58, 0xef, 0x63, 0x25 },
	{ 0x34, 0x4a, 0xec, 0xc0, 0x01, 0xe0, 0x73, 0x00, 0x49, 0x7e, 0x21, 0xb9, 0x92, 0x63, 0xec, 0xd5 },
	{ 0xd4, 0x1d, 0x8c, 0xd9, 0x8f, 0x00, 0xb2, 0x04, 0xe9, 0x80, 0x09, 0x98, 0xec, 0xf8, 0x42, 0x7e } };

/* A conversation index with a conversation identifier, also see [MS-PST] 5.4
 */
static const uint8_t pff_test_write_message_conversation_index[ 27 ] = {
	0x01, 0x01, 0xd2, 0x34, 0x56, 0x78, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4, 0xa5,
	0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xac, 0xad, 0xae, 0xaf, 0x00, 0x01,
	0x02, 0x03, 0x04 };

/* Tests the libpff_write_conversation functions
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_conversation_functions(
     void )
{
	uint8_t data[ 512 ];
	uint8_t hash[ 16 ];
	uint8_t upper_case_topic[ 66 ];

	libcerror_error_t *error = NULL;
	size_t data_sizes[ 7 ]   = { 0, 3, 55, 56, 64, 119, 510 };
	int result               = 0;
	int test_index           = 0;

	memory_set(
	 data,
	 'a',
	 512 );

	/* Test libpff_write_conversation_calculate_md5
	 */
	for( test_index = 0;
	     test_index < 7;
	     test_index++ )
	{
		result = libpff_write_conversation_calculate_md5(
		          ( test_index == 1 ) ? (uint8_t *) "abc" : data,
		          data_sizes[ test_index ],
		          hash,
		          16,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = memory_compare(
		          hash,
		          pff_test_write_message_md5_hashes[ test_index ],
		          16 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );
	}
	result = libpff_write_conversation_calculate_md5(
	          NULL,
	          0,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_conversation_calculate_md5(
	          NULL,
	          1,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_calculate_md5(
	          data,
	          511,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_calculate_md5(
	          data,
	          3,
	          NULL,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_calculate_md5(
	          data,
	          3,
	          hash,
	          15,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	/* Test libpff_write_conversation_copy_topic_to_upper_case
	 */
	result = libpff_write_conversation_copy_topic_to_upper_case(
	          pff_test_write_message_topic,
	          66,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = memory_compare(
	          upper_case_topic,
	          pff_test_write_message_upper_case_topic,
	          66 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* The upper case of U+0250, of an end-of-string character and
	 * of a surrogate without its pair is not known
	 */
	result = libpff_write_conversation_copy_topic_to_upper_case(
	          (uint8_t *) "a\0\x50\x02",
	          4,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          (uint8_t *) "a\0\0\0",
	          4,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          (uint8_t *) "\x3d\xd8" "a\0",
	          4,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          (uint8_t *) "a\0\x3d\xd8",
	          4,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          NULL,
	          0,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          NULL,
	          2,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          pff_test_write_message_topic,
	          65,
	          upper_case_topic,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          pff_test_write_message_topic,
	          66,
	          NULL,
	          66,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_copy_topic_to_upper_case(
	          pff_test_write_message_topic,
	          66,
	          upper_case_topic,
	          64,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	/* Test libpff_write_conversation_get_identifier_from_index
	 */
	result = libpff_write_conversation_get_identifier_from_index(
	          pff_test_write_message_conversation_index,
	          27,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = memory_compare(
	          hash,
	          &( pff_test_write_message_conversation_index[ 6 ] ),
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_conversation_get_identifier_from_index(
	          pff_test_write_message_conversation_index,
	          22,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* A conversation index of less than 22 bytes or that does not start
	 * with 0x01 contains no conversation identifier
	 */
	result = libpff_write_conversation_get_identifier_from_index(
	          pff_test_write_message_conversation_index,
	          21,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_get_identifier_from_index(
	          &( pff_test_write_message_conversation_index[ 2 ] ),
	          25,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_get_identifier_from_index(
	          NULL,
	          0,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_get_identifier_from_index(
	          NULL,
	          27,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_get_identifier_from_index(
	          pff_test_write_message_conversation_index,
	          27,
	          NULL,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_get_identifier_from_index(
	          pff_test_write_message_conversation_index,
	          27,
	          hash,
	          15,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	/* Test libpff_write_conversation_get_identifier_from_topic
	 */
	result = libpff_write_conversation_get_identifier_from_topic(
	          (uint8_t *) "M\0i\0x\0e\0d\0 \0C\0a\0s\0e\0 \0T\0o\0p\0i\0c\0",
	          32,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = memory_compare(
	          hash,
	          pff_test_write_message_conversation_identifiers[ 0 ],
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_conversation_get_identifier_from_topic(
	          pff_test_write_message_topic,
	          22,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = memory_compare(
	          hash,
	          pff_test_write_message_conversation_identifiers[ 1 ],
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* A topic of 255 characters has a conversation identifier,
	 * one of 256 characters has none
	 */
	for( test_index = 0;
	     test_index < 512;
	     test_index += 2 )
	{
		data[ test_index ]     = 'a';
		data[ test_index + 1 ] = 0;
	}
	result = libpff_write_conversation_get_identifier_from_topic(
	          data,
	          510,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = memory_compare(
	          hash,
	          pff_test_write_message_conversation_identifiers[ 2 ],
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	result = libpff_write_conversation_get_identifier_from_topic(
	          data,
	          512,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	/* An empty topic has a conversation identifier
	 */
	result = libpff_write_conversation_get_identifier_from_topic(
	          NULL,
	          0,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = memory_compare(
	          hash,
	          pff_test_write_message_conversation_identifiers[ 3 ],
	          16 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* A topic with a character of which the upper case is not known
	 */
	result = libpff_write_conversation_get_identifier_from_topic(
	          (uint8_t *) "a\0\x50\x02",
	          4,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_conversation_get_identifier_from_topic(
	          NULL,
	          2,
	          hash,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_get_identifier_from_topic(
	          data,
	          2,
	          NULL,
	          16,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_conversation_get_identifier_from_topic(
	          data,
	          2,
	          hash,
	          15,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Determines if a row of a table has a value with specific data
 * A value without data is that of a cell that is not set
 * Returns 1 if the row has the value, 0 if not or -1 on error
 */
int pff_test_write_message_row_has_value(
     libpff_item_t *table,
     int row_index,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t *value_data,
     size_t value_data_size )
{
	uint8_t data[ 64 ];

	libcerror_error_t *error            = NULL;
	libpff_record_entry_t *record_entry = NULL;
	libpff_record_set_t *record_set     = NULL;
	size_t data_size                    = 0;
	int has_value                       = 0;
	int result                          = 0;

	result = libpff_item_get_record_set_by_index(
	          table,
	          row_index,
	          &record_set,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_record_set_get_entry_by_type(
	          record_set,
	          entry_type,
	          value_type,
	          &record_entry,
	          LIBPFF_ENTRY_VALUE_FLAG_IGNORE_NAME_TO_ID_MAP,
	          &error );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	if( result != 0 )
	{
		result = libpff_record_entry_get_data_size(
		          record_entry,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "data_size",
		 (uint64_t) data_size,
		 (uint64_t) 65 );

		if( data_size > 0 )
		{
			result = libpff_record_entry_get_data(
			          record_entry,
			          data,
			          data_size,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_record_entry_free(
		          &record_entry,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	if( ( data_size == value_data_size )
	 && ( ( data_size == 0 )
	  ||  ( memory_compare(
	         data,
	         value_data,
	         data_size ) == 0 ) ) )
	{
		has_value = 1;
	}
	result = libpff_record_set_free(
	          &record_set,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	return( has_value );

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
	return( -1 );
}

/* The number of messages of the conversation identifier and of the subject test
 */
#define PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES	8
#define PFF_TEST_WRITE_MESSAGE_NUMBER_OF_SUBJECT_MESSAGES	15

/* Tests the values of a message the library maintains from other values:
 * the conversation identifier (0x3013) of the row of the contents table,
 * which is not a value of the message, also see [MS-PST] 5.4, and the length
 * of the subject prefix in the subject (0x0037), also see [MS-PST] 2.5.3.1.1
 * The Inbox Repair Tool of Outlook reports a row with another conversation
 * identifier than the one it calculates
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_maintained_values(
     void )
{
	char filename[ 1024 ];
	uint8_t expected_subject[ 64 ];

	/* The conversation topic in UTF-8, NULL if the message has none,
	 * the last topics are one with U+0250, of which the upper case is not
	 * known, and one with a sharp s and an u with diaeresis
	 */
	const char *topics[ PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES ] = {
		"Mixed Case Topic",
		"Mixed Case Topic",
		"Mixed Case Topic",
		NULL,
		"a\xc9\x90",
		"stra\xc3\x9f" "e \xc3\xbc" "ber",
		NULL,
		"" };

	/* If the message has a conversation index, the conversation index tracking
	 * value: 0 for none, 1 for true or 2 for false, and the conversation identifier
	 * of the row: -1 for none, -2 for that of the conversation index, otherwise
	 * the index of that of the topic
	 */
	const int conversations[ PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES ][ 3 ] = {
		{ 0, 0, 0 },
		{ 1, 1, -2 },
		{ 1, 2, 0 },
		{ 0, 0, -1 },
		{ 0, 1, -1 },
		{ 0, 0, 1 },
		{ 1, 1, -2 },
		{ 1, 0, 3 } };

	/* The subject and the subject prefix, both in UTF-8 and NULL if not set
	 */
	const char *subjects[ PFF_TEST_WRITE_MESSAGE_NUMBER_OF_SUBJECT_MESSAGES ][ 2 ] = {
		{ "RE: hello", NULL },
		{ "hello", NULL },
		{ "Antwort: hello", "Antwort: " },
		{ "RE: hello", "" },
		{ "\x01\x01" "hello", NULL },
		{ "12: hello", NULL },
		{ "ABCD: hello", NULL },
		{ "FW:hello", NULL },
		{ "RE: hello", "XX: " },
		{ NULL, "RE: " },
		{ "", NULL },
		{ "A: b", NULL },
		{ ": hello", NULL },
		{ "\x01", NULL },
		{ "\x01\x63" "x", NULL } };

	/* The value of the character of the subject that contains the length of
	 * the prefix plus one: 0 if the subject is stored as it was set
	 * or -1 if the message has no subject
	 * The last subjects start with U+0001 without the length of a prefix
	 * they contain
	 */
	const int subject_prefix_values[ PFF_TEST_WRITE_MESSAGE_NUMBER_OF_SUBJECT_MESSAGES ] = {
		5, 1, 10, 1, 0, 1, 1, 1, 5, -1, 1, 4, 1, 1, 1 };

	libcerror_error_t *error      = NULL;
	libpff_file_t *file           = NULL;
	libpff_item_t *read_folder    = NULL;
	libpff_item_t *read_message   = NULL;
	libpff_item_t *table          = NULL;
	libpff_write_item_t *folder   = NULL;
	libpff_write_item_t *message  = NULL;
	const uint8_t *identifier     = NULL;
	size_t expected_subject_size  = 0;
	size_t string_index           = 0;
	size_t string_length          = 0;
	size_t value_data_size        = 0;
	uint32_t folder_identifier    = 0;
	uint8_t boolean_value         = 0;
	int expected_result           = 0;
	int message_index             = 0;
	int number_of_messages        = 0;
	int result                    = 0;
	int test_index                = 0;

	filename[ 0 ] = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.maintained_values.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( test_index = 0;
	     test_index < PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES;
	     test_index++ )
	{
		result = libpff_write_folder_add_message(
		          folder,
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* A conversation identifier of the caller is not stored
		 */
		result = libpff_write_item_set_entry_value(
		          message,
		          0x3013,
		          0x0102,
		          pff_test_write_message_record_key,
		          16,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		result = libpff_write_item_open_entry_value_stream(
		          message,
		          0x3013,
		          0x0102,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		if( topics[ test_index ] != NULL )
		{
			result = libpff_write_item_set_entry_value_utf8_string(
			          message,
			          0x0070,
			          (uint8_t *) topics[ test_index ],
			          narrow_string_length(
			           topics[ test_index ] ),
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		if( conversations[ test_index ][ 0 ] != 0 )
		{
			result = libpff_write_item_set_entry_value(
			          message,
			          0x0071,
			          0x0102,
			          pff_test_write_message_conversation_index,
			          27,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		if( conversations[ test_index ][ 1 ] != 0 )
		{
			boolean_value = (uint8_t) ( ( conversations[ test_index ][ 1 ] == 1 ) ? 1 : 0 );

			result = libpff_write_item_set_entry_value(
			          message,
			          0x3016,
			          0x000b,
			          &boolean_value,
			          1,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	for( test_index = 0;
	     test_index < PFF_TEST_WRITE_MESSAGE_NUMBER_OF_SUBJECT_MESSAGES;
	     test_index++ )
	{
		result = libpff_write_folder_add_message(
		          folder,
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The subject prefix and the normalized subject are not stored
		 */
		if( subjects[ test_index ][ 1 ] != NULL )
		{
			result = libpff_write_item_set_entry_value_utf8_string(
			          message,
			          0x003d,
			          (uint8_t *) subjects[ test_index ][ 1 ],
			          narrow_string_length(
			           subjects[ test_index ][ 1 ] ),
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )
		}
		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0e1d,
		          (uint8_t *) "hello",
		          5,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		if( subjects[ test_index ][ 0 ] != NULL )
		{
			result = libpff_write_item_set_entry_value_utf8_string(
			          message,
			          0x0037,
			          (uint8_t *) subjects[ test_index ][ 0 ],
			          narrow_string_length(
			           subjects[ test_index ][ 0 ] ),
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		/* The creation time must be a filetime: a value of another value
		 * type would leave the message without creation time
		 */
		result = libpff_write_item_set_entry_value(
		          message,
		          0x3007,
		          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		          pff_test_write_message_record_key,
		          4,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		result = libpff_write_item_set_entry_value(
		          message,
		          0x3007,
		          LIBPFF_VALUE_TYPE_MULTI_VALUE_FILETIME,
		          pff_test_write_message_record_key,
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		result = libpff_write_item_open_entry_value_stream(
		          message,
		          0x3007,
		          LIBPFF_VALUE_TYPE_BINARY_DATA,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		if( test_index == 0 )
		{
			result = libpff_write_item_set_entry_value(
			          message,
			          0x3007,
			          LIBPFF_VALUE_TYPE_FILETIME,
			          pff_test_write_message_record_key,
			          8,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	/* A subject of the maximum size, the length of the prefix is added as well
	 */
	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( string_index = 0;
	     string_index < 262144;
	     string_index += 2 )
	{
		pff_test_write_message_value_buffer[ string_index ]     = (uint8_t) 's';
		pff_test_write_message_value_buffer[ string_index + 1 ] = 0;
	}
	result = libpff_write_item_set_entry_value(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_write_message_value_buffer,
	          262146,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_write_message_value_buffer,
	          262144,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The validator requires a subject that starts with the length of its prefix
	 */
	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the file
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_number_of_sub_messages(
	          read_folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES + PFF_TEST_WRITE_MESSAGE_NUMBER_OF_SUBJECT_MESSAGES + 1 );

	result = libpff_folder_get_sub_messages(
	          read_folder,
	          &table,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( message_index = 0;
	     message_index < number_of_messages;
	     message_index++ )
	{
		result = libpff_folder_get_sub_message(
		          read_folder,
		          message_index,
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_compare_row(
		          table,
		          message_index,
		          read_message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* The conversation identifier is no value of the message
		 */
		result = pff_test_write_functions_item_has_value(
		          read_message,
		          0x3013,
		          0x0102,
		          pff_test_write_message_record_key,
		          16 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		if( message_index < PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES )
		{
			test_index = message_index;

			if( conversations[ test_index ][ 2 ] == -1 )
			{
				identifier = NULL;
			}
			else if( conversations[ test_index ][ 2 ] == -2 )
			{
				identifier = &( pff_test_write_message_conversation_index[ 6 ] );
			}
			else
			{
				identifier = pff_test_write_message_conversation_identifiers[ conversations[ test_index ][ 2 ] ];
			}
			result = pff_test_write_message_row_has_value(
			          table,
			          message_index,
			          0x3013,
			          0x0102,
			          identifier,
			          ( identifier != NULL ) ? 16 : 0 );

			if( result != 1 )
			{
				fprintf(
				 stdout,
				 "Mismatch in conversation identifier of message: %d.\n",
				 message_index );
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		else if( message_index == ( number_of_messages - 1 ) )
		{
			result = pff_test_write_functions_item_get_value(
			          read_message,
			          0x0037,
			          LIBPFF_VALUE_TYPE_STRING_UNICODE,
			          pff_test_write_message_value_buffer,
			          PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE,
			          &value_data_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 (size_t) 262148 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data[ 0 ]",
			 pff_test_write_message_value_buffer[ 0 ],
			 (uint8_t) 0x01 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data[ 2 ]",
			 pff_test_write_message_value_buffer[ 2 ],
			 (uint8_t) 0x01 );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data[ 4 ]",
			 pff_test_write_message_value_buffer[ 4 ],
			 (uint8_t) 's' );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data[ 262146 ]",
			 pff_test_write_message_value_buffer[ 262146 ],
			 (uint8_t) 's' );
		}
		else
		{
			test_index = message_index - PFF_TEST_WRITE_MESSAGE_NUMBER_OF_CONVERSATION_MESSAGES;

			/* The creation time that was set
			 */
			result = pff_test_write_functions_item_has_value(
			          read_message,
			          0x3007,
			          LIBPFF_VALUE_TYPE_FILETIME,
			          pff_test_write_message_record_key,
			          8 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 ( test_index == 0 ) ? 1 : 0 );

			/* The subject is U+0001, the length of the prefix plus one
			 * and the subject that was set
			 */
			expected_subject_size = 0;

			if( subject_prefix_values[ test_index ] > 0 )
			{
				expected_subject[ 0 ] = 0x01;
				expected_subject[ 1 ] = 0;
				expected_subject[ 2 ] = (uint8_t) subject_prefix_values[ test_index ];
				expected_subject[ 3 ] = 0;

				expected_subject_size = 4;
			}
			if( subject_prefix_values[ test_index ] >= 0 )
			{
				string_length = narrow_string_length(
				                 subjects[ test_index ][ 0 ] );

				for( string_index = 0;
				     string_index < string_length;
				     string_index++ )
				{
					expected_subject[ expected_subject_size++ ] = (uint8_t) subjects[ test_index ][ 0 ][ string_index ];
					expected_subject[ expected_subject_size++ ] = 0;
				}
			}
			result = pff_test_write_functions_item_has_value(
			          read_message,
			          0x0037,
			          LIBPFF_VALUE_TYPE_STRING_UNICODE,
			          expected_subject,
			          expected_subject_size );

			expected_result = ( subject_prefix_values[ test_index ] >= 0 ) ? 1 : 0;

			if( result != expected_result )
			{
				fprintf(
				 stdout,
				 "Mismatch in subject of message: %d.\n",
				 message_index );
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 expected_result );
		}
		result = libpff_item_free(
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &table,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( pff_test_write_message_output_directory == NULL )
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
	if( table != NULL )
	{
		libpff_item_free(
		 &table,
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
	if( file != NULL )
	{
		libpff_file_close(
		 file,
		 NULL );
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( ( pff_test_write_message_output_directory == NULL )
	 && ( filename[ 0 ] != 0 ) )
	{
		remove(
		 filename );
	}
	return( 0 );
}

/* Tests discarding a message of which the commit failed after its
 * recipient table was written and the row identifiers of recipients
 * The blocks of the recipient table are part of the transaction of the message,
 * they are deleted when the message is freed. The row identifier of a recipient
 * is the unique value of the file at the time the recipient is committed,
 * also see [MS-PST] 2.4.5.3
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_rollback(
     void )
{
	char filename[ 1024 ];
	uint32_t expected_row_identifiers[ 3 ];
	uint32_t recipient_row_identifiers[ 4 ];
	uint32_t recipient_row_versions[ 4 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	libpff_write_item_t *recipient                = NULL;
	libpff_write_message_builder_t *builder       = NULL;
	uint64_t initial_number_of_blocks             = 0;
	uint64_t number_of_blocks                     = 0;
	uint64_t open_number_of_blocks                = 0;
	uint32_t folder_identifier                    = 0;
	uint32_t message_flags                        = 0;
	uint32_t message_index                        = 0;
	uint32_t message_size                         = 0;
	uint32_t row_identifier                       = 0;
	int capacity                                  = 0;
	int number_of_entries                         = 0;
	int number_of_recipients                      = 0;
	int recipient_index                           = 0;
	int result                                    = 0;
	int test_index                                = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.rollback.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_add_committed_message(
	          folder,
	          0,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_get_number_of_blocks(
	          file,
	          &initial_number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test 0: a message of which the commit fails after its recipient table was
	 *         written: the sub node tree of the message does not accept
	 *         the recipient table, as if the message had the maximum number
	 *         of sub nodes
	 * Test 1: a message that was written and is freed without being committed
	 * Test 2: a message that is committed
	 */
	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		result = pff_test_write_message_add_message(
		          folder,
		          1,
		          1,
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		builder = ( (libpff_internal_write_item_t *) message )->message;

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "builder",
		 builder );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "builder->sub_node_tree",
		 builder->sub_node_tree );

		/* A value that is stored as the data of a sub node
		 */
		memory_set(
		 pff_test_write_message_value_buffer,
		 'd',
		 30000 );

		result = libpff_write_item_set_entry_value(
		          message,
		          0x1000,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          30000,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The recipients 0, 1 and 3 are committed, recipient 2 is freed
		 * Recipient 1 has a value that is stored as the data of a sub node
		 * of the recipient table
		 */
		for( recipient_index = 0;
		     recipient_index < 4;
		     recipient_index++ )
		{
			result = libpff_write_message_add_recipient(
			          message,
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_set_entry_value_utf8_string(
			          recipient,
			          0x3001,
			          (uint8_t *) "Recipient",
			          9,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			if( recipient_index == 1 )
			{
				result = libpff_write_item_set_entry_value(
				          recipient,
				          0x5000,
				          LIBPFF_VALUE_TYPE_BINARY_DATA,
				          pff_test_write_message_value_buffer,
				          20000,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
			}
			/* A recipient that was not committed has no identifier
			 */
			result = libpff_write_item_get_identifier(
			          recipient,
			          &row_identifier,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

			if( recipient_index != 2 )
			{
				/* The row identifier is the next unique value of the file,
				 * not the number of the recipient in the message
				 */
				row_identifier = write_handle->ndb->next_unique_value;

				expected_row_identifiers[ ( recipient_index < 2 ) ? recipient_index : 2 ] = row_identifier;

				result = libpff_write_item_commit(
				          recipient,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				row_identifier = 0;

				result = libpff_write_item_get_identifier(
				          recipient,
				          &row_identifier,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "row_identifier",
				 row_identifier,
				 expected_row_identifiers[ ( recipient_index < 2 ) ? recipient_index : 2 ] );

				PFF_TEST_ASSERT_EQUAL_UINT32(
				 "next_unique_value",
				 write_handle->ndb->next_unique_value,
				 row_identifier + 1 );
			}
			result = libpff_write_item_free(
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &open_number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_index == 0 )
		{
			number_of_entries = builder->sub_node_tree->number_of_entries;
			capacity          = builder->sub_node_tree->capacity;

			builder->sub_node_tree->number_of_entries = LIBPFF_WRITE_MAXIMUM_SUB_NODES;
			builder->sub_node_tree->capacity          = LIBPFF_WRITE_MAXIMUM_SUB_NODES;

			result = libpff_write_item_commit(
			          message,
			          &error );

			builder->sub_node_tree->number_of_entries = number_of_entries;
			builder->sub_node_tree->capacity          = capacity;

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			/* The message is invalid, the file is not
			 */
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "builder->state",
			 builder->state,
			 LIBPFF_WRITE_MESSAGE_STATE_INVALID );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "write_handle->state",
			 write_handle->state,
			 LIBPFF_WRITE_STATE_WRITING );

			result = libpff_write_item_commit(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )
		}
		else if( test_index == 1 )
		{
			result = libpff_write_message_builder_write(
			          builder,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "builder->state",
			 builder->state,
			 LIBPFF_WRITE_MESSAGE_STATE_OPEN );
		}
		else
		{
			result = libpff_write_item_commit(
			          message,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* The recipient table consists of more than one block
		 */
		if( number_of_blocks < ( open_number_of_blocks + 2 ) )
		{
			fprintf(
			 stdout,
			 "%s:%d number_of_blocks (%" PRIu64 ") < %" PRIu64 "\n",
			 __FILE__,
			 __LINE__,
			 number_of_blocks,
			 open_number_of_blocks + 2 );

			goto on_error;
		}
		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_uncommitted_items",
		 write_handle->number_of_uncommitted_items,
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "number_of_open_messages",
		 folder_builder->number_of_open_messages,
		 (uint32_t) 0 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "write_handle->state",
		 write_handle->state,
		 LIBPFF_WRITE_STATE_WRITING );

		if( test_index < 2 )
		{
			/* Nothing of the message remains
			 */
			result = pff_test_write_message_get_number_of_blocks(
			          file,
			          &number_of_blocks );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "number_of_blocks",
			 number_of_blocks,
			 initial_number_of_blocks );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "number_of_messages",
			 folder_builder->number_of_messages,
			 (uint32_t) 1 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "number_of_messages",
			 folder_builder->number_of_messages,
			 (uint32_t) 2 );
		}
	}
	/* The folder can still be used
	 */
	result = pff_test_write_message_add_committed_message(
	          folder,
	          2,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          3,
	          0,
	          2,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The rows of the recipients of the message that was committed
	 */
	result = pff_test_write_message_read_message(
	          filename,
	          folder_identifier,
	          0,
	          1,
	          &message_index,
	          &message_flags,
	          &message_size,
	          recipient_row_identifiers,
	          recipient_row_versions,
	          4,
	          &number_of_recipients );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "message_index",
	 message_index,
	 (uint32_t) 1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_recipients",
	 number_of_recipients,
	 3 );

	for( recipient_index = 0;
	     recipient_index < 3;
	     recipient_index++ )
	{
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "recipient_row_identifier",
		 recipient_row_identifiers[ recipient_index ],
		 expected_row_identifiers[ recipient_index ] );

		/* A row version is a unique value that was retrieved after
		 * the recipients were committed
		 */
		if( recipient_row_versions[ recipient_index ] <= ( ( recipient_index == 0 ) ? expected_row_identifiers[ 2 ] : recipient_row_versions[ recipient_index - 1 ] ) )
		{
			fprintf(
			 stdout,
			 "%s:%d row version: 0x%08" PRIx32 " of recipient: %d does not ascend\n",
			 __FILE__,
			 __LINE__,
			 recipient_row_versions[ recipient_index ],
			 recipient_index );

			goto on_error;
		}
	}
	if( pff_test_write_message_output_directory == NULL )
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
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the limits of the contents tables of a folder
 * The limits are lowered, since reaching the limits of the format
 * requires millions of messages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_capacity(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_handle_t *write_handle           = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	libpff_write_table_context_t *table_context   = NULL;
	uint64_t initial_number_of_blocks             = 0;
	uint64_t number_of_blocks                     = 0;
	uint32_t folder_identifier                    = 0;
	int limit_index                               = 0;
	int result                                    = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.capacity.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_can_add_message(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_add_committed_message(
	          folder,
	          0,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_add_committed_message(
	          folder,
	          1,
	          1,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder->contents_table",
	 folder_builder->contents_table );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder->associated_contents_table",
	 folder_builder->associated_contents_table );

	/* Limit 0 to 2: the number of heap pages, the number of sub nodes and the size
	 *               of the row matrix of the contents table
	 * Limit 3 to 5: those of the associated contents table
	 */
	for( limit_index = 0;
	     limit_index < 6;
	     limit_index++ )
	{
		table_context = ( limit_index < 3 ) ? folder_builder->contents_table : folder_builder->associated_contents_table;

		switch( limit_index % 3 )
		{
			case 0:
				table_context->maximum_number_of_heap_pages = 1;
				break;

			case 1:
				table_context->maximum_number_of_sub_nodes = 0;
				break;

			default:
				table_context->maximum_row_matrix_size = 1;
				break;
		}
		result = libpff_write_folder_can_add_message(
		          folder,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		/* A message can be added, it cannot be committed
		 */
		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &initial_number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_message_add_message(
		          folder,
		          2 + ( 2 * limit_index ),
		          0,
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( limit_index >= 3 )
		{
			result = libpff_write_message_set_associated(
			          message,
			          1,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		result = libcerror_error_matches(
		          error,
		          LIBCERROR_ERROR_DOMAIN_OUTPUT,
		          LIBCERROR_OUTPUT_ERROR_INSUFFICIENT_SPACE );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		libcerror_error_free(
		 &error );

		/* Nothing was written and the message is unchanged
		 */
		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_blocks",
		 number_of_blocks,
		 initial_number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "write_handle->state",
		 write_handle->state,
		 LIBPFF_WRITE_STATE_WRITING );

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0070,
		          (uint8_t *) "Topic",
		          5,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* A message for the other table of the folder can be committed
		 */
		result = pff_test_write_message_add_committed_message(
		          folder,
		          3 + ( 2 * limit_index ),
		          1,
		          (uint8_t) ( limit_index < 3 ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		switch( limit_index % 3 )
		{
			case 0:
				table_context->maximum_number_of_heap_pages = LIBPFF_WRITE_TABLE_HEAP_PAGES_SOFT_MAXIMUM;
				break;

			case 1:
				table_context->maximum_number_of_sub_nodes = LIBPFF_WRITE_TABLE_SUB_NODES_SOFT_MAXIMUM;
				break;

			default:
				table_context->maximum_row_matrix_size = LIBPFF_WRITE_TABLE_ROW_MATRIX_SOFT_MAXIMUM;
				break;
		}
		result = libpff_write_folder_can_add_message(
		          folder,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	/* The messages 0, 2, 4, 6, 9, 11 and 13 and the associated messages 1, 3, 5, 7, 8, 10 and 12
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_messages",
	 folder_builder->number_of_messages,
	 (uint32_t) 7 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_associated_messages",
	 folder_builder->number_of_associated_messages,
	 (uint32_t) 7 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_unread_messages",
	 folder_builder->number_of_unread_messages,
	 (uint32_t) 4 );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          7,
	          7,
	          4,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_message_output_directory == NULL )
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests sealing the contents of a folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_seal_contents(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	libpff_write_item_t *sub_folder               = NULL;
	size64_t index_memory_usage                   = 0;
	size64_t table_memory_usage                   = 0;
	uint32_t folder_identifier                    = 0;
	uint32_t sub_folder_identifier                = 0;
	int message_index                             = 0;
	int result                                    = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.seal_contents.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
	          &table_memory_usage,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_memory_usage",
	 (uint64_t) table_memory_usage,
	 (uint64_t) 0 );

	/* The contents table is kept in memory while it fits a single block,
	 * after that its memory usage does not depend on the number of messages
	 */
	for( message_index = 0;
	     message_index < 3000;
	     message_index++ )
	{
		result = pff_test_write_message_add_committed_message(
		          folder,
		          message_index,
		          (uint32_t) ( message_index % 2 ),
		          (uint8_t) ( ( message_index % 100 ) == 99 ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( ( message_index == 0 )
		 || ( message_index == 1500 )
		 || ( message_index == 2999 ) )
		{
			result = libpff_file_get_write_memory_usage(
			          file,
			          &index_memory_usage,
			          &table_memory_usage,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			if( table_memory_usage == 0 )
			{
				fprintf(
				 stdout,
				 "%s:%d table_memory_usage is 0\n",
				 __FILE__,
				 __LINE__ );

				goto on_error;
			}
			PFF_TEST_ASSERT_LESS_THAN_UINT64(
			 "table_memory_usage",
			 (uint64_t) table_memory_usage,
			 (uint64_t) 131072 );
		}
	}
	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "folder_builder->contents_table->state",
	 folder_builder->contents_table->state,
	 LIBPFF_WRITE_TABLE_STATE_STREAMED );

	/* The contents cannot be sealed while the folder has a message that is
	 * neither committed nor freed
	 */
	result = pff_test_write_message_add_message(
	          folder,
	          3000,
	          0,
	          &message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_folder_seal_contents(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_seal_contents(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* Sealing the contents frees the memory of the contents tables
	 */
	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
	          &table_memory_usage,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "table_memory_usage",
	 (uint64_t) table_memory_usage,
	 (uint64_t) 0 );

	PFF_TEST_ASSERT_IS_NULL(
	 "folder_builder->contents_table",
	 folder_builder->contents_table );

	PFF_TEST_ASSERT_IS_NULL(
	 "folder_builder->associated_contents_table",
	 folder_builder->associated_contents_table );

	result = libpff_write_folder_seal_contents(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* No messages can be added, values and sub folders can
	 */
	result = libpff_write_folder_can_add_message(
	          folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_write_folder_add_message(
	          folder,
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value_utf8_string(
	          folder,
	          0x3004,
	          (uint8_t *) "Comment",
	          7,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_add_sub_folder(
	          folder,
	          &sub_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          sub_folder,
	          0x3001,
	          (uint8_t *) "Sub folder",
	          10,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_get_identifier(
	          sub_folder,
	          &sub_folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_add_committed_message(
	          sub_folder,
	          0,
	          0,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* A folder that never contained a message can be sealed
	 */
	result = libpff_write_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_DELETED_ITEMS,
	          &sub_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_seal_contents(
	          sub_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &sub_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          2970,
	          30,
	          1500,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          sub_folder_identifier,
	          1,
	          0,
	          1,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( pff_test_write_message_output_directory == NULL )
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
	if( sub_folder != NULL )
	{
		libpff_write_item_free(
		 &sub_folder,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the display to, display cc and display bcc values the library
 * creates from the display names of the recipients
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_recipient_names(
     void )
{
	char filename[ 1024 ];
	uint8_t expected_names[ 128 ];
	uint8_t name_data[ 4000 ];

	libcerror_error_t *error                = NULL;
	libpff_file_t *file                     = NULL;
	libpff_item_t *read_folder              = NULL;
	libpff_item_t *read_message             = NULL;
	libpff_write_item_t *folder             = NULL;
	libpff_write_item_t *message            = NULL;
	libpff_write_item_t *recipient          = NULL;
	libpff_write_message_builder_t *builder = NULL;
	const uint8_t *value_data               = NULL;
	size_t expected_names_size              = 0;
	size_t name_index                       = 0;
	size_t value_data_size                  = 0;
	uint32_t folder_identifier              = 0;
	uint32_t recipient_type                 = 0;
	uint16_t value_type                     = 0;
	int message_index                       = 0;
	int number_of_recipients                = 0;
	int recipient_index                     = 0;
	int result                              = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.recipient_names.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* Message 0: recipients 0, 3 and 6 are to, 1 and 4 cc and 2 and 5 bcc recipients,
	 *            recipient 3 has no display name, the recipient types of
	 *            the recipients 4, 5 and 6 contain flags
	 * Message 1: as message 0, the display to and the display bcc value that
	 *            are set are not stored
	 * Message 2: 200 to recipients of which the display names have a size of 4000,
	 *            the display to value contains those of all recipients: the Inbox
	 *            Repair Tool reports a message of which the value was cut
	 */
	for( message_index = 0;
	     message_index < 3;
	     message_index++ )
	{
		result = pff_test_write_message_add_message(
		          folder,
		          message_index,
		          (uint32_t) ( message_index % 2 ),
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( message_index == 1 )
		{
			/* The display to, cc and bcc values are maintained by the library
			 */
			result = libpff_write_item_set_entry_value_utf8_string(
			          message,
			          0x0e04,
			          (uint8_t *) "Somebody",
			          8,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

			result = libpff_write_item_set_entry_value_utf8_string(
			          message,
			          0x0e02,
			          (uint8_t *) "Nobody",
			          6,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )
		}
		number_of_recipients = ( message_index < 2 ) ? 7 : 200;

		for( recipient_index = 0;
		     recipient_index < number_of_recipients;
		     recipient_index++ )
		{
			result = libpff_write_message_add_recipient(
			          message,
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			if( message_index < 2 )
			{
				name_data[ 0 ] = (uint8_t) ( 'A' + recipient_index );
				name_data[ 1 ] = 0;

				if( recipient_index != 3 )
				{
					result = libpff_write_item_set_entry_value(
					          recipient,
					          0x3001,
					          LIBPFF_VALUE_TYPE_STRING_UNICODE,
					          name_data,
					          2,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
				}
				/* The recipient type of a recipient is to if it is not set
				 * The Inbox Repair Tool uses the 2 LSB of the recipient type,
				 * the other bits are flags such as MAPI_P1 (0x10000000) and
				 * MAPI_SUBMITTED (0x80000000)
				 */
				recipient_type = (uint32_t) ( 1 + ( recipient_index % 3 ) );

				if( recipient_index == 4 )
				{
					recipient_type |= 0x10000000UL;
				}
				else if( recipient_index == 5 )
				{
					recipient_type |= 0x00000004UL;
				}
				else if( recipient_index == 6 )
				{
					recipient_type |= 0x80000000UL;
				}
				if( recipient_index != 0 )
				{
					result = pff_test_write_message_set_integer_32bit(
					          recipient,
					          0x0c15,
					          recipient_type,
					          &error );

					PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
				}
			}
			else
			{
				for( name_index = 0;
				     name_index < 4000;
				     name_index += 2 )
				{
					name_data[ name_index ]     = (uint8_t) ( 'a' + ( recipient_index % 26 ) );
					name_data[ name_index + 1 ] = 0;
				}
				result = libpff_write_item_set_entry_value(
				          recipient,
				          0x3001,
				          LIBPFF_VALUE_TYPE_STRING_UNICODE,
				          name_data,
				          4000,
				          &error );

				PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
			}
			result = libpff_write_item_commit(
			          recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_free(
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		if( message_index < 2 )
		{
			/* A recipient without display name has an empty one: the Inbox
			 * Repair Tool reports a message with a row of the recipient
			 * table that has no display name
			 */
			builder = ( (libpff_internal_write_item_t *) message )->message;

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "builder",
			 builder );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "builder->number_of_recipients",
			 builder->number_of_recipients,
			 7 );

			value_data_size = 1;

			result = libpff_write_property_set_get_value(
			          builder->recipients[ 3 ],
			          0x3001,
			          &value_type,
			          &value_data,
			          &value_data_size,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "value_type",
			 value_type,
			 (uint16_t) LIBPFF_VALUE_TYPE_STRING_UNICODE );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 (size_t) 0 );
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the display values
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( message_index = 0;
	     message_index < 3;
	     message_index++ )
	{
		result = libpff_folder_get_sub_message(
		          read_folder,
		          message_index,
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The display to value
		 */
		result = pff_test_write_functions_item_get_value(
		          read_message,
		          0x0e04,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE,
		          &value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( message_index < 2 )
		{
			result = pff_test_write_functions_copy_ascii_to_utf16_stream(
			          "A; G",
			          expected_names,
			          sizeof( expected_names ),
			          &expected_names_size );
		}
		if( message_index < 2 )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 expected_names_size );

			result = memory_compare(
			          pff_test_write_message_value_buffer,
			          expected_names,
			          expected_names_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else
		{
			/* 200 names of 4000 bytes and 199 separators of 4 bytes
			 */
			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 (size_t) ( ( 200 * 4000 ) + ( 199 * 4 ) ) );

			for( recipient_index = 0;
			     recipient_index < 200;
			     recipient_index++ )
			{
				name_index = (size_t) recipient_index * 4004;

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "value_data",
				 pff_test_write_message_value_buffer[ name_index ],
				 (uint8_t) ( 'a' + ( recipient_index % 26 ) ) );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "value_data",
				 pff_test_write_message_value_buffer[ name_index + 3998 ],
				 (uint8_t) ( 'a' + ( recipient_index % 26 ) ) );

				if( recipient_index < 199 )
				{
					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "value_data",
					 pff_test_write_message_value_buffer[ name_index + 4000 ],
					 (uint8_t) ';' );

					PFF_TEST_ASSERT_EQUAL_UINT8(
					 "value_data",
					 pff_test_write_message_value_buffer[ name_index + 4002 ],
					 (uint8_t) ' ' );
				}
			}
		}
		/* The display cc value
		 */
		result = pff_test_write_functions_item_get_value(
		          read_message,
		          0x0e03,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE,
		          &value_data_size );

		if( message_index < 2 )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = pff_test_write_functions_copy_ascii_to_utf16_stream(
			          "B; E",
			          expected_names,
			          sizeof( expected_names ),
			          &expected_names_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 expected_names_size );

			result = memory_compare(
			          pff_test_write_message_value_buffer,
			          expected_names,
			          expected_names_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		/* The display bcc value, which Outlook stores as well and the Inbox
		 * Repair Tool counts in the size of the message
		 */
		result = pff_test_write_functions_item_get_value(
		          read_message,
		          0x0e02,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          pff_test_write_message_value_buffer,
		          PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE,
		          &value_data_size );

		if( message_index < 2 )
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			result = pff_test_write_functions_copy_ascii_to_utf16_stream(
			          "C; F",
			          expected_names,
			          sizeof( expected_names ),
			          &expected_names_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 expected_names_size );

			result = memory_compare(
			          pff_test_write_message_value_buffer,
			          expected_names,
			          expected_names_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}

		result = libpff_item_free(
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( pff_test_write_message_output_directory == NULL )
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
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the display to and display cc values the library creates from
 * display names of recipients that are larger than the data of a block
 * The Inbox Repair Tool ends its display values in front of the first such
 * name, whatever the recipient type, and reports a message of which
 * the display values have another size, the library does the same
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_recipient_names_limit(
     void )
{
	char filename[ 1024 ];

	/* The sizes of the display names of the 2 to and the 2 cc recipients of a message
	 */
	size_t name_sizes[ 3 ][ 2 ][ 2 ] = {
		{ { 8176, 2 }, { 8176, 2 } },
		{ { 2, 2 }, { 8178, 2 } },
		{ { 262144, 2 }, { 2, 2 } } };

	/* The number of names in the display to and the display cc value of a message
	 */
	int expected_number_of_names[ 3 ][ 2 ] = {
		{ 2, 2 },
		{ 1, 0 },
		{ 0, 0 } };

	libcerror_error_t *error       = NULL;
	libpff_file_t *file            = NULL;
	libpff_item_t *read_folder     = NULL;
	libpff_item_t *read_message    = NULL;
	libpff_write_item_t *folder    = NULL;
	libpff_write_item_t *message   = NULL;
	libpff_write_item_t *recipient = NULL;
	size_t expected_size           = 0;
	size_t name_index              = 0;
	size_t name_size               = 0;
	size_t value_data_size         = 0;
	uint32_t folder_identifier     = 0;
	int message_index              = 0;
	int recipient_index            = 0;
	int recipient_type             = 0;
	int result                     = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.recipient_names_limit.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* Message 0: first to and cc names of 8176 bytes, the largest ones that
	 *            do not end the display values
	 * Message 1: a first cc name of 8178 bytes, which follows the first to name:
	 *            the display to value has one name, there is no display cc value
	 * Message 2: a first to name of 262144 bytes, which is the largest value:
	 *            there is neither a display to nor a display cc value
	 */
	for( message_index = 0;
	     message_index < 3;
	     message_index++ )
	{
		result = pff_test_write_message_add_message(
		          folder,
		          message_index,
		          0,
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		/* The recipients 0 and 2 are to and 1 and 3 cc recipients
		 */
		for( recipient_index = 0;
		     recipient_index < 4;
		     recipient_index++ )
		{
			recipient_type = recipient_index % 2;
			name_size      = name_sizes[ message_index ][ recipient_type ][ recipient_index / 2 ];

			for( name_index = 0;
			     name_index < name_size;
			     name_index += 2 )
			{
				pff_test_write_message_value_buffer[ name_index ]     = (uint8_t) ( 'a' + ( recipient_index / 2 ) );
				pff_test_write_message_value_buffer[ name_index + 1 ] = 0;
			}
			result = libpff_write_message_add_recipient(
			          message,
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_set_entry_value(
			          recipient,
			          0x3001,
			          LIBPFF_VALUE_TYPE_STRING_UNICODE,
			          pff_test_write_message_value_buffer,
			          name_size,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = pff_test_write_message_set_integer_32bit(
			          recipient,
			          0x0c15,
			          (uint32_t) ( 1 + recipient_type ),
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_commit(
			          recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_write_item_free(
			          &recipient,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the display values
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( message_index = 0;
	     message_index < 3;
	     message_index++ )
	{
		result = libpff_folder_get_sub_message(
		          read_folder,
		          message_index,
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		for( recipient_type = 0;
		     recipient_type < 2;
		     recipient_type++ )
		{
			value_data_size = 0;

			result = pff_test_write_functions_item_get_value(
			          read_message,
			          ( recipient_type == 0 ) ? 0x0e04 : 0x0e03,
			          LIBPFF_VALUE_TYPE_STRING_UNICODE,
			          pff_test_write_message_value_buffer,
			          PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE,
			          &value_data_size );

			if( expected_number_of_names[ message_index ][ recipient_type ] == 0 )
			{
				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 0 );

				continue;
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			name_size     = name_sizes[ message_index ][ recipient_type ][ 0 ];
			expected_size = name_size;

			if( expected_number_of_names[ message_index ][ recipient_type ] == 2 )
			{
				expected_size += 4 + name_sizes[ message_index ][ recipient_type ][ 1 ];
			}
			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "value_data_size",
			 value_data_size,
			 expected_size );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data",
			 pff_test_write_message_value_buffer[ 0 ],
			 (uint8_t) 'a' );

			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data",
			 pff_test_write_message_value_buffer[ name_size - 2 ],
			 (uint8_t) 'a' );

			if( expected_number_of_names[ message_index ][ recipient_type ] == 2 )
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "value_data",
				 pff_test_write_message_value_buffer[ name_size ],
				 (uint8_t) ';' );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "value_data",
				 pff_test_write_message_value_buffer[ name_size + 2 ],
				 (uint8_t) ' ' );

				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "value_data",
				 pff_test_write_message_value_buffer[ name_size + 4 ],
				 (uint8_t) 'b' );
			}
		}
		result = libpff_item_free(
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( pff_test_write_message_output_directory == NULL )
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
	if( recipient != NULL )
	{
		libpff_write_item_free(
		 &recipient,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the values a message or an attachment shares with its row
 * A value of 2048 bytes or more that is a column of the contents table, of
 * the associated contents table or of the attachment table is the data of
 * a sub node of the message or of the attachment, the sub node of the table
 * refers to the same data and the block has a reference count of 3, as
 * written by Outlook
 * The Inbox Repair Tool reports a row that contains a copy of such a value:
 * "Contents Table for ..., row doesn't match sub-object"
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_shared_values(
     void )
{
	char filename[ 1024 ];

	/* The entry types, value types and sizes of the values of message 0:
	 * the largest value that is copied, the smallest that is shared,
	 * a value of a data array and a value that is not a column
	 */
	static const uint32_t entry_types[ 4 ]  = { 0x0070, 0x0042, 0x0071, 0x1000 };
	static const uint32_t value_types[ 4 ]  = { 0x001f, 0x001f, 0x0102, 0x001f };
	static const size_t value_sizes[ 4 ]    = { 2046, 2048, 9000, 3000 };

	libcerror_error_t *error            = NULL;
	libpff_file_t *file                 = NULL;
	libpff_item_t *read_folder          = NULL;
	libpff_item_t *read_message         = NULL;
	libpff_write_handle_t *write_handle = NULL;
	libpff_write_item_t *attachment     = NULL;
	libpff_write_item_t *folder         = NULL;
	libpff_write_item_t *message        = NULL;
	size_t value_data_size              = 0;
	size_t value_index                  = 0;
	uint64_t entry_index                = 0;
	uint32_t folder_identifier          = 0;
	uint8_t flags                       = 0;
	int number_of_shared_blocks         = 0;
	int result                          = 0;

	result = pff_test_write_message_create_file(
	          "pff_test_write_message.shared_values.pst",
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( value_index = 0;
	     value_index < 9000;
	     value_index += 2 )
	{
		pff_test_write_message_value_buffer[ value_index ]     = (uint8_t) ( 'a' + ( ( value_index / 2 ) % 26 ) );
		pff_test_write_message_value_buffer[ value_index + 1 ] = 0;
	}
	/* Message 0: a message with an attachment of which the name has 2048 bytes
	 */
	result = pff_test_write_message_add_message(
	          folder,
	          0,
	          1,
	          &message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	for( value_index = 0;
	     value_index < 4;
	     value_index++ )
	{
		result = libpff_write_item_set_entry_value(
		          message,
		          entry_types[ value_index ],
		          value_types[ value_index ],
		          pff_test_write_message_value_buffer,
		          value_sizes[ value_index ],
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3704,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          pff_test_write_message_value_buffer,
	          2048,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* Message 1: an associated message with a value of 4000 bytes that is
	 * a column of the associated contents table
	 */
	result = pff_test_write_message_add_message(
	          folder,
	          1,
	          1,
	          &message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_message_set_associated(
	          message,
	          1,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value(
	          message,
	          0x7004,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          pff_test_write_message_value_buffer,
	          4000,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The blocks that are shared: the data of the sender name, the data array
	 * of the conversation index, the data of the name of the attachment and
	 * the data of the value of the associated message
	 */
	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "write_handle",
	 write_handle );

	for( entry_index = 0;
	     entry_index < write_handle->ndb->block_index->number_of_entries;
	     entry_index++ )
	{
		result = libpff_write_block_index_get_entry(
		          write_handle->ndb->block_index,
		          entry_index,
		          NULL,
		          NULL,
		          NULL,
		          &flags,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		if( ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED ) != 0 )
		{
			number_of_shared_blocks++;
		}
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_shared_blocks",
	 number_of_shared_blocks,
	 4 );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The validator checks that the rows refer to the data of the values
	 * and the reference counts of the blocks
	 */
	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Read the values of message 0
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( value_index = 0;
	     value_index < 4;
	     value_index++ )
	{
		result = pff_test_write_functions_item_get_value(
		          read_message,
		          entry_types[ value_index ],
		          value_types[ value_index ],
		          pff_test_write_message_row_value_buffer,
		          PFF_TEST_WRITE_MESSAGE_VALUE_BUFFER_SIZE,
		          &value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "value_data_size",
		 value_data_size,
		 value_sizes[ value_index ] );

		result = memory_compare(
		          pff_test_write_message_row_value_buffer,
		          pff_test_write_message_value_buffer,
		          value_data_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );
	}
	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( pff_test_write_message_output_directory == NULL )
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
	if( attachment != NULL )
	{
		libpff_write_item_free(
		 &attachment,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Writes a small file with messages of which the values are larger than
 * the buffer of the write IO
 * Returns 1 if successful, 0 if a function failed, in which case the write items
 * were freed and the file was not finalized
 */
int pff_test_write_message_write_small_file(
     libpff_file_t *file )
{
	libcerror_error_t *error         = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	libpff_write_item_t *message     = NULL;
	libpff_write_item_t *recipient   = NULL;
	int message_index                = 0;
	int result                       = 0;

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	if( result == 1 )
	{
		result = libpff_write_folder_add_sub_folder(
		          ipm_subtree,
		          &folder,
		          &error );
	}
	for( message_index = 0;
	     ( result == 1 ) && ( message_index < 6 );
	     message_index++ )
	{
		result = libpff_write_folder_add_message(
		          folder,
		          &message,
		          &error );

		if( result == 1 )
		{
			memory_set(
			 pff_test_write_message_value_buffer,
			 'w',
			 400000 );

			result = libpff_write_item_set_entry_value(
			          message,
			          0x1000,
			          LIBPFF_VALUE_TYPE_STRING_UNICODE,
			          pff_test_write_message_value_buffer,
			          400000,
			          &error );
		}
		if( result == 1 )
		{
			result = libpff_write_message_add_recipient(
			          message,
			          &recipient,
			          &error );
		}
		if( result == 1 )
		{
			result = libpff_write_item_set_entry_value(
			          recipient,
			          0x5000,
			          LIBPFF_VALUE_TYPE_BINARY_DATA,
			          pff_test_write_message_value_buffer,
			          300000,
			          &error );
		}
		if( result == 1 )
		{
			result = libpff_write_item_commit(
			          recipient,
			          &error );
		}
		if( recipient != NULL )
		{
			libpff_write_item_free(
			 &recipient,
			 NULL );
		}
		/* Every other message is freed without being committed
		 */
		if( ( result == 1 )
		 && ( ( message_index % 2 ) == 0 ) )
		{
			result = libpff_write_item_commit(
			          message,
			          &error );
		}
		if( message != NULL )
		{
			libpff_write_item_free(
			 &message,
			 NULL );
		}
		if( ( result == 1 )
		 && ( message_index == 3 ) )
		{
			result = libpff_write_folder_seal_contents(
			          folder,
			          &error );

			if( result == 1 )
			{
				libpff_write_item_free(
				 &folder,
				 NULL );

				result = libpff_write_folder_add_sub_folder(
				          ipm_subtree,
				          &folder,
				          &error );
			}
		}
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
	if( result == 1 )
	{
		result = libpff_file_write_finalize(
		          file,
		          &error );
	}
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( ( result == 1 ) ? 1 : 0 );
}

/* Tests writing messages with a file IO handle of which a write fails
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_write_failure(
     void )
{
	uint8_t signature[ 4 ];

	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_write_item_t *folder      = NULL;
	ssize_t read_count               = 0;
	int maximum_number_of_writes     = 0;
	int number_of_failures           = 0;
	int result                       = 0;
	int was_written                  = 0;

	for( maximum_number_of_writes = 0;
	     maximum_number_of_writes < 64;
	     maximum_number_of_writes++ )
	{
		result = pff_test_write_sparse_io_initialize(
		          &file_io_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libbfio_handle_open(
		          file_io_handle,
		          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_sparse_io_set_maximum_number_of_writes(
		          file_io_handle,
		          maximum_number_of_writes,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_initialize(
		          &file,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_open_file_io_handle(
		          file,
		          file_io_handle,
		          LIBPFF_OPEN_WRITE,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		was_written = pff_test_write_message_write_small_file(
		               file );

		if( was_written == 0 )
		{
			/* After a write failed no function succeeds and the file has no signature
			 */
			number_of_failures++;

			result = libpff_file_get_write_folder(
			          file,
			          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
			          &folder,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			result = libpff_file_write_finalize(
			          file,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

			result = libpff_file_close(
			          file,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )
		}
		else
		{
			result = libpff_file_close(
			          file,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )
		}
		result = libpff_file_free(
		          &file,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		memory_set(
		 signature,
		 0,
		 4 );

		read_count = libbfio_handle_read_buffer_at_offset(
		              file_io_handle,
		              signature,
		              4,
		              0,
		              &error );

		if( read_count == -1 )
		{
			libcerror_error_free(
			 &error );
		}
		result = memory_compare(
		          signature,
		          "!BDN",
		          4 );

		if( was_written == 0 )
		{
			PFF_TEST_ASSERT_NOT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		else
		{
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );
		}
		result = libbfio_handle_close(
		          file_io_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

		result = libbfio_handle_free(
		          &file_io_handle,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		if( was_written != 0 )
		{
			break;
		}
	}
	/* The file was written once the maximum number of writes was large enough
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "was_written",
	 was_written,
	 1 );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "number_of_failures",
	 number_of_failures,
	 4 );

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
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Tests a commit of a message that fails after the message was written
 * The blocks of the message are part of the file, though the message is not
 * part of its folder or its row has no message, hence the write handle fails:
 * no function succeeds afterwards and the file is not finalized
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_commit_failure(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error                = NULL;
	libpff_file_t *file                     = NULL;
	libpff_write_handle_t *write_handle     = NULL;
	libpff_write_item_t *folder             = NULL;
	libpff_write_item_t *message            = NULL;
	libpff_write_item_t *root_folder        = NULL;
	libpff_write_message_builder_t *builder = NULL;
	uint64_t initial_number_of_blocks       = 0;
	uint64_t number_of_blocks               = 0;
	int result                              = 0;
	int test_index                          = 0;

	/* Test 0: the node identifier of the message cannot be allocated
	 * Test 1: as test 0 for an associated message
	 * Test 2: the row of the message cannot be appended to the contents table,
	 *         since there is no unique value left for its row version
	 */
	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		result = pff_test_write_message_create_file(
		          "pff_test_write_message.commit_failure.pst",
		          0,
		          filename,
		          sizeof( filename ),
		          &file,
		          &folder );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		write_handle = ( (libpff_internal_file_t *) file )->write_handle;

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "write_handle",
		 write_handle );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "write_handle->ndb",
		 write_handle->ndb );

		result = pff_test_write_message_add_committed_message(
		          folder,
		          0,
		          0,
		          (uint8_t) ( test_index == 1 ) );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = pff_test_write_message_add_message(
		          folder,
		          1,
		          0,
		          &message );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_index == 1 )
		{
			result = libpff_write_message_set_associated(
			          message,
			          1,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		builder = ( (libpff_internal_write_item_t *) message )->message;

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "builder",
		 builder );

		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &initial_number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( test_index == 0 )
		{
			write_handle->ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE ] = LIBPFF_WRITE_MAXIMUM_NODE_INDEX;
		}
		else if( test_index == 1 )
		{
			write_handle->ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT ] = LIBPFF_WRITE_MAXIMUM_NODE_INDEX;
		}
		else
		{
			write_handle->ndb->next_unique_value = 0xffffffffUL;
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		/* The message was written before its commit failed
		 */
		result = pff_test_write_message_get_number_of_blocks(
		          file,
		          &number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		if( number_of_blocks <= initial_number_of_blocks )
		{
			fprintf(
			 stdout,
			 "%s:%d number_of_blocks (%" PRIu64 ") <= %" PRIu64 "\n",
			 __FILE__,
			 __LINE__,
			 number_of_blocks,
			 initial_number_of_blocks );

			goto on_error;
		}

		/* The message is invalid and so is the file
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "builder->state",
		 builder->state,
		 LIBPFF_WRITE_MESSAGE_STATE_INVALID );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "write_handle->state",
		 write_handle->state,
		 LIBPFF_WRITE_STATE_FAILED );

		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The limit that was reached is lifted, the write handle remains failed
		 */
		if( test_index == 0 )
		{
			write_handle->ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE ] = LIBPFF_WRITE_NODE_INDEX_START_MESSAGE + 2;
		}
		else if( test_index == 1 )
		{
			write_handle->ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT ] = LIBPFF_WRITE_NODE_INDEX_START_ASSOCIATED + 2;
		}
		result = libpff_write_folder_add_message(
		          folder,
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		PFF_TEST_ASSERT_IS_NULL(
		 "message",
		 message );

		result = libpff_file_get_write_folder(
		          file,
		          LIBPFF_WRITE_FOLDER_TYPE_ROOT,
		          &root_folder,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		PFF_TEST_ASSERT_IS_NULL(
		 "root_folder",
		 root_folder );

		result = libpff_write_item_free(
		          &folder,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_file_write_finalize(
		          file,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "write_handle->state",
		 write_handle->state,
		 LIBPFF_WRITE_STATE_FAILED );

		result = libpff_file_close(
		          file,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_FAILURE( result )

		result = libpff_file_free(
		          &file,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* A file that was not finalized has no signature
		 */
		result = pff_test_write_functions_file_has_signature(
		          filename );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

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
		libpff_write_item_free(
		 &root_folder,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Writes the file of a variant: a folder with messages that have the values
 * of the columns of the contents table, recipients and an associated message
 * and reads the number of messages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_variant(
     const char *name,
     uint32_t write_options,
     const char *validator_arguments )
{
	char filename[ 1024 ];
	char string[ 64 ];
	uint8_t value_data[ 22 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_item_t *read_folder                    = NULL;
	libpff_item_t *read_message                   = NULL;
	libpff_item_t *recipients                     = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	static const char *subject_prefixes[ 3 ]      = { "", "RE: ", "FW: " };
	size_t value_data_size                        = 0;
	uint64_t filetime                             = 0;
	uint32_t folder_identifier                    = 0;
	int expected_result                           = 0;
	int message_index                             = 0;
	int print_count                               = 0;
	int result                                    = 0;

	result = pff_test_write_message_create_file(
	          name,
	          write_options,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( message_index = 0;
	     message_index < 40;
	     message_index++ )
	{
		result = libpff_write_folder_add_message(
		          folder,
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          PFF_TEST_WRITE_MESSAGE_ENTRY_TYPE_INDEX,
		          (uint32_t) message_index,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x001a,
		          (uint8_t *) "IPM.Note",
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x0e07,
		          (uint32_t) ( message_index % 2 ),
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The subject starts with a marker and the size of its prefix + 1,
		 * also see [MS-PST] 2.5.3.1.1
		 */
		print_count = narrow_string_snprintf(
		               string,
		               sizeof( string ),
		               "\x01%c%sConversation %d",
		               ( ( message_index % 3 ) == 0 ) ? 1 : 5,
		               subject_prefixes[ message_index % 3 ],
		               message_index / 3 );

		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "print_count",
		 print_count,
		 0 );

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0037,
		          (uint8_t *) string,
		          (size_t) print_count,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		print_count = narrow_string_snprintf(
		               string,
		               sizeof( string ),
		               "Conversation %d",
		               message_index / 3 );

		PFF_TEST_ASSERT_GREATER_THAN_INT(
		 "print_count",
		 print_count,
		 0 );

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0070,
		          (uint8_t *) string,
		          (size_t) print_count,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* The conversation index: a header of 22 bytes, also see [MS-OXOMSG] 2.2.1.3
		 */
		memory_set(
		 value_data,
		 0,
		 22 );

		value_data[ 0 ]  = 0x01;
		value_data[ 1 ]  = 0xdc;
		value_data[ 6 ]  = (uint8_t) ( message_index / 3 );
		value_data[ 21 ] = 0x5a;

		result = libpff_write_item_set_entry_value(
		          message,
		          0x0071,
		          LIBPFF_VALUE_TYPE_BINARY_DATA,
		          value_data,
		          22,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* 2026-01-01 and a day per message
		 */
		filetime = ( ( (uint64_t) 0x01dc7ab1UL << 32 ) | 0x92810000UL )
		         + ( (uint64_t) message_index * 864000 * 1000000 );

		byte_stream_copy_from_uint64_little_endian(
		 value_data,
		 filetime );

		result = libpff_write_item_set_entry_value(
		          message,
		          0x0039,
		          LIBPFF_VALUE_TYPE_FILETIME,
		          value_data,
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value(
		          message,
		          0x0e06,
		          LIBPFF_VALUE_TYPE_FILETIME,
		          value_data,
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value(
		          message,
		          0x3007,
		          LIBPFF_VALUE_TYPE_FILETIME,
		          value_data,
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value(
		          message,
		          0x3008,
		          LIBPFF_VALUE_TYPE_FILETIME,
		          value_data,
		          8,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x0017,
		          (uint32_t) ( message_index % 3 ),
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x0036,
		          0,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0042,
		          (uint8_t *) "The Sender",
		          10,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0c1a,
		          (uint8_t *) "The Sender",
		          10,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		value_data[ 0 ] = 1;

		result = libpff_write_item_set_entry_value(
		          message,
		          0x0057,
		          LIBPFF_VALUE_TYPE_BOOLEAN,
		          value_data,
		          1,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x0e17,
		          (uint32_t) message_index,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x1000,
		          (uint8_t *) "The body of the message.\r\n",
		          26,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		/* Values of the extended set of contents table columns:
		 * the icon index and a value of a named property the file contains by default
		 */
		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x1080,
		          ( ( message_index % 2 ) == 0 ) ? 0xffffffffUL : 0x00000100UL,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x8010,
		          (uint32_t) message_index,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		if( ( message_index % 4 ) != 0 )
		{
			result = pff_test_write_message_add_recipient(
			          message,
			          message_index,
			          0,
			          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
		if( message_index == 39 )
		{
			result = libpff_write_message_set_associated(
			          message,
			          1,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	/* The contents table has the 59 columns of the extended set or,
	 * with the template contents columns option, the 28 columns of the template
	 */
	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder->contents_table",
	 folder_builder->contents_table );

	expected_result = 59;

	if( ( write_options & LIBPFF_WRITE_OPTION_TEMPLATE_CONTENTS_COLUMNS ) != 0 )
	{
		expected_result = 28;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_columns",
	 folder_builder->contents_table->column_set->number_of_columns,
	 expected_result );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = pff_test_write_message_close_file(
	          &file,
	          filename,
	          validator_arguments );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_read_folder(
	          filename,
	          folder_identifier,
	          39,
	          1,
	          20,
	          1 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The message status is only a value of the message with the message status
	 * in property context option, a message without recipients only has
	 * a recipient table without the omit empty recipient table option
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( message_index = 4;
	     message_index < 6;
	     message_index++ )
	{
		result = libpff_folder_get_sub_message(
		          read_folder,
		          message_index,
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_functions_item_get_value(
		          read_message,
		          0x0e17,
		          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
		          value_data,
		          4,
		          &value_data_size );

		expected_result = 0;

		if( ( write_options & LIBPFF_WRITE_OPTION_MESSAGE_STATUS_IN_PC ) != 0 )
		{
			expected_result = 1;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 expected_result );

		if( result != 0 )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "value_data[ 0 ]",
			 value_data[ 0 ],
			 (uint8_t) message_index );
		}
		result = libpff_message_get_recipients(
		          read_message,
		          &recipients,
		          &error );

		if( ( message_index == 4 )
		 && ( ( write_options & LIBPFF_WRITE_OPTION_OMIT_EMPTY_RECIPIENT_TABLE ) != 0 ) )
		{
			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )
		}
		else
		{
			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

			result = libpff_item_free(
			          &recipients,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_item_free(
		          &read_message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	if( pff_test_write_message_output_directory == NULL )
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
	if( recipients != NULL )
	{
		libpff_item_free(
		 &recipients,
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests the variants of a file with messages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_variants(
     void )
{
	int result = 0;

	result = pff_test_write_message_variant(
	          "pff_test_write_message.default.pst",
	          0,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_variant(
	          "pff_test_write_message.message_status_in_pc.pst",
	          LIBPFF_WRITE_OPTION_MESSAGE_STATUS_IN_PC,
	          "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_variant(
	          "pff_test_write_message.omit_empty_recipient_table.pst",
	          LIBPFF_WRITE_OPTION_OMIT_EMPTY_RECIPIENT_TABLE,
	          "--allow MESSAGE.RECIPIENT-TABLE-MISSING" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_variant(
	          "pff_test_write_message.template_contents_columns.pst",
	          LIBPFF_WRITE_OPTION_TEMPLATE_CONTENTS_COLUMNS,
	          "--allow FOLDER.VIEW-COLUMNS" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_message_variant(
	          "pff_test_write_message.combined.pst",
	          LIBPFF_WRITE_OPTION_MESSAGE_STATUS_IN_PC
	          | LIBPFF_WRITE_OPTION_OMIT_EMPTY_RECIPIENT_TABLE
	          | LIBPFF_WRITE_OPTION_TEMPLATE_CONTENTS_COLUMNS,
	          "--allow MESSAGE.RECIPIENT-TABLE-MISSING,FOLDER.VIEW-COLUMNS" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Writes a folder with a number of messages and reads a sample of the messages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_folder_with_messages(
     const char *name,
     int number_of_messages,
     uint8_t read_messages )
{
	char filename[ 1024 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_write_folder_builder_t *folder_builder = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	size64_t file_size                            = 0;
	size64_t index_memory_usage                   = 0;
	size64_t table_memory_usage                   = 0;
	uint32_t folder_identifier                    = 0;
	int message_index                             = 0;
	int result                                    = 0;

	result = pff_test_write_message_create_file(
	          name,
	          0,
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	folder_builder = pff_test_write_message_get_folder_builder(
	                  file,
	                  folder );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "folder_builder",
	 folder_builder );

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	for( message_index = 0;
	     message_index < number_of_messages;
	     message_index++ )
	{
		if( ( message_index % 1000 ) == 0 )
		{
			result = libpff_write_folder_can_add_message(
			          folder,
			          &error );

			PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
		}
		result = libpff_write_folder_add_message(
		          folder,
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          PFF_TEST_WRITE_MESSAGE_ENTRY_TYPE_INDEX,
		          (uint32_t) message_index,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = pff_test_write_message_set_integer_32bit(
		          message,
		          0x0e07,
		          (uint32_t) ( message_index % 2 ),
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_set_entry_value_utf8_string(
		          message,
		          0x0037,
		          (uint8_t *) "\x01\x01Subject",
		          9,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )
	}
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_messages",
	 folder_builder->number_of_messages,
	 (uint32_t) number_of_messages );

	/* The memory used by the contents table does not depend on the number of messages,
	 * except for 8 bytes per heap page
	 */
	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
	          &table_memory_usage,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_LESS_THAN_UINT64(
	 "table_memory_usage",
	 (uint64_t) table_memory_usage,
	 (uint64_t) 262144 );

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_write_size(
	          file,
	          &file_size,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The first (data) free map page is part of section 128
	 */
	if( ( number_of_messages >= PFF_TEST_WRITE_MESSAGE_LARGE_FOLDER_NUMBER_OF_MESSAGES )
	 && ( file_size <= (size64_t) ( LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (size64_t) 129 * LIBPFF_WRITE_SECTION_SIZE ) ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d file_size is too small\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}
	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_MESSAGE_ASSERT_RESULT( result, 1 )

	/* The Inbox Repair Tool of Outlook counts the rows of a table in 16 bits
	 * and reports the contents table of a folder with more than 65535 messages
	 * as damaged ("bad row count"), Outlook lists and opens all of them
	 */
	result = pff_test_write_functions_run_validator(
	          filename,
	          ( number_of_messages > 65535 ) ? "--allow TC.ROW-COUNT" : "" );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( read_messages != 0 )
	{
		result = pff_test_write_message_read_folder(
		          filename,
		          folder_identifier,
		          number_of_messages,
		          0,
		          (uint32_t) ( ( number_of_messages + 1 ) / 2 ),
		          2 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	if( pff_test_write_message_output_directory == NULL )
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	return( 0 );
}

/* Tests a folder with 20000 messages, of which the contents table is written
 * while the messages are committed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_medium_folder(
     void )
{
	return( pff_test_write_message_folder_with_messages(
	         "pff_test_write_message.medium_folder.pst",
	         20000,
	         1 ) );
}

/* Tests a folder with 300000 messages, of which the contents table has a row
 * index of more than one level, heap pages with a fill level map and a row matrix
 * data tree of more than one level
 * The file has a size of more than 32 MiB, which requires a (data) free map page
 * The test writes a file of 276 MiB, hence it is skipped unless the environment
 * variable PFF_TEST_WRITE_LARGE_FOLDER or PFF_TEST_WRITE_READ_LARGE_FOLDER is set:
 * the tests of the table context, the b-tree-on-heap, the heap and the NDB
 * write these structures of this size without the messages
 * The messages are only read if the environment variable PFF_TEST_WRITE_READ_LARGE_FOLDER
 * is set, since the library needs several minutes to open a file that
 * contains a folder with this many messages
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_message_large_folder(
     void )
{
	uint8_t read_messages  = 0;
	uint8_t write_messages = 0;

#if defined( HAVE_STDLIB_H ) && !defined( WINAPI )
	const char *value = NULL;

	value = getenv(
	         "PFF_TEST_WRITE_LARGE_FOLDER" );

	if( ( value != NULL )
	 && ( value[ 0 ] != 0 ) )
	{
		write_messages = 1;
	}
	value = getenv(
	         "PFF_TEST_WRITE_READ_LARGE_FOLDER" );

	if( ( value != NULL )
	 && ( value[ 0 ] != 0 ) )
	{
		read_messages  = 1;
		write_messages = 1;
	}
#endif
	/* Nothing is printed: the test suite expects a test without output
	 */
	if( write_messages == 0 )
	{
		return( 1 );
	}
	return( pff_test_write_message_folder_with_messages(
	         "pff_test_write_message.large_folder.pst",
	         PFF_TEST_WRITE_MESSAGE_LARGE_FOLDER_NUMBER_OF_MESSAGES,
	         read_messages ) );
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
#else
#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )
	if( argc > 1 )
	{
		pff_test_write_message_output_directory = argv[ 1 ];
	}
#else
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )
#endif
#endif

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

	PFF_TEST_RUN(
	 "libpff_write_message_builder_properties",
	 pff_test_write_message_builder_properties );

	PFF_TEST_RUN(
	 "libpff_write_message_states",
	 pff_test_write_message_states );

	PFF_TEST_RUN(
	 "libpff_write_message_close_with_open_items",
	 pff_test_write_message_close_with_open_items );

	PFF_TEST_RUN(
	 "libpff_write_message_discard",
	 pff_test_write_message_discard );

	PFF_TEST_RUN(
	 "libpff_write_handle_check_abort",
	 pff_test_write_message_write_handle_abort );

	PFF_TEST_RUN(
	 "libpff_write_message_string_values",
	 pff_test_write_message_string_values );

	PFF_TEST_RUN(
	 "libpff_write_message_discard_data",
	 pff_test_write_message_discard_data );

	PFF_TEST_RUN(
	 "libpff_write_message_flags_and_size",
	 pff_test_write_message_flags_and_size );

	PFF_TEST_RUN(
	 "libpff_write_conversation_get_identifier_from_topic",
	 pff_test_write_message_conversation_functions );

	PFF_TEST_RUN(
	 "libpff_write_message_maintained_values",
	 pff_test_write_message_maintained_values );

	PFF_TEST_RUN(
	 "libpff_write_message_rollback",
	 pff_test_write_message_rollback );

	PFF_TEST_RUN(
	 "libpff_write_message_capacity",
	 pff_test_write_message_capacity );

	PFF_TEST_RUN(
	 "libpff_write_message_seal_contents",
	 pff_test_write_message_seal_contents );

	PFF_TEST_RUN(
	 "libpff_write_message_recipient_names",
	 pff_test_write_message_recipient_names );

	PFF_TEST_RUN(
	 "libpff_write_message_recipient_names_limit",
	 pff_test_write_message_recipient_names_limit );

	PFF_TEST_RUN(
	 "libpff_write_message_shared_values",
	 pff_test_write_message_shared_values );

	PFF_TEST_RUN(
	 "libpff_write_message_write_failure",
	 pff_test_write_message_write_failure );

	PFF_TEST_RUN(
	 "libpff_write_message_commit_failure",
	 pff_test_write_message_commit_failure );

	PFF_TEST_RUN(
	 "libpff_write_message_variants",
	 pff_test_write_message_variants );

	PFF_TEST_RUN(
	 "libpff_write_message_medium_folder",
	 pff_test_write_message_medium_folder );

	PFF_TEST_RUN(
	 "libpff_write_message_large_folder",
	 pff_test_write_message_large_folder );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

