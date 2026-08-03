/*
 * Write handle functions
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

/* The function rand_s is declared if _CRT_RAND_S is defined
 * before the first include of stdlib.h
 */
#if ( defined( _MSC_VER ) || defined( __MINGW32__ ) ) && !defined( _CRT_RAND_S )
#define _CRT_RAND_S
#endif

#include <common.h>
#include <byte_stream.h>
#include <file_stream.h>
#include <memory.h>
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#if defined( HAVE_UNISTD_H )
#include <unistd.h>
#endif

#include <time.h>

/* The function rand_s is provided by the Microsoft C runtime
 */
#if defined( _MSC_VER ) || defined( __MINGW64_VERSION_MAJOR )
#define LIBPFF_WRITE_HANDLE_HAVE_RAND_S		1
#endif

#include "libpff_definitions.h"
#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_folder_builder.h"
#include "libpff_write_handle.h"
#include "libpff_write_name_to_id_map.h"
#include "libpff_write_ndb.h"
#include "libpff_write_node_index.h"
#include "libpff_write_store_builder.h"

/* The number of folders memory is allocated for at first
 */
#define LIBPFF_WRITE_HANDLE_INITIAL_FOLDERS_CAPACITY		16

/* The estimated size of the blocks of a folder that was not written:
 * the property context, the hierarchy table, the contents table,
 * the associated contents table and the row in the hierarchy table
 * of the parent folder
 */
#define LIBPFF_WRITE_HANDLE_ESTIMATED_FOLDER_SIZE		960

/* The estimated size of the blocks of the message store and
 * of the name to id map without its streams
 */
#define LIBPFF_WRITE_HANDLE_ESTIMATED_STORE_SIZE		8192

/* The estimated size of the record of a value in a property context:
 * the record and its share of the branch records and of the heap page maps
 */
#define LIBPFF_WRITE_HANDLE_ESTIMATED_RECORD_SIZE		16

/* The estimated size a value that is stored in a sub node needs besides
 * its data: the block trailer, the alignment of the block and the entry
 * of the sub node
 */
#define LIBPFF_WRITE_HANDLE_ESTIMATED_SUB_NODE_SIZE		128

/* The estimated size of a row of the receive folder table without
 * the message class: the row, its row index entry and its share of
 * the heap page maps
 */
#define LIBPFF_WRITE_HANDLE_ESTIMATED_RECEIVE_FOLDER_SIZE	32

/* The estimated size of an entry of the name to id map: 8 bytes in
 * the entry stream and 8 bytes in a hash bucket, where the hash buckets
 * can leave up to a third of a heap page unused
 */
#define LIBPFF_WRITE_HANDLE_ESTIMATED_NAME_TO_ID_MAP_ENTRY_SIZE	20

/* The names of the folders every file contains
 * in UTF-16 little-endian without end-of-string character
 */
static const uint8_t libpff_write_handle_ipm_sub_tree_name[ 46 ] = {
	'T', 0, 'o', 0, 'p', 0, ' ', 0, 'o', 0, 'f', 0, ' ', 0, 'P', 0, 'e', 0, 'r', 0, 's', 0, 'o', 0,
	'n', 0, 'a', 0, 'l', 0, ' ', 0, 'F', 0, 'o', 0, 'l', 0, 'd', 0, 'e', 0, 'r', 0, 's', 0 };

static const uint8_t libpff_write_handle_search_root_name[ 22 ] = {
	'S', 0, 'e', 0, 'a', 0, 'r', 0, 'c', 0, 'h', 0, ' ', 0, 'R', 0, 'o', 0, 'o', 0, 't', 0 };

static const uint8_t libpff_write_handle_deleted_items_name[ 26 ] = {
	'D', 0, 'e', 0, 'l', 0, 'e', 0, 't', 0, 'e', 0, 'd', 0, ' ', 0, 'I', 0, 't', 0, 'e', 0, 'm', 0,
	's', 0 };

/* Creates a write handle
 * Make sure the value write_handle is referencing, is set to NULL
 * The file IO handle must be open for writing and is not owned by the write handle
 * The abort value is not owned by the write handle either, it is set
 * to a value other than 0 to signal abort and can be NULL
 * Nothing is written until the write handle is started
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_initialize(
     libpff_write_handle_t **write_handle,
     libbfio_handle_t *file_io_handle,
     const int *abort,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_initialize";
	time_t timestamp      = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( *write_handle != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write handle value already set.",
		 function );

		return( -1 );
	}
	if( file_io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file IO handle.",
		 function );

		return( -1 );
	}
	*write_handle = memory_allocate_structure(
	                 libpff_write_handle_t );

	if( *write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create write handle.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *write_handle,
	     0,
	     sizeof( libpff_write_handle_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear write handle.",
		 function );

		goto on_error;
	}
	( *write_handle )->file_io_handle  = file_io_handle;
	( *write_handle )->abort           = abort;
	( *write_handle )->state           = LIBPFF_WRITE_STATE_CONFIGURING;
	( *write_handle )->encryption_type = LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE;

	/* The creation time is a FILETIME: the number of 100 nanoseconds since January 1, 1601,
	 * which is 11644473600 seconds before January 1, 1970
	 */
	timestamp = time(
	             NULL );

	if( timestamp != (time_t) -1 )
	{
		( *write_handle )->creation_time = ( (uint64_t) timestamp + ( ( (uint64_t) 0x00000002UL << 32 ) | 0xb6109100UL ) ) * 10000000UL;
	}
	return( 1 );

on_error:
	if( *write_handle != NULL )
	{
		memory_free(
		 *write_handle );

		*write_handle = NULL;
	}
	return( -1 );
}

/* Frees a write handle
 * The file is not changed, the write items must have been detached
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_free(
     libpff_write_handle_t **write_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_free";
	int folder_index      = 0;
	int result            = 1;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( *write_handle != NULL )
	{
		if( ( *write_handle )->folders != NULL )
		{
			for( folder_index = 0;
			     folder_index < ( *write_handle )->number_of_folders;
			     folder_index++ )
			{
				if( libpff_write_folder_builder_free(
				     &( ( *write_handle )->folders[ folder_index ] ),
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_RUNTIME,
					 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
					 "%s: unable to free folder: %d.",
					 function,
					 folder_index );

					result = -1;
				}
			}
			memory_free(
			 ( *write_handle )->folders );
		}
		if( ( *write_handle )->store != NULL )
		{
			if( libpff_write_store_builder_free(
			     &( ( *write_handle )->store ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free store.",
				 function );

				result = -1;
			}
		}
		if( ( *write_handle )->name_to_id_map != NULL )
		{
			if( libpff_write_name_to_id_map_free(
			     &( ( *write_handle )->name_to_id_map ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free name to id map.",
				 function );

				result = -1;
			}
		}
		if( ( *write_handle )->ndb != NULL )
		{
			if( libpff_write_ndb_free(
			     &( ( *write_handle )->ndb ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free NDB.",
				 function );

				result = -1;
			}
		}
		memory_free(
		 *write_handle );

		*write_handle = NULL;
	}
	return( result );
}

/* Determines if abort was signalled
 * In which case the state is changed into aborted, unless the file was
 * finalized before: no valid file can result afterwards
 * The abort value is only read, hence an abort that was signalled
 * while another function changed the state is not lost
 * Returns 1 if abort was signalled, 0 if not or -1 on error
 */
int libpff_write_handle_check_abort(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_check_abort";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( write_handle->state == LIBPFF_WRITE_STATE_ABORTED )
	{
		return( 1 );
	}
	if( ( write_handle->abort == NULL )
	 || ( *( write_handle->abort ) == 0 )
	 || ( write_handle->state == LIBPFF_WRITE_STATE_FINALIZED ) )
	{
		return( 0 );
	}
	write_handle->state = LIBPFF_WRITE_STATE_ABORTED;

	return( 1 );
}

/* Sets the encryption type
 * Which can only be set while the state is configuring
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_set_encryption_type(
     libpff_write_handle_t *write_handle,
     uint8_t encryption_type,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_set_encryption_type";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write handle - encryption type can no longer be set.",
		 function );

		return( -1 );
	}
	if( ( encryption_type != LIBPFF_ENCRYPTION_TYPE_NONE )
	 && ( encryption_type != LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported encryption type: %" PRIu8 ".",
		 function,
		 encryption_type );

		return( -1 );
	}
	write_handle->encryption_type = encryption_type;

	return( 1 );
}

/* Sets the record key of the message store
 * Which can only be set while the state is configuring
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_set_record_key(
     libpff_write_handle_t *write_handle,
     const uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_set_record_key";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write handle - record key can no longer be set.",
		 function );

		return( -1 );
	}
	if( record_key == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid record key.",
		 function );

		return( -1 );
	}
	if( record_key_size != LIBPFF_WRITE_HANDLE_RECORD_KEY_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid record key size value out of bounds.",
		 function );

		return( -1 );
	}
	if( memory_copy(
	     write_handle->record_key,
	     record_key,
	     LIBPFF_WRITE_HANDLE_RECORD_KEY_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy record key.",
		 function );

		return( -1 );
	}
	write_handle->record_key_is_set = 1;

	return( 1 );
}

/* Sets the (internal) write options
 * Which can only be set while the state is configuring
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_set_options(
     libpff_write_handle_t *write_handle,
     uint32_t options,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_set_options";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write handle - options can no longer be set.",
		 function );

		return( -1 );
	}
	write_handle->options = options;

	return( 1 );
}

/* Retrieves a pseudo-random value (xorshift128+)
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_get_random_value(
     libpff_write_handle_t *write_handle,
     uint64_t *random_value,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_get_random_value";
	uint64_t value1       = 0;
	uint64_t value2       = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( random_value == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid random value.",
		 function );

		return( -1 );
	}
	if( ( write_handle->random_state[ 0 ] == 0 )
	 && ( write_handle->random_state[ 1 ] == 0 ) )
	{
		write_handle->random_state[ 0 ] = ( (uint64_t) 0x9e3779b9UL << 32 ) | 0x7f4a7c15UL;
		write_handle->random_state[ 1 ] = ( (uint64_t) 0xbf58476dUL << 32 ) | 0x1ce4e5b9UL;
	}
	value1 = write_handle->random_state[ 0 ];
	value2 = write_handle->random_state[ 1 ];

	*random_value = value1 + value2;

	write_handle->random_state[ 0 ] = value2;

	value1 ^= value1 << 23;
	value1 ^= value2 ^ ( value1 >> 18 ) ^ ( value2 >> 5 );

	write_handle->random_state[ 1 ] = value1;

	return( 1 );
}

/* Retrieves random data from the operating system
 * Returns 1 if successful, 0 if not available or -1 on error
 */
int libpff_write_handle_get_system_random_data(
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	static char *function   = "libpff_write_handle_get_system_random_data";

#if defined( LIBPFF_WRITE_HANDLE_HAVE_RAND_S )
	size_t data_offset      = 0;
	unsigned int value      = 0;
#else
	FILE *random_stream     = NULL;
	size_t read_count       = 0;
#endif

	if( data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
#if defined( LIBPFF_WRITE_HANDLE_HAVE_RAND_S )
	while( data_offset < data_size )
	{
		if( rand_s(
		     &value ) != 0 )
		{
			return( 0 );
		}
		data[ data_offset++ ] = (uint8_t) ( value & 0xff );

		if( data_offset < data_size )
		{
			data[ data_offset++ ] = (uint8_t) ( ( value >> 8 ) & 0xff );
		}
		if( data_offset < data_size )
		{
			data[ data_offset++ ] = (uint8_t) ( ( value >> 16 ) & 0xff );
		}
		if( data_offset < data_size )
		{
			data[ data_offset++ ] = (uint8_t) ( ( value >> 24 ) & 0xff );
		}
	}
	return( 1 );
#else
	random_stream = file_stream_open(
	                 "/dev/urandom",
	                 FILE_STREAM_OPEN_READ );

	if( random_stream == NULL )
	{
		return( 0 );
	}
	read_count = file_stream_read(
	              random_stream,
	              data,
	              data_size );

	file_stream_close(
	 random_stream );

	if( read_count != data_size )
	{
		return( 0 );
	}
	return( 1 );
#endif /* defined( LIBPFF_WRITE_HANDLE_HAVE_RAND_S ) */
}

/* Generates a random record key
 * From random data of the operating system, into which the time,
 * the processor time, the process identifier and the addresses of
 * the write handle and of a local variable are mixed
 * Without random data of the operating system the record key is
 * pseudo-random: it depends on the latter values only
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_generate_record_key(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	uint8_t random_data[ 16 ];

	static char *function = "libpff_write_handle_generate_record_key";
	uint64_t value        = 0;
	int result            = 0;
	int value_index       = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	write_handle->random_state[ 0 ] ^= write_handle->creation_time;
	write_handle->random_state[ 0 ] ^= (uint64_t) time( NULL ) << 32;
	write_handle->random_state[ 0 ] ^= (uint64_t) clock();
	write_handle->random_state[ 1 ] ^= (uint64_t) ( (size_t) write_handle );
	write_handle->random_state[ 1 ] ^= (uint64_t) ( (size_t) &value ) << 24;
	write_handle->random_state[ 1 ] ^= (uint64_t) ( (size_t) write_handle->file_io_handle ) << 40;

#if defined( WINAPI )
	write_handle->random_state[ 0 ] ^= (uint64_t) GetCurrentProcessId() << 16;
#elif defined( HAVE_UNISTD_H )
	write_handle->random_state[ 0 ] ^= (uint64_t) getpid() << 16;
#endif
	result = libpff_write_handle_get_system_random_data(
	          random_data,
	          16,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve random data.",
		 function );

		return( -1 );
	}
	else if( result != 0 )
	{
		byte_stream_copy_to_uint64_little_endian(
		 &( random_data[ 0 ] ),
		 value );

		write_handle->random_state[ 0 ] ^= value;

		byte_stream_copy_to_uint64_little_endian(
		 &( random_data[ 8 ] ),
		 value );

		write_handle->random_state[ 1 ] ^= value;
	}
	/* The first values of the generator depend little on the seed
	 */
	for( value_index = 0;
	     value_index < 16;
	     value_index++ )
	{
		if( libpff_write_handle_get_random_value(
		     write_handle,
		     &value,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve random value.",
			 function );

			return( -1 );
		}
	}
	byte_stream_copy_from_uint64_little_endian(
	 &( write_handle->record_key[ 0 ] ),
	 value );

	if( libpff_write_handle_get_random_value(
	     write_handle,
	     &value,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve random value.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint64_little_endian(
	 &( write_handle->record_key[ 8 ] ),
	 value );

	return( 1 );
}

/* Retrieves the record key of the message store
 * A record key that was not set is generated, it can be replaced
 * while the state is configuring
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_get_record_key(
     libpff_write_handle_t *write_handle,
     uint8_t *record_key,
     size_t record_key_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_get_record_key";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( record_key == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid record key.",
		 function );

		return( -1 );
	}
	if( record_key_size < LIBPFF_WRITE_HANDLE_RECORD_KEY_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid record key size value too small.",
		 function );

		return( -1 );
	}
	if( record_key_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid record key size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( write_handle->record_key_is_set == 0 )
	{
		if( libpff_write_handle_generate_record_key(
		     write_handle,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to generate record key.",
			 function );

			return( -1 );
		}
		write_handle->record_key_is_set = 1;
	}
	if( memory_copy(
	     record_key,
	     write_handle->record_key,
	     LIBPFF_WRITE_HANDLE_RECORD_KEY_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy record key.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Starts writing: creates the NDB, the name to id map, the table templates,
 * the root folder, the IPM sub tree, the search root, the deleted items
 * folder and the message store, also see [MS-PST] 2.7.1
 * Afterwards the encryption type, the record key and the options can no
 * longer be set
 * On error the state is changed into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_start(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder = NULL;
	static char *function                 = "libpff_write_handle_start";
	uint64_t value                        = 0;
	int folder_index                      = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( write_handle->state != LIBPFF_WRITE_STATE_CONFIGURING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write handle - already started.",
		 function );

		return( -1 );
	}
	if( write_handle->record_key_is_set == 0 )
	{
		if( libpff_write_handle_generate_record_key(
		     write_handle,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to generate record key.",
			 function );

			goto on_error;
		}
		write_handle->record_key_is_set = 1;
	}
	/* The pseudo-random number generator is seeded from the record key
	 */
	byte_stream_copy_to_uint64_little_endian(
	 &( write_handle->record_key[ 0 ] ),
	 value );

	write_handle->random_state[ 0 ] ^= value;

	byte_stream_copy_to_uint64_little_endian(
	 &( write_handle->record_key[ 8 ] ),
	 value );

	write_handle->random_state[ 1 ] ^= value;

	if( libpff_write_ndb_initialize(
	     &( write_handle->ndb ),
	     write_handle->file_io_handle,
	     write_handle->encryption_type,
	     write_handle->options,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create NDB.",
		 function );

		goto on_error;
	}
	if( libpff_write_name_to_id_map_initialize(
	     &( write_handle->name_to_id_map ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create name to id map.",
		 function );

		goto on_error;
	}
	if( libpff_write_store_builder_write_templates(
	     write_handle->ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write table templates.",
		 function );

		goto on_error;
	}
	/* The root folder
	 */
	write_handle->folders = (libpff_write_folder_builder_t **) memory_allocate(
	                                                            sizeof( libpff_write_folder_builder_t * ) * LIBPFF_WRITE_HANDLE_INITIAL_FOLDERS_CAPACITY );

	if( write_handle->folders == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create folders.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     write_handle->folders,
	     0,
	     sizeof( libpff_write_folder_builder_t * ) * LIBPFF_WRITE_HANDLE_INITIAL_FOLDERS_CAPACITY ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear folders.",
		 function );

		goto on_error;
	}
	write_handle->folders_capacity = LIBPFF_WRITE_HANDLE_INITIAL_FOLDERS_CAPACITY;

	if( libpff_write_folder_builder_initialize(
	     &( write_handle->folders[ 0 ] ),
	     LIBPFF_WRITE_FOLDER_IDENTIFIER_ROOT,
	     LIBPFF_WRITE_FOLDER_INDEX_ROOT,
	     LIBPFF_WRITE_FOLDER_INDEX_ROOT,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create root folder.",
		 function );

		goto on_error;
	}
	write_handle->number_of_folders           = 1;
	write_handle->number_of_unwritten_folders = 1;

	/* The state is needed to add the folders
	 */
	write_handle->state = LIBPFF_WRITE_STATE_WRITING;

	/* The IPM sub tree
	 */
	if( libpff_write_handle_add_folder(
	     write_handle,
	     LIBPFF_WRITE_FOLDER_INDEX_ROOT,
	     &folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add IPM sub tree.",
		 function );

		goto on_error;
	}
	if( folder_index != LIBPFF_WRITE_FOLDER_INDEX_IPM_SUBTREE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid IPM sub tree folder index value out of bounds.",
		 function );

		goto on_error;
	}
	if( libpff_write_handle_set_folder_value(
	     write_handle,
	     folder_index,
	     0x3001,
	     0x001f,
	     libpff_write_handle_ipm_sub_tree_name,
	     46,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set name of IPM sub tree.",
		 function );

		goto on_error;
	}
	/* The search root
	 */
	if( libpff_write_handle_add_folder(
	     write_handle,
	     LIBPFF_WRITE_FOLDER_INDEX_ROOT,
	     &folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add search root.",
		 function );

		goto on_error;
	}
	if( folder_index != LIBPFF_WRITE_FOLDER_INDEX_SEARCH_ROOT )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid search root folder index value out of bounds.",
		 function );

		goto on_error;
	}
	if( libpff_write_handle_set_folder_value(
	     write_handle,
	     folder_index,
	     0x3001,
	     0x001f,
	     libpff_write_handle_search_root_name,
	     22,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set name of search root.",
		 function );

		goto on_error;
	}
	/* The deleted items folder
	 */
	if( libpff_write_handle_add_folder(
	     write_handle,
	     LIBPFF_WRITE_FOLDER_INDEX_IPM_SUBTREE,
	     &folder_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add deleted items folder.",
		 function );

		goto on_error;
	}
	if( folder_index != LIBPFF_WRITE_FOLDER_INDEX_DELETED_ITEMS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid deleted items folder index value out of bounds.",
		 function );

		goto on_error;
	}
	if( libpff_write_handle_set_folder_value(
	     write_handle,
	     folder_index,
	     0x3001,
	     0x001f,
	     libpff_write_handle_deleted_items_name,
	     26,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set name of deleted items folder.",
		 function );

		goto on_error;
	}
	/* The message store
	 */
	folder = write_handle->folders[ LIBPFF_WRITE_FOLDER_INDEX_DELETED_ITEMS ];

	if( libpff_write_store_builder_initialize(
	     &( write_handle->store ),
	     write_handle->record_key,
	     write_handle->folders[ LIBPFF_WRITE_FOLDER_INDEX_IPM_SUBTREE ]->identifier,
	     write_handle->folders[ LIBPFF_WRITE_FOLDER_INDEX_SEARCH_ROOT ]->identifier,
	     folder->identifier,
	     write_handle->options,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create store.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	write_handle->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

/* Makes sure the state is writing, the write handle is started if needed
 * Fails if abort was signalled, in which case the state is changed into aborted
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_require_writing(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_require_writing";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_check_abort(
	     write_handle,
	     error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if abort was signalled.",
		 function );

		return( -1 );
	}
	switch( write_handle->state )
	{
		case LIBPFF_WRITE_STATE_CONFIGURING:
			if( libpff_write_handle_start(
			     write_handle,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
				 "%s: unable to start write handle.",
				 function );

				return( -1 );
			}
			/* An abort that was signalled while the write handle was started
			 */
			if( libpff_write_handle_check_abort(
			     write_handle,
			     error ) != 0 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_ABORT_REQUESTED,
				 "%s: invalid file - abort requested.",
				 function );

				return( -1 );
			}
			break;

		case LIBPFF_WRITE_STATE_WRITING:
			break;

		case LIBPFF_WRITE_STATE_FINALIZED:
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid file - already finalized.",
			 function );

			return( -1 );

		case LIBPFF_WRITE_STATE_ABORTED:
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_ABORT_REQUESTED,
			 "%s: invalid file - abort requested.",
			 function );

			return( -1 );

		case LIBPFF_WRITE_STATE_FAILED:
		default:
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid file - write failed earlier.",
			 function );

			return( -1 );
	}
	return( 1 );
}

/* Updates the state: changes it into failed if that of the NDB is
 * Which must be done after a function failed that writes blocks
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_update_state(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_update_state";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state == LIBPFF_WRITE_STATE_WRITING )
	 && ( write_handle->ndb != NULL )
	 && ( write_handle->ndb->state == LIBPFF_WRITE_STATE_FAILED ) )
	{
		write_handle->state = LIBPFF_WRITE_STATE_FAILED;
	}
	return( 1 );
}

/* Adds a folder
 * The (node) identifiers of the property context and of the hierarchy,
 * contents and associated contents table of the folder share the index,
 * also see [MS-PST] 2.4.4
 * Fails without changing anything if the depth of the folder would exceed
 * the maximum
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_add_folder(
     libpff_write_handle_t *write_handle,
     int parent_folder_index,
     int *folder_index,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder        = NULL;
	libpff_write_folder_builder_t *parent_folder = NULL;
	void *reallocation                           = NULL;
	static char *function                        = "libpff_write_handle_add_folder";
	uint32_t identifier                          = 0;
	int capacity                                 = 0;
	int safe_folder_index                        = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( folder_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folder index.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state != LIBPFF_WRITE_STATE_WRITING )
	 || ( write_handle->ndb == NULL )
	 || ( write_handle->folders == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write handle - not writing.",
		 function );

		return( -1 );
	}
	if( ( parent_folder_index < 0 )
	 || ( parent_folder_index >= write_handle->number_of_folders ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid parent folder index value out of bounds.",
		 function );

		return( -1 );
	}
	parent_folder = write_handle->folders[ parent_folder_index ];

	if( parent_folder->depth >= LIBPFF_WRITE_MAXIMUM_FOLDER_DEPTH )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid folder depth value exceeds maximum: %d.",
		 function,
		 LIBPFF_WRITE_MAXIMUM_FOLDER_DEPTH );

		return( -1 );
	}
	if( write_handle->number_of_folders >= LIBPFF_WRITE_HANDLE_MAXIMUM_NUMBER_OF_FOLDERS )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of folders value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( write_handle->number_of_folders >= write_handle->folders_capacity )
	{
		capacity = write_handle->folders_capacity * 2;

		reallocation = memory_reallocate(
		                write_handle->folders,
		                sizeof( libpff_write_folder_builder_t * ) * (size_t) capacity );

		if( reallocation == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to resize folders.",
			 function );

			return( -1 );
		}
		write_handle->folders          = (libpff_write_folder_builder_t **) reallocation;
		write_handle->folders_capacity = capacity;
	}
	safe_folder_index = write_handle->number_of_folders;

	if( libpff_write_ndb_allocate_folder_identifier(
	     write_handle->ndb,
	     &identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to allocate folder identifier.",
		 function );

		return( -1 );
	}
	/* From here on a failure leaves a gap in the folder identifiers
	 */
	if( ( identifier >> 5 ) != ( LIBPFF_WRITE_NODE_INDEX_START_DEFAULT + (uint32_t) safe_folder_index ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid folder identifier: 0x%08" PRIx32 " value out of bounds.",
		 function,
		 identifier );

		goto on_error;
	}
	if( libpff_write_folder_builder_initialize(
	     &folder,
	     identifier,
	     safe_folder_index,
	     parent_folder_index,
	     (uint16_t) ( parent_folder->depth + 1 ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create folder.",
		 function );

		goto on_error;
	}
	write_handle->folders[ safe_folder_index ] = folder;

	write_handle->number_of_folders += 1;

	if( parent_folder->last_sub_folder_index == -1 )
	{
		parent_folder->first_sub_folder_index = safe_folder_index;
	}
	else
	{
		write_handle->folders[ parent_folder->last_sub_folder_index ]->next_sibling_index = safe_folder_index;
	}
	parent_folder->last_sub_folder_index  = safe_folder_index;
	parent_folder->number_of_sub_folders += 1;

	write_handle->number_of_unwritten_folders += 1;

	*folder_index = safe_folder_index;

	return( 1 );

on_error:
	write_handle->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

/* Retrieves a specific folder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_get_folder_by_index(
     libpff_write_handle_t *write_handle,
     int folder_index,
     libpff_write_folder_builder_t **folder,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_get_folder_by_index";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( folder == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folder.",
		 function );

		return( -1 );
	}
	if( ( write_handle->folders == NULL )
	 || ( folder_index < 0 )
	 || ( folder_index >= write_handle->number_of_folders )
	 || ( write_handle->folders[ folder_index ] == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid folder index value out of bounds.",
		 function );

		return( -1 );
	}
	*folder = write_handle->folders[ folder_index ];

	return( 1 );
}

/* Retrieves the index of the folder with a specific (node) identifier
 * While the state is configuring the folders are those the file
 * contains once the write handle is started
 * Returns 1 if successful, 0 if no such folder or -1 on error
 */
int libpff_write_handle_get_folder_index_by_identifier(
     libpff_write_handle_t *write_handle,
     uint32_t identifier,
     int *folder_index,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_handle_get_folder_index_by_identifier";
	uint32_t node_index        = 0;
	uint32_t number_of_folders = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( folder_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folder index.",
		 function );

		return( -1 );
	}
	if( write_handle->state == LIBPFF_WRITE_STATE_CONFIGURING )
	{
		/* The folders the file contains once the write handle is started
		 */
		number_of_folders = LIBPFF_WRITE_HANDLE_NUMBER_OF_PREDEFINED_FOLDERS;
	}
	else if( write_handle->folders != NULL )
	{
		number_of_folders = (uint32_t) write_handle->number_of_folders;
	}
	if( ( number_of_folders == 0 )
	 || ( ( identifier & 0x1f ) != LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER ) )
	{
		return( 0 );
	}
	if( identifier == LIBPFF_WRITE_FOLDER_IDENTIFIER_ROOT )
	{
		*folder_index = LIBPFF_WRITE_FOLDER_INDEX_ROOT;

		return( 1 );
	}
	node_index = identifier >> 5;

	if( ( node_index <= LIBPFF_WRITE_NODE_INDEX_START_DEFAULT )
	 || ( ( node_index - LIBPFF_WRITE_NODE_INDEX_START_DEFAULT ) >= number_of_folders ) )
	{
		return( 0 );
	}
	*folder_index = (int) ( node_index - LIBPFF_WRITE_NODE_INDEX_START_DEFAULT );

	return( 1 );
}

/* Retrieves the estimated size of the blocks of a value of a property set
 * Which is that of the record of the value and of the value data, where
 * heap pages can remain unused up to the size of the value that follows,
 * a value that is also stored in a row of a table is counted twice
 * The estimated size is 0 if the property set has no such value
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_get_estimated_value_size(
     libpff_write_property_set_t *property_set,
     uint16_t entry_type,
     uint8_t is_table_value,
     uint64_t *estimated_size,
     libcerror_error_t **error )
{
	const uint8_t *value_data = NULL;
	static char *function     = "libpff_write_handle_get_estimated_value_size";
	size_t value_data_size    = 0;
	uint64_t safe_size        = 0;
	uint16_t value_type       = 0;
	int result                = 0;

	if( estimated_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid estimated size.",
		 function );

		return( -1 );
	}
	result = libpff_write_property_set_get_value(
	          property_set,
	          entry_type,
	          &value_type,
	          &value_data,
	          &value_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	else if( result == 0 )
	{
		*estimated_size = 0;

		return( 1 );
	}
	if( value_data_size == 0 )
	{
		safe_size = 0;
	}
	else if( value_data_size <= ( LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE / 8 ) )
	{
		safe_size = (uint64_t) value_data_size + ( (uint64_t) value_data_size / 7 ) + 2;
	}
	else if( value_data_size <= LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE )
	{
		safe_size = (uint64_t) value_data_size * 2;
	}
	else
	{
		safe_size = (uint64_t) value_data_size + LIBPFF_WRITE_HANDLE_ESTIMATED_SUB_NODE_SIZE;
	}
	if( is_table_value != 0 )
	{
		safe_size *= 2;
	}
	*estimated_size = safe_size + LIBPFF_WRITE_HANDLE_ESTIMATED_RECORD_SIZE;

	return( 1 );
}

/* Sets a value of a folder
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_handle_set_folder_value(
     libpff_write_handle_t *write_handle,
     int folder_index,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder = NULL;
	static char *function                 = "libpff_write_handle_set_folder_value";
	uint64_t estimated_size               = 0;
	uint64_t previous_size                = 0;
	uint8_t is_table_value                = 0;
	int result                            = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_get_folder_by_index(
	     write_handle,
	     folder_index,
	     &folder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder: %d.",
		 function,
		 folder_index );

		return( -1 );
	}
	if( ( folder->property_set == NULL )
	 || ( folder->is_written != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder - already written.",
		 function );

		return( -1 );
	}
	/* The display name and the container class are also stored in
	 * the hierarchy table of the parent folder
	 */
	if( ( entry_type == 0x3001 )
	 || ( entry_type == 0x3613 ) )
	{
		is_table_value = 1;
	}
	if( libpff_write_handle_get_estimated_value_size(
	     folder->property_set,
	     entry_type,
	     is_table_value,
	     &previous_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve estimated size of value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	result = libpff_write_folder_builder_set_value(
	          folder,
	          write_handle->ndb,
	          entry_type,
	          value_type,
	          value_data,
	          value_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set value of folder: %d.",
		 function,
		 folder_index );

		return( -1 );
	}
	if( libpff_write_handle_get_estimated_value_size(
	     folder->property_set,
	     entry_type,
	     is_table_value,
	     &estimated_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve estimated size of value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	write_handle->pending_values_size -= previous_size;
	write_handle->pending_values_size += estimated_size;

	return( result );
}

/* Sets a value of the message store
 * Returns 1 if successful, 0 if the value is maintained by the library and
 * was not stored or -1 on error
 */
int libpff_write_handle_set_store_value(
     libpff_write_handle_t *write_handle,
     uint16_t entry_type,
     uint16_t value_type,
     const uint8_t *value_data,
     size_t value_data_size,
     libcerror_error_t **error )
{
	static char *function   = "libpff_write_handle_set_store_value";
	uint64_t estimated_size = 0;
	uint64_t previous_size  = 0;
	int result              = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( ( write_handle->store == NULL )
	 || ( write_handle->store->property_set == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write handle - missing store.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_get_estimated_value_size(
	     write_handle->store->property_set,
	     entry_type,
	     0,
	     &previous_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve estimated size of value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}

	result = libpff_write_store_builder_set_value(
	          write_handle->store,
	          write_handle->ndb,
	          entry_type,
	          value_type,
	          value_data,
	          value_data_size,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to set value of store.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_get_estimated_value_size(
	     write_handle->store->property_set,
	     entry_type,
	     0,
	     &estimated_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve estimated size of value: 0x%04" PRIx16 ".",
		 function,
		 entry_type );

		return( -1 );
	}
	write_handle->pending_values_size -= previous_size;
	write_handle->pending_values_size += estimated_size;

	return( result );
}

/* Updates the amount of memory used by the contents tables
 * Which must be done after the contents tables of a folder were changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_update_table_memory_usage(
     libpff_write_handle_t *write_handle,
     libpff_write_folder_builder_t *folder,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_update_table_memory_usage";
	size64_t memory_usage = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( folder == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid folder.",
		 function );

		return( -1 );
	}
	if( libpff_write_folder_builder_get_table_memory_usage(
	     folder,
	     &memory_usage,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve table memory usage of folder.",
		 function );

		return( -1 );
	}
	write_handle->table_memory_usage -= folder->table_memory_usage;
	write_handle->table_memory_usage += memory_usage;

	folder->table_memory_usage = memory_usage;

	return( 1 );
}

/* Seals the contents of a folder
 * Fails without changing anything if the folder has messages
 * that are neither committed nor freed
 * On any other error the state is changed into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_seal_folder(
     libpff_write_handle_t *write_handle,
     int folder_index,
     libcerror_error_t **error )
{
	libpff_write_folder_builder_t *folder = NULL;
	static char *function                 = "libpff_write_handle_seal_folder";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state != LIBPFF_WRITE_STATE_WRITING )
	 || ( write_handle->ndb == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write handle - not writing.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_get_folder_by_index(
	     write_handle,
	     folder_index,
	     &folder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve folder: %d.",
		 function,
		 folder_index );

		return( -1 );
	}
	if( folder->contents_are_sealed != 0 )
	{
		return( 1 );
	}
	if( folder->number_of_open_messages != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid folder - %" PRIu32 " messages are neither committed nor freed.",
		 function,
		 folder->number_of_open_messages );

		return( -1 );
	}
	if( libpff_write_folder_builder_seal_contents(
	     folder,
	     write_handle->ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to seal contents of folder: %d.",
		 function,
		 folder_index );

		write_handle->state = LIBPFF_WRITE_STATE_FAILED;

		return( -1 );
	}
	if( libpff_write_handle_update_table_memory_usage(
	     write_handle,
	     folder,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to update table memory usage.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the amount of memory used
 * The index memory is that of the NDB, of which the block and the node index
 * grow with the file, of the folders without their values and of the name
 * to id map, the table memory is that of the contents tables of the folders
 * of which the contents were not sealed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_get_memory_usage(
     libpff_write_handle_t *write_handle,
     size64_t *index_memory_usage,
     size64_t *table_memory_usage,
     libcerror_error_t **error )
{
	static char *function      = "libpff_write_handle_get_memory_usage";
	size64_t map_memory_usage  = 0;
	size64_t safe_memory_usage = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( index_memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid index memory usage.",
		 function );

		return( -1 );
	}
	if( table_memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table memory usage.",
		 function );

		return( -1 );
	}
	if( write_handle->ndb != NULL )
	{
		if( libpff_write_ndb_get_memory_usage(
		     write_handle->ndb,
		     &safe_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of NDB.",
			 function );

			return( -1 );
		}
	}
	if( write_handle->name_to_id_map != NULL )
	{
		if( libpff_write_name_to_id_map_get_memory_usage(
		     write_handle->name_to_id_map,
		     &map_memory_usage,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve memory usage of name to id map.",
			 function );

			return( -1 );
		}
	}
	safe_memory_usage += map_memory_usage;
	safe_memory_usage += (size64_t) sizeof( libpff_write_handle_t );
	safe_memory_usage += (size64_t) write_handle->folders_capacity * sizeof( libpff_write_folder_builder_t * );
	safe_memory_usage += (size64_t) write_handle->number_of_folders * ( sizeof( libpff_write_folder_builder_t ) + sizeof( libpff_write_property_set_t ) );

	*index_memory_usage = safe_memory_usage;
	*table_memory_usage = write_handle->table_memory_usage;

	return( 1 );
}

/* Retrieves an estimate of the size of the file if it would be finalized now
 * Which is the size of the file after it was finalized
 * The estimate is that of the NDB to which the blocks, the nodes and
 * the index pages are added of what is written when the file is finalized:
 * the folders, the message store, the receive folder table and the name
 * to id map
 * The estimate is an upper bound: the size of the file after it was
 * finalized is not larger
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_get_estimated_final_size(
     libpff_write_handle_t *write_handle,
     size64_t *size,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_handle_get_estimated_final_size";
	uint64_t number_of_blocks    = 0;
	uint64_t number_of_nodes     = 0;
	uint64_t number_of_pages     = 0;
	uint64_t number_of_sections  = 0;
	uint64_t pending_size        = 0;
	uint64_t safe_size           = 0;
	uint64_t section_overhead    = 0;
	int number_of_folders        = 0;

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid size.",
		 function );

		return( -1 );
	}
	if( write_handle->state == LIBPFF_WRITE_STATE_CONFIGURING )
	{
		/* A file without messages and without folders other than
		 * those every file contains consists of a single section
		 */
		*size = (size64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + LIBPFF_WRITE_SECTION_SIZE;

		return( 1 );
	}
	if( ( write_handle->ndb == NULL )
	 || ( write_handle->ndb->allocator == NULL )
	 || ( write_handle->ndb->block_index == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid write handle - missing NDB.",
		 function );

		return( -1 );
	}
	if( write_handle->state != LIBPFF_WRITE_STATE_WRITING )
	{
		if( libpff_write_ndb_get_estimated_final_size(
		     write_handle->ndb,
		     size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve estimated final size of NDB.",
			 function );

			return( -1 );
		}
		return( 1 );
	}
	if( libpff_write_node_index_get_number_of_entries(
	     write_handle->ndb->node_index,
	     &number_of_nodes,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve number of entries of node index.",
		 function );

		return( -1 );
	}
	number_of_folders = write_handle->number_of_unwritten_folders;

	/* The size of the data that is written when the file is finalized
	 */
	pending_size  = (uint64_t) number_of_folders * LIBPFF_WRITE_HANDLE_ESTIMATED_FOLDER_SIZE;
	pending_size += (uint64_t) write_handle->pending_values_size;
	pending_size += (uint64_t) write_handle->table_memory_usage;
	pending_size += LIBPFF_WRITE_HANDLE_ESTIMATED_STORE_SIZE;

	if( write_handle->store != NULL )
	{
		/* The message classes are stored in heap pages, of which up to
		 * the size of the largest message class can remain unused
		 */
		pending_size += (uint64_t) write_handle->store->number_of_receive_folders * LIBPFF_WRITE_HANDLE_ESTIMATED_RECEIVE_FOLDER_SIZE;
		pending_size += (uint64_t) write_handle->store->receive_folders_data_size;
		pending_size += (uint64_t) write_handle->store->receive_folders_data_size / 14;
	}
	if( write_handle->name_to_id_map != NULL )
	{
		pending_size += (uint64_t) write_handle->name_to_id_map->guid_stream_size;
		pending_size += (uint64_t) write_handle->name_to_id_map->string_stream_size;
		pending_size += (uint64_t) write_handle->name_to_id_map->number_of_entries * LIBPFF_WRITE_HANDLE_ESTIMATED_NAME_TO_ID_MAP_ENTRY_SIZE;
	}
	/* The block trailers, the alignment of the blocks and the entries of
	 * the data and sub node trees
	 */
	pending_size += pending_size / 32;

	/* A block contains at least the data of a value that does not fit in
	 * a heap page, the estimate uses half of that size
	 */
	number_of_blocks = write_handle->ndb->block_index->number_of_entries
	                 + ( (uint64_t) number_of_folders * 4 )
	                 + ( pending_size / ( LIBPFF_WRITE_HEAP_MAXIMUM_ALLOCATION_SIZE / 2 ) )
	                 + 16;

	number_of_nodes += ( (uint64_t) number_of_folders * 4 ) + 16;

	/* The leaf pages, to which 7 percent is added for the branch pages and
	 * the pages at the start of the sections the index pages are stored in
	 */
	number_of_pages = ( number_of_blocks / LIBPFF_WRITE_OFFSETS_INDEX_LEAF_FILL )
	                + ( number_of_nodes / LIBPFF_WRITE_DESCRIPTORS_INDEX_LEAF_FILL );

	number_of_pages += ( ( number_of_pages * 7 ) / 100 ) + 16;

	pending_size += number_of_pages * LIBPFF_WRITE_PAGE_SIZE;

	/* A section starts with up to 2 allocation tables and since a block is
	 * not stored across sections, the end of a section can remain unused
	 * up to the size of the largest block less one slot
	 */
	section_overhead = ( 2 * LIBPFF_WRITE_PAGE_SIZE ) + LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE - LIBPFF_WRITE_SLOT_SIZE;

	number_of_sections = ( pending_size / ( LIBPFF_WRITE_SECTION_SIZE - section_overhead ) ) + 1;

	safe_size = (uint64_t) write_handle->ndb->allocator->cursor + pending_size + ( number_of_sections * section_overhead );

	/* The file is not smaller than the largest size it had
	 */
	if( ( write_handle->ndb->io != NULL )
	 && ( safe_size < (uint64_t) write_handle->ndb->io->maximum_size ) )
	{
		safe_size = (uint64_t) write_handle->ndb->io->maximum_size;
	}

	number_of_sections = ( ( safe_size - 1 - LIBPFF_WRITE_FIRST_SECTION_OFFSET ) / LIBPFF_WRITE_SECTION_SIZE ) + 1;

	*size = (size64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (size64_t) number_of_sections * LIBPFF_WRITE_SECTION_SIZE );

	return( 1 );
}

/* Finalizes the file: writes the folders, last to first, so that the sub folders
 * of a folder are written before the folder, the message store, the name to id
 * map and finalizes the NDB
 * Fails without changing anything if messages, attachments or recipients
 * are neither committed nor freed
 * Fails if abort was signalled before the NDB is finalized, an abort
 * that is signalled while the NDB is finalized has no effect:
 * the file is finalized
 * On any other error the state is changed into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_handle_finalize(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	static char *function         = "libpff_write_handle_finalize";
	uint64_t data_identifier      = 0;
	uint64_t sub_nodes_identifier = 0;
	int folder_index              = 0;

	if( libpff_write_handle_require_writing(
	     write_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid write handle - unsupported state.",
		 function );

		return( -1 );
	}
	if( write_handle->number_of_uncommitted_items != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid write handle - %d messages, attachments or recipients are neither committed nor freed.",
		 function,
		 write_handle->number_of_uncommitted_items );

		return( -1 );
	}
	for( folder_index = write_handle->number_of_folders - 1;
	     folder_index >= 0;
	     folder_index-- )
	{
		if( libpff_write_handle_check_abort(
		     write_handle,
		     error ) != 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_ABORT_REQUESTED,
			 "%s: invalid file - abort requested.",
			 function );

			return( -1 );
		}
		if( libpff_write_folder_builder_write(
		     write_handle->folders[ folder_index ],
		     write_handle->folders,
		     write_handle->number_of_folders,
		     write_handle->ndb,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write folder: %d.",
			 function,
			 folder_index );

			goto on_error;
		}
		write_handle->number_of_unwritten_folders -= 1;

		if( libpff_write_handle_update_table_memory_usage(
		     write_handle,
		     write_handle->folders[ folder_index ],
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to update table memory usage.",
			 function );

			goto on_error;
		}
	}
	if( libpff_write_store_builder_write(
	     write_handle->store,
	     write_handle->ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write store.",
		 function );

		goto on_error;
	}
	if( libpff_write_name_to_id_map_write(
	     write_handle->name_to_id_map,
	     write_handle->ndb,
	     &data_identifier,
	     &sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write name to id map.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_add_node(
	     write_handle->ndb,
	     LIBPFF_WRITE_STORE_IDENTIFIER_NAME_TO_ID_MAP,
	     0,
	     data_identifier,
	     sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to add name to id map node.",
		 function );

		goto on_error;
	}
	for( folder_index = 0;
	     folder_index < write_handle->number_of_folders;
	     folder_index++ )
	{
		if( libpff_write_folder_builder_add_nodes(
		     write_handle->folders[ folder_index ],
		     write_handle->folders,
		     write_handle->number_of_folders,
		     write_handle->ndb,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add nodes of folder: %d.",
			 function,
			 folder_index );

			goto on_error;
		}
	}
	/* The last moment abort is honoured: the NDB is finalized as a whole
	 */
	if( libpff_write_handle_check_abort(
	     write_handle,
	     error ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_ABORT_REQUESTED,
		 "%s: invalid file - abort requested.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_finalize(
	     write_handle->ndb,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finalize NDB.",
		 function );

		goto on_error;
	}
	write_handle->state               = LIBPFF_WRITE_STATE_FINALIZED;
	write_handle->pending_values_size = 0;

	return( 1 );

on_error:
	write_handle->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

/* Closes the write handle
 * A file that was neither finalized nor aborted is not a valid file
 * Returns 0 if the file was finalized or aborted or -1 on error
 */
int libpff_write_handle_close(
     libpff_write_handle_t *write_handle,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_handle_close";

	if( write_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid write handle.",
		 function );

		return( -1 );
	}
	if( libpff_write_handle_check_abort(
	     write_handle,
	     error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to determine if abort was signalled.",
		 function );

		return( -1 );
	}
	if( ( write_handle->state != LIBPFF_WRITE_STATE_FINALIZED )
	 && ( write_handle->state != LIBPFF_WRITE_STATE_ABORTED ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid file - not finalized.",
		 function );

		return( -1 );
	}
	return( 0 );
}

