/*
 * Library write scale and limits test program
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

/* This program is not part of the automated tests: it writes files of
 * several GiB and runs for minutes. Without the environment variable
 * PFF_TEST_WRITE_STRESS it does nothing.
 *
 * Usage: PFF_TEST_WRITE_STRESS=all pff_test_write_stress [ directory ]
 *
 * The files are written to the directory, or to the current directory, and
 * are removed afterwards unless a directory was provided.
 *
 * PFF_TEST_WRITE_STRESS                     "all" (or "1"), "scale" or "limit": the tests to run
 * PFF_TEST_WRITE_STRESS_NUMBER_OF_MESSAGES  the number of messages in the large folder (1000000)
 * PFF_TEST_WRITE_STRESS_NUMBER_OF_FOLDERS   the number of folders in the folder tree (100000)
 * PFF_TEST_WRITE_STRESS_ATTACHMENT_SIZES    the sizes in bytes of the large attachments,
 *                                           separated by a comma (4187593113, which is 3.9 GiB)
 * PFF_TEST_WRITE_STRESS_FILE_SIZE           the minimum size in bytes of the file, messages with
 *                                           attachments of 32 MiB are added to reach it (0)
 * PFF_TEST_WRITE_STRESS_SKIP_READ           if set the file is not read with the library
 * PFF_TEST_WRITE_STRESS_SKIP_MEMORY         if set the peak resident set size is not compared,
 *                                           which is needed if the program is instrumented or
 *                                           if the platform does not provide it, without
 *                                           this variable the test fails on such a platform
 * PFF_TEST_PSTCHECK                         the path of pstcheck.py, to validate the files
 *
 * The data of an attachment with the seed s consists of the 64-bit little-endian
 * integers ( ( s * 0x100000001b3 ) + i ) * 0x9e3779b97f4a7c15 + s for i = 0, 1, ...
 * The large attachments have the seeds 1, 2, ... in the order of their sizes.
 */

#include <common.h>
#include <file_stream.h>
#include <memory.h>
#include <narrow_string.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_SYS_TIME_H ) && !defined( WINAPI )
#include <sys/time.h>
#endif

#include <time.h>

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_unused.h"
#include "pff_test_write_functions.h"

#include "../libpff/libpff_file.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_handle.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_node_index.h"
#include "../libpff/libpff_write_property_set.h"

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The entry type of the value that contains the index of a folder or a message or
 * the seed of the data of an attachment
 */
#define PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX			0x4001

/* The size of the buffer used to write and read data
 */
#define PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE			( 1024 * 1024 )

/* The maximum number of large attachments
 */
#define PFF_TEST_WRITE_STRESS_MAXIMUM_NUMBER_OF_ATTACHMENTS	8

/* The largest attachment that is read with the library
 * The library reads the data of a value into memory, also see MEMORY_MAXIMUM_ALLOCATION_SIZE
 */
#define PFF_TEST_WRITE_STRESS_MAXIMUM_READ_SIZE			( (size64_t) 128 * 1024 * 1024 )

/* The size of the data of an attachment of a filler message: 32 MiB
 */
#define PFF_TEST_WRITE_STRESS_FILLER_ATTACHMENT_SIZE		( (size64_t) 32 * 1024 * 1024 )

/* The size of the data of the attachment of every
 * PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL-th message of the large folder
 */
#define PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_SIZE		( (size64_t) 20000 )
#define PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL	1000

/* The number of sub folders of a group of the folder tree and
 * the interval of the folders that contain a message
 */
#define PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP			1000
#define PFF_TEST_WRITE_STRESS_FOLDER_MESSAGE_INTERVAL		100

/* The number of messages, groups and folders that are read
 */
#define PFF_TEST_WRITE_STRESS_NUMBER_OF_SAMPLES			64

/* The memory the library uses to write a file: 8 bytes per block, 20 bytes per node,
 * 1.25 KiB per folder, the buffers of the tables of the folders that are not sealed
 * and 2 MiB for the output and working buffers
 * The peak resident set size of the program, without that at the start of
 * the program, should not exceed the sum by more than 15 %
 *
 * The memory per folder is a fixed budget for a folder as this program creates it:
 * a short name, a container class and a 32-bit value
 * It does not follow the structures of the library: if a folder needs more memory
 * the expected memory usage does not grow with it
 * In addition the memory of the folders is counted from the structures of the library:
 * the folder, its property set, its properties and the data of every value, with
 * 16 bytes for each of these allocations, the result must fit the budget
 */
#define PFF_TEST_WRITE_STRESS_MEMORY_PER_BLOCK			8
#define PFF_TEST_WRITE_STRESS_MEMORY_PER_NODE			20
#define PFF_TEST_WRITE_STRESS_MEMORY_PER_FOLDER			1280
#define PFF_TEST_WRITE_STRESS_MEMORY_PER_ALLOCATION		16
#define PFF_TEST_WRITE_STRESS_MEMORY_FIXED			( 2 * 1024 * 1024 )

#define PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, expected_result ) \
	if( result != expected_result ) \
	{ \
		fprintf( stdout, "%s:%d result (%d) != %d\n", __FILE__, __LINE__, result, expected_result ); \
		if( error != NULL ) \
		{ \
			libcerror_error_backtrace_fprint( error, stdout ); \
		} \
		goto on_error; \
	} \
	PFF_TEST_ASSERT_IS_NULL( "error", error )

#define PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 )

/* The directory to keep the test files in or NULL if the test files should be removed
 */
static const char *pff_test_write_stress_output_directory = NULL;

static const uint8_t pff_test_write_stress_record_key[ 16 ] = {
	0x51, 0x62, 0x73, 0x84, 0x95, 0xa6, 0xb7, 0xc8, 0xd9, 0xea, 0xfb, 0x0c, 0x1d, 0x2e, 0x3f, 0x40 };

static uint8_t pff_test_write_stress_data_buffer[ PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE ];

static uint8_t pff_test_write_stress_read_buffer[ PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE ];

/* The measurements of a file that was written
 */
typedef struct pff_test_write_stress_measurements pff_test_write_stress_measurements_t;

struct pff_test_write_stress_measurements
{
	/* The number of blocks and nodes and folders
	 */
	uint64_t number_of_blocks;
	uint64_t number_of_nodes;
	uint64_t number_of_folders;

	/* The memory usage the library reports before the file is finalized
	 */
	size64_t index_memory_usage;
	size64_t table_memory_usage;

	/* The memory usage of the folders with their values before the file is finalized
	 */
	size64_t folders_memory_usage;

	/* The estimate of the size before the file is finalized and the size of the file
	 */
	size64_t estimated_size;
	size64_t file_size;

	/* The peak resident set size after the file was finalized
	 */
	uint64_t peak_memory_usage;

	/* Value to indicate the peak resident set size is available
	 */
	int peak_memory_usage_available;
};

/* The peak resident set size at the start of the program, 0 if not available
 */
static uint64_t pff_test_write_stress_initial_memory_usage = 0;

/* Value to indicate the peak resident set size at the start of the program is available
 */
static int pff_test_write_stress_initial_memory_usage_available = 0;

/* Fills a buffer with the data of an attachment at a specific offset
 * The data is determined by the seed
 */
void pff_test_write_stress_fill_data(
      uint8_t *data,
      size_t data_size,
      uint32_t seed,
      uint64_t data_offset )
{
	size_t data_index     = 0;
	uint64_t base_value   = 0;
	uint64_t factor       = 0;
	uint64_t value_64bit  = 0;
	uint64_t value_index  = 0;
	uint8_t byte_index    = 0;

	factor     = ( (uint64_t) 0x9e3779b9UL << 32 ) | (uint64_t) 0x7f4a7c15UL;
	base_value = (uint64_t) seed * ( ( (uint64_t) 0x100UL << 32 ) | (uint64_t) 0x000001b3UL );

	value_index = data_offset / 8;
	byte_index  = (uint8_t) ( data_offset % 8 );
	value_64bit = ( ( ( base_value + value_index ) * factor ) + seed ) >> ( 8 * byte_index );

	while( data_index < data_size )
	{
		if( byte_index == 8 )
		{
			value_index++;

			value_64bit = ( ( base_value + value_index ) * factor ) + seed;
			byte_index  = 0;
		}
		data[ data_index++ ] = (uint8_t) ( value_64bit & 0xff );

		value_64bit >>= 8;

		byte_index++;
	}
}

/* Retrieves the value of an environment variable that contains a list of
 * decimal numbers separated by a comma
 * Returns 1 if successful, 0 if the variable is not set or -1 on error
 */
int pff_test_write_stress_get_parameters(
     const char *name,
     uint64_t *values,
     int maximum_number_of_values,
     int *number_of_values )
{
	const char *string    = NULL;
	uint64_t value_64bit  = 0;
	int has_digit         = 0;
	int value_index       = 0;

	string = getenv(
	          name );

	if( ( string == NULL )
	 || ( string[ 0 ] == 0 ) )
	{
		return( 0 );
	}
	while( 1 )
	{
		if( ( *string >= '0' )
		 && ( *string <= '9' ) )
		{
			if( value_64bit > ( ( ( (uint64_t) 1 << 60 ) - 10 ) / 10 ) )
			{
				break;
			}
			value_64bit = ( value_64bit * 10 ) + (uint64_t) ( *string - '0' );
			has_digit   = 1;
		}
		else if( ( ( *string == ',' )
		       || ( *string == 0 ) )
		      && ( has_digit != 0 )
		      && ( value_index < maximum_number_of_values ) )
		{
			values[ value_index++ ] = value_64bit;

			value_64bit = 0;
			has_digit   = 0;

			if( *string == 0 )
			{
				*number_of_values = value_index;

				return( 1 );
			}
		}
		else
		{
			break;
		}
		string++;
	}
	fprintf(
	 stdout,
	 "Unsupported value of: %s\n",
	 name );

	return( -1 );
}

/* Retrieves the value of an environment variable that contains a decimal number
 * Returns 1 if successful, 0 if the variable is not set or -1 on error
 */
int pff_test_write_stress_get_parameter(
     const char *name,
     uint64_t *value_64bit )
{
	int number_of_values = 0;

	return( pff_test_write_stress_get_parameters(
	         name,
	         value_64bit,
	         1,
	         &number_of_values ) );
}

/* Determines if a test should be run
 * Returns 1 if the test should be run or 0 if not
 */
int pff_test_write_stress_is_enabled(
     const char *test_name )
{
	const char *value = NULL;

	value = getenv(
	         "PFF_TEST_WRITE_STRESS" );

	if( ( value == NULL )
	 || ( value[ 0 ] == 0 ) )
	{
		return( 0 );
	}
	if( ( narrow_string_compare(
	       value,
	       "1",
	       2 ) == 0 )
	 || ( narrow_string_compare(
	       value,
	       "all",
	       4 ) == 0 )
	 || ( narrow_string_compare(
	       value,
	       test_name,
	       narrow_string_length(
	        test_name ) + 1 ) == 0 ) )
	{
		return( 1 );
	}
	return( 0 );
}

/* Retrieves the peak resident set size of the program
 * Returns 1 if successful or 0 if not available
 */
int pff_test_write_stress_get_peak_memory_usage(
     uint64_t *peak_memory_usage )
{
	char line[ 256 ];

	FILE *file_stream = NULL;
	size_t line_index = 0;
	uint64_t value    = 0;
	int result        = 0;

	file_stream = file_stream_open(
	               "/proc/self/status",
	               "r" );

	if( file_stream == NULL )
	{
		return( 0 );
	}
	while( fgets(
	        line,
	        sizeof( line ),
	        file_stream ) != NULL )
	{
		if( narrow_string_compare(
		     line,
		     "VmHWM:",
		     6 ) != 0 )
		{
			continue;
		}
		line_index = 6;

		while( ( line[ line_index ] == ' ' )
		    || ( line[ line_index ] == '\t' ) )
		{
			line_index++;
		}
		while( ( line[ line_index ] >= '0' )
		    && ( line[ line_index ] <= '9' ) )
		{
			value = ( value * 10 ) + (uint64_t) ( line[ line_index ] - '0' );

			line_index++;
		}
		*peak_memory_usage = value * 1024;

		result = 1;

		break;
	}
	file_stream_close(
	 file_stream );

	return( result );
}

/* Prints the memory usage the library reports and the peak resident set size
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_print_memory_usage(
     libpff_file_t *file,
     const char *description )
{
	libcerror_error_t *error    = NULL;
	size64_t index_memory_usage = 0;
	size64_t table_memory_usage = 0;
	uint64_t peak_memory_usage  = 0;
	int result                  = 0;

	result = libpff_file_get_write_memory_usage(
	          file,
	          &index_memory_usage,
	          &table_memory_usage,
	          &error );

	if( result != 1 )
	{
		libcerror_error_free(
		 &error );

		return( 0 );
	}
	pff_test_write_stress_get_peak_memory_usage(
	 &peak_memory_usage );

	fprintf(
	 stdout,
	 "memory usage %s: index %" PRIu64 " bytes, tables %" PRIu64 " bytes, peak resident set size: %" PRIu64 " bytes\n",
	 description,
	 (uint64_t) index_memory_usage,
	 (uint64_t) table_memory_usage,
	 peak_memory_usage );

	return( 1 );
}

/* Retrieves the current time in seconds
 */
double pff_test_write_stress_get_time(
        void )
{
#if defined( HAVE_SYS_TIME_H ) && !defined( WINAPI )
	struct timeval time_value;

	if( gettimeofday(
	     &time_value,
	     NULL ) == 0 )
	{
		return( (double) time_value.tv_sec + ( (double) time_value.tv_usec / 1000000.0 ) );
	}
#endif
	return( (double) time(
	                  NULL ) );
}

/* Retrieves the size of a file
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_get_file_size(
     const char *filename,
     size64_t *file_size )
{
	libbfio_handle_t *file_io_handle = NULL;
	libcerror_error_t *error         = NULL;
	int result                       = 0;

	result = libbfio_file_initialize(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libbfio_file_set_name(
	          file_io_handle,
	          filename,
	          narrow_string_length(
	           filename ),
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libbfio_handle_open(
	          file_io_handle,
	          LIBBFIO_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libbfio_handle_get_size(
	          file_io_handle,
	          file_size,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libbfio_handle_close(
	          file_io_handle,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 0 )

	result = libbfio_handle_free(
	          &file_io_handle,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &file_io_handle,
		 NULL );
	}
	return( 0 );
}

/* Retrieves the number of blocks that were written and not deleted
 */
uint64_t pff_test_write_stress_get_number_of_blocks(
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
int pff_test_write_stress_set_integer_32bit(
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

/* Sets a string value that consists of a name and a number
 * Returns the result of libpff_write_item_set_entry_value_utf8_string
 */
int pff_test_write_stress_set_string(
     libpff_write_item_t *write_item,
     uint32_t entry_type,
     const char *name,
     uint32_t number,
     libcerror_error_t **error )
{
	char string[ 128 ];

	int print_count = 0;

	print_count = narrow_string_snprintf(
	               string,
	               sizeof( string ),
	               "%s %" PRIu32 "",
	               name,
	               number );

	if( ( print_count <= 0 )
	 || ( (size_t) print_count >= sizeof( string ) ) )
	{
		return( -1 );
	}
	return( libpff_write_item_set_entry_value_utf8_string(
	         write_item,
	         entry_type,
	         (uint8_t *) string,
	         (size_t) print_count,
	         error ) );
}

/* Creates a file
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_create_file(
     const char *name,
     char *filename,
     size_t filename_size,
     libpff_file_t **file )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = pff_test_write_functions_get_filename(
	          filename,
	          filename_size,
	          pff_test_write_stress_output_directory,
	          name );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_file_initialize(
	          file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          *file,
	          filename,
	          LIBPFF_OPEN_WRITE,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_set_record_key(
	          *file,
	          pff_test_write_stress_record_key,
	          16,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Adds a sub folder with an index and a name to a folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_add_folder(
     libpff_write_item_t *parent_folder,
     const char *name,
     uint32_t folder_index,
     libpff_write_item_t **folder )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_write_folder_add_sub_folder(
	          parent_folder,
	          folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_string(
	          *folder,
	          0x3001,
	          name,
	          folder_index,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *folder,
	          0x3613,
	          (uint8_t *) "IPF.Note",
	          8,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          *folder,
	          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
	          folder_index,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	if( *folder != NULL )
	{
		libpff_write_item_free(
		 folder,
		 NULL );
	}
	return( 0 );
}

/* Adds a sub folder of the IPM sub tree and retrieves its identifier
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_add_top_folder(
     libpff_file_t *file,
     const char *name,
     uint32_t folder_index,
     libpff_write_item_t **folder,
     uint32_t *folder_identifier )
{
	libcerror_error_t *error         = NULL;
	libpff_write_item_t *ipm_subtree = NULL;
	int result                       = 0;

	result = libpff_file_get_write_folder(
	          file,
	          LIBPFF_WRITE_FOLDER_TYPE_IPM_SUBTREE,
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_add_folder(
	          ipm_subtree,
	          name,
	          folder_index,
	          folder );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &ipm_subtree,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_get_identifier(
	          *folder,
	          folder_identifier,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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

/* Adds a message with an index, a message class, flags, a subject,
 * a sender name, a delivery time and a body to a folder
 * The message is not committed
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_add_message(
     libpff_write_item_t *folder,
     uint32_t message_index,
     libpff_write_item_t **message )
{
	char string[ 64 ];
	uint8_t value_data[ 8 ];

	libcerror_error_t *error = NULL;
	uint64_t filetime        = 0;
	int print_count          = 0;
	int result               = 0;

	result = libpff_write_folder_can_add_message(
	          folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_folder_add_message(
	          folder,
	          message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          *message,
	          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
	          message_index,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *message,
	          0x001a,
	          (uint8_t *) "IPM.Note",
	          8,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          *message,
	          0x0e07,
	          message_index % 2,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	/* The subject starts with the marker of a subject without prefix
	 */
	print_count = narrow_string_snprintf(
	               string,
	               sizeof( string ),
	               "\x01\x01Message %" PRIu32 "",
	               message_index );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	result = libpff_write_item_set_entry_value_utf8_string(
	          *message,
	          0x0037,
	          (uint8_t *) string,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_string(
	          *message,
	          0x0042,
	          "Sender",
	          message_index % 1000,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	/* 2020-01-01 00:00:00 UTC and a minute per message
	 */
	filetime = ( ( (uint64_t) 0x01d5c036UL << 32 ) | (uint64_t) 0x69050000UL )
	         + ( (uint64_t) message_index * 600000000UL );

	value_data[ 0 ] = (uint8_t) ( filetime & 0xff );
	value_data[ 1 ] = (uint8_t) ( ( filetime >> 8 ) & 0xff );
	value_data[ 2 ] = (uint8_t) ( ( filetime >> 16 ) & 0xff );
	value_data[ 3 ] = (uint8_t) ( ( filetime >> 24 ) & 0xff );
	value_data[ 4 ] = (uint8_t) ( ( filetime >> 32 ) & 0xff );
	value_data[ 5 ] = (uint8_t) ( ( filetime >> 40 ) & 0xff );
	value_data[ 6 ] = (uint8_t) ( ( filetime >> 48 ) & 0xff );
	value_data[ 7 ] = (uint8_t) ( ( filetime >> 56 ) & 0xff );

	result = libpff_write_item_set_entry_value(
	          *message,
	          0x0e06,
	          LIBPFF_VALUE_TYPE_FILETIME,
	          value_data,
	          8,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_string(
	          *message,
	          0x1000,
	          "The body of message",
	          message_index,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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

/* Adds a recipient to a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_add_recipient(
     libpff_write_item_t *message,
     uint32_t recipient_index )
{
	libcerror_error_t *error       = NULL;
	libpff_write_item_t *recipient = NULL;
	int result                     = 0;

	result = libpff_write_message_add_recipient(
	          message,
	          &recipient,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_string(
	          recipient,
	          0x3001,
	          "Recipient",
	          recipient_index,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          recipient,
	          0x0c15,
	          1,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          recipient,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &recipient,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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

/* Writes data to the entry value stream of a write item
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_write_stream_data(
     libpff_write_item_t *write_item,
     uint32_t seed,
     size64_t data_size )
{
	libcerror_error_t *error = NULL;
	size64_t data_offset     = 0;
	size_t write_size        = 0;
	ssize_t write_count      = 0;

	while( data_offset < data_size )
	{
		write_size = PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE;

		if( (size64_t) write_size > ( data_size - data_offset ) )
		{
			write_size = (size_t) ( data_size - data_offset );
		}
		pff_test_write_stress_fill_data(
		 pff_test_write_stress_data_buffer,
		 write_size,
		 seed,
		 data_offset );

		write_count = libpff_write_item_write_entry_value_buffer(
		               write_item,
		               pff_test_write_stress_data_buffer,
		               write_size,
		               &error );

		if( write_count != (ssize_t) write_size )
		{
			fprintf(
			 stdout,
			 "%s:%d unable to write data at offset: %" PRIu64 "\n",
			 __FILE__,
			 __LINE__,
			 (uint64_t) data_offset );

			if( error != NULL )
			{
				libcerror_error_backtrace_fprint(
				 error,
				 stdout );
			}
			goto on_error;
		}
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

/* Adds an attachment with its seed and a filename to a message and
 * opens the stream of its data
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_add_attachment(
     libpff_write_item_t *message,
     uint32_t seed,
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

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          *attachment,
	          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
	          seed,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          *attachment,
	          0x3707,
	          (uint8_t *) name,
	          (size_t) print_count,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          *attachment,
	          0x3705,
	          1,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_open_entry_value_stream(
	          *attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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

/* Closes the stream of the data of an attachment, commits and frees the attachment
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_commit_attachment(
     libpff_write_item_t **attachment )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_write_item_close_entry_value_stream(
	          *attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          *attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Adds an attachment with data to a message, commits and frees it
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_add_committed_attachment(
     libpff_write_item_t *message,
     uint32_t seed,
     size64_t data_size )
{
	libpff_write_item_t *attachment = NULL;
	int result                      = 0;

	result = pff_test_write_stress_add_attachment(
	          message,
	          seed,
	          &attachment );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_stream_data(
	          attachment,
	          seed,
	          data_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_commit_attachment(
	          &attachment );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	return( 1 );

on_error:
	if( attachment != NULL )
	{
		libpff_write_item_free(
		 &attachment,
		 NULL );
	}
	return( 0 );
}

/* Commits and frees a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_commit_message(
     libpff_write_item_t **message )
{
	libcerror_error_t *error = NULL;
	int result               = 0;

	result = libpff_write_item_commit(
	          *message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Finalizes, closes and frees a file, measures and validates it
 * The validator arguments are those of pff_test_write_functions_run_validator
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_close_file(
     libpff_file_t **file,
     const char *filename,
     const char *validator_arguments,
     pff_test_write_stress_measurements_t *measurements )
{
	libcerror_error_t *error            = NULL;
	libpff_write_handle_t *write_handle = NULL;
	size64_t finalized_size             = 0;
	size64_t memory_usage               = 0;
	double start_time                   = 0.0;
	int folder_index                    = 0;
	int number_of_allocations           = 0;
	int property_index                  = 0;
	int result                          = 0;

	result = libpff_file_get_write_memory_usage(
	          *file,
	          &( measurements->index_memory_usage ),
	          &( measurements->table_memory_usage ),
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	write_handle = ( (libpff_internal_file_t *) *file )->write_handle;

	measurements->folders_memory_usage = (size64_t) write_handle->folders_capacity * sizeof( libpff_write_folder_builder_t * );

	for( folder_index = 0;
	     folder_index < write_handle->number_of_folders;
	     folder_index++ )
	{
		result = libpff_write_property_set_get_memory_usage(
		          write_handle->folders[ folder_index ]->property_set,
		          &memory_usage,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		measurements->folders_memory_usage += sizeof( libpff_write_folder_builder_t ) + memory_usage;

		number_of_allocations = 3;

		for( property_index = 0;
		     property_index < write_handle->folders[ folder_index ]->property_set->number_of_properties;
		     property_index++ )
		{
			if( write_handle->folders[ folder_index ]->property_set->properties[ property_index ].value_data != NULL )
			{
				number_of_allocations++;
			}
		}
		measurements->folders_memory_usage += number_of_allocations * PFF_TEST_WRITE_STRESS_MEMORY_PER_ALLOCATION;
	}

	result = libpff_file_get_write_size(
	          *file,
	          &( measurements->estimated_size ),
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	start_time = pff_test_write_stress_get_time();

	result = libpff_file_write_finalize(
	          *file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	fprintf(
	 stdout,
	 "finalize: %.1f s\n",
	 pff_test_write_stress_get_time() - start_time );

	measurements->number_of_blocks = write_handle->ndb->block_index->number_of_entries
	                               - write_handle->ndb->block_index->number_of_deleted_entries;

	measurements->number_of_folders = (uint64_t) write_handle->number_of_folders;

	result = libpff_write_node_index_get_number_of_entries(
	          write_handle->ndb->node_index,
	          &( measurements->number_of_nodes ),
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_write_size(
	          *file,
	          &finalized_size,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          *file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 0 )

	measurements->peak_memory_usage = 0;

	measurements->peak_memory_usage_available = pff_test_write_stress_get_peak_memory_usage(
	                                             &( measurements->peak_memory_usage ) );

	result = libpff_file_free(
	          file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_get_file_size(
	          filename,
	          &( measurements->file_size ) );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	fprintf(
	 stdout,
	 "file size: %" PRIu64 " bytes, estimate before finalize: %" PRIu64 " bytes (%+.3f %%)\n",
	 (uint64_t) measurements->file_size,
	 (uint64_t) measurements->estimated_size,
	 ( ( (double) measurements->estimated_size - (double) measurements->file_size ) * 100.0 ) / (double) measurements->file_size );

	/* The size of a finalized file is exact
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "finalized_size",
	 (uint64_t) finalized_size,
	 (uint64_t) measurements->file_size );

	/* The estimate is not smaller than the size of the file and not more than 2 % larger
	 */
	if( ( measurements->estimated_size < measurements->file_size )
	 || ( ( measurements->estimated_size - measurements->file_size ) > ( measurements->file_size / 50 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d estimated_size is out of bounds\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}
	start_time = pff_test_write_stress_get_time();

	result = pff_test_write_functions_run_validator(
	          filename,
	          validator_arguments );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	fprintf(
	 stdout,
	 "validate: %.1f s\n",
	 pff_test_write_stress_get_time() - start_time );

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
int pff_test_write_stress_get_integer_32bit(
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
		*value_32bit = ( (uint32_t) value_data[ 3 ] << 24 )
		             | ( (uint32_t) value_data[ 2 ] << 16 )
		             | ( (uint32_t) value_data[ 1 ] << 8 )
		             | value_data[ 0 ];
	}
	return( result );
}

/* Compares a string value of an item with a name and a number
 * Returns 1 if equal or 0 if not
 */
int pff_test_write_stress_compare_string(
     libpff_item_t *item,
     uint32_t entry_type,
     const char *name,
     uint32_t number )
{
	char string[ 128 ];
	uint8_t utf16_stream[ 256 ];

	size_t utf16_stream_size = 0;
	int print_count          = 0;
	int result               = 0;

	print_count = narrow_string_snprintf(
	               string,
	               sizeof( string ),
	               "%s %" PRIu32 "",
	               name,
	               number );

	if( ( print_count <= 0 )
	 || ( (size_t) print_count >= sizeof( string ) ) )
	{
		return( 0 );
	}
	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          string,
	          utf16_stream,
	          sizeof( utf16_stream ),
	          &utf16_stream_size );

	if( result != 1 )
	{
		return( 0 );
	}
	result = pff_test_write_functions_item_has_value(
	          item,
	          entry_type,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          utf16_stream,
	          utf16_stream_size );

	if( result != 1 )
	{
		fprintf(
		 stdout,
		 "%s:%d mismatch in value: 0x%04" PRIx32 " expected: %s\n",
		 __FILE__,
		 __LINE__,
		 entry_type,
		 string );

		return( 0 );
	}
	return( 1 );
}

/* Reads an attachment and compares its seed, its attachment size and its data
 * The library reads the values of an item into memory and does not read a value
 * of more than PFF_TEST_WRITE_STRESS_MAXIMUM_READ_SIZE, hence an attachment
 * with more data is not read
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_read_attachment(
     libpff_item_t *message,
     int attachment_index,
     uint32_t expected_seed,
     size64_t expected_data_size )
{
	libcerror_error_t *error  = NULL;
	libpff_item_t *attachment = NULL;
	size64_t data_offset      = 0;
	size64_t data_size        = 0;
	size_t read_size          = 0;
	ssize_t read_count        = 0;
	uint32_t value_32bit      = 0;
	int attachment_type       = 0;
	int result                = 0;

	if( expected_data_size > PFF_TEST_WRITE_STRESS_MAXIMUM_READ_SIZE )
	{
		return( 1 );
	}
	result = libpff_message_get_attachment(
	          message,
	          attachment_index,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_get_integer_32bit(
	          attachment,
	          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "seed",
	 value_32bit,
	 expected_seed );

	result = libpff_attachment_get_type(
	          attachment,
	          &attachment_type,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "attachment_type",
	 attachment_type,
	 LIBPFF_ATTACHMENT_TYPE_DATA );

	/* The attachment size is the size of the values of the attachment
	 */
	result = pff_test_write_stress_get_integer_32bit(
	          attachment,
	          0x0e20,
	          &value_32bit );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	if( ( (size64_t) value_32bit < expected_data_size )
	 || ( (size64_t) value_32bit > ( expected_data_size + 1024 ) ) )
	{
		fprintf(
		 stdout,
		 "%s:%d attachment_size (%" PRIu32 ") is out of bounds\n",
		 __FILE__,
		 __LINE__,
		 value_32bit );

		goto on_error;
	}
	result = libpff_attachment_get_data_size(
	          attachment,
	          &data_size,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "data_size",
	 (uint64_t) data_size,
	 (uint64_t) expected_data_size );

	while( data_offset < data_size )
	{
		read_size = PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE;

		if( (size64_t) read_size > ( data_size - data_offset ) )
		{
			read_size = (size_t) ( data_size - data_offset );
		}
		read_count = libpff_attachment_data_read_buffer(
		              attachment,
		              pff_test_write_stress_read_buffer,
		              read_size,
		              &error );

		PFF_TEST_ASSERT_EQUAL_SSIZE(
		 "read_count",
		 read_count,
		 (ssize_t) read_size );

		PFF_TEST_ASSERT_IS_NULL(
		 "error",
		 error );

		pff_test_write_stress_fill_data(
		 pff_test_write_stress_data_buffer,
		 read_size,
		 expected_seed,
		 data_offset );

		result = memory_compare(
		          pff_test_write_stress_read_buffer,
		          pff_test_write_stress_data_buffer,
		          read_size );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 0 );

		data_offset += read_size;
	}
	result = libpff_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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
	return( 0 );
}

/* Reads a message and compares its index, its subject, its body and
 * the number of its recipients and attachments
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_read_message(
     libpff_item_t *message,
     uint32_t expected_message_index,
     int expected_number_of_recipients,
     int expected_number_of_attachments )
{
	char string[ 64 ];
	uint8_t utf16_stream[ 128 ];

	libcerror_error_t *error  = NULL;
	libpff_item_t *recipients = NULL;
	size_t utf16_stream_size  = 0;
	uint32_t value_32bit      = 0;
	int number_of_attachments = 0;
	int number_of_recipients  = 0;
	int print_count           = 0;
	int result                = 0;

	result = pff_test_write_stress_get_integer_32bit(
	          message,
	          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
	          &value_32bit );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "message_index",
	 value_32bit,
	 expected_message_index );

	print_count = narrow_string_snprintf(
	               string,
	               sizeof( string ),
	               "\x01\x01Message %" PRIu32 "",
	               expected_message_index );

	PFF_TEST_ASSERT_GREATER_THAN_INT(
	 "print_count",
	 print_count,
	 0 );

	result = pff_test_write_functions_copy_ascii_to_utf16_stream(
	          string,
	          utf16_stream,
	          sizeof( utf16_stream ),
	          &utf16_stream_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_functions_item_has_value(
	          message,
	          0x0037,
	          LIBPFF_VALUE_TYPE_STRING_UNICODE,
	          utf16_stream,
	          utf16_stream_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_compare_string(
	          message,
	          0x1000,
	          "The body of message",
	          expected_message_index );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_message_get_recipients(
	          message,
	          &recipients,
	          &error );

	/* A message without recipients has a recipients table without rows
	 */
	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_item_get_number_of_record_sets(
	          recipients,
	          &number_of_recipients,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_recipients",
	 number_of_recipients,
	 expected_number_of_recipients );

	result = libpff_item_free(
	          &recipients,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
	result = libpff_message_get_number_of_attachments(
	          message,
	          &number_of_attachments,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_attachments",
	 number_of_attachments,
	 expected_number_of_attachments );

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
	return( 0 );
}

/* Writes data to the entry value stream of a write item that is refused
 * since the size of the value would exceed the maximum
 * Returns 1 if the data was refused or 0 if not
 */
int pff_test_write_stress_write_refused_data(
     libpff_write_item_t *write_item,
     size_t data_size )
{
	libcerror_error_t *error = NULL;
	ssize_t write_count      = 0;
	int result               = 0;

	write_count = libpff_write_item_write_entry_value_buffer(
	               write_item,
	               pff_test_write_stress_data_buffer,
	               data_size,
	               &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "write_count",
	 write_count,
	 (ssize_t) -1 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "error",
	 error );

	result = libcerror_error_matches(
	          error,
	          LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
	          LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM );

	if( result == 0 )
	{
		libcerror_error_backtrace_fprint(
		 error,
		 stdout );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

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

/* Tests the limit of the size of a value: 4 GiB - 1
 * A stream accepts 4 GiB - 1 bytes. More data is refused and the stream
 * is discarded, after which the item can be given other data or can be freed.
 * Nothing of a discarded stream or of an item that was freed remains in
 * the file. A value of 4 GiB is refused.
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_value_limit(
     void )
{
	char filename[ 1024 ];
	pff_test_write_stress_measurements_t measurements;

	libcerror_error_t *error        = NULL;
	libpff_file_t *file             = NULL;
	libpff_item_t *read_folder      = NULL;
	libpff_item_t *read_message     = NULL;
	libpff_write_item_t *attachment = NULL;
	libpff_write_item_t *folder     = NULL;
	libpff_write_item_t *message    = NULL;
	uint8_t *value_data             = NULL;
	size64_t maximum_data_size      = 0;
	uint64_t number_of_blocks       = 0;
	double start_time               = 0.0;
	uint32_t folder_identifier      = 0;
	int number_of_messages          = 0;
	int result                      = 0;

	filename[ 0 ] = 0;

	if( pff_test_write_stress_is_enabled(
	     "limit" ) == 0 )
	{
		return( 1 );
	}
	maximum_data_size = (size64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE;
	start_time        = pff_test_write_stress_get_time();

	result = pff_test_write_stress_create_file(
	          "pff_test_write_stress.value_limit.pst",
	          filename,
	          sizeof( filename ),
	          &file );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_add_top_folder(
	          file,
	          "Limits",
	          0,
	          &folder,
	          &folder_identifier );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	/* Message 0: an attachment with data of the maximum size
	 */
	result = pff_test_write_stress_add_message(
	          folder,
	          0,
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_add_committed_attachment(
	          message,
	          1,
	          maximum_data_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_add_committed_attachment(
	          message,
	          2,
	          1000 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_commit_message(
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	/* Message 1: an attachment of which the data exceeds the maximum size
	 * The write is refused and the stream is discarded: nothing of it remains in
	 * the file. The attachment has no data and can be given other data.
	 */
	result = pff_test_write_stress_add_message(
	          folder,
	          1,
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	number_of_blocks = pff_test_write_stress_get_number_of_blocks(
	                    file );

	result = pff_test_write_stress_add_attachment(
	          message,
	          3,
	          &attachment );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_stream_data(
	          attachment,
	          3,
	          maximum_data_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_refused_data(
	          attachment,
	          1 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_blocks",
	 pff_test_write_stress_get_number_of_blocks(
	  file ),
	 number_of_blocks );

	result = libpff_write_item_close_entry_value_stream(
	          attachment,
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

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_write_stream_data(
	          attachment,
	          3,
	          100000 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_commit_attachment(
	          &attachment );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	/* An attachment of which the object data exceeds the maximum size by
	 * less than the size of a write, the attachment is freed
	 */
	number_of_blocks = pff_test_write_stress_get_number_of_blocks(
	                    file );

	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_open_entry_value_stream(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_OBJECT,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_write_stream_data(
	          attachment,
	          4,
	          maximum_data_size - ( PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE / 2 ) );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_refused_data(
	          attachment,
	          PFF_TEST_WRITE_STRESS_DATA_BUFFER_SIZE );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_blocks",
	 pff_test_write_stress_get_number_of_blocks(
	  file ),
	 number_of_blocks );

	result = pff_test_write_stress_commit_message(
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	/* Message 2: a value of the message that exceeds the maximum size,
	 * the message is freed and nothing of it remains in the file
	 */
	number_of_blocks = pff_test_write_stress_get_number_of_blocks(
	                    file );

	result = pff_test_write_stress_add_message(
	          folder,
	          2,
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_write_item_open_entry_value_stream(
	          message,
	          0x1013,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_write_stream_data(
	          message,
	          5,
	          maximum_data_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_refused_data(
	          message,
	          1 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "number_of_blocks",
	 pff_test_write_stress_get_number_of_blocks(
	  file ),
	 number_of_blocks );

	/* Message 3: a value of 4 GiB is refused, which requires a size_t of 64 bits
	 * The data is not accessed, hence the memory is not initialized
	 */
	result = pff_test_write_stress_add_message(
	          folder,
	          3,
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_write_message_add_attachment(
	          message,
	          &attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_set_integer_32bit(
	          attachment,
	          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
	          6,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          attachment,
	          0x3704,
	          (uint8_t *) "attachment6.bin",
	          15,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_set_entry_value_utf8_string(
	          attachment,
	          0x3707,
	          (uint8_t *) "attachment6.bin",
	          15,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	if( (size64_t) ( (size_t) -1 ) > maximum_data_size )
	{
		value_data = (uint8_t *) malloc(
		                          (size_t) ( maximum_data_size + 1 ) );
	}
	if( value_data != NULL )
	{
		result = libpff_write_item_set_entry_value(
		          attachment,
		          0x3701,
		          LIBPFF_VALUE_TYPE_BINARY_DATA,
		          value_data,
		          (size_t) ( maximum_data_size + 1 ),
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

		result = libpff_write_item_set_entry_value(
		          message,
		          0x1013,
		          LIBPFF_VALUE_TYPE_BINARY_DATA,
		          value_data,
		          (size_t) ( maximum_data_size + 1 ),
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

		free(
		 value_data );

		value_data = NULL;
	}
	pff_test_write_stress_fill_data(
	 pff_test_write_stress_data_buffer,
	 5000,
	 6,
	 0 );

	result = libpff_write_item_set_entry_value(
	          attachment,
	          0x3701,
	          LIBPFF_VALUE_TYPE_BINARY_DATA,
	          pff_test_write_stress_data_buffer,
	          5000,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_commit(
	          attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_write_item_free(
	          &attachment,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_commit_message(
	          &message );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	fprintf(
	 stdout,
	 "write: %.1f s\n",
	 pff_test_write_stress_get_time() - start_time );

	result = pff_test_write_stress_close_file(
	          &file,
	          filename,
	          "",
	          &measurements );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	/* Read the file
	 */
	result = libpff_file_initialize(
	          &file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_open(
	          file,
	          filename,
	          LIBPFF_OPEN_READ,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_number_of_sub_messages(
	          read_folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 3 );

	/* Message 0
	 */
	result = libpff_folder_get_sub_message(
	          read_folder,
	          0,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_read_message(
	          read_message,
	          0,
	          0,
	          2 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_read_attachment(
	          read_message,
	          0,
	          1,
	          maximum_data_size );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_read_attachment(
	          read_message,
	          1,
	          2,
	          1000 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	/* Message 1
	 */
	result = libpff_folder_get_sub_message(
	          read_folder,
	          1,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_read_message(
	          read_message,
	          1,
	          0,
	          1 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_read_attachment(
	          read_message,
	          0,
	          3,
	          100000 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	/* Message 3
	 */
	result = libpff_folder_get_sub_message(
	          read_folder,
	          2,
	          &read_message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_read_message(
	          read_message,
	          3,
	          0,
	          1 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_read_attachment(
	          read_message,
	          0,
	          6,
	          5000 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_item_free(
	          &read_message,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_item_free(
	          &read_folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_file_close(
	          file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 0 )

	result = libpff_file_free(
	          &file,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	if( pff_test_write_stress_output_directory == NULL )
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
	if( value_data != NULL )
	{
		free(
		 value_data );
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
	if( ( filename[ 0 ] != 0 )
	 && ( pff_test_write_stress_output_directory == NULL ) )
	{
		remove(
		 filename );
	}
	return( 0 );
}

/* Writes the large folder: a folder with a number of messages
 * Every PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL-th message has
 * a recipient and an attachment
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_write_large_folder(
     libpff_file_t *file,
     uint32_t number_of_messages,
     uint32_t *folder_identifier )
{
	libcerror_error_t *error     = NULL;
	libpff_write_item_t *folder  = NULL;
	libpff_write_item_t *message = NULL;
	double start_time            = 0.0;
	double write_time            = 0.0;
	uint32_t message_index       = 0;
	int result                   = 0;

	start_time = pff_test_write_stress_get_time();

	result = pff_test_write_stress_add_top_folder(
	          file,
	          "Large folder",
	          0,
	          &folder,
	          folder_identifier );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	for( message_index = 0;
	     message_index < number_of_messages;
	     message_index++ )
	{
		result = pff_test_write_stress_add_message(
		          folder,
		          message_index,
		          &message );

		if( result != 1 )
		{
			fprintf(
			 stdout,
			 "%s:%d unable to add message: %" PRIu32 "\n",
			 __FILE__,
			 __LINE__,
			 message_index );

			goto on_error;
		}
		if( ( message_index % PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL ) == 0 )
		{
			result = pff_test_write_stress_add_recipient(
			          message,
			          message_index );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

			result = pff_test_write_stress_add_committed_attachment(
			          message,
			          message_index,
			          PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_SIZE );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )
		}
		result = pff_test_write_stress_commit_message(
		          &message );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )
	}
	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	write_time = pff_test_write_stress_get_time() - start_time;

	fprintf(
	 stdout,
	 "large folder: %" PRIu32 " messages in %.1f s (%.0f messages/s)\n",
	 number_of_messages,
	 write_time,
	 ( write_time > 0.0 ) ? (double) number_of_messages / write_time : 0.0 );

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
	return( 0 );
}

/* Writes the folder tree: a folder with groups of at most
 * PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP - 1 sub folders
 * The number of folders includes the folder itself and the groups
 * Every PFF_TEST_WRITE_STRESS_FOLDER_MESSAGE_INTERVAL-th folder contains a message
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_write_folder_tree(
     libpff_file_t *file,
     uint32_t number_of_folders,
     uint32_t *folder_identifier )
{
	libcerror_error_t *error          = NULL;
	libpff_write_item_t *folder       = NULL;
	libpff_write_item_t *group_folder = NULL;
	libpff_write_item_t *message      = NULL;
	libpff_write_item_t *top_folder   = NULL;
	double start_time                 = 0.0;
	double write_time                 = 0.0;
	uint32_t folder_index             = 0;
	int result                        = 0;

	start_time = pff_test_write_stress_get_time();

	result = pff_test_write_stress_add_top_folder(
	          file,
	          "Folders",
	          0,
	          &top_folder,
	          folder_identifier );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	for( folder_index = 1;
	     folder_index < number_of_folders;
	     folder_index++ )
	{
		if( ( ( folder_index - 1 ) % PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP ) == 0 )
		{
			if( group_folder != NULL )
			{
				result = libpff_write_item_free(
				          &group_folder,
				          &error );

				PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
			}
			result = pff_test_write_stress_add_folder(
			          top_folder,
			          "Group",
			          folder_index,
			          &group_folder );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

			continue;
		}
		result = pff_test_write_stress_add_folder(
		          group_folder,
		          "Folder",
		          folder_index,
		          &folder );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		if( ( folder_index % PFF_TEST_WRITE_STRESS_FOLDER_MESSAGE_INTERVAL ) == 0 )
		{
			result = pff_test_write_stress_add_message(
			          folder,
			          folder_index,
			          &message );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

			result = pff_test_write_stress_commit_message(
			          &message );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )
		}
		result = libpff_write_item_free(
		          &folder,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
	}
	if( group_folder != NULL )
	{
		result = libpff_write_item_free(
		          &group_folder,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
	}
	result = libpff_write_item_free(
	          &top_folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	write_time = pff_test_write_stress_get_time() - start_time;

	fprintf(
	 stdout,
	 "folder tree: %" PRIu32 " folders in %.1f s\n",
	 number_of_folders,
	 write_time );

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
	if( group_folder != NULL )
	{
		libpff_write_item_free(
		 &group_folder,
		 NULL );
	}
	if( top_folder != NULL )
	{
		libpff_write_item_free(
		 &top_folder,
		 NULL );
	}
	return( 0 );
}

/* Writes a folder with messages with attachments
 * If attachment sizes are provided every message has an attachment of
 * that size with the seeds 1, 2, ... and a small attachment, otherwise
 * messages with an attachment of PFF_TEST_WRITE_STRESS_FILLER_ATTACHMENT_SIZE
 * are added until the size of the file will be the minimum or more
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_write_attachments_folder(
     libpff_file_t *file,
     const char *name,
     const uint64_t *attachment_sizes,
     int number_of_attachment_sizes,
     size64_t minimum_file_size,
     uint32_t *folder_identifier,
     uint32_t *number_of_messages )
{
	libcerror_error_t *error     = NULL;
	libpff_write_item_t *folder  = NULL;
	libpff_write_item_t *message = NULL;
	size64_t attachment_size     = 0;
	size64_t data_size           = 0;
	size64_t file_size           = 0;
	double start_time            = 0.0;
	double write_time            = 0.0;
	uint32_t message_index       = 0;
	int result                   = 0;

	start_time = pff_test_write_stress_get_time();

	result = pff_test_write_stress_add_top_folder(
	          file,
	          name,
	          0,
	          &folder,
	          folder_identifier );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	while( 1 )
	{
		if( attachment_sizes != NULL )
		{
			if( message_index >= (uint32_t) number_of_attachment_sizes )
			{
				break;
			}
			attachment_size = (size64_t) attachment_sizes[ message_index ];
		}
		else
		{
			result = libpff_file_get_write_size(
			          file,
			          &file_size,
			          &error );

			PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

			/* The estimate is at most 2 % larger than the size of the file
			 */
			if( ( file_size - ( file_size / 50 ) ) >= minimum_file_size )
			{
				break;
			}
			attachment_size = PFF_TEST_WRITE_STRESS_FILLER_ATTACHMENT_SIZE;
		}
		result = pff_test_write_stress_add_message(
		          folder,
		          message_index,
		          &message );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = pff_test_write_stress_add_recipient(
		          message,
		          message_index );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = pff_test_write_stress_add_committed_attachment(
		          message,
		          message_index + 1,
		          attachment_size );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		if( attachment_sizes != NULL )
		{
			result = pff_test_write_stress_add_committed_attachment(
			          message,
			          message_index + 1001,
			          1000 );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )
		}
		result = pff_test_write_stress_commit_message(
		          &message );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		data_size += attachment_size;

		message_index++;
	}
	result = libpff_write_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	write_time = pff_test_write_stress_get_time() - start_time;

	fprintf(
	 stdout,
	 "%s: %" PRIu32 " messages with %" PRIu64 " bytes of attachment data in %.1f s (%.1f MiB/s)\n",
	 name,
	 message_index,
	 (uint64_t) data_size,
	 write_time,
	 ( write_time > 0.0 ) ? ( (double) data_size / 1048576.0 ) / write_time : 0.0 );

	*number_of_messages = message_index;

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
	return( 0 );
}

/* Reads a sample of the messages of the large folder
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_read_large_folder(
     libpff_file_t *file,
     uint32_t folder_identifier,
     uint32_t expected_number_of_messages )
{
	libcerror_error_t *error = NULL;
	libpff_item_t *folder    = NULL;
	libpff_item_t *message   = NULL;
	uint32_t message_index   = 0;
	uint32_t sample_interval = 0;
	int has_attachment       = 0;
	int number_of_messages   = 0;
	int result               = 0;

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = pff_test_write_stress_compare_string(
	          folder,
	          0x3001,
	          "Large folder",
	          0 );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = libpff_folder_get_number_of_sub_messages(
	          folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 (int) expected_number_of_messages );

	/* The interval is a multiple of PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL
	 * and the messages before and after a message with an attachment are read as well
	 */
	sample_interval = expected_number_of_messages / PFF_TEST_WRITE_STRESS_NUMBER_OF_SAMPLES;
	sample_interval = ( ( sample_interval / PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL ) + 1 )
	                * PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL;

	for( message_index = 0;
	     message_index < expected_number_of_messages;
	     message_index++ )
	{
		if( ( ( message_index % sample_interval ) > 1 )
		 && ( ( message_index % sample_interval ) < ( sample_interval - 1 ) )
		 && ( message_index != ( expected_number_of_messages - 1 ) ) )
		{
			message_index += sample_interval - ( message_index % sample_interval ) - 2;

			continue;
		}
		has_attachment = ( ( message_index % PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_INTERVAL ) == 0 ) ? 1 : 0;

		result = libpff_folder_get_sub_message(
		          folder,
		          (int) message_index,
		          &message,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		result = pff_test_write_stress_read_message(
		          message,
		          message_index,
		          has_attachment,
		          has_attachment );

		if( result != 1 )
		{
			fprintf(
			 stdout,
			 "%s:%d unable to read message: %" PRIu32 "\n",
			 __FILE__,
			 __LINE__,
			 message_index );

			goto on_error;
		}
		if( has_attachment != 0 )
		{
			result = pff_test_write_stress_read_attachment(
			          message,
			          0,
			          message_index,
			          PFF_TEST_WRITE_STRESS_MESSAGE_ATTACHMENT_SIZE );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )
		}
		result = libpff_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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
	if( folder != NULL )
	{
		libpff_item_free(
		 &folder,
		 NULL );
	}
	return( 0 );
}

/* Reads a sample of the folders of the folder tree
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_read_folder_tree(
     libpff_file_t *file,
     uint32_t folder_identifier,
     uint32_t expected_number_of_folders )
{
	libcerror_error_t *error        = NULL;
	libpff_item_t *folder           = NULL;
	libpff_item_t *group_folder     = NULL;
	libpff_item_t *message          = NULL;
	libpff_item_t *top_folder       = NULL;
	uint32_t expected_folder_index  = 0;
	uint32_t group_interval         = 0;
	uint32_t value_32bit            = 0;
	int expected_number_of_groups   = 0;
	int expected_number_of_messages = 0;
	int expected_number_of_sub_folders = 0;
	int group_index                 = 0;
	int number_of_messages          = 0;
	int number_of_sub_folders       = 0;
	int result                      = 0;
	int sub_folder_index            = 0;

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &top_folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_number_of_sub_folders(
	          top_folder,
	          &number_of_sub_folders,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	expected_number_of_groups = (int) ( ( expected_number_of_folders - 1 + PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP - 1 )
	                                  / PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_sub_folders",
	 number_of_sub_folders,
	 expected_number_of_groups );

	group_interval = ( (uint32_t) expected_number_of_groups / 8 ) + 1;

	for( group_index = 0;
	     group_index < expected_number_of_groups;
	     group_index++ )
	{
		if( ( ( (uint32_t) group_index % group_interval ) != 0 )
		 && ( group_index != ( expected_number_of_groups - 1 ) ) )
		{
			continue;
		}
		result = libpff_folder_get_sub_folder(
		          top_folder,
		          group_index,
		          &group_folder,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		expected_folder_index = 1 + ( (uint32_t) group_index * PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP );

		result = pff_test_write_stress_compare_string(
		          group_folder,
		          0x3001,
		          "Group",
		          expected_folder_index );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = libpff_folder_get_number_of_sub_folders(
		          group_folder,
		          &number_of_sub_folders,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		if( group_index < ( expected_number_of_groups - 1 ) )
		{
			expected_number_of_sub_folders = PFF_TEST_WRITE_STRESS_FOLDERS_PER_GROUP - 1;
		}
		else
		{
			expected_number_of_sub_folders = (int) ( expected_number_of_folders - 1 - expected_folder_index );
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "number_of_sub_folders",
		 number_of_sub_folders,
		 expected_number_of_sub_folders );

		for( sub_folder_index = 0;
		     sub_folder_index < number_of_sub_folders;
		     sub_folder_index++ )
		{
			if( ( ( sub_folder_index % 97 ) != 0 )
			 && ( ( ( expected_folder_index + 1 + (uint32_t) sub_folder_index ) % PFF_TEST_WRITE_STRESS_FOLDER_MESSAGE_INTERVAL ) != 0 )
			 && ( sub_folder_index != ( number_of_sub_folders - 1 ) ) )
			{
				continue;
			}
			result = libpff_folder_get_sub_folder(
			          group_folder,
			          sub_folder_index,
			          &folder,
			          &error );

			PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

			result = pff_test_write_stress_get_integer_32bit(
			          folder,
			          PFF_TEST_WRITE_STRESS_ENTRY_TYPE_INDEX,
			          &value_32bit );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "folder_index",
			 value_32bit,
			 expected_folder_index + 1 + (uint32_t) sub_folder_index );

			result = pff_test_write_stress_compare_string(
			          folder,
			          0x3001,
			          "Folder",
			          value_32bit );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

			result = libpff_folder_get_number_of_sub_messages(
			          folder,
			          &number_of_messages,
			          &error );

			PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

			expected_number_of_messages = ( ( value_32bit % PFF_TEST_WRITE_STRESS_FOLDER_MESSAGE_INTERVAL ) == 0 ) ? 1 : 0;

			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_messages",
			 number_of_messages,
			 expected_number_of_messages );

			if( number_of_messages != 0 )
			{
				result = libpff_folder_get_sub_message(
				          folder,
				          0,
				          &message,
				          &error );

				PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

				result = pff_test_write_stress_read_message(
				          message,
				          value_32bit,
				          0,
				          0 );

				PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

				result = libpff_item_free(
				          &message,
				          &error );

				PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
			}
			result = libpff_item_free(
			          &folder,
			          &error );

			PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
		}
		result = libpff_item_free(
		          &group_folder,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &top_folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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
	if( folder != NULL )
	{
		libpff_item_free(
		 &folder,
		 NULL );
	}
	if( group_folder != NULL )
	{
		libpff_item_free(
		 &group_folder,
		 NULL );
	}
	if( top_folder != NULL )
	{
		libpff_item_free(
		 &top_folder,
		 NULL );
	}
	return( 0 );
}

/* Reads a sample of the messages of a folder with messages with attachments
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_read_attachments_folder(
     libpff_file_t *file,
     uint32_t folder_identifier,
     const uint64_t *attachment_sizes,
     uint32_t expected_number_of_messages )
{
	libcerror_error_t *error = NULL;
	libpff_item_t *folder    = NULL;
	libpff_item_t *message   = NULL;
	size64_t attachment_size = 0;
	uint32_t message_index   = 0;
	uint32_t sample_interval = 0;
	int number_of_messages   = 0;
	int result               = 0;

	result = libpff_file_get_item_by_identifier(
	          file,
	          folder_identifier,
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	result = libpff_folder_get_number_of_sub_messages(
	          folder,
	          &number_of_messages,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_messages",
	 number_of_messages,
	 (int) expected_number_of_messages );

	sample_interval = 1;

	if( attachment_sizes == NULL )
	{
		sample_interval = ( expected_number_of_messages / 4 ) + 1;
	}
	for( message_index = 0;
	     message_index < expected_number_of_messages;
	     message_index++ )
	{
		if( ( ( message_index % sample_interval ) != 0 )
		 && ( message_index != ( expected_number_of_messages - 1 ) ) )
		{
			continue;
		}
		result = libpff_folder_get_sub_message(
		          folder,
		          (int) message_index,
		          &message,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		result = pff_test_write_stress_read_message(
		          message,
		          message_index,
		          1,
		          ( attachment_sizes != NULL ) ? 2 : 1 );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		if( attachment_sizes != NULL )
		{
			attachment_size = (size64_t) attachment_sizes[ message_index ];
		}
		else
		{
			attachment_size = PFF_TEST_WRITE_STRESS_FILLER_ATTACHMENT_SIZE;
		}
		result = pff_test_write_stress_read_attachment(
		          message,
		          0,
		          message_index + 1,
		          attachment_size );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		if( attachment_sizes != NULL )
		{
			result = pff_test_write_stress_read_attachment(
			          message,
			          1,
			          message_index + 1001,
			          1000 );

			PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )
		}
		result = libpff_item_free(
		          &message,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )
	}
	result = libpff_item_free(
	          &folder,
	          &error );

	PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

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
	if( folder != NULL )
	{
		libpff_item_free(
		 &folder,
		 NULL );
	}
	return( 0 );
}

/* Tests a file with a folder with a large number of messages, a large number
 * of folders, large attachments and optionally a minimum size
 * The memory usage and the estimate of the size of the file are compared with
 * their bounds, the file is validated and a sample of its items is read
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_stress_scale(
     void )
{
	char filename[ 1024 ];
	uint64_t attachment_sizes[ PFF_TEST_WRITE_STRESS_MAXIMUM_NUMBER_OF_ATTACHMENTS ];
	pff_test_write_stress_measurements_t measurements;

	libcerror_error_t *error              = NULL;
	libpff_file_t *file                   = NULL;
	double read_time                      = 0.0;
	double start_time                     = 0.0;
	double write_time                     = 0.0;
	uint64_t expected_memory_usage        = 0;
	uint64_t minimum_file_size            = 0;
	uint64_t number_of_folders            = 100000;
	uint64_t number_of_messages           = 1000000;
	uint64_t peak_memory_usage            = 0;
	uint64_t skip_read                    = 0;
	uint32_t attachments_folder_identifier = 0;
	uint32_t filler_folder_identifier     = 0;
	uint32_t folder_tree_identifier       = 0;
	uint32_t large_folder_identifier      = 0;
	uint32_t number_of_attachment_messages = 0;
	uint32_t number_of_filler_messages    = 0;
	int number_of_attachment_sizes        = 1;
	int result                            = 0;

	filename[ 0 ] = 0;

	if( pff_test_write_stress_is_enabled(
	     "scale" ) == 0 )
	{
		return( 1 );
	}
	/* 3.9 GiB
	 */
	attachment_sizes[ 0 ] = ( (uint64_t) 0xf9999999UL );

	result = pff_test_write_stress_get_parameter(
	          "PFF_TEST_WRITE_STRESS_NUMBER_OF_MESSAGES",
	          &number_of_messages );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = pff_test_write_stress_get_parameter(
	          "PFF_TEST_WRITE_STRESS_NUMBER_OF_FOLDERS",
	          &number_of_folders );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = pff_test_write_stress_get_parameters(
	          "PFF_TEST_WRITE_STRESS_ATTACHMENT_SIZES",
	          attachment_sizes,
	          PFF_TEST_WRITE_STRESS_MAXIMUM_NUMBER_OF_ATTACHMENTS,
	          &number_of_attachment_sizes );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	result = pff_test_write_stress_get_parameter(
	          "PFF_TEST_WRITE_STRESS_FILE_SIZE",
	          &minimum_file_size );

	PFF_TEST_ASSERT_NOT_EQUAL_INT(
	 "result",
	 result,
	 -1 );

	if( getenv(
	     "PFF_TEST_WRITE_STRESS_SKIP_READ" ) != NULL )
	{
		skip_read = 1;
	}
	if( ( number_of_messages > (uint64_t) 0x03ffffffUL )
	 || ( number_of_folders < 2 )
	 || ( number_of_folders > (uint64_t) 0x03ffffffUL ) )
	{
		fprintf(
		 stdout,
		 "Unsupported number of messages or folders.\n" );

		goto on_error;
	}
	start_time = pff_test_write_stress_get_time();

	result = pff_test_write_stress_create_file(
	          "pff_test_write_stress.scale.pst",
	          filename,
	          sizeof( filename ),
	          &file );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_print_memory_usage(
	          file,
	          "at start" );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_large_folder(
	          file,
	          (uint32_t) number_of_messages,
	          &large_folder_identifier );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_print_memory_usage(
	          file,
	          "after the large folder" );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_folder_tree(
	          file,
	          (uint32_t) number_of_folders,
	          &folder_tree_identifier );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_print_memory_usage(
	          file,
	          "after the folder tree" );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_attachments_folder(
	          file,
	          "Attachments",
	          attachment_sizes,
	          number_of_attachment_sizes,
	          0,
	          &attachments_folder_identifier,
	          &number_of_attachment_messages );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_write_attachments_folder(
	          file,
	          "Filler",
	          NULL,
	          0,
	          (size64_t) minimum_file_size,
	          &filler_folder_identifier,
	          &number_of_filler_messages );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	result = pff_test_write_stress_print_memory_usage(
	          file,
	          "before finalize" );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	/* The Inbox Repair Tool counts the rows of a table in 16 bits and
	 * reports the contents table of a folder with more than 65535 messages
	 * as damaged ("bad row count"), Outlook lists and opens all of them
	 */
	result = pff_test_write_stress_close_file(
	          &file,
	          filename,
	          ( number_of_messages > 65535 ) ? "--allow TC.ROW-COUNT" : "",
	          &measurements );

	PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

	write_time = pff_test_write_stress_get_time() - start_time;

	fprintf(
	 stdout,
	 "written, finalized and validated in %.1f s\n",
	 write_time );

	expected_memory_usage = ( measurements.number_of_blocks * PFF_TEST_WRITE_STRESS_MEMORY_PER_BLOCK )
	                      + ( measurements.number_of_nodes * PFF_TEST_WRITE_STRESS_MEMORY_PER_NODE )
	                      + ( measurements.number_of_folders * PFF_TEST_WRITE_STRESS_MEMORY_PER_FOLDER )
	                      + measurements.table_memory_usage
	                      + PFF_TEST_WRITE_STRESS_MEMORY_FIXED;

	fprintf(
	 stdout,
	 "blocks: %" PRIu64 ", nodes: %" PRIu64 ", folders: %" PRIu64 "\n",
	 measurements.number_of_blocks,
	 measurements.number_of_nodes,
	 measurements.number_of_folders );

	fprintf(
	 stdout,
	 "memory usage of the folders with their values: %" PRIu64 " bytes (%" PRIu64 " bytes per folder), budget: %" PRIu64 " bytes (%d bytes per folder)\n",
	 (uint64_t) measurements.folders_memory_usage,
	 (uint64_t) measurements.folders_memory_usage / measurements.number_of_folders,
	 measurements.number_of_folders * PFF_TEST_WRITE_STRESS_MEMORY_PER_FOLDER,
	 PFF_TEST_WRITE_STRESS_MEMORY_PER_FOLDER );

	/* The memory of the folders counted from the structures of the library must fit the budget,
	 * this does not depend on the peak resident set size
	 */
	PFF_TEST_ASSERT_LESS_THAN_UINT64(
	 "measurements.folders_memory_usage",
	 (uint64_t) measurements.folders_memory_usage,
	 ( measurements.number_of_folders * PFF_TEST_WRITE_STRESS_MEMORY_PER_FOLDER ) + 1 );

	if( measurements.peak_memory_usage > pff_test_write_stress_initial_memory_usage )
	{
		peak_memory_usage = measurements.peak_memory_usage - pff_test_write_stress_initial_memory_usage;
	}
	fprintf(
	 stdout,
	 "memory usage expected: %" PRIu64 " bytes, peak resident set size: %" PRIu64 " bytes of which %" PRIu64 " bytes at the start, difference: %+.1f %%\n",
	 expected_memory_usage,
	 measurements.peak_memory_usage,
	 pff_test_write_stress_initial_memory_usage,
	 ( ( (double) peak_memory_usage - (double) expected_memory_usage ) * 100.0 ) / (double) expected_memory_usage );

	if( minimum_file_size != 0 )
	{
		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "minimum_file_size",
		 minimum_file_size,
		 (uint64_t) measurements.file_size + 1 );
	}
	if( getenv(
	     "PFF_TEST_WRITE_STRESS_SKIP_MEMORY" ) != NULL )
	{
		fprintf(
		 stdout,
		 "peak resident set size not compared: PFF_TEST_WRITE_STRESS_SKIP_MEMORY is set\n" );
	}
	else
	{
		/* Without the peak resident set size there is nothing to compare,
		 * which must not pass for a successful comparison
		 */
		if( ( measurements.peak_memory_usage_available == 0 )
		 || ( pff_test_write_stress_initial_memory_usage_available == 0 )
		 || ( measurements.peak_memory_usage == 0 ) )
		{
			fprintf(
			 stdout,
			 "%s:%d peak resident set size not available, set PFF_TEST_WRITE_STRESS_SKIP_MEMORY to run the test without the comparison\n",
			 __FILE__,
			 __LINE__ );

			goto on_error;
		}
		PFF_TEST_ASSERT_LESS_THAN_UINT64(
		 "peak_memory_usage",
		 peak_memory_usage,
		 expected_memory_usage + ( ( expected_memory_usage * 15 ) / 100 ) + 1 );
	}

	if( skip_read == 0 )
	{
		start_time = pff_test_write_stress_get_time();

		result = libpff_file_initialize(
		          &file,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		result = libpff_file_open(
		          file,
		          filename,
		          LIBPFF_OPEN_READ,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		fprintf(
		 stdout,
		 "opened for reading in %.1f s\n",
		 pff_test_write_stress_get_time() - start_time );

		result = pff_test_write_stress_read_large_folder(
		          file,
		          large_folder_identifier,
		          (uint32_t) number_of_messages );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = pff_test_write_stress_read_folder_tree(
		          file,
		          folder_tree_identifier,
		          (uint32_t) number_of_folders );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = pff_test_write_stress_read_attachments_folder(
		          file,
		          attachments_folder_identifier,
		          attachment_sizes,
		          number_of_attachment_messages );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = pff_test_write_stress_read_attachments_folder(
		          file,
		          filler_folder_identifier,
		          NULL,
		          number_of_filler_messages );

		PFF_TEST_WRITE_STRESS_ASSERT_SUCCESS( result )

		result = libpff_file_close(
		          file,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 0 )

		result = libpff_file_free(
		          &file,
		          &error );

		PFF_TEST_WRITE_STRESS_ASSERT_RESULT( result, 1 )

		read_time = pff_test_write_stress_get_time() - start_time;

		fprintf(
		 stdout,
		 "read in %.1f s\n",
		 read_time );
	}
	if( pff_test_write_stress_output_directory == NULL )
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
	if( file != NULL )
	{
		libpff_file_free(
		 &file,
		 NULL );
	}
	if( ( filename[ 0 ] != 0 )
	 && ( pff_test_write_stress_output_directory == NULL ) )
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
		pff_test_write_stress_output_directory = argv[ 1 ];
	}
#else
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )
#endif
#endif

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

	pff_test_write_stress_initial_memory_usage_available = pff_test_write_stress_get_peak_memory_usage(
	                                                        &pff_test_write_stress_initial_memory_usage );

	/* The measurements are printed when they are made
	 */
	setvbuf(
	 stdout,
	 NULL,
	 _IOLBF,
	 0 );

	/* The scale test is run first, since it measures the peak resident set size of the program
	 */
	PFF_TEST_RUN(
	 "libpff_write_stress_scale",
	 pff_test_write_stress_scale );

	PFF_TEST_RUN(
	 "libpff_write_stress_value_limit",
	 pff_test_write_stress_value_limit );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

