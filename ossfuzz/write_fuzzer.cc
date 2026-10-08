/*
 * OSS-Fuzz target for libpff write support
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

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Note that some of the OSS-Fuzz engines use C++
 */
extern "C" {

#include "ossfuzz_libbfio.h"
#include "ossfuzz_libpff.h"

#if !defined( LIBPFF_HAVE_BFIO )

/* Opens a file using a Basic File IO (bfio) handle
 * Returns 1 if successful or -1 on error
 */
LIBPFF_EXTERN \
int libpff_file_open_file_io_handle(
      libpff_file_t *file,
      libbfio_handle_t *file_io_handle,
      int access_flags,
      libpff_error_t **error );

#endif /* !defined( LIBPFF_HAVE_BFIO ) */

/* The size of the memory range the file is written to:
 * the file header and 6 allocation table sections
 * Writing fails if the file needs more
 */
#define FUZZER_FILE_SIZE		( 0x4400 + ( 6 * 0x3e000 ) )

/* The size of the buffer with the data of larger values
 */
#define FUZZER_VALUE_DATA_SIZE		16384

/* Limits the number of items to read per parent
 * and the depth to bound the time a single input takes
 */
#define FUZZER_SUB_ITEM_LIMIT		8
#define FUZZER_RECURSION_DEPTH_LIMIT	6

/* The write items the operations apply to
 */
enum FUZZER_WRITE_ITEMS
{
	FUZZER_WRITE_ITEM_MESSAGE_STORE,
	FUZZER_WRITE_ITEM_FOLDER,
	FUZZER_WRITE_ITEM_MESSAGE,
	FUZZER_WRITE_ITEM_ATTACHMENT,
	FUZZER_WRITE_ITEM_EMBEDDED_MESSAGE,
	FUZZER_WRITE_ITEM_SUB_ATTACHMENT,
	FUZZER_WRITE_ITEM_RECIPIENT,
	FUZZER_NUMBER_OF_WRITE_ITEMS
};

/* The value types used by the operations
 */
static const uint32_t fuzzer_value_types[ 16 ] = {
	0x0002, 0x0003, 0x0004, 0x0005, 0x0006, 0x0007, 0x000b, 0x0014,
	0x001e, 0x001f, 0x0040, 0x0048, 0x0102, 0x000d, 0x1003, 0x101f };

/* The entry types used by the operations when the input does not provide one
 */
static const uint32_t fuzzer_entry_types[ 16 ] = {
	0x001a, 0x0037, 0x0e06, 0x0e07, 0x0c15, 0x1000, 0x1009, 0x1013,
	0x3001, 0x3003, 0x3613, 0x3701, 0x3705, 0x3707, 0x370b, 0x7c00 };

static const uint8_t fuzzer_guid[ 16 ] = {
	0x29, 0x03, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0xc0, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x46 };

/* Reads a message of a file that was written:
 * its values, recipients, attachments and embedded messages
 */
static void fuzzer_read_message(
             libpff_item_t *message,
             int recursion_depth )
{
	uint8_t buffer[ 4096 ];

	libpff_item_t *attachment        = NULL;
	libpff_item_t *embedded_message  = NULL;
	libpff_item_t *recipients        = NULL;
	libpff_record_entry_t *entry     = NULL;
	libpff_record_set_t *record_set  = NULL;
	size64_t data_size               = 0;
	size_t string_size               = 0;
	int attachment_index             = 0;
	int attachment_type              = 0;
	int entry_index                  = 0;
	int number_of_attachments        = 0;
	int number_of_entries            = 0;
	int number_of_record_sets        = 0;

	if( recursion_depth > FUZZER_RECURSION_DEPTH_LIMIT )
	{
		return;
	}
	libpff_message_get_entry_value_utf8_string_size(
	 message,
	 0x0037,
	 &string_size,
	 NULL );

	libpff_message_get_plain_text_body_size(
	 message,
	 &string_size,
	 NULL );

	if( libpff_item_get_record_set_by_index(
	     message,
	     0,
	     &record_set,
	     NULL ) == 1 )
	{
		if( libpff_record_set_get_number_of_entries(
		     record_set,
		     &number_of_entries,
		     NULL ) != 1 )
		{
			number_of_entries = 0;
		}
		for( entry_index = 0;
		     entry_index < number_of_entries;
		     entry_index++ )
		{
			if( entry_index >= ( 4 * FUZZER_SUB_ITEM_LIMIT ) )
			{
				break;
			}
			if( libpff_record_set_get_entry_by_index(
			     record_set,
			     entry_index,
			     &entry,
			     NULL ) == 1 )
			{
				libpff_record_entry_get_data(
				 entry,
				 buffer,
				 sizeof( buffer ),
				 NULL );

				libpff_record_entry_free(
				 &entry,
				 NULL );
			}
		}
		libpff_record_set_free(
		 &record_set,
		 NULL );
	}
	if( libpff_message_get_recipients(
	     message,
	     &recipients,
	     NULL ) == 1 )
	{
		libpff_item_get_number_of_record_sets(
		 recipients,
		 &number_of_record_sets,
		 NULL );

		libpff_item_free(
		 &recipients,
		 NULL );
	}
	if( libpff_message_get_number_of_attachments(
	     message,
	     &number_of_attachments,
	     NULL ) != 1 )
	{
		number_of_attachments = 0;
	}
	for( attachment_index = 0;
	     attachment_index < number_of_attachments;
	     attachment_index++ )
	{
		if( attachment_index >= FUZZER_SUB_ITEM_LIMIT )
		{
			break;
		}
		if( libpff_message_get_attachment(
		     message,
		     attachment_index,
		     &attachment,
		     NULL ) != 1 )
		{
			continue;
		}
		if( libpff_attachment_get_type(
		     attachment,
		     &attachment_type,
		     NULL ) == 1 )
		{
			if( attachment_type == LIBPFF_ATTACHMENT_TYPE_DATA )
			{
				if( libpff_attachment_get_data_size(
				     attachment,
				     &data_size,
				     NULL ) == 1 )
				{
					libpff_attachment_data_read_buffer(
					 attachment,
					 buffer,
					 sizeof( buffer ),
					 NULL );
				}
			}
			else if( attachment_type == LIBPFF_ATTACHMENT_TYPE_ITEM )
			{
				if( libpff_attachment_get_item(
				     attachment,
				     &embedded_message,
				     NULL ) == 1 )
				{
					fuzzer_read_message(
					 embedded_message,
					 recursion_depth + 1 );

					libpff_item_free(
					 &embedded_message,
					 NULL );
				}
			}
		}
		libpff_item_free(
		 &attachment,
		 NULL );
	}
}

/* Reads a folder of a file that was written:
 * its name, messages, associated messages and sub folders
 */
static void fuzzer_read_folder(
             libpff_item_t *folder,
             int recursion_depth )
{
	libpff_item_t *sub_item = NULL;
	size_t string_size      = 0;
	int number_of_sub_items = 0;
	int sub_item_index      = 0;

	if( recursion_depth > FUZZER_RECURSION_DEPTH_LIMIT )
	{
		return;
	}
	libpff_folder_get_utf8_name_size(
	 folder,
	 &string_size,
	 NULL );

	if( libpff_folder_get_number_of_sub_messages(
	     folder,
	     &number_of_sub_items,
	     NULL ) != 1 )
	{
		number_of_sub_items = 0;
	}
	for( sub_item_index = 0;
	     sub_item_index < number_of_sub_items;
	     sub_item_index++ )
	{
		if( sub_item_index >= FUZZER_SUB_ITEM_LIMIT )
		{
			break;
		}
		if( libpff_folder_get_sub_message(
		     folder,
		     sub_item_index,
		     &sub_item,
		     NULL ) == 1 )
		{
			fuzzer_read_message(
			 sub_item,
			 recursion_depth + 1 );

			libpff_item_free(
			 &sub_item,
			 NULL );
		}
	}
	if( libpff_folder_get_number_of_sub_associated_contents(
	     folder,
	     &number_of_sub_items,
	     NULL ) != 1 )
	{
		number_of_sub_items = 0;
	}
	for( sub_item_index = 0;
	     sub_item_index < number_of_sub_items;
	     sub_item_index++ )
	{
		if( sub_item_index >= FUZZER_SUB_ITEM_LIMIT )
		{
			break;
		}
		if( libpff_folder_get_sub_associated_content(
		     folder,
		     sub_item_index,
		     &sub_item,
		     NULL ) == 1 )
		{
			fuzzer_read_message(
			 sub_item,
			 recursion_depth + 1 );

			libpff_item_free(
			 &sub_item,
			 NULL );
		}
	}
	if( libpff_folder_get_number_of_sub_folders(
	     folder,
	     &number_of_sub_items,
	     NULL ) != 1 )
	{
		number_of_sub_items = 0;
	}
	for( sub_item_index = 0;
	     sub_item_index < number_of_sub_items;
	     sub_item_index++ )
	{
		if( sub_item_index >= FUZZER_SUB_ITEM_LIMIT )
		{
			break;
		}
		if( libpff_folder_get_sub_folder(
		     folder,
		     sub_item_index,
		     &sub_item,
		     NULL ) == 1 )
		{
			fuzzer_read_folder(
			 sub_item,
			 recursion_depth + 1 );

			libpff_item_free(
			 &sub_item,
			 NULL );
		}
	}
}

/* Reads a file that was written from a memory range
 * A file that was finalized must be a file that can be opened
 */
static void fuzzer_read_file(
             uint8_t *file_data,
             size_t file_size )
{
	libbfio_handle_t *file_io_handle = NULL;
	libpff_file_t *file              = NULL;
	libpff_item_t *root_folder       = NULL;

	if( libbfio_memory_range_initialize(
	     &file_io_handle,
	     NULL ) != 1 )
	{
		return;
	}
	if( libbfio_memory_range_set(
	     file_io_handle,
	     file_data,
	     file_size,
	     NULL ) != 1 )
	{
		goto on_error_libbfio;
	}
	if( libpff_file_initialize(
	     &file,
	     NULL ) != 1 )
	{
		goto on_error_libbfio;
	}
	if( libpff_file_open_file_io_handle(
	     file,
	     file_io_handle,
	     LIBPFF_OPEN_READ,
	     NULL ) != 1 )
	{
		abort();
	}
	if( libpff_file_is_corrupted(
	     file,
	     NULL ) != 0 )
	{
		abort();
	}
	if( libpff_file_get_root_folder(
	     file,
	     &root_folder,
	     NULL ) != 1 )
	{
		abort();
	}
	fuzzer_read_folder(
	 root_folder,
	 0 );

	libpff_item_free(
	 &root_folder,
	 NULL );

	libpff_file_close(
	 file,
	 NULL );

	libpff_file_free(
	 &file,
	 NULL );

on_error_libbfio:
	libbfio_handle_free(
	 &file_io_handle,
	 NULL );
}

/* Replaces a write item, the previous write item is freed
 */
static void fuzzer_replace_write_item(
             libpff_write_item_t **write_item,
             libpff_write_item_t **new_write_item )
{
	if( *new_write_item != NULL )
	{
		libpff_write_item_free(
		 write_item,
		 NULL );

		*write_item     = *new_write_item;
		*new_write_item = NULL;
	}
}

/* The input is interpreted as a sequence of operations on a file
 * that is opened for writing in a memory range
 * Afterwards the file is finalized and read
 */
int LLVMFuzzerTestOneInput(
      const uint8_t *data,
      size_t size )
{
	uint8_t entry_identifier[ LIBPFF_ENTRY_IDENTIFIER_SIZE ];
	uint8_t record_key[ 16 ];

	libpff_write_item_t *write_items[ FUZZER_NUMBER_OF_WRITE_ITEMS ];
	const uint8_t *values_data[ 4 ];
	size_t values_data_sizes[ 4 ];

	libbfio_handle_t *file_io_handle     = NULL;
	libpff_file_t *file                  = NULL;
	libpff_write_item_t *new_write_item  = NULL;
	libpff_write_item_t *write_item      = NULL;
	const uint8_t *operand_data          = NULL;
	uint8_t *file_data                   = NULL;
	uint8_t *value_data                  = NULL;
	size64_t index_memory_usage          = 0;
	size64_t table_memory_usage          = 0;
	size64_t write_size                  = 0;
	size_t data_offset                   = 0;
	size_t operand_data_size             = 0;
	size_t value_data_offset             = 0;
	uint32_t entry_type                  = 0;
	uint32_t identifier                  = 0;
	uint32_t named_entry_type            = 0;
	uint32_t value_type                  = 0;
	uint8_t item_type                    = 0;
	uint8_t operands[ 5 ]                = { 0, 0, 0, 0, 0 };
	uint8_t operation                    = 0;
	int item_index                       = 0;
	int operand_index                    = 0;
	int value_index                      = 0;

	for( item_index = 0;
	     item_index < FUZZER_NUMBER_OF_WRITE_ITEMS;
	     item_index++ )
	{
		write_items[ item_index ] = NULL;
	}
	file_data = (uint8_t *) calloc(
	                         1,
	                         FUZZER_FILE_SIZE );

	if( file_data == NULL )
	{
		return( 0 );
	}
	value_data = (uint8_t *) malloc(
	                          FUZZER_VALUE_DATA_SIZE );

	if( value_data == NULL )
	{
		goto on_error_memory;
	}
	/* The data of larger values is a string that is valid in every string format
	 */
	for( value_data_offset = 0;
	     value_data_offset < FUZZER_VALUE_DATA_SIZE;
	     value_data_offset += 2 )
	{
		value_data[ value_data_offset ]     = (uint8_t) ( 'a' + ( ( value_data_offset / 2 ) % 26 ) );
		value_data[ value_data_offset + 1 ] = 0;
	}
	if( libbfio_memory_range_initialize(
	     &file_io_handle,
	     NULL ) != 1 )
	{
		goto on_error_memory;
	}
	if( libbfio_memory_range_set(
	     file_io_handle,
	     file_data,
	     FUZZER_FILE_SIZE,
	     NULL ) != 1 )
	{
		goto on_error_libbfio;
	}
	if( libpff_file_initialize(
	     &file,
	     NULL ) != 1 )
	{
		goto on_error_libbfio;
	}
	if( libpff_file_open_file_io_handle(
	     file,
	     file_io_handle,
	     LIBPFF_OPEN_WRITE,
	     NULL ) != 1 )
	{
		goto on_error_libpff_file;
	}
	if( size > 0 )
	{
		libpff_file_set_encryption_type(
		 file,
		 data[ 0 ] & 0x03,
		 NULL );

		if( ( data[ 0 ] & 0x04 ) != 0 )
		{
			libpff_file_set_record_key(
			 file,
			 fuzzer_guid,
			 16,
			 NULL );
		}
		data_offset = 1;
	}
	libpff_file_get_write_message_store(
	 file,
	 &( write_items[ FUZZER_WRITE_ITEM_MESSAGE_STORE ] ),
	 NULL );

	libpff_file_get_write_folder(
	 file,
	 LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	 &( write_items[ FUZZER_WRITE_ITEM_FOLDER ] ),
	 NULL );

	while( data_offset < size )
	{
		operation = data[ data_offset++ ];

		/* Every operation has 5 operands: the write item, the entry type (2),
		 * the value type and the size of the operand data, followed by the operand data
		 */
		for( operand_index = 0;
		     operand_index < 5;
		     operand_index++ )
		{
			operands[ operand_index ] = 0;

			if( data_offset < size )
			{
				operands[ operand_index ] = data[ data_offset++ ];
			}
		}
		write_item = write_items[ operands[ 0 ] % FUZZER_NUMBER_OF_WRITE_ITEMS ];
		entry_type = ( (uint32_t) operands[ 2 ] << 8 ) | operands[ 1 ];
		value_type = fuzzer_value_types[ operands[ 3 ] % 16 ];

		if( operands[ 2 ] == 0xff )
		{
			entry_type = fuzzer_entry_types[ operands[ 1 ] % 16 ];
		}
		else if( operands[ 2 ] == 0xfe )
		{
			entry_type = named_entry_type;
		}
		if( operands[ 4 ] >= 0xf0 )
		{
			operand_data      = value_data;
			operand_data_size = (size_t) ( operands[ 4 ] - 0xef ) * 1024;
		}
		else
		{
			operand_data      = &( data[ data_offset ] );
			operand_data_size = operands[ 4 ];

			if( operand_data_size > ( size - data_offset ) )
			{
				operand_data_size = size - data_offset;
			}
			data_offset += operand_data_size;
		}
		switch( operation % 20 )
		{
			case 0:
				libpff_write_folder_add_sub_folder(
				 write_items[ FUZZER_WRITE_ITEM_FOLDER ],
				 &new_write_item,
				 NULL );

				fuzzer_replace_write_item(
				 &( write_items[ FUZZER_WRITE_ITEM_FOLDER ] ),
				 &new_write_item );

				break;

			case 1:
				libpff_file_get_write_folder(
				 file,
				 operands[ 0 ] % 6,
				 &new_write_item,
				 NULL );

				fuzzer_replace_write_item(
				 &( write_items[ FUZZER_WRITE_ITEM_FOLDER ] ),
				 &new_write_item );

				break;

			case 2:
				if( write_items[ FUZZER_WRITE_ITEM_MESSAGE ] == NULL )
				{
					libpff_write_folder_can_add_message(
					 write_items[ FUZZER_WRITE_ITEM_FOLDER ],
					 NULL );

					libpff_write_folder_add_message(
					 write_items[ FUZZER_WRITE_ITEM_FOLDER ],
					 &( write_items[ FUZZER_WRITE_ITEM_MESSAGE ] ),
					 NULL );
				}
				break;

			case 3:
				libpff_write_item_set_entry_value(
				 write_item,
				 entry_type,
				 value_type,
				 operand_data,
				 operand_data_size,
				 NULL );

				break;

			case 4:
				if( ( operands[ 3 ] & 0x01 ) == 0 )
				{
					libpff_write_item_set_entry_value_utf8_string(
					 write_item,
					 entry_type,
					 operand_data,
					 operand_data_size,
					 NULL );
				}
				else
				{
					/* The operand data is copied since it is not aligned
					 */
					if( operand_data != value_data )
					{
						memcpy(
						 value_data,
						 operand_data,
						 operand_data_size & ~( (size_t) 1 ) );
					}
					libpff_write_item_set_entry_value_utf16_string(
					 write_item,
					 entry_type,
					 (uint16_t *) value_data,
					 operand_data_size / 2,
					 NULL );
				}
				break;

			case 5:
				for( value_index = 0;
				     value_index < 4;
				     value_index++ )
				{
					values_data[ value_index ]       = &( value_data[ value_index * 64 ] );
					values_data_sizes[ value_index ] = ( operand_data_size / 4 ) % 64;
				}
				libpff_write_item_set_entry_multi_value(
				 write_item,
				 entry_type,
				 value_type,
				 values_data,
				 values_data_sizes,
				 operands[ 4 ] % 5,
				 NULL );

				break;

			case 6:
				if( write_items[ FUZZER_WRITE_ITEM_RECIPIENT ] == NULL )
				{
					libpff_write_message_add_recipient(
					 write_items[ ( ( operands[ 0 ] & 0x01 ) == 0 ) ? FUZZER_WRITE_ITEM_MESSAGE : FUZZER_WRITE_ITEM_EMBEDDED_MESSAGE ],
					 &( write_items[ FUZZER_WRITE_ITEM_RECIPIENT ] ),
					 NULL );
				}
				break;

			case 7:
				if( write_items[ FUZZER_WRITE_ITEM_ATTACHMENT ] == NULL )
				{
					libpff_write_message_add_attachment(
					 write_items[ FUZZER_WRITE_ITEM_MESSAGE ],
					 &( write_items[ FUZZER_WRITE_ITEM_ATTACHMENT ] ),
					 NULL );
				}
				else if( write_items[ FUZZER_WRITE_ITEM_SUB_ATTACHMENT ] == NULL )
				{
					libpff_write_message_add_attachment(
					 write_items[ FUZZER_WRITE_ITEM_EMBEDDED_MESSAGE ],
					 &( write_items[ FUZZER_WRITE_ITEM_SUB_ATTACHMENT ] ),
					 NULL );
				}
				break;

			case 8:
				if( write_items[ FUZZER_WRITE_ITEM_EMBEDDED_MESSAGE ] == NULL )
				{
					libpff_write_attachment_add_embedded_message(
					 write_items[ FUZZER_WRITE_ITEM_ATTACHMENT ],
					 &( write_items[ FUZZER_WRITE_ITEM_EMBEDDED_MESSAGE ] ),
					 NULL );
				}
				break;

			case 9:
				libpff_write_item_commit(
				 write_item,
				 NULL );

				break;

			case 10:
				item_index = operands[ 0 ] % FUZZER_NUMBER_OF_WRITE_ITEMS;

				if( item_index > FUZZER_WRITE_ITEM_FOLDER )
				{
					libpff_write_item_free(
					 &( write_items[ item_index ] ),
					 NULL );
				}
				break;

			case 11:
				libpff_write_item_open_entry_value_stream(
				 write_item,
				 entry_type,
				 value_type,
				 NULL );

				break;

			case 12:
				libpff_write_item_write_entry_value_buffer(
				 write_item,
				 operand_data,
				 operand_data_size,
				 NULL );

				break;

			case 13:
				libpff_write_item_close_entry_value_stream(
				 write_item,
				 NULL );

				break;

			case 14:
				libpff_write_folder_seal_contents(
				 write_items[ FUZZER_WRITE_ITEM_FOLDER ],
				 NULL );

				break;

			case 15:
				if( ( operands[ 3 ] & 0x03 ) == 0 )
				{
					libpff_file_add_named_property_by_number(
					 file,
					 fuzzer_guid,
					 16,
					 entry_type,
					 &named_entry_type,
					 NULL );
				}
				else if( ( operands[ 3 ] & 0x03 ) == 1 )
				{
					libpff_file_add_named_property_by_utf8_name(
					 file,
					 fuzzer_guid,
					 16,
					 operand_data,
					 operand_data_size,
					 &named_entry_type,
					 NULL );
				}
				else
				{
					/* The operand data is copied since it is not aligned
					 */
					if( operand_data != value_data )
					{
						memcpy(
						 value_data,
						 operand_data,
						 operand_data_size & ~( (size_t) 1 ) );
					}
					libpff_file_add_named_property_by_utf16_name(
					 file,
					 fuzzer_guid,
					 16,
					 (uint16_t *) value_data,
					 operand_data_size / 2,
					 &named_entry_type,
					 NULL );
				}
				break;

			case 16:
				libpff_write_message_set_associated(
				 write_items[ FUZZER_WRITE_ITEM_MESSAGE ],
				 operands[ 3 ] & 0x03,
				 NULL );

				break;

			case 17:
				libpff_file_set_receive_folder(
				 file,
				 operand_data,
				 operand_data_size,
				 write_item,
				 NULL );

				break;

			case 18:
				libpff_write_item_get_type(
				 write_item,
				 &item_type,
				 NULL );

				libpff_write_item_get_identifier(
				 write_item,
				 &identifier,
				 NULL );

				libpff_write_item_get_entry_identifier(
				 write_item,
				 entry_identifier,
				 LIBPFF_ENTRY_IDENTIFIER_SIZE,
				 NULL );

				libpff_file_get_record_key(
				 file,
				 record_key,
				 16,
				 NULL );

				libpff_file_get_write_size(
				 file,
				 &write_size,
				 NULL );

				libpff_file_get_write_memory_usage(
				 file,
				 &index_memory_usage,
				 &table_memory_usage,
				 NULL );

				break;

			default:
				libpff_file_get_write_folder_by_identifier(
				 file,
				 ( operands[ 3 ] == 0 ) ? identifier : entry_type,
				 &new_write_item,
				 NULL );

				fuzzer_replace_write_item(
				 &( write_items[ FUZZER_WRITE_ITEM_FOLDER ] ),
				 &new_write_item );

				break;
		}
		/* Restore the data of larger values
		 */
		if( ( operation % 20 == 4 )
		 || ( operation % 20 == 15 ) )
		{
			for( value_data_offset = 0;
			     value_data_offset < 256;
			     value_data_offset += 2 )
			{
				value_data[ value_data_offset ]     = (uint8_t) ( 'a' + ( ( value_data_offset / 2 ) % 26 ) );
				value_data[ value_data_offset + 1 ] = 0;
			}
		}
	}
	/* The write items that are not committed are discarded,
	 * a sub item can be freed before or after its parent
	 */
	for( item_index = FUZZER_NUMBER_OF_WRITE_ITEMS - 1;
	     item_index >= 0;
	     item_index-- )
	{
		if( ( size > 0 )
		 && ( ( data[ 0 ] & 0x08 ) != 0 ) )
		{
			libpff_write_item_free(
			 &( write_items[ ( FUZZER_NUMBER_OF_WRITE_ITEMS - 1 ) - item_index ] ),
			 NULL );
		}
		else
		{
			libpff_write_item_free(
			 &( write_items[ item_index ] ),
			 NULL );
		}
	}
	write_size = 0;

	if( libpff_file_write_finalize(
	     file,
	     NULL ) == 1 )
	{
		if( libpff_file_get_write_size(
		     file,
		     &write_size,
		     NULL ) != 1 )
		{
			abort();
		}
		if( ( write_size < 0x4400 )
		 || ( write_size > FUZZER_FILE_SIZE ) )
		{
			abort();
		}
		if( libpff_file_close(
		     file,
		     NULL ) != 0 )
		{
			abort();
		}
	}
	else
	{
		libpff_file_close(
		 file,
		 NULL );

		/* A file that was not finalized has no signature
		 */
		if( memcmp(
		     file_data,
		     "!BDN",
		     4 ) == 0 )
		{
			abort();
		}
	}
on_error_libpff_file:
	for( item_index = 0;
	     item_index < FUZZER_NUMBER_OF_WRITE_ITEMS;
	     item_index++ )
	{
		libpff_write_item_free(
		 &( write_items[ item_index ] ),
		 NULL );
	}
	libpff_file_free(
	 &file,
	 NULL );

on_error_libbfio:
	libbfio_handle_free(
	 &file_io_handle,
	 NULL );

	if( write_size != 0 )
	{
		fuzzer_read_file(
		 file_data,
		 (size_t) write_size );
	}
on_error_memory:
	if( value_data != NULL )
	{
		free(
		 value_data );
	}
	free(
	 file_data );

	return( 0 );
}

} /* extern "C" */

