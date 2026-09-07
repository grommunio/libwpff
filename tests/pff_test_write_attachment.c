/*
 * Library write attachment functions test program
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

#include "../libpff/libpff_file.h"
#include "../libpff/libpff_write_attachment_builder.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_file.h"
#include "../libpff/libpff_write_handle.h"
#include "../libpff/libpff_write_item.h"
#include "../libpff/libpff_write_message_builder.h"
#include "../libpff/libpff_write_property_set.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The entry type of the value that contains the index of a message or
 * the seed of the data of an attachment
 */
#define PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX		0x4001

/* The size of the buffer used to write and read data
 */
#define PFF_TEST_WRITE_ATTACHMENT_DATA_BUFFER_SIZE		65536

/* The number of attachments of the message with many attachments
 * Which needs a sub node tree of more than one level
 */
#define PFF_TEST_WRITE_ATTACHMENT_NUMBER_OF_ATTACHMENTS	1000

/* The number of messages that are embedded in each other
 */
#define PFF_TEST_WRITE_ATTACHMENT_NESTING_DEPTH			5

/* The size of the large attachment: 3 GiB
 */
#define PFF_TEST_WRITE_ATTACHMENT_LARGE_SIZE			( (size64_t) 3 * 1024 * 1024 * 1024 )

/* The ways the data of an attachment is provided
 * NONE:   the attachment has no data
 * VALUE:  as a binary data value
 * STREAM: as a stream of binary data
 * OBJECT: as a stream of object data
 */
enum PFF_TEST_WRITE_ATTACHMENT_DATA_MODES
{
	PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE	= 0,
	PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_VALUE	= 1,
	PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM	= 2,
	PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT	= 3
};

#define PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, expected_result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, expected_result ) \
	PFF_TEST_ASSERT_IS_NULL( "error", error )

#define PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ) \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ) \
	libcerror_error_free( &error );

#define PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 )

/* The directory to keep the test files in or NULL if the test files should be removed
 */
static const char *pff_test_write_attachment_output_directory = NULL;

static const uint8_t pff_test_write_attachment_record_key[ 16 ] = {
	0x41, 0x52, 0x63, 0x74, 0x85, 0x96, 0xa7, 0xb8, 0xc9, 0xda, 0xeb, 0xfc, 0x0d, 0x1e, 0x2f, 0x30 };

/* The sizes of the data of the attachments: no data, a single byte,
 * the largest heap allocation and one byte more, the largest block and
 * one byte more, more than a data array of blocks can contain
 */
static const size64_t pff_test_write_attachment_data_sizes[ 7 ] = {
	0, 1, 3580, 3581, 8176, 8177, 9 * 1024 * 1024 };

static uint8_t pff_test_write_attachment_data_buffer[ PFF_TEST_WRITE_ATTACHMENT_DATA_BUFFER_SIZE ];

static uint8_t pff_test_write_attachment_read_buffer[ PFF_TEST_WRITE_ATTACHMENT_DATA_BUFFER_SIZE ];

/* The data of an attachment that is provided as a value
 */
static uint8_t *pff_test_write_attachment_value_data = NULL;

/* Fills a buffer with the data of an attachment at a specific offset
 * The data is determined by the seed
 */
void pff_test_write_attachment_fill_data(
      uint8_t *data,
      size_t data_size,
      uint32_t seed,
      uint64_t data_offset )
{
	size_t data_index = 0;

	for( data_index = 0;
	     data_index < data_size;
	     data_index++ )
	{
		data[ data_index ] = (uint8_t) ( ( data_offset * 131 )
		                               + ( (uint64_t) seed * 17 )
		                               + ( ( data_offset >> 8 ) * 7 )
		                               + ( data_offset >> 16 )
		                               + ( data_offset >> 24 ) );
		data_offset++;
	}
}

/* Creates a file and a folder in the IPM sub tree
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_create_file(
     const char *name,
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
	          pff_test_write_attachment_output_directory,
	          name );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_file_initialize(
	          file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          *file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_set_record_key(
	          *file,
	          pff_test_write_attachment_record_key,
	          16,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_write_folder(
	          *file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_add_sub_folder(
	          ipm_subtree,
	          folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *folder,
	          0x3001,
	          (uint8_t *) "Attachments",
	          11,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *folder,
	          0x3613,
	          (uint8_t *) "IPF.Note",
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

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
int pff_test_write_attachment_close_file(
     libpff_file_t **file,
     const char *filename )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_file_write_finalize(
	          *file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          *file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_functions_run_validator(
	          filename,
	          "" );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Retrieves the number of blocks that were written and not deleted
 */
uint64_t pff_test_write_attachment_get_number_of_blocks(
          libpff_file_t *file )
{
	libpff_write_handle_t *write_handle = NULL;

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	return( write_handle->ndb->block_index->number_of_entries
	      - write_handle->ndb->block_index->number_of_deleted_entries );
}

/* Sets a 32-bit integer value
 * Returns the result of libpff_write_item_set_entry_value
 */
int pff_test_write_attachment_set_integer_32bit(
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

/* Writes data to the open entry value stream of a write item
 * in buffers of the write size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_write_stream_data(
     libpff_write_item_t *write_item,
     uint32_t seed,
     size64_t data_size,
     size_t write_size )
{
	libcerror_error_t *error = NULL;
	size64_t data_offset     = 0;
	ssize_t write_count      = 0;

	while( data_offset < data_size )
	{
		if( (size64_t) write_size > ( data_size - data_offset ) )
		{
			write_size = (size_t) ( data_size - data_offset );
		}
		pff_test_write_attachment_fill_data(
		 pff_test_write_attachment_data_buffer,
		 write_size,
		 seed,
		 data_offset );

		write_count = libpff_write_item_write_entry_value_buffer(
		               write_item,
		               pff_test_write_attachment_data_buffer,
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
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Sets the data of an attachment
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_set_data(
     libpff_write_item_t *attachment,
     uint8_t data_mode,
     uint32_t seed,
     size64_t data_size )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	if( data_mode == PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_VALUE )
	{
		if( data_size > 0 )
		{
			pff_test_write_attachment_value_data = (uint8_t *) memory_allocate(
			                                                    (size_t) data_size );

			PFF_TEST_ASSERT_IS_NOT_NULL(
			 "pff_test_write_attachment_value_data",
			 pff_test_write_attachment_value_data );

			pff_test_write_attachment_fill_data(
			 pff_test_write_attachment_value_data,
			 (size_t) data_size,
			 seed,
			 0 );
		}
		result = libpff_write_item_set_entry_value(
		          attachment,
		          0x3701,
		          LIBPFF_VALUE_TYPE_BINARY_DATA,
		          pff_test_write_attachment_value_data,
		          (size_t) data_size,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		if( pff_test_write_attachment_value_data != NULL )
		{
			memory_free(
			 pff_test_write_attachment_value_data );

			pff_test_write_attachment_value_data = NULL;
		}
	}
	else if( data_mode != PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE )
	{
		result = libpff_write_item_open_entry_value_stream(
		          attachment,
		          0x3701,
		          ( data_mode == PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT ) ? LIBPFF_VALUE_TYPE_OBJECT : LIBPFF_VALUE_TYPE_BINARY_DATA,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		/* The write size is no multiple of the block data size
		 */
		result = pff_test_write_attachment_write_stream_data(
		          attachment,
		          seed,
		          data_size,
		          ( data_size > 100000 ) ? PFF_TEST_WRITE_ATTACHMENT_DATA_BUFFER_SIZE : 5000 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_write_item_close_entry_value_stream(
		          attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( pff_test_write_attachment_value_data != NULL )
	{
		memory_free(
		 pff_test_write_attachment_value_data );

		pff_test_write_attachment_value_data = NULL;
	}
	return( 0 );
}

/* Adds an attachment with its seed, a filename and data to a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_add_attachment(
     libpff_write_item_t *message,
     uint8_t data_mode,
     uint32_t seed,
     size64_t data_size,
     libpff_write_item_t **attachment )
{
	char name[ 64 ];

	libcerror_error_t *error = NULL;
	int print_count          = 0;
	int result               = 0;

	result = libpff_write_message_add_attachment(
	          message,
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_set_integer_32bit(
	          *attachment,
	          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
	          seed,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	print_count = narrow_string_snprintf(
	               name,
	               sizeof( name ),
	               "attachment%" PRIu32 ".bin",
	               seed );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	result = libpff_write_item_set_entry_value_utf8_string(
	          *attachment,
	          0x3704,
	          (uint8_t *) name,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *attachment,
	          0x3707,
	          (uint8_t *) name,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_set_data(
	          *attachment,
	          data_mode,
	          seed,
	          data_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *attachment != NULL )
	{
		libpff_write_item_free(
		 attachment,
		 NULL );
	}
	return( 0 );
}

/* Adds an attachment to a message, commits and frees it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_add_committed_attachment(
     libpff_write_item_t *message,
     uint8_t data_mode,
     uint32_t seed,
     size64_t data_size )
{
	libcerror_error_t *error        = NULL;
	libpff_write_item_t *attachment = NULL;
	int result                      = 0;

	result = pff_test_write_attachment_add_attachment(
	          message,
	          data_mode,
	          seed,
	          data_size,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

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

/* Sets the index and a subject of a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_set_message_values(
     libpff_write_item_t *message,
     int message_index )
{
	char subject[ 64 ];

	libcerror_error_t *error = NULL;
	int print_count          = 0;
	int result               = 0;

	result = pff_test_write_attachment_set_integer_32bit(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
	          (uint32_t) message_index,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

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
	          message,
	          0x0037,
	          (uint8_t *) subject,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Adds a message with its index and a subject to a folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_add_message(
     libpff_write_item_t *folder,
     int message_index,
     libpff_write_item_t **message )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_write_folder_add_message(
	          folder,
	          message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_set_message_values(
	          *message,
	          message_index );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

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

/* Commits and frees a write item
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_commit_and_free(
     libpff_write_item_t **write_item )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_write_item_commit(
	          *write_item,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          write_item,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Opens a file for reading and retrieves a folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_open_file(
     const char *filename,
     uint32_t folder_identifier,
     libpff_file_t **file,
     libpff_item_t **folder )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_file_initialize(
	          file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          *file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          *file,
	          folder_identifier,
	          folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Retrieves a 32-bit integer value of an item
 * Returns 1 if successful, 0 if the item has no such value or -1 on error
 */
int pff_test_write_attachment_get_integer_32bit(
     libpff_item_t *item,
     uint32_t entry_type,
     uint32_t *value_32bit )
{
	uint8_t value_data[ 4 ];

	size_t value_data_size = 0;
	int result             = 0;

	result = pff_test_write_functions_item_get_value(
	          item,
	          entry_type,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	          value_data,
	          4,
	          &value_data_size );

	if( result == 1 )
	{
		if( value_data_size != 4 )
		{
			return( -1 );
		}
		byte_stream_copy_to_uint32_little_endian(
		 value_data,
		 *value_32bit );
	}
	return( result );
}

/* Determines the sum of the value data sizes of an item, without
 * that of the value of a specific entry type
 * The object identifier and the object size are set to the (sub node)
 * identifier and the size in the data (0x3701) of an attachment if it is
 * an object, also see [MS-PST] 2.3.3.5
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_get_values_size(
     libpff_item_t *item,
     uint32_t excluded_entry_type,
     uint64_t *values_size,
     uint32_t *object_identifier,
     uint32_t *object_size )
{
	uint8_t value_data[ 8 ];

	libcerror_error_t *error            = NULL;
	libpff_record_entry_t *record_entry = NULL;
	libpff_record_set_t *record_set     = NULL;
	size_t data_size                    = 0;
	uint32_t entry_type                 = 0;
	uint32_t value_type                 = 0;
	int entry_index                     = 0;
	int number_of_entries               = 0;
	int result                          = 0;

	*values_size       = 0;
	*object_identifier = 0;
	*object_size       = 0;

	result = libpff_item_get_record_set_by_index(
	          item,
	          0,
	          &record_set,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_record_set_get_number_of_entries(
	          record_set,
	          &number_of_entries,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		result = libpff_record_set_get_entry_by_index(
		          record_set,
		          entry_index,
		          &record_entry,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_record_entry_get_entry_type(
		          record_entry,
		          &entry_type,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_record_entry_get_value_type(
		          record_entry,
		          &value_type,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_record_entry_get_data_size(
		          record_entry,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		if( entry_type != excluded_entry_type )
		{
			*values_size += data_size;
		}
		if( ( entry_type == 0x3701 )
		 && ( value_type == LIBPFF_VALUE_TYPE_OBJECT ) )
		{
			PFF_TEST_ASSERT_EQUAL_SIZE(
			 "data_size",
			 data_size,
			 (size_t) 8 );

			result = libpff_record_entry_get_data(
			          record_entry,
			          value_data,
			          8,
			          &error );

			PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

			byte_stream_copy_to_uint32_little_endian(
			 value_data,
			 *object_identifier );

			byte_stream_copy_to_uint32_little_endian(
			 &( value_data[ 4 ] ),
			 *object_size );
		}
		result = libpff_record_entry_free(
		          &record_entry,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	result = libpff_record_set_free(
	          &record_set,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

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
	return( 0 );
}

/* Reads an attachment and compares: its seed, its attachment method,
 * its data with the data of the seed and its attachment size with the sum
 * of its value data sizes, in which the size of its object takes the place
 * of the value data size of the object value, as written by Outlook
 * The attachment size is added to the attachments size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_read_attachment(
     libpff_item_t *attachment,
     uint32_t expected_seed,
     uint32_t expected_method,
     int expected_type,
     size64_t expected_data_size,
     uint64_t *attachments_size )
{
	libcerror_error_t *error   = NULL;
	size64_t data_offset       = 0;
	size64_t data_size         = 0;
	size_t read_size           = 0;
	ssize_t read_count         = 0;
	uint64_t values_size       = 0;
	uint32_t object_identifier = 0;
	uint32_t object_size       = 0;
	uint32_t value_32bit       = 0;
	int attachment_type        = 0;
	int result                 = 0;

	result = pff_test_write_attachment_get_integer_32bit(
	          attachment,
	          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "seed",
	 value_32bit,
	 expected_seed );

	result = pff_test_write_attachment_get_integer_32bit(
	          attachment,
	          0x3705,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "attachment_method",
	 value_32bit,
	 expected_method );

	result = pff_test_write_attachment_get_integer_32bit(
	          attachment,
	          0x370b,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "rendering_position",
	 value_32bit,
	 (uint32_t) 0xffffffffUL );

	result = libpff_attachment_get_type(
	          attachment,
	          &attachment_type,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "attachment_type",
	 attachment_type,
	 expected_type );

	if( expected_type == LIBPFF_ATTACHMENT_TYPE_DATA )
	{
		result = libpff_attachment_get_data_size(
		          attachment,
		          &data_size,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "data_size",
		 (uint64_t) data_size,
		 (uint64_t) expected_data_size );

		while( data_offset < data_size )
		{
			read_size = PFF_TEST_WRITE_ATTACHMENT_DATA_BUFFER_SIZE;

			if( (size64_t) read_size > ( data_size - data_offset ) )
			{
				read_size = (size_t) ( data_size - data_offset );
			}
			read_count = libpff_attachment_data_read_buffer(
			              attachment,
			              pff_test_write_attachment_read_buffer,
			              read_size,
			              &error );

			PFF_TEST_ASSERT_EQUAL_SSIZE(
			 "read_count",
			 read_count,
			 (ssize_t) read_size );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			pff_test_write_attachment_fill_data(
			 pff_test_write_attachment_data_buffer,
			 read_size,
			 expected_seed,
			 data_offset );

			result = memory_compare(
			          pff_test_write_attachment_read_buffer,
			          pff_test_write_attachment_data_buffer,
			          read_size );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			data_offset += read_size;
		}
	}
	result = pff_test_write_attachment_get_integer_32bit(
	          attachment,
	          0x0e20,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_get_values_size(
	          attachment,
	          0x0e20,
	          &values_size,
	          &object_identifier,
	          &object_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* The object of an embedded message is a sub node of the message
	 * node (identifier) type, object data is a sub node of type 0x09,
	 * the only other type the Inbox Repair Tool accepts for an object
	 */
	if( object_size != 0 )
	{
		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "object_identifier",
		 (uint32_t) ( object_identifier & 0x1f ),
		 (uint32_t) ( ( expected_method == 5 ) ? 0x04 : 0x09 ) );
	}
	/* The attachment size itself is part of the sum, the object size
	 * takes the place of the 8 bytes of the object value
	 */
	values_size += 4;

	if( object_size != 0 )
	{
		values_size -= 8;
		values_size += object_size;
	}
	/* Of a sum of 4 GiB and more the lower 32 bits are stored
	 */
	values_size &= 0xffffffffUL;

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "attachment_size",
	 (uint64_t) value_32bit,
	 values_size );

	*attachments_size += value_32bit;

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Compares the number of attachments, the has attachments flag (mfHasAttach)
 * of the message flags and the message size of a message
 * The message size is the size of the data of the node of the message and
 * of the data of all its sub nodes, as written by Outlook, of a size of 4 GiB
 * and more the lower 32 bits are stored, which is more than the sum of
 * the value data sizes of the message, of the recipients size and of
 * the attachments size if that sum is less than 4 GiB
 * The validator compares the message size with the data of the file
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_read_message_values(
     libpff_item_t *message,
     int expected_number_of_attachments,
     uint64_t recipients_size,
     uint64_t attachments_size )
{
	libcerror_error_t *error   = NULL;
	uint64_t values_size       = 0;
	uint32_t object_identifier = 0;
	uint32_t object_size       = 0;
	uint32_t value_32bit       = 0;
	int number_of_attachments  = 0;
	int result                 = 0;

	result = libpff_message_get_number_of_attachments(
	          message,
	          &number_of_attachments,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_attachments",
	 number_of_attachments,
	 expected_number_of_attachments );

	result = pff_test_write_attachment_get_integer_32bit(
	          message,
	          0x0e07,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	value_32bit &= 0x00000010UL;

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "has_attachments",
	 value_32bit,
	 (uint32_t) ( ( expected_number_of_attachments > 0 ) ? 0x00000010UL : 0 ) );

	result = pff_test_write_attachment_get_integer_32bit(
	          message,
	          0x0e08,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_get_values_size(
	          message,
	          0x0e08,
	          &values_size,
	          &object_identifier,
	          &object_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	values_size += recipients_size;
	values_size += attachments_size;

	if( values_size < (uint64_t) 0xf0000000UL )
	{
		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "values_size",
		 values_size,
		 (uint64_t) value_32bit );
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

/* Reads the message of a folder with a specific index and its attachments
 * The attachments have data with consecutive seeds and the data sizes
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_read_message(
     libpff_item_t *folder,
     int message_index,
     uint8_t data_mode,
     uint32_t first_seed,
     const size64_t *data_sizes,
     int number_of_attachments )
{
	libcerror_error_t *error  = NULL;
	libpff_item_t *attachment = NULL;
	libpff_item_t *message    = NULL;
	uint64_t attachments_size = 0;
	uint32_t expected_method  = 0;
	uint32_t value_32bit      = 0;
	int attachment_index      = 0;
	int expected_type         = 0;
	int result                = 0;

	if( data_mode == PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE )
	{
		expected_method = 0;
		expected_type   = LIBPFF_ATTACHMENT_TYPE_UNDEFINED;
	}
	else if( data_mode == PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT )
	{
		expected_method = 6;
		expected_type   = LIBPFF_ATTACHMENT_TYPE_DATA;
	}
	else
	{
		expected_method = 1;
		expected_type   = LIBPFF_ATTACHMENT_TYPE_DATA;
	}
	result = libpff_folder_get_sub_message(
	          folder,
	          message_index,
	          &message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_get_integer_32bit(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "message_index",
	 value_32bit,
	 (uint32_t) message_index );

	for( attachment_index = 0;
	     attachment_index < number_of_attachments;
	     attachment_index++ )
	{
		result = libpff_message_get_attachment(
		          message,
		          attachment_index,
		          &attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_read_attachment(
		          attachment,
		          first_seed + (uint32_t) attachment_index,
		          expected_method,
		          expected_type,
		          ( data_sizes != NULL ) ? data_sizes[ attachment_index ] : 0,
		          &attachments_size );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_item_free(
		          &attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	result = pff_test_write_attachment_read_message_values(
	          message,
	          number_of_attachments,
	          0,
	          attachments_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( attachment != NULL )
	{
		libpff_item_free(
		 &attachment,
		 NULL );
	}
	if( message != NULL )
	{
		libpff_item_free(
		 &message,
		 NULL );
	}
	return( 0 );
}

/* Closes and frees a file that was opened for reading and removes it
 * unless the test files are kept
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_close_read_file(
     libpff_file_t **file,
     libpff_item_t **folder,
     const char *filename )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_item_free(
	          folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          *file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	if( pff_test_write_attachment_output_directory == NULL )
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
	return( 0 );
}

/* Tests attachments with data of different sizes, that is provided as a value,
 * as a stream and as a stream of object data, an attachment without data and
 * a message without attachments
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_attachment_data(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error           = NULL;
	libpff_file_t *file                = NULL;
	libpff_item_t *read_folder         = NULL;
	libpff_write_item_t *folder        = NULL;
	libpff_write_item_t *message       = NULL;
	static const size64_t object_sizes[ 4 ] = { 1, 8177, 100000, 9 * 1024 * 1024 };
	uint32_t folder_identifier         = 0;
	int data_index                     = 0;
	int message_index                  = 0;
	int number_of_messages             = 0;
	int result                         = 0;

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.attachment_data.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* Message 0: the data is provided as a value
	 * Message 1: the data is provided as a stream
	 */
	for( message_index = 0;
	     message_index < 2;
	     message_index++ )
	{
		result = pff_test_write_attachment_add_message(
		          folder,
		          message_index,
		          &message );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		for( data_index = 0;
		     data_index < 7;
		     data_index++ )
		{
			result = pff_test_write_attachment_add_committed_attachment(
			          message,
			          (uint8_t) ( ( message_index == 0 ) ? PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_VALUE : PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM ),
			          (uint32_t) ( ( message_index * 10 ) + data_index ),
			          pff_test_write_attachment_data_sizes[ data_index ] );

			PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
		}
		result = pff_test_write_attachment_commit_and_free(
		          &message );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	/* Message 2: the data is provided as a stream of object data
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          2,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	for( data_index = 0;
	     data_index < 4;
	     data_index++ )
	{
		result = pff_test_write_attachment_add_committed_attachment(
		          message,
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT,
		          (uint32_t) ( 20 + data_index ),
		          object_sizes[ data_index ] );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Message 3: attachments without data
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          3,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	for( data_index = 0;
	     data_index < 2;
	     data_index++ )
	{
		result = pff_test_write_attachment_add_committed_attachment(
		          message,
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
		          (uint32_t) ( 30 + data_index ),
		          0 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Message 4: a message without attachments of which the message flags
	 * have the has attachments flag (mfHasAttach)
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          4,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_set_integer_32bit(
	          message,
	          0x0e07,
	          0x00000011UL,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Read the file
	 */
	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_number_of_sub_messages(
	          read_folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 5 );

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          0,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_VALUE,
	          0,
	          pff_test_write_attachment_data_sizes,
	          7 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          1,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          10,
	          pff_test_write_attachment_data_sizes,
	          7 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          2,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT,
	          20,
	          object_sizes,
	          4 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          3,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          30,
	          NULL,
	          2 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          4,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          0,
	          NULL,
	          0 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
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

/* Tests a message with many attachments, of which the sub node tree and
 * the attachment table have more than one level, and the maximum number
 * of sub nodes of a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_many_attachments(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error                = NULL;
	libpff_file_t *file                     = NULL;
	libpff_item_t *read_folder              = NULL;
	libpff_write_item_t *attachment         = NULL;
	libpff_write_item_t *folder             = NULL;
	libpff_write_item_t *message            = NULL;
	libpff_write_message_builder_t *builder = NULL;
	size64_t *data_sizes                    = NULL;
	uint32_t folder_identifier              = 0;
	int attachment_index                    = 0;
	int number_of_entries                   = 0;
	int result                              = 0;

	data_sizes = (size64_t *) memory_allocate(
	                           sizeof( size64_t ) * PFF_TEST_WRITE_ATTACHMENT_NUMBER_OF_ATTACHMENTS );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "data_sizes",
	 data_sizes );

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.many_attachments.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	for( attachment_index = 0;
	     attachment_index < PFF_TEST_WRITE_ATTACHMENT_NUMBER_OF_ATTACHMENTS;
	     attachment_index++ )
	{
		/* Every 100th attachment has data that is stored as the data of a sub node
		 */
		data_sizes[ attachment_index ] = (size64_t) ( 16 + ( attachment_index * 3 ) );

		if( ( attachment_index % 100 ) == 99 )
		{
			data_sizes[ attachment_index ] += 9000;
		}
		result = pff_test_write_attachment_add_committed_attachment(
		          message,
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
		          (uint32_t) ( 1000 + attachment_index ),
		          data_sizes[ attachment_index ] );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	/* Test that an attachment cannot be committed if the sub node tree of
	 * the message would not have room left for the sub nodes that are
	 * added when the message is committed
	 */
	builder = ( (libpff_internal_write_item_t *) message )->message;

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "builder",
	 builder );

	number_of_entries = builder->sub_node_tree->number_of_entries;

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_entries",
	 number_of_entries,
	 PFF_TEST_WRITE_ATTACHMENT_NUMBER_OF_ATTACHMENTS );

	builder->sub_node_tree->number_of_entries = LIBPFF_WRITE_MAXIMUM_SUB_NODES - 5 - builder->property_set->number_of_properties;

	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          3000,
	          0,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	builder->sub_node_tree->number_of_entries = number_of_entries;

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          0,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          1000,
	          data_sizes,
	          PFF_TEST_WRITE_ATTACHMENT_NUMBER_OF_ATTACHMENTS );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	memory_free(
	 data_sizes );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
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
	if( data_sizes != NULL )
	{
		memory_free(
		 data_sizes );
	}
	return( 0 );
}

/* Adds the content of a message at a level of the nesting: an attachment
 * with data, a recipient and, unless the level is the last one,
 * an attachment with an embedded message with the content of the next level
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_add_nested_content(
     libpff_write_item_t *message,
     int level )
{
	libcerror_error_t *error              = NULL;
	libpff_write_item_t *attachment       = NULL;
	libpff_write_item_t *embedded_message = NULL;
	libpff_write_item_t *recipient        = NULL;
	uint32_t identifier                   = 0;
	uint8_t item_type                     = 0;
	int result                            = 0;

	result = pff_test_write_attachment_add_committed_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          (uint32_t) ( 100 + level ),
	          (size64_t) ( 5000 + level ) );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          recipient,
	          0x3001,
	          (uint8_t *) "Recipient",
	          9,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_commit_and_free(
	          &recipient );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	if( level < PFF_TEST_WRITE_ATTACHMENT_NESTING_DEPTH )
	{
		result = libpff_write_message_add_attachment(
		          message,
		          &attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_set_integer_32bit(
		          attachment,
		          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
		          (uint32_t) ( 200 + level ),
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		/* The attachment method of an attachment with an embedded message
		 * is set by the library
		 */
		result = pff_test_write_attachment_set_integer_32bit(
		          attachment,
		          0x3705,
		          1,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_write_attachment_add_embedded_message(
		          attachment,
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_get_type(
		          embedded_message,
		          &item_type,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "item_type",
		 item_type,
		 (uint8_t) LIBPFF_WRITE_ITEM_TYPE_EMBEDDED_MESSAGE );

		result = pff_test_write_attachment_set_message_values(
		          embedded_message,
		          level + 1 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		/* The message status is not stored for an embedded message
		 */
		result = pff_test_write_attachment_set_integer_32bit(
		          embedded_message,
		          0x0e17,
		          1,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

		/* An embedded message cannot be an associated message
		 */
		result = libpff_write_message_set_associated(
		          embedded_message,
		          1,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

		result = pff_test_write_attachment_add_nested_content(
		          embedded_message,
		          level + 1 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		/* An attachment cannot be committed before its embedded message
		 */
		result = libpff_write_item_commit(
		          attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

		result = libpff_write_item_commit(
		          embedded_message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_write_item_get_identifier(
		          embedded_message,
		          &identifier,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		identifier &= 0x1f;

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "identifier type",
		 identifier,
		 (uint32_t) 0x04 );

		result = libpff_write_item_free(
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_commit_and_free(
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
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

/* Reads the content of a message at a level of the nesting
 * The message size is the size the attachment of the message
 * refers to, or 0 at the first level
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_read_nested_content(
     libpff_item_t *message,
     int level,
     uint32_t expected_message_size )
{
	libcerror_error_t *error        = NULL;
	libpff_item_t *attachment       = NULL;
	libpff_item_t *embedded_message = NULL;
	libpff_item_t *recipients       = NULL;
	uint64_t attachments_size       = 0;
	uint64_t recipients_size        = 0;
	uint64_t values_size            = 0;
	uint32_t object_identifier      = 0;
	uint32_t object_size            = 0;
	uint32_t value_32bit            = 0;
	int number_of_attachments       = 0;
	int result                      = 0;

	result = pff_test_write_attachment_get_integer_32bit(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "level",
	 value_32bit,
	 (uint32_t) level );

	if( level > 0 )
	{
		result = pff_test_write_attachment_get_integer_32bit(
		          message,
		          0x0e08,
		          &value_32bit );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "message_size",
		 value_32bit,
		 expected_message_size );

		/* An embedded message has no message status and is no associated message
		 */
		result = pff_test_write_attachment_get_integer_32bit(
		          message,
		          0x0e17,
		          &value_32bit );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = pff_test_write_attachment_get_integer_32bit(
		          message,
		          0x0e07,
		          &value_32bit );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		value_32bit &= 0x00000040UL;

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "associated",
		 value_32bit,
		 (uint32_t) 0 );
	}
	number_of_attachments = ( level < PFF_TEST_WRITE_ATTACHMENT_NESTING_DEPTH ) ? 2 : 1;

	result = libpff_message_get_attachment(
	          message,
	          0,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_read_attachment(
	          attachment,
	          (uint32_t) ( 100 + level ),
	          1,
	          LIBPFF_ATTACHMENT_TYPE_DATA,
	          (size64_t) ( 5000 + level ),
	          &attachments_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	if( level < PFF_TEST_WRITE_ATTACHMENT_NESTING_DEPTH )
	{
		result = libpff_message_get_attachment(
		          message,
		          1,
		          &attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_read_attachment(
		          attachment,
		          (uint32_t) ( 200 + level ),
		          5,
		          LIBPFF_ATTACHMENT_TYPE_ITEM,
		          0,
		          &attachments_size );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = pff_test_write_attachment_get_values_size(
		          attachment,
		          0x0e20,
		          &values_size,
		          &object_identifier,
		          &object_size );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_attachment_get_item(
		          attachment,
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_read_nested_content(
		          embedded_message,
		          level + 1,
		          object_size );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_item_free(
		          &embedded_message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_item_free(
		          &attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	/* The recipient has a display name of 9 characters and
	 * a recipient type
	 */
	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_item_free(
	          &recipients,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	recipients_size = 18 + 4;

	result = pff_test_write_attachment_read_message_values(
	          message,
	          number_of_attachments,
	          recipients_size,
	          attachments_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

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

/* Tests messages that are embedded in each other
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_nesting(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error     = NULL;
	libpff_file_t *file          = NULL;
	libpff_item_t *read_folder   = NULL;
	libpff_item_t *read_message  = NULL;
	libpff_write_item_t *folder  = NULL;
	libpff_write_item_t *message = NULL;
	uint32_t folder_identifier   = 0;
	int result                   = 0;

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.nesting.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_nested_content(
	          message,
	          0 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_read_nested_content(
	          read_message,
	          0,
	          0 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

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

/* Adds an attachment with an open stream to a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_add_attachment_with_open_stream(
     libpff_write_item_t *message,
     uint32_t value_type,
     libpff_write_item_t **attachment )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          90,
	          0,
	          attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_open_entry_value_stream(
	          *attachment,
	          0x3701,
	          value_type,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_write_stream_data(
	          *attachment,
	          90,
	          20000,
	          5000 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *attachment != NULL )
	{
		libpff_write_item_free(
		 attachment,
		 NULL );
	}
	return( 0 );
}

/* Tests that nothing remains of messages, attachments and streams that
 * are freed without having been committed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_discard(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error              = NULL;
	libpff_file_t *file                   = NULL;
	libpff_item_t *read_folder            = NULL;
	libpff_write_handle_t *write_handle   = NULL;
	libpff_write_item_t *attachment       = NULL;
	libpff_write_item_t *embedded_message = NULL;
	libpff_write_item_t *folder           = NULL;
	libpff_write_item_t *inner_attachment = NULL;
	libpff_write_item_t *message          = NULL;
	static const size64_t data_sizes[ 3 ] = { 100, 3000, 0 };
	uint64_t initial_number_of_blocks     = 0;
	uint32_t folder_identifier            = 0;
	uint32_t identifier                   = 0;
	uint8_t item_type                     = 0;
	int number_of_messages                = 0;
	int result                            = 0;
	int test_index                        = 0;

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.discard.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_committed_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          0,
	          data_sizes[ 0 ] );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	initial_number_of_blocks = pff_test_write_attachment_get_number_of_blocks(
	                            file );

	/* Test 0: an attachment with an open stream of binary data is freed
	 * Test 1: an attachment with an open stream of object data is freed
	 * Test 2: an attachment with binary data that is stored as the data of
	 *         a sub node is freed
	 * Test 3: an attachment with object data is freed
	 * Test 4: a message with attachments that were committed is freed
	 * Test 5: an attachment with an embedded message that was committed is freed
	 * Test 6: a message with a value that is stored as the data of a sub node
	 *         and an open stream is freed
	 */
	for( test_index = 0;
	     test_index < 7;
	     test_index++ )
	{
		result = pff_test_write_attachment_add_message(
		          folder,
		          10 + test_index,
		          &message );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		switch( test_index )
		{
			case 0:
			case 1:
				result = pff_test_write_attachment_add_attachment_with_open_stream(
				          message,
				          ( test_index == 0 ) ? LIBPFF_VALUE_TYPE_BINARY_DATA : LIBPFF_VALUE_TYPE_OBJECT,
				          &attachment );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				PFF_TEST_ASSERT_NOT_EQUAL_INT64(
				 "number_of_blocks",
				 (int64_t) pff_test_write_attachment_get_number_of_blocks(
				            file ),
				 (int64_t) initial_number_of_blocks );

				break;

			case 2:
			case 3:
				result = pff_test_write_attachment_add_attachment(
				          message,
				          (uint8_t) ( ( test_index == 2 ) ? PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM : PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT ),
				          91,
				          20000,
				          &attachment );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				break;

			case 4:
				result = pff_test_write_attachment_add_committed_attachment(
				          message,
				          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
				          92,
				          20000 );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				result = pff_test_write_attachment_add_committed_attachment(
				          message,
				          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT,
				          93,
				          20000 );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				break;

			case 5:
				result = pff_test_write_attachment_add_attachment(
				          message,
				          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
				          94,
				          0,
				          &attachment );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				result = libpff_write_attachment_add_embedded_message(
				          attachment,
				          &embedded_message,
				          &error );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

				result = pff_test_write_attachment_add_committed_attachment(
				          embedded_message,
				          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
				          95,
				          20000 );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				result = pff_test_write_attachment_commit_and_free(
				          &embedded_message );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				break;

			case 6:
				result = libpff_write_item_open_entry_value_stream(
				          message,
				          0x1013,
				          LIBPFF_VALUE_TYPE_BINARY_DATA,
				          &error );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

				result = pff_test_write_attachment_write_stream_data(
				          message,
				          96,
				          20000,
				          5000 );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				result = libpff_write_item_close_entry_value_stream(
				          message,
				          &error );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

				result = libpff_write_item_open_entry_value_stream(
				          message,
				          0x1009,
				          LIBPFF_VALUE_TYPE_BINARY_DATA,
				          &error );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

				result = pff_test_write_attachment_write_stream_data(
				          message,
				          97,
				          20000,
				          5000 );

				PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

				break;
		}
		if( attachment != NULL )
		{
			result = libpff_write_item_free(
			          &attachment,
			          &error );

			PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "number_of_blocks",
			 pff_test_write_attachment_get_number_of_blocks(
			  file ),
			 initial_number_of_blocks );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_uncommitted_items",
			 write_handle->number_of_uncommitted_items,
			 1 );
		}
		result = libpff_write_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_UINT64(
		 "number_of_blocks",
		 pff_test_write_attachment_get_number_of_blocks(
		  file ),
		 initial_number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_uncommitted_items",
		 write_handle->number_of_uncommitted_items,
		 0 );
	}
	/* Test that an embedded message that is freed leaves an attachment
	 * that can get data and can be committed
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          1,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          0,
	          0,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_committed_attachment(
	          embedded_message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          98,
	          20000 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_blocks",
	 pff_test_write_attachment_get_number_of_blocks(
	  file ),
	 initial_number_of_blocks );

	result = pff_test_write_attachment_set_data(
	          attachment,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          0,
	          data_sizes[ 1 ] );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	initial_number_of_blocks = pff_test_write_attachment_get_number_of_blocks(
	                            file );

	/* Test that a message that is freed discards the attachment, the embedded
	 * message and the attachment of the embedded message that are neither
	 * committed nor freed, afterwards their write items can only be freed
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          20,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          99,
	          0,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_committed_attachment(
	          embedded_message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          98,
	          20000 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_attachment_with_open_stream(
	          embedded_message,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &inner_attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 4 );

	/* A file cannot be finalized and a message cannot be committed while
	 * it has attachments that are neither committed nor freed
	 */
	result = libpff_file_write_finalize(
	          file,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_blocks",
	 pff_test_write_attachment_get_number_of_blocks(
	  file ),
	 initial_number_of_blocks );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 0 );

	result = libpff_write_item_get_type(
	          attachment,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_get_identifier(
	          embedded_message,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_close_entry_value_stream(
	          inner_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = pff_test_write_attachment_set_integer_32bit(
	          inner_attachment,
	          0x3705,
	          1,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &inner_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* Test that a message of which an attachment was freed can be committed
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          2,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_attachment_with_open_stream(
	          message,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_number_of_sub_messages(
	          read_folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 3 );

	for( test_index = 0;
	     test_index < 3;
	     test_index++ )
	{
		result = pff_test_write_attachment_read_message(
		          read_folder,
		          test_index,
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
		          0,
		          &( data_sizes[ test_index ] ),
		          ( test_index < 2 ) ? 1 : 0 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( read_folder != NULL )
	{
		libpff_item_free(
		 &read_folder,
		 NULL );
	}
	if( inner_attachment != NULL )
	{
		libpff_write_item_free(
		 &inner_attachment,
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

/* Tests the states of an attachment and the values that are maintained
 * by the library
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_states(
     void )
{
	char filename[ 1024 ];
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t value_data[ 16 ];

	libcerror_error_t *error                      = NULL;
	libpff_file_t *file                           = NULL;
	libpff_item_t *read_attachment                = NULL;
	libpff_item_t *read_folder                    = NULL;
	libpff_item_t *read_message                   = NULL;
	libpff_write_attachment_builder_t *builder    = NULL;
	libpff_write_item_t *attachment               = NULL;
	libpff_write_item_t *embedded_message         = NULL;
	libpff_write_item_t *folder                   = NULL;
	libpff_write_item_t *message                  = NULL;
	libpff_write_item_t *second_message           = NULL;
	static const uint32_t expected_methods[ 8 ]   = { 0, 1, 6, 2, 4, 5, 1, 0 };
	ssize_t write_count                           = 0;
	uint32_t folder_identifier                    = 0;
	uint32_t identifier                           = 0;
	uint32_t value_32bit                          = 0;
	uint8_t item_type                             = 0;
	int attachment_index                          = 0;
	int result                                    = 0;

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.states.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Test the arguments
	 */
	result = libpff_write_message_add_attachment(
	          NULL,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_message_add_attachment(
	          message,
	          NULL,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_message_add_attachment(
	          folder,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_attachment_add_embedded_message(
	          message,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* Attachment 0: an attachment without data
	 */
	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          NULL,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_get_type(
	          attachment,
	          &item_type,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "item_type",
	 item_type,
	 (uint8_t) LIBPFF_WRITE_ITEM_TYPE_ATTACHMENT );

	builder = ( (libpff_internal_write_item_t *) attachment )->attachment;

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "builder",
	 builder );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "builder->state",
	 builder->state,
	 (uint8_t) LIBPFF_WRITE_ATTACHMENT_STATE_OPEN );

	/* The identifier is available after the attachment was committed
	 */
	result = libpff_write_item_get_identifier(
	          attachment,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	/* The attachment size, the attachment number and the record key are not stored
	 */
	result = pff_test_write_attachment_set_integer_32bit(
	          attachment,
	          0x0e20,
	          12345,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = pff_test_write_attachment_set_integer_32bit(
	          attachment,
	          0x0e21,
	          7,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x0ff9,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          16,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x0ff9,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	write_count = libpff_write_item_write_entry_value_buffer(
	               attachment,
	               value_data,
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

	result = libpff_write_item_close_entry_value_stream(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* A value that is a column of the attachment table must have
	 * the value type of the column
	 */
	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3704,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          (uint8_t *) "name",
	          4,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3705,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* A value of the error value type cannot be written: Outlook stores
	 * no such property and the Inbox Repair Tool does not count it in
	 * the attachment size ("missing or invalid PR_ATTACH_SIZE")
	 */
	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x5000,
	          LIBPFF_VALUE_TYPE_ERROR,
	          value_data,
	          4,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* The data cannot be set as an object value and only streams of
	 * strings, binary data and object data are supported
	 */
	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3702,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3705,
	          LIBPFF_VALUE_TYPE_INTEGER_32BIT_SIGNED,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* The entry type of a named property must be part of the name to id map
	 */
	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0xfff0,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* Object data without size is not supported
	 */
	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_close_entry_value_stream(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "builder->object_stream_is_open",
	 builder->object_stream_is_open,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "builder->data_type",
	 builder->data_type,
	 (uint8_t) LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE );

	/* A write item cannot be committed and cannot get another stream,
	 * data or an embedded message while it has an open stream
	 */
	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x370e,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "builder->state",
	 builder->state,
	 (uint8_t) LIBPFF_WRITE_ATTACHMENT_STATE_OPEN );

	/* Binary data without size is supported, remove the data by
	 * discarding the attachment
	 */
	result = libpff_write_item_close_entry_value_stream(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "builder->data_type",
	 builder->data_type,
	 (uint8_t) LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_BINARY );

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          0,
	          0,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* Test an attachment that was committed
	 */
	result = libpff_write_item_get_identifier(
	          attachment,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	identifier &= 0x1f;

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "identifier type",
	 identifier,
	 (uint32_t) 0x05 );

	result = libpff_write_item_get_entry_identifier(
	          attachment,
	          entry_identifier,
	          LIBPFF_ENTRY_IDENTIFIER_SIZE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = pff_test_write_attachment_set_integer_32bit(
	          attachment,
	          0x3705,
	          1,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* Attachment 1: binary data that replaces binary data
	 * Object data or an embedded message cannot replace binary data
	 */
	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          77,
	          9000,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_set_integer_32bit(
	          attachment,
	          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
	          1,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = pff_test_write_attachment_set_data(
	          attachment,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_VALUE,
	          1,
	          5000 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Attachment 2: object data
	 * Binary data or an embedded message cannot replace object data
	 */
	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT,
	          2,
	          5000,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = pff_test_write_attachment_commit_and_free(
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Attachment 3 and 4: an attachment method that was set is not changed
	 */
	for( attachment_index = 3;
	     attachment_index < 5;
	     attachment_index++ )
	{
		result = pff_test_write_attachment_add_attachment(
		          message,
		          (uint8_t) ( ( attachment_index == 3 ) ? PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE : PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM ),
		          (uint32_t) attachment_index,
		          ( attachment_index == 3 ) ? 0 : 5000,
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = pff_test_write_attachment_set_integer_32bit(
		          attachment,
		          0x3705,
		          expected_methods[ attachment_index ],
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_commit_and_free(
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	/* Attachment 5: an embedded message
	 * An attachment has one embedded message, which cannot be replaced
	 * by data once it was committed
	 */
	result = pff_test_write_attachment_add_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          5,
	          0,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &second_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_IS_NULL(
	 "second_message",
	 second_message );

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = pff_test_write_attachment_set_message_values(
	          embedded_message,
	          1 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* The identifier of an embedded message is available after it was
	 * committed, an embedded message has no entry identifier
	 */
	result = libpff_write_item_get_identifier(
	          embedded_message,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_commit(
	          embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_get_entry_identifier(
	          embedded_message,
	          entry_identifier,
	          LIBPFF_ENTRY_IDENTIFIER_SIZE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &second_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* The embedded message write item is detached when its attachment is freed
	 */
	result = pff_test_write_attachment_commit_and_free(
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          embedded_message,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_free(
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* Attachment 6 and 7: the attachment method embedded message of
	 * an attachment without embedded message is replaced by that of
	 * the data of the attachment
	 */
	for( attachment_index = 6;
	     attachment_index < 8;
	     attachment_index++ )
	{
		result = pff_test_write_attachment_add_attachment(
		          message,
		          (uint8_t) ( ( attachment_index == 7 ) ? PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE : PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM ),
		          (uint32_t) attachment_index,
		          ( attachment_index == 7 ) ? 0 : 5000,
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = pff_test_write_attachment_set_integer_32bit(
		          attachment,
		          0x3705,
		          5,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_commit_and_free(
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	/* An attachment cannot be added to a message that was committed
	 */
	result = libpff_write_item_commit(
	          message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_IS_NULL(
	 "attachment",
	 attachment );

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* Message 1: a message without attachments
	 */
	result = pff_test_write_attachment_add_message(
	          folder,
	          1,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Read the file
	 */
	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_message_get_number_of_attachments(
	          read_message,
	          &attachment_index,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_attachments",
	 attachment_index,
	 8 );

	for( attachment_index = 0;
	     attachment_index < 8;
	     attachment_index++ )
	{
		result = libpff_message_get_attachment(
		          read_message,
		          attachment_index,
		          &read_attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_get_integer_32bit(
		          read_attachment,
		          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
		          &value_32bit );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "attachment_index",
		 value_32bit,
		 (uint32_t) attachment_index );

		result = pff_test_write_attachment_get_integer_32bit(
		          read_attachment,
		          0x3705,
		          &value_32bit );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "attachment_method",
		 value_32bit,
		 expected_methods[ attachment_index ] );

		/* The values that are not stored
		 */
		result = pff_test_write_attachment_get_integer_32bit(
		          read_attachment,
		          0x0e21,
		          &value_32bit );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		result = libpff_item_free(
		          &read_attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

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
	if( second_message != NULL )
	{
		libpff_write_item_free(
		 &second_message,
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

/* Tests the entry value streams of a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_message_streams(
     void )
{
	char filename[ 1024 ];
	uint8_t value_data[ 16 ];

	libcerror_error_t *error     = NULL;
	libpff_file_t *file          = NULL;
	libpff_item_t *read_folder   = NULL;
	libpff_item_t *read_message  = NULL;
	libpff_write_item_t *folder  = NULL;
	libpff_write_item_t *message = NULL;
	uint8_t *read_data           = NULL;
	size_t read_data_size        = 0;
	size_t value_data_size       = 0;
	ssize_t write_count          = 0;
	uint32_t folder_identifier   = 0;
	int result                   = 0;
	int stream_index             = 0;

	/* The entry types, value types and sizes of the streams: a value that is
	 * stored as the data of a sub node, a value that is stored in the heap,
	 * a value without data and a value that is a column of the associated
	 * contents table, of which the library keeps a copy for the row
	 * The display to value (0x0e04) is maintained by the library
	 */
	static const uint32_t entry_types[ 5 ]  = { 0x1000, 0x1013, 0x1009, 0x007d, 0x3001 };
	static const uint32_t value_types[ 5 ]  = { 0x001f, 0x0102, 0x0102, 0x001f, 0x001f };
	static const size64_t data_sizes[ 5 ]   = { 100000, 3580, 0, 9000, 30000 };

	read_data = (uint8_t *) memory_allocate(
	                         131072 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "read_data",
	 read_data );

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.message_streams.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Test the arguments
	 */
	result = libpff_write_item_open_entry_value_stream(
	          NULL,
	          0x1000,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x0000,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x1000,
	          LIBPFF_VALUE_TYPE_MULTI_VALUE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* A value that is a column of the contents table must have
	 * the value type of the column
	 */
	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_ASCII,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = libpff_write_item_close_entry_value_stream(
	          message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	write_count = libpff_write_item_write_entry_value_buffer(
	               message,
	               value_data,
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

	/* The values that are maintained by the library are not stored
	 */
	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x0e1d,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x0fff,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_close_entry_value_stream(
	          message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	/* The display to, cc and bcc values are maintained by the library
	 */
	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x0e04,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x0e02,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 0 )

	/* A value of a stream replaces a value that was set
	 */
	result = libpff_write_item_set_entry_value_utf8_string(
	          message,
	          0x1000,
	          (uint8_t *) "body",
	          4,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	for( stream_index = 0;
	     stream_index < 5;
	     stream_index++ )
	{
		result = libpff_write_item_open_entry_value_stream(
		          message,
		          entry_types[ stream_index ],
		          value_types[ stream_index ],
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		/* A write item has a single stream and cannot be committed
		 * while the stream is open
		 */
		result = libpff_write_item_open_entry_value_stream(
		          message,
		          0x1035,
		          LIBPFF_VALUE_TYPE_STRING_UNICODE,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

		result = libpff_write_item_commit(
		          message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

		write_count = libpff_write_item_write_entry_value_buffer(
		               message,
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

		result = pff_test_write_attachment_write_stream_data(
		          message,
		          (uint32_t) ( 60 + stream_index ),
		          data_sizes[ stream_index ],
		          1000 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_write_item_close_entry_value_stream(
		          message,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	/* The stream of a value that is a column of a contents table cannot
	 * exceed the maximum size of such a value, the stream is closed and
	 * the value that was set remains
	 */
	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x3001,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_write_stream_data(
	          message,
	          70,
	          LIBPFF_WRITE_MIRROR_VALUE_MAXIMUM_SIZE,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_BUFFER_SIZE );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	write_count = libpff_write_item_write_entry_value_buffer(
	               message,
	               value_data,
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

	result = libpff_write_item_close_entry_value_stream(
	          message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Read the file
	 */
	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	for( stream_index = 0;
	     stream_index < 5;
	     stream_index++ )
	{
		result = pff_test_write_functions_item_get_value(
		          read_message,
		          entry_types[ stream_index ],
		          value_types[ stream_index ],
		          read_data,
		          131072,
		          &value_data_size );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		PFF_TEST_ASSERT_EQUAL_SIZE(
		 "value_data_size",
		 value_data_size,
		 (size_t) data_sizes[ stream_index ] );

		read_data_size = 0;

		while( read_data_size < value_data_size )
		{
			pff_test_write_attachment_fill_data(
			 pff_test_write_attachment_data_buffer,
			 1000,
			 (uint32_t) ( 60 + stream_index ),
			 read_data_size );

			result = memory_compare(
			          &( read_data[ read_data_size ] ),
			          pff_test_write_attachment_data_buffer,
			          ( ( value_data_size - read_data_size ) < 1000 ) ? ( value_data_size - read_data_size ) : 1000 );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 0 );

			read_data_size += 1000;
		}
	}
	result = pff_test_write_attachment_read_message_values(
	          read_message,
	          0,
	          0,
	          0 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	memory_free(
	 read_data );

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
	if( read_data != NULL )
	{
		memory_free(
		 read_data );
	}
	return( 0 );
}

/* Tests the maximum number of messages that can be embedded in each other
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_embedding_depth(
     void )
{
	char filename[ 1024 ];

	libpff_item_t *read_attachments[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH ];
	libpff_item_t *read_messages[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH + 1 ];
	libpff_write_item_t *attachments[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH ];
	libpff_write_item_t *messages[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH + 1 ];

	libcerror_error_t *error              = NULL;
	libpff_file_t *file                   = NULL;
	libpff_item_t *read_attachment        = NULL;
	libpff_item_t *read_folder            = NULL;
	libpff_write_handle_t *write_handle   = NULL;
	libpff_write_item_t *attachment       = NULL;
	libpff_write_item_t *embedded_message = NULL;
	libpff_write_item_t *folder           = NULL;
	uint64_t attachments_size             = 0;
	uint32_t folder_identifier            = 0;
	uint32_t value_32bit                  = 0;
	int depth                             = 0;
	int number_of_attachments             = 0;
	int number_of_uncommitted_items       = 0;
	int result                            = 0;

	for( depth = 0;
	     depth < LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth++ )
	{
		attachments[ depth ]      = NULL;
		messages[ depth ]         = NULL;
		read_attachments[ depth ] = NULL;
		read_messages[ depth ]    = NULL;
	}
	messages[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH ]      = NULL;
	read_messages[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH ] = NULL;

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.embedding_depth.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	write_handle = ( (libpff_internal_file_t *) file )->write_handle;

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &( messages[ 0 ] ) );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Embed the maximum number of messages in each other
	 */
	for( depth = 0;
	     depth < LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth++ )
	{
		result = pff_test_write_attachment_add_attachment(
		          messages[ depth ],
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
		          (uint32_t) ( 300 + depth ),
		          0,
		          &( attachments[ depth ] ) );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_write_attachment_add_embedded_message(
		          attachments[ depth ],
		          &( messages[ depth + 1 ] ),
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_set_message_values(
		          messages[ depth + 1 ],
		          depth + 1 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	/* Test that the innermost message cannot contain an embedded message
	 * and that its attachment can have data instead, which is stored as
	 * a sub node of the attachment and adds a level of sub node trees
	 */
	result = pff_test_write_attachment_add_attachment(
	          messages[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH ],
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
	          400,
	          0,
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	number_of_uncommitted_items = write_handle->number_of_uncommitted_items;

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_IS_NULL(
	 "embedded_message",
	 embedded_message );

	result = libpff_write_attachment_add_embedded_message(
	          attachment,
	          &embedded_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

	PFF_TEST_ASSERT_IS_NULL(
	 "embedded_message",
	 embedded_message );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_uncommitted_items",
	 write_handle->number_of_uncommitted_items,
	 number_of_uncommitted_items );

	result = pff_test_write_attachment_set_data(
	          attachment,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          400,
	          9000 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &attachment );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	for( depth = LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth > 0;
	     depth-- )
	{
		result = pff_test_write_attachment_commit_and_free(
		          &( messages[ depth ] ) );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = pff_test_write_attachment_commit_and_free(
		          &( attachments[ depth - 1 ] ) );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	result = pff_test_write_attachment_commit_and_free(
	          &( messages[ 0 ] ) );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Read the file
	 */
	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &( read_messages[ 0 ] ),
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	for( depth = 0;
	     depth <= LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth++ )
	{
		result = pff_test_write_attachment_get_integer_32bit(
		          read_messages[ depth ],
		          PFF_TEST_WRITE_ATTACHMENT_ENTRY_TYPE_INDEX,
		          &value_32bit );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "message index",
		 value_32bit,
		 (uint32_t) depth );

		result = libpff_message_get_number_of_attachments(
		          read_messages[ depth ],
		          &number_of_attachments,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_attachments",
		 number_of_attachments,
		 1 );

		if( depth == LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH )
		{
			break;
		}
		result = libpff_message_get_attachment(
		          read_messages[ depth ],
		          0,
		          &( read_attachments[ depth ] ),
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_read_attachment(
		          read_attachments[ depth ],
		          (uint32_t) ( 300 + depth ),
		          5,
		          LIBPFF_ATTACHMENT_TYPE_ITEM,
		          0,
		          &attachments_size );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = libpff_attachment_get_item(
		          read_attachments[ depth ],
		          &( read_messages[ depth + 1 ] ),
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	result = libpff_message_get_attachment(
	          read_messages[ LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH ],
	          0,
	          &read_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_read_attachment(
	          read_attachment,
	          400,
	          1,
	          LIBPFF_ATTACHMENT_TYPE_DATA,
	          9000,
	          &attachments_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	for( depth = LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth > 0;
	     depth-- )
	{
		result = libpff_item_free(
		          &( read_messages[ depth ] ),
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = libpff_item_free(
		          &( read_attachments[ depth - 1 ] ),
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &( read_messages[ 0 ] ),
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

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
	for( depth = LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth >= 0;
	     depth-- )
	{
		if( read_messages[ depth ] != NULL )
		{
			libpff_item_free(
			 &( read_messages[ depth ] ),
			 NULL );
		}
		if( ( depth > 0 )
		 && ( read_attachments[ depth - 1 ] != NULL ) )
		{
			libpff_item_free(
			 &( read_attachments[ depth - 1 ] ),
			 NULL );
		}
	}
	if( read_folder != NULL )
	{
		libpff_item_free(
		 &read_folder,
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
	/* Freeing the outermost message discards what it contains, the write
	 * items it contains are detached and only free their resources
	 */
	for( depth = 0;
	     depth <= LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH;
	     depth++ )
	{
		if( messages[ depth ] != NULL )
		{
			libpff_write_item_free(
			 &( messages[ depth ] ),
			 NULL );
		}
		if( ( depth < LIBPFF_WRITE_ATTACHMENT_BUILDER_MAXIMUM_EMBEDDING_DEPTH )
		 && ( attachments[ depth ] != NULL ) )
		{
			libpff_write_item_free(
			 &( attachments[ depth ] ),
			 NULL );
		}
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

/* Tests that nothing remains of the object data of an attachment if
 * writing to or closing its stream fails after blocks were written and
 * that the attachment can get data and be committed afterwards
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_object_stream_failure(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error                              = NULL;
	libpff_file_t *file                                   = NULL;
	libpff_item_t *read_folder                            = NULL;
	libpff_write_attachment_builder_t *attachment_builder = NULL;
	libpff_write_item_t *attachment                       = NULL;
	libpff_write_item_t *folder                           = NULL;
	libpff_write_item_t *message                          = NULL;
	static const size64_t data_sizes[ 2 ]                 = { 30000, 30001 };
	ssize_t write_count                                   = 0;
	uint64_t initial_number_of_blocks                     = 0;
	uint32_t folder_identifier                            = 0;
	int number_of_messages                                = 0;
	int result                                            = 0;
	int test_index                                        = 0;

	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.object_stream_failure.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	/* Test 0: writing to the stream of the object data fails
	 * Test 1: closing the stream of the object data fails
	 * The failure is provoked by marking the data tree of the object data
	 * as finalized after blocks were written
	 */
	for( test_index = 0;
	     test_index < 2;
	     test_index++ )
	{
		result = pff_test_write_attachment_add_attachment(
		          message,
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_NONE,
		          (uint32_t) ( 90 + test_index ),
		          0,
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		attachment_builder = ( (libpff_internal_write_item_t *) attachment )->attachment;

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "attachment_builder",
		 attachment_builder );

		initial_number_of_blocks = pff_test_write_attachment_get_number_of_blocks(
		                            file );

		result = libpff_write_item_open_entry_value_stream(
		          attachment,
		          0x3701,
		          LIBPFF_VALUE_TYPE_OBJECT,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

		result = pff_test_write_attachment_write_stream_data(
		          attachment,
		          (uint32_t) ( 90 + test_index ),
		          20000,
		          5000 );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		PFF_TEST_ASSERT_NOT_EQUAL_INT64(
		 "number_of_blocks",
		 (int64_t) pff_test_write_attachment_get_number_of_blocks(
		            file ),
		 (int64_t) initial_number_of_blocks );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "attachment_builder->object_data_tree",
		 attachment_builder->object_data_tree );

		attachment_builder->object_data_tree->is_finalized = 1;

		if( test_index == 0 )
		{
			write_count = libpff_write_item_write_entry_value_buffer(
			               attachment,
			               pff_test_write_attachment_data_buffer,
			               100,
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
		}
		else
		{
			result = libpff_write_item_close_entry_value_stream(
			          attachment,
			          &error );

			PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )
		}
		/* The stream was aborted, its blocks were marked as deleted and
		 * the attachment has no data
		 */
		PFF_TEST_ASSERT_EQUAL_INT64(
		 "number_of_blocks",
		 (int64_t) pff_test_write_attachment_get_number_of_blocks(
		            file ),
		 (int64_t) initial_number_of_blocks );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "attachment_builder->object_stream_is_open",
		 attachment_builder->object_stream_is_open,
		 0 );

		PFF_TEST_ASSERT_IS_NULL(
		 "attachment_builder->object_data_tree",
		 attachment_builder->object_data_tree );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "attachment_builder->data_type",
		 attachment_builder->data_type,
		 (uint8_t) LIBPFF_WRITE_ATTACHMENT_DATA_TYPE_NONE );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "attachment_builder->object_identifier",
		 attachment_builder->object_identifier,
		 (uint32_t) 0 );

		write_count = libpff_write_item_write_entry_value_buffer(
		               attachment,
		               pff_test_write_attachment_data_buffer,
		               100,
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

		result = libpff_write_item_close_entry_value_stream(
		          attachment,
		          &error );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_FAILURE( result )

		/* The attachment is kept, gets object data and is committed
		 */
		result = pff_test_write_attachment_set_data(
		          attachment,
		          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT,
		          (uint32_t) ( 90 + test_index ),
		          data_sizes[ test_index ] );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

		result = pff_test_write_attachment_commit_and_free(
		          &attachment );

		PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )
	}
	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* The validator reports a block that is not referenced
	 */
	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_number_of_sub_messages(
	          read_folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 1 );

	result = pff_test_write_attachment_read_message(
	          read_folder,
	          0,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_OBJECT,
	          90,
	          data_sizes,
	          2 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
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

/* Tests an attachment of 3 GiB, of which the attachment size and
 * the message size are more than 0x7fffffff: the Inbox Repair Tool of
 * Outlook reports an attachment size and a message size of 0x7fffffff
 * for such an attachment
 * The library reads a value into memory and does not read a value
 * of more than 128 MiB, hence the data of the attachment is not read,
 * the file is validated if a validator is available
 * The test is skipped unless the environment variable
 * PFF_TEST_WRITE_LARGE_ATTACHMENT is set, the file is removed
 * unless the test files are kept
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_attachment_large_attachment(
     void )
{
	char filename[ 1024 ];

	libcerror_error_t *error         = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *read_attachment   = NULL;
	libpff_item_t *read_folder       = NULL;
	libpff_item_t *read_message      = NULL;
	libpff_write_item_t *folder      = NULL;
	libpff_write_item_t *message     = NULL;
	const char *environment_variable = NULL;
	uint64_t attachments_size        = 0;
	uint64_t large_attachment_size   = 0;
	uint32_t folder_identifier       = 0;
	uint32_t value_32bit             = 0;
	int result                       = 0;

	filename[ 0 ] = 0;

	environment_variable = getenv(
	                        "PFF_TEST_WRITE_LARGE_ATTACHMENT" );

	/* Nothing is printed: the test suite expects a test without output
	 */
	if( ( environment_variable == NULL )
	 || ( environment_variable[ 0 ] == 0 ) )
	{
		return( 1 );
	}
	result = pff_test_write_attachment_create_file(
	          "pff_test_write_attachment.large_attachment.pst",
	          filename,
	          sizeof( filename ),
	          &file,
	          &folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_get_identifier(
	          folder,
	          &folder_identifier,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_committed_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          0,
	          PFF_TEST_WRITE_ATTACHMENT_LARGE_SIZE );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_add_committed_attachment(
	          message,
	          PFF_TEST_WRITE_ATTACHMENT_DATA_MODE_STREAM,
	          1,
	          1000 );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_commit_and_free(
	          &message );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_file(
	          &file,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_open_file(
	          filename,
	          folder_identifier,
	          &file,
	          &read_folder );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = libpff_message_get_attachment(
	          read_message,
	          1,
	          &read_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_read_attachment(
	          read_attachment,
	          1,
	          1,
	          LIBPFF_ATTACHMENT_TYPE_DATA,
	          1000,
	          &attachments_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	/* The large attachment has the values of the other attachment
	 */
	large_attachment_size = attachments_size - 1000 + PFF_TEST_WRITE_ATTACHMENT_LARGE_SIZE;

	result = libpff_message_get_attachment(
	          read_message,
	          0,
	          &read_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_get_integer_32bit(
	          read_attachment,
	          0x0e20,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "attachment_size",
	 (uint64_t) value_32bit,
	 large_attachment_size );

	result = libpff_item_free(
	          &read_attachment,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	attachments_size += large_attachment_size;

	result = pff_test_write_attachment_read_message_values(
	          read_message,
	          2,
	          0,
	          attachments_size );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	result = pff_test_write_attachment_get_integer_32bit(
	          read_message,
	          0x0e08,
	          &value_32bit );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_LESS_THAN_UINT64(
	 "attachments_size",
	 attachments_size,
	 (uint64_t) value_32bit );

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_RESULT( result, 1 )

	result = pff_test_write_attachment_close_read_file(
	          &file,
	          &read_folder,
	          filename );

	PFF_TEST_WRITE_ATTACHMENT_ASSERT_SUCCESS( result )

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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( ( filename[ 0 ] != 0 )
	 && ( pff_test_write_attachment_output_directory == NULL ) )
	{
		remove(
		 filename );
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
#else
#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )
	if( argc > 1 )
	{
		pff_test_write_attachment_output_directory = argv[ 1 ];
	}
#else
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )
#endif
#endif

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

	PFF_TEST_RUN(
	 "libpff_write_attachment_states",
	 pff_test_write_attachment_states );

	PFF_TEST_RUN(
	 "libpff_write_attachment_message_streams",
	 pff_test_write_attachment_message_streams );

	PFF_TEST_RUN(
	 "libpff_write_attachment_attachment_data",
	 pff_test_write_attachment_attachment_data );

	PFF_TEST_RUN(
	 "libpff_write_attachment_many_attachments",
	 pff_test_write_attachment_many_attachments );

	PFF_TEST_RUN(
	 "libpff_write_attachment_nesting",
	 pff_test_write_attachment_nesting );

	PFF_TEST_RUN(
	 "libpff_write_attachment_discard",
	 pff_test_write_attachment_discard );

	PFF_TEST_RUN(
	 "libpff_write_attachment_embedding_depth",
	 pff_test_write_attachment_embedding_depth );

	PFF_TEST_RUN(
	 "libpff_write_attachment_object_stream_failure",
	 pff_test_write_attachment_object_stream_failure );

	PFF_TEST_RUN(
	 "libpff_write_attachment_large_attachment",
	 pff_test_write_attachment_large_attachment );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

