/*
 * Functions for testing the write support through the public functions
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
#include "pff_test_unused.h"
#include "pff_test_write_functions.h"

/* The maximum size of a file that is read to retrieve the node identifiers
 */
#define PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE	( 64 * 1024 * 1024 )

/* Creates the name of a file in the directory, that can be NULL
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_functions_get_filename(
     char *filename,
     size_t filename_size,
     const char *directory,
     const char *name )
{
	int print_count = 0;

	print_count = narrow_string_snprintf(
	               filename,
	               filename_size,
	               "%s%s%s",
	               ( directory != NULL ) ? directory : "",
	               ( directory != NULL ) ? "/" : "",
	               name );

	if( ( print_count <= 0 )
	 || ( (size_t) print_count >= filename_size ) )
	{
		return( 0 );
	}
	return( 1 );
}

/* Runs the validator with the level msg on a file if the environment variable
 * PFF_TEST_PSTCHECK contains the path of pstcheck.py and python3 is available,
 * otherwise the validation is skipped, an error of the validator itself
 * is a failure
 * The arguments are added to the command, can be an empty string
 * Returns 1 if successful or skipped, 0 if not
 */
int pff_test_write_functions_run_validator(
     const char *filename,
     const char *arguments )
{
#if defined( HAVE_STDLIB_H ) && !defined( WINAPI )
	char command[ 2048 ];

	const char *validator_path = NULL;
	int exit_status            = 0;
	int print_count            = 0;

	validator_path = getenv(
	                  "PFF_TEST_PSTCHECK" );

	if( ( validator_path == NULL )
	 || ( validator_path[ 0 ] == 0 ) )
	{
		return( 1 );
	}
	/* The output of the validator is only of interest if the validation fails
	 */
	print_count = narrow_string_snprintf(
	               command,
	               sizeof( command ),
	               "python3 '%s' --level msg %s '%s' >/dev/null 2>&1",
	               validator_path,
	               arguments,
	               filename );

	if( ( print_count < 0 )
	 || ( (size_t) print_count >= sizeof( command ) ) )
	{
		fprintf(
		 stdout,
		 "Unable to create validator command.\n" );

		return( 0 );
	}
	/* The validation is skipped if python3 cannot be executed
	 * Every exit status of the validator other than 0 is a failure, which
	 * includes 124: a level that is not available, and 126: an error of
	 * the validator itself
	 */
	exit_status = system(
	               "python3 -c pass >/dev/null 2>&1" );

	if( exit_status != 0 )
	{
		fprintf(
		 stdout,
		 "Validation of: %s skipped (python3 is not available).\n",
		 filename );

		return( 1 );
	}
	exit_status = system(
	               command );

	if( exit_status == -1 )
	{
		fprintf(
		 stdout,
		 "Validation of: %s failed (unable to run validator).\n",
		 filename );

		return( 0 );
	}
	exit_status = ( exit_status >> 8 ) & 0xff;

	if( exit_status != 0 )
	{
		fprintf(
		 stdout,
		 "Validation of: %s failed (exit status: %d).\n",
		 filename,
		 exit_status );

		fflush(
		 stdout );

		/* Run the validator again to show the violations
		 */
		command[ print_count - 16 ] = 0;

		if( system(
		     command ) == -1 )
		{
			fprintf(
			 stdout,
			 "Unable to run validator.\n" );
		}
		return( 0 );
	}
#else
	PFF_TEST_UNREFERENCED_PARAMETER( filename )
	PFF_TEST_UNREFERENCED_PARAMETER( arguments )

#endif /* defined( HAVE_STDLIB_H ) && !defined( WINAPI ) */

	return( 1 );
}

/* Determines if a file starts with the signature of a PFF file
 * Returns 1 if the file has the signature, 0 if not or -1 on error
 */
int pff_test_write_functions_file_has_signature(
     const char *filename )
{
	uint8_t signature[ 4 ] = { 0, 0, 0, 0 };

	FILE *file_stream      = NULL;
	size_t read_count      = 0;

	file_stream = file_stream_open(
	               filename,
	               "rb" );

	if( file_stream == NULL )
	{
		return( -1 );
	}
	read_count = file_stream_read(
	              file_stream,
	              signature,
	              4 );

	file_stream_close(
	 file_stream );

	if( ( read_count == 4 )
	 && ( signature[ 0 ] == (uint8_t) '!' )
	 && ( signature[ 1 ] == (uint8_t) 'B' )
	 && ( signature[ 2 ] == (uint8_t) 'D' )
	 && ( signature[ 3 ] == (uint8_t) 'N' ) )
	{
		return( 1 );
	}
	return( 0 );
}

/* Reads the node identifiers of a page of the descriptors index (NBT)
 * and of its sub pages, also see [MS-PST] 2.2.2.7.7
 * Returns 1 if successful or 0 if not
 */
static int pff_test_write_functions_read_index_page(
            const uint8_t *file_data,
            size_t file_data_size,
            uint64_t page_offset,
            int recursion_depth,
            uint32_t *identifiers,
            uint32_t *parent_identifiers,
            int maximum_number_of_identifiers,
            int *number_of_identifiers )
{
	const uint8_t *page_data    = NULL;
	uint64_t sub_page_offset    = 0;
	uint8_t entry_index         = 0;
	uint8_t entry_size          = 0;
	uint8_t level               = 0;
	uint8_t number_of_entries   = 0;

	if( ( recursion_depth > 8 )
	 || ( page_offset > (uint64_t) file_data_size )
	 || ( ( (uint64_t) file_data_size - page_offset ) < 512 ) )
	{
		return( 0 );
	}
	page_data         = &( file_data[ page_offset ] );
	number_of_entries = page_data[ 488 ];
	entry_size        = page_data[ 490 ];
	level             = page_data[ 491 ];

	if( ( page_data[ 496 ] != 0x81 )
	 || ( entry_size < 24 )
	 || ( ( (size_t) number_of_entries * entry_size ) > 488 ) )
	{
		return( 0 );
	}
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		if( level > 0 )
		{
			byte_stream_copy_to_uint64_little_endian(
			 &( page_data[ ( (size_t) entry_index * entry_size ) + 16 ] ),
			 sub_page_offset );

			if( pff_test_write_functions_read_index_page(
			     file_data,
			     file_data_size,
			     sub_page_offset,
			     recursion_depth + 1,
			     identifiers,
			     parent_identifiers,
			     maximum_number_of_identifiers,
			     number_of_identifiers ) != 1 )
			{
				return( 0 );
			}
		}
		else
		{
			if( ( entry_size < 32 )
			 || ( *number_of_identifiers >= maximum_number_of_identifiers ) )
			{
				return( 0 );
			}
			byte_stream_copy_to_uint32_little_endian(
			 &( page_data[ (size_t) entry_index * entry_size ] ),
			 identifiers[ *number_of_identifiers ] );

			byte_stream_copy_to_uint32_little_endian(
			 &( page_data[ ( (size_t) entry_index * entry_size ) + 24 ] ),
			 parent_identifiers[ *number_of_identifiers ] );

			*number_of_identifiers += 1;
		}
	}
	return( 1 );
}

/* Retrieves the identifiers and parent identifiers of the nodes of a file
 * in ascending order, by reading the descriptors index (NBT) of the file
 * without the library
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_functions_get_node_identifiers(
     const char *filename,
     uint32_t *identifiers,
     uint32_t *parent_identifiers,
     int maximum_number_of_identifiers,
     int *number_of_identifiers )
{
	FILE *file_stream    = NULL;
	uint8_t *file_data   = NULL;
	size_t file_size     = 0;
	uint64_t page_offset = 0;
	int result           = 0;

	*number_of_identifiers = 0;

	file_stream = file_stream_open(
	               filename,
	               "rb" );

	if( file_stream == NULL )
	{
		return( 0 );
	}
	file_data = (uint8_t *) memory_allocate(
	                         PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE );

	if( file_data != NULL )
	{
		file_size = file_stream_read(
		             file_stream,
		             file_data,
		             PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE );

		if( ( file_size >= 564 )
		 && ( file_size < PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE ) )
		{
			/* The file offset of the root page of the descriptors index,
			 * also see [MS-PST] 2.2.2.5
			 */
			byte_stream_copy_to_uint64_little_endian(
			 &( file_data[ 224 ] ),
			 page_offset );

			result = pff_test_write_functions_read_index_page(
			          file_data,
			          file_size,
			          page_offset,
			          0,
			          identifiers,
			          parent_identifiers,
			          maximum_number_of_identifiers,
			          number_of_identifiers );
		}
		memory_free(
		 file_data );
	}
	file_stream_close(
	 file_stream );

	return( result );
}

/* Reads a file into a buffer that is allocated
 * Returns 1 if successful or 0 if not
 */
static int pff_test_write_functions_read_file(
            const char *filename,
            uint8_t **file_data,
            size_t *file_data_size )
{
	FILE *file_stream = NULL;
	uint8_t *data     = NULL;
	size_t data_size  = 0;

	file_stream = file_stream_open(
	               filename,
	               "rb" );

	if( file_stream == NULL )
	{
		return( 0 );
	}
	data = (uint8_t *) memory_allocate(
	                    PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE );

	if( data != NULL )
	{
		data_size = file_stream_read(
		             file_stream,
		             data,
		             PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE );
	}
	file_stream_close(
	 file_stream );

	if( ( data == NULL )
	 || ( data_size < 564 )
	 || ( data_size >= PFF_TEST_WRITE_FUNCTIONS_MAXIMUM_FILE_SIZE ) )
	{
		if( data != NULL )
		{
			memory_free(
			 data );
		}
		return( 0 );
	}
	*file_data      = data;
	*file_data_size = data_size;

	return( 1 );
}

/* Retrieves the entry of a key from a page of the descriptors index (NBT)
 * or of the offsets index (BBT) or from its sub pages, also see [MS-PST] 2.2.2.7.7
 * Only the bits of the key mask are compared
 * Returns 1 if successful or 0 if there is no such entry
 */
static int pff_test_write_functions_get_index_entry(
            const uint8_t *file_data,
            size_t file_data_size,
            uint64_t page_offset,
            uint8_t page_type,
            uint8_t leaf_entry_size,
            uint64_t key,
            uint64_t key_mask,
            int recursion_depth,
            const uint8_t **entry_data )
{
	const uint8_t *page_data  = NULL;
	uint64_t entry_key        = 0;
	uint64_t sub_page_offset  = 0;
	uint8_t entry_index       = 0;
	uint8_t entry_size        = 0;
	uint8_t level             = 0;
	uint8_t number_of_entries = 0;

	if( ( recursion_depth > 8 )
	 || ( page_offset > (uint64_t) file_data_size )
	 || ( ( (uint64_t) file_data_size - page_offset ) < 512 ) )
	{
		return( 0 );
	}
	page_data         = &( file_data[ page_offset ] );
	number_of_entries = page_data[ 488 ];
	entry_size        = page_data[ 490 ];
	level             = page_data[ 491 ];

	if( ( page_data[ 496 ] != page_type )
	 || ( entry_size < 24 )
	 || ( ( level == 0 )
	  &&  ( entry_size != leaf_entry_size ) )
	 || ( ( (size_t) number_of_entries * entry_size ) > 488 ) )
	{
		return( 0 );
	}
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		if( level > 0 )
		{
			byte_stream_copy_to_uint64_little_endian(
			 &( page_data[ ( (size_t) entry_index * entry_size ) + 16 ] ),
			 sub_page_offset );

			if( pff_test_write_functions_get_index_entry(
			     file_data,
			     file_data_size,
			     sub_page_offset,
			     page_type,
			     leaf_entry_size,
			     key,
			     key_mask,
			     recursion_depth + 1,
			     entry_data ) == 1 )
			{
				return( 1 );
			}
		}
		else
		{
			byte_stream_copy_to_uint64_little_endian(
			 &( page_data[ (size_t) entry_index * entry_size ] ),
			 entry_key );

			if( ( entry_key & key_mask ) == ( key & key_mask ) )
			{
				*entry_data = &( page_data[ (size_t) entry_index * entry_size ] );

				return( 1 );
			}
		}
	}
	return( 0 );
}

/* Retrieves the data of a node of a file as it is stored in the file,
 * by reading the descriptors index (NBT) and the offsets index (BBT)
 * of the file without the library
 * The data size is 0 if the node has no data, a node with more than
 * one data block is not supported
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_functions_get_node_data(
     const char *filename,
     uint32_t identifier,
     uint8_t *data,
     size_t data_size,
     size_t *data_data_size )
{
	const uint8_t *entry_data = NULL;
	uint8_t *file_data        = NULL;
	size_t file_data_size     = 0;
	uint64_t block_offset     = 0;
	uint64_t data_identifier  = 0;
	uint64_t page_offset      = 0;
	uint16_t block_data_size  = 0;
	int result                = 0;

	*data_data_size = 0;

	if( pff_test_write_functions_read_file(
	     filename,
	     &file_data,
	     &file_data_size ) != 1 )
	{
		return( 0 );
	}
	/* The file offset of the root page of the descriptors index,
	 * also see [MS-PST] 2.2.2.5
	 */
	byte_stream_copy_to_uint64_little_endian(
	 &( file_data[ 224 ] ),
	 page_offset );

	result = pff_test_write_functions_get_index_entry(
	          file_data,
	          file_data_size,
	          page_offset,
	          0x81,
	          32,
	          (uint64_t) identifier,
	          (uint64_t) 0xffffffffUL,
	          0,
	          &entry_data );

	if( result == 1 )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( entry_data[ 8 ] ),
		 data_identifier );

		if( ( data_identifier & 0x02 ) != 0 )
		{
			result = 0;
		}
		else if( data_identifier != 0 )
		{
			/* The file offset of the root page of the offsets index
			 */
			byte_stream_copy_to_uint64_little_endian(
			 &( file_data[ 240 ] ),
			 page_offset );

			result = pff_test_write_functions_get_index_entry(
			          file_data,
			          file_data_size,
			          page_offset,
			          0x80,
			          24,
			          data_identifier,
			          ~( (uint64_t) 1 ),
			          0,
			          &entry_data );

			if( result == 1 )
			{
				byte_stream_copy_to_uint64_little_endian(
				 &( entry_data[ 8 ] ),
				 block_offset );

				byte_stream_copy_to_uint16_little_endian(
				 &( entry_data[ 16 ] ),
				 block_data_size );

				if( ( (size_t) block_data_size > data_size )
				 || ( block_offset > (uint64_t) file_data_size )
				 || ( ( (uint64_t) file_data_size - block_offset ) < (uint64_t) block_data_size ) )
				{
					result = 0;
				}
				else
				{
					memory_copy(
					 data,
					 &( file_data[ block_offset ] ),
					 (size_t) block_data_size );

					*data_data_size = (size_t) block_data_size;
				}
			}
		}
	}
	memory_free(
	 file_data );

	return( result );
}

/* Retrieves the file offset and the data size of a block
 * from the offsets index (BBT), also see [MS-PST] 2.2.2.7.7.3
 * Returns 1 if successful or 0 if not
 */
static int pff_test_write_functions_get_block(
            const uint8_t *file_data,
            size_t file_data_size,
            uint64_t identifier,
            const uint8_t **block_data,
            uint16_t *block_data_size )
{
	const uint8_t *entry_data = NULL;
	uint64_t block_offset     = 0;
	uint64_t page_offset      = 0;
	uint16_t data_size        = 0;

	/* The file offset of the root page of the offsets index,
	 * also see [MS-PST] 2.2.2.5
	 */
	byte_stream_copy_to_uint64_little_endian(
	 &( file_data[ 240 ] ),
	 page_offset );

	if( pff_test_write_functions_get_index_entry(
	     file_data,
	     file_data_size,
	     page_offset,
	     0x80,
	     24,
	     identifier,
	     ~( (uint64_t) 1 ),
	     0,
	     &entry_data ) != 1 )
	{
		return( 0 );
	}
	byte_stream_copy_to_uint64_little_endian(
	 &( entry_data[ 8 ] ),
	 block_offset );

	byte_stream_copy_to_uint16_little_endian(
	 &( entry_data[ 16 ] ),
	 data_size );

	if( ( block_offset > (uint64_t) file_data_size )
	 || ( ( (uint64_t) file_data_size - block_offset ) < (uint64_t) data_size ) )
	{
		return( 0 );
	}
	*block_data      = &( file_data[ block_offset ] );
	*block_data_size = data_size;

	return( 1 );
}

/* Retrieves the data and sub nodes identifiers of a sub node
 * from a sub node tree (SLBLOCK or SIBLOCK), also see [MS-PST] 2.2.2.8.3.3
 * Returns 1 if successful or 0 if not
 */
static int pff_test_write_functions_get_sub_node(
            const uint8_t *file_data,
            size_t file_data_size,
            uint64_t sub_nodes_identifier,
            uint32_t identifier,
            int recursion_depth,
            uint64_t *data_identifier,
            uint64_t *sub_sub_nodes_identifier )
{
	const uint8_t *block_data  = NULL;
	uint64_t entry_identifier  = 0;
	uint64_t leaf_identifier   = 0;
	size_t entry_offset        = 0;
	size_t entry_size          = 0;
	uint16_t block_data_size   = 0;
	uint16_t entry_index       = 0;
	uint16_t number_of_entries = 0;

	if( ( recursion_depth > 1 )
	 || ( pff_test_write_functions_get_block(
	       file_data,
	       file_data_size,
	       sub_nodes_identifier,
	       &block_data,
	       &block_data_size ) != 1 )
	 || ( block_data_size < 8 )
	 || ( block_data[ 0 ] != 0x02 )
	 || ( block_data[ 1 ] > 1 ) )
	{
		return( 0 );
	}
	byte_stream_copy_to_uint16_little_endian(
	 &( block_data[ 2 ] ),
	 number_of_entries );

	entry_size = ( block_data[ 1 ] == 0 ) ? 24 : 16;

	if( ( (size_t) number_of_entries * entry_size ) > ( (size_t) block_data_size - 8 ) )
	{
		return( 0 );
	}
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		entry_offset = 8 + ( (size_t) entry_index * entry_size );

		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ entry_offset ] ),
		 entry_identifier );

		if( block_data[ 1 ] == 0 )
		{
			if( (uint32_t) entry_identifier != identifier )
			{
				continue;
			}
			byte_stream_copy_to_uint64_little_endian(
			 &( block_data[ entry_offset + 8 ] ),
			 *data_identifier );

			byte_stream_copy_to_uint64_little_endian(
			 &( block_data[ entry_offset + 16 ] ),
			 *sub_sub_nodes_identifier );

			return( 1 );
		}
		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ entry_offset + 8 ] ),
		 leaf_identifier );

		if( pff_test_write_functions_get_sub_node(
		     file_data,
		     file_data_size,
		     leaf_identifier,
		     identifier,
		     recursion_depth + 1,
		     data_identifier,
		     sub_sub_nodes_identifier ) == 1 )
		{
			return( 1 );
		}
	}
	return( 0 );
}

/* Determines the size of the data of a node and of the data of all its sub nodes
 * from its data identifier and its sub nodes identifier
 * The size of the data is that of the block or the total size in the data array
 * (XBLOCK or XXBLOCK), also see [MS-PST] 2.2.2.8.3.2
 * Returns 1 if successful or 0 if not
 */
static int pff_test_write_functions_get_tree_size(
            const uint8_t *file_data,
            size_t file_data_size,
            uint64_t data_identifier,
            uint64_t sub_nodes_identifier,
            int recursion_depth,
            uint64_t *tree_size )
{
	const uint8_t *block_data     = NULL;
	uint64_t entry_identifier     = 0;
	uint64_t sub_data_identifier  = 0;
	uint64_t sub_sub_identifier   = 0;
	size_t entry_offset           = 0;
	size_t entry_size             = 0;
	uint32_t total_size           = 0;
	uint16_t block_data_size      = 0;
	uint16_t entry_index          = 0;
	uint16_t number_of_entries    = 0;

	if( recursion_depth > 128 )
	{
		return( 0 );
	}
	if( data_identifier != 0 )
	{
		if( pff_test_write_functions_get_block(
		     file_data,
		     file_data_size,
		     data_identifier,
		     &block_data,
		     &block_data_size ) != 1 )
		{
			return( 0 );
		}
		if( ( data_identifier & 0x02 ) == 0 )
		{
			*tree_size += block_data_size;
		}
		else
		{
			if( ( block_data_size < 8 )
			 || ( block_data[ 0 ] != 0x01 ) )
			{
				return( 0 );
			}
			byte_stream_copy_to_uint32_little_endian(
			 &( block_data[ 4 ] ),
			 total_size );

			*tree_size += total_size;
		}
	}
	if( sub_nodes_identifier == 0 )
	{
		return( 1 );
	}
	if( ( pff_test_write_functions_get_block(
	       file_data,
	       file_data_size,
	       sub_nodes_identifier,
	       &block_data,
	       &block_data_size ) != 1 )
	 || ( block_data_size < 8 )
	 || ( block_data[ 0 ] != 0x02 )
	 || ( block_data[ 1 ] > 1 ) )
	{
		return( 0 );
	}
	byte_stream_copy_to_uint16_little_endian(
	 &( block_data[ 2 ] ),
	 number_of_entries );

	entry_size = ( block_data[ 1 ] == 0 ) ? 24 : 16;

	if( ( (size_t) number_of_entries * entry_size ) > ( (size_t) block_data_size - 8 ) )
	{
		return( 0 );
	}
	for( entry_index = 0;
	     entry_index < number_of_entries;
	     entry_index++ )
	{
		entry_offset = 8 + ( (size_t) entry_index * entry_size );

		byte_stream_copy_to_uint64_little_endian(
		 &( block_data[ entry_offset + 8 ] ),
		 entry_identifier );

		if( block_data[ 1 ] != 0 )
		{
			/* The entry of a branch node (SIBLOCK) refers to a leaf node (SLBLOCK)
			 */
			sub_data_identifier = 0;
			sub_sub_identifier  = entry_identifier;
		}
		else
		{
			sub_data_identifier = entry_identifier;

			byte_stream_copy_to_uint64_little_endian(
			 &( block_data[ entry_offset + 16 ] ),
			 sub_sub_identifier );
		}
		if( pff_test_write_functions_get_tree_size(
		     file_data,
		     file_data_size,
		     sub_data_identifier,
		     sub_sub_identifier,
		     recursion_depth + 1,
		     tree_size ) != 1 )
		{
			return( 0 );
		}
	}
	return( 1 );
}

/* Retrieves the size of the data of a node of a file and of the data of all
 * its sub nodes, which is the message size Outlook stores for a message,
 * by reading the descriptors index (NBT), the offsets index (BBT),
 * the data arrays and the sub node trees of the file without the library
 * The identifiers are that of the node followed by those of the sub nodes
 * that lead to the sub node of which the size is retrieved
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_functions_get_node_size(
     const char *filename,
     const uint32_t *identifiers,
     int number_of_identifiers,
     uint64_t *node_size )
{
	const uint8_t *entry_data     = NULL;
	uint8_t *file_data            = NULL;
	size_t file_data_size         = 0;
	uint64_t data_identifier      = 0;
	uint64_t page_offset          = 0;
	uint64_t safe_node_size       = 0;
	uint64_t sub_nodes_identifier = 0;
	uint64_t sub_data_identifier  = 0;
	uint64_t sub_sub_identifier   = 0;
	int identifier_index          = 0;
	int result                    = 0;

	*node_size = 0;

	if( number_of_identifiers < 1 )
	{
		return( 0 );
	}
	if( pff_test_write_functions_read_file(
	     filename,
	     &file_data,
	     &file_data_size ) != 1 )
	{
		return( 0 );
	}
	/* The file offset of the root page of the descriptors index,
	 * also see [MS-PST] 2.2.2.5
	 */
	byte_stream_copy_to_uint64_little_endian(
	 &( file_data[ 224 ] ),
	 page_offset );

	result = pff_test_write_functions_get_index_entry(
	          file_data,
	          file_data_size,
	          page_offset,
	          0x81,
	          32,
	          (uint64_t) identifiers[ 0 ],
	          (uint64_t) 0xffffffffUL,
	          0,
	          &entry_data );

	if( result == 1 )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( entry_data[ 8 ] ),
		 data_identifier );

		byte_stream_copy_to_uint64_little_endian(
		 &( entry_data[ 16 ] ),
		 sub_nodes_identifier );
	}
	for( identifier_index = 1;
	     ( result == 1 ) && ( identifier_index < number_of_identifiers );
	     identifier_index++ )
	{
		result = pff_test_write_functions_get_sub_node(
		          file_data,
		          file_data_size,
		          sub_nodes_identifier,
		          identifiers[ identifier_index ],
		          0,
		          &sub_data_identifier,
		          &sub_sub_identifier );

		data_identifier      = sub_data_identifier;
		sub_nodes_identifier = sub_sub_identifier;
	}
	if( result == 1 )
	{
		result = pff_test_write_functions_get_tree_size(
		          file_data,
		          file_data_size,
		          data_identifier,
		          sub_nodes_identifier,
		          0,
		          &safe_node_size );
	}
	if( result == 1 )
	{
		*node_size = safe_node_size;
	}
	memory_free(
	 file_data );

	return( result );
}

/* Copies an ASCII string to an UTF-16 little-endian stream
 * without end-of-string character
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_functions_copy_ascii_to_utf16_stream(
     const char *string,
     uint8_t *utf16_stream,
     size_t utf16_stream_size,
     size_t *utf16_stream_data_size )
{
	size_t string_index  = 0;
	size_t string_length = 0;

	string_length = narrow_string_length(
	                 string );

	if( ( string_length * 2 ) > utf16_stream_size )
	{
		return( 0 );
	}
	for( string_index = 0;
	     string_index < string_length;
	     string_index++ )
	{
		utf16_stream[ string_index * 2 ]         = (uint8_t) string[ string_index ];
		utf16_stream[ ( string_index * 2 ) + 1 ] = 0;
	}
	*utf16_stream_data_size = string_length * 2;

	return( 1 );
}

/* Retrieves the data of a value of an item with the functions to read a file
 * Returns 1 if successful, 0 if the item has no such value or -1 on error
 */
int pff_test_write_functions_item_get_value(
     libpff_item_t *item,
     uint32_t entry_type,
     uint32_t value_type,
     uint8_t *value_data,
     size_t value_data_size,
     size_t *value_data_data_size )
{
	libpff_record_entry_t *record_entry = NULL;
	libpff_record_set_t *record_set     = NULL;
	size_t data_size                    = 0;
	int result                          = 0;

	if( libpff_item_get_record_set_by_index(
	     item,
	     0,
	     &record_set,
	     NULL ) != 1 )
	{
		return( -1 );
	}
	result = libpff_record_set_get_entry_by_type(
	          record_set,
	          entry_type,
	          value_type,
	          &record_entry,
	          0,
	          NULL );

	if( result == 1 )
	{
		if( libpff_record_entry_get_data_size(
		     record_entry,
		     &data_size,
		     NULL ) != 1 )
		{
			result = -1;
		}
		else if( data_size > value_data_size )
		{
			result = -1;
		}
		else if( ( data_size > 0 )
		      && ( libpff_record_entry_get_data(
		            record_entry,
		            value_data,
		            data_size,
		            NULL ) != 1 ) )
		{
			result = -1;
		}
		*value_data_data_size = data_size;
	}
	if( record_entry != NULL )
	{
		libpff_record_entry_free(
		 &record_entry,
		 NULL );
	}
	libpff_record_set_free(
	 &record_set,
	 NULL );

	return( result );
}

/* Determines if an item has a value with specific data
 * Returns 1 if the item has the value, 0 if not or -1 on error
 */
int pff_test_write_functions_item_has_value(
     libpff_item_t *item,
     uint32_t entry_type,
     uint32_t value_type,
     const uint8_t *value_data,
     size_t value_data_size )
{
	uint8_t data[ 8192 ];

	size_t data_size = 0;
	int result       = 0;

	result = pff_test_write_functions_item_get_value(
	          item,
	          entry_type,
	          value_type,
	          data,
	          sizeof( data ),
	          &data_size );

	if( result != 1 )
	{
		return( result );
	}
	if( ( data_size != value_data_size )
	 || ( ( data_size > 0 )
	  &&  ( memory_compare(
	         data,
	         value_data,
	         data_size ) != 0 ) ) )
	{
		return( 0 );
	}
	return( 1 );
}

