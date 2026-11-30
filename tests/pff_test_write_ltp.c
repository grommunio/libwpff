/*
 * Functions to write and read back a test file of nodes that
 * contain lists, tables and properties (LTP) data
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

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_unused.h"
#include "pff_test_write_ltp.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_descriptors_index.h"
#include "../libpff/libpff_file_header.h"
#include "../libpff/libpff_index_value.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_table.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_ndb.h"

/* The functions in this file use internal functions of the library,
 * which are not available when the library is used as a DLL
 */
#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* Creates a file to write nodes to
 * If no filename is provided the data of the file is kept in memory
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_ltp_file_open_write(
     pff_test_write_ltp_file_t *file,
     const char *filename,
     uint8_t encryption_type,
     libcerror_error_t **error )
{
	static char *function  = "pff_test_write_ltp_file_open_write";
	size_t filename_length = 0;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     file,
	     0,
	     sizeof( pff_test_write_ltp_file_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear file.",
		 function );

		return( -1 );
	}
	file->encryption_type = encryption_type;

	if( filename != NULL )
	{
		filename_length = narrow_string_length(
		                   filename );

		if( ( filename_length == 0 )
		 || ( filename_length >= sizeof( file->filename ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid filename length value out of bounds.",
			 function );

			return( -1 );
		}
		if( memory_copy(
		     file->filename,
		     filename,
		     filename_length + 1 ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy filename.",
			 function );

			return( -1 );
		}
		if( libbfio_file_initialize(
		     &( file->file_io_handle ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create file IO handle.",
			 function );

			goto on_error;
		}
		if( libbfio_file_set_name(
		     file->file_io_handle,
		     file->filename,
		     filename_length,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to set name of file IO handle.",
			 function );

			goto on_error;
		}
	}
	else
	{
		if( pff_test_write_sparse_io_initialize(
		     &( file->file_io_handle ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
			 "%s: unable to create file IO handle.",
			 function );

			goto on_error;
		}
	}
	if( libbfio_handle_open(
	     file->file_io_handle,
	     LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_OPEN_FAILED,
		 "%s: unable to open file IO handle.",
		 function );

		goto on_error;
	}
	if( libpff_write_ndb_initialize(
	     &( file->ndb ),
	     file->file_io_handle,
	     encryption_type,
	     0,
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
	return( 1 );

on_error:
	if( file->file_io_handle != NULL )
	{
		libbfio_handle_free(
		 &( file->file_io_handle ),
		 NULL );
	}
	return( -1 );
}

/* Finalizes the NDB and prepares the file for reading
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_ltp_file_open_read(
     pff_test_write_ltp_file_t *file,
     libcerror_error_t **error )
{
	libpff_file_header_t *file_header = NULL;
	static char *function             = "pff_test_write_ltp_file_open_read";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_finalize(
	     file->ndb,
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
	if( libpff_write_ndb_free(
	     &( file->ndb ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free NDB.",
		 function );

		goto on_error;
	}
	if( libpff_file_header_initialize(
	     &file_header,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create file header.",
		 function );

		goto on_error;
	}
	if( libpff_file_header_read_file_io_handle(
	     file_header,
	     file->file_io_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_READ_FAILED,
		 "%s: unable to read file header.",
		 function );

		goto on_error;
	}
	if( ( file_header->file_type != LIBPFF_FILE_TYPE_64BIT )
	 || ( file_header->encryption_type != file->encryption_type ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported file type or encryption type.",
		 function );

		goto on_error;
	}
	if( libpff_io_handle_initialize(
	     &( file->io_handle ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create IO handle.",
		 function );

		goto on_error;
	}
	file->io_handle->file_type       = file_header->file_type;
	file->io_handle->encryption_type = file_header->encryption_type;
	file->io_handle->file_size       = file_header->file_size;

	if( libpff_descriptors_index_initialize(
	     &( file->descriptors_index ),
	     file_header->descriptors_index_root_node_offset,
	     file_header->descriptors_index_root_node_back_pointer,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create descriptors index.",
		 function );

		goto on_error;
	}
	if( libpff_offsets_index_initialize(
	     &( file->offsets_index ),
	     file_header->offsets_index_root_node_offset,
	     file_header->offsets_index_root_node_back_pointer,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create offsets index.",
		 function );

		goto on_error;
	}
	if( libpff_file_header_free(
	     &file_header,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free file header.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( file_header != NULL )
	{
		libpff_file_header_free(
		 &file_header,
		 NULL );
	}
	return( -1 );
}

/* Reads the table of a node using the read functions of the library
 * The node is looked up in the descriptors index
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_ltp_file_read_table(
     pff_test_write_ltp_file_t *file,
     uint32_t node_identifier,
     libpff_table_t **table,
     libcerror_error_t **error )
{
	libpff_index_value_t *index_value = NULL;
	static char *function             = "pff_test_write_ltp_file_read_table";

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( table == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid table.",
		 function );

		return( -1 );
	}
	if( libpff_descriptors_index_get_index_value_by_identifier(
	     file->descriptors_index,
	     file->io_handle,
	     file->file_io_handle,
	     node_identifier,
	     0,
	     &index_value,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve node: 0x%08" PRIx32 " from descriptors index.",
		 function,
		 node_identifier );

		goto on_error;
	}
	if( libpff_table_initialize(
	     table,
	     node_identifier,
	     index_value->data_identifier,
	     index_value->local_descriptors_identifier,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create table of node: 0x%08" PRIx32 ".",
		 function,
		 node_identifier );

		goto on_error;
	}
	if( libpff_index_value_free(
	     &index_value,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free index value.",
		 function );

		goto on_error;
	}
	if( libpff_table_read(
	     *table,
	     file->io_handle,
	     file->file_io_handle,
	     file->offsets_index,
	     NULL,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_READ_FAILED,
		 "%s: unable to read table of node: 0x%08" PRIx32 ".",
		 function,
		 node_identifier );

		goto on_error;
	}
	return( 1 );

on_error:
	if( index_value != NULL )
	{
		libpff_index_value_free(
		 &index_value,
		 NULL );
	}
	if( *table != NULL )
	{
		libpff_table_free(
		 table,
		 NULL );
	}
	return( -1 );
}

/* Closes the file and frees its values
 * Values that are not set are ignored
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_ltp_file_close(
     pff_test_write_ltp_file_t *file,
     libcerror_error_t **error )
{
	static char *function = "pff_test_write_ltp_file_close";
	int result            = 1;

	if( file == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file.",
		 function );

		return( -1 );
	}
	if( file->offsets_index != NULL )
	{
		if( libpff_offsets_index_free(
		     &( file->offsets_index ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free offsets index.",
			 function );

			result = -1;
		}
	}
	if( file->descriptors_index != NULL )
	{
		if( libpff_descriptors_index_free(
		     &( file->descriptors_index ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free descriptors index.",
			 function );

			result = -1;
		}
	}
	if( file->io_handle != NULL )
	{
		if( libpff_io_handle_free(
		     &( file->io_handle ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free IO handle.",
			 function );

			result = -1;
		}
	}
	if( file->ndb != NULL )
	{
		if( libpff_write_ndb_free(
		     &( file->ndb ),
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
	if( file->file_io_handle != NULL )
	{
		if( libbfio_handle_close(
		     file->file_io_handle,
		     error ) != 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_CLOSE_FAILED,
			 "%s: unable to close file IO handle.",
			 function );

			result = -1;
		}
		if( libbfio_handle_free(
		     &( file->file_io_handle ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
			 "%s: unable to free file IO handle.",
			 function );

			result = -1;
		}
	}
	return( result );
}

/* Runs the validator on a file if the environment variable PFF_TEST_PSTCHECK
 * contains the path of pstcheck.py and python3 is available,
 * otherwise the validation is skipped, an error of the validator itself
 * is a failure
 * The arguments are added to the command, can be an empty string
 * Returns 1 if successful or skipped, 0 if not
 */
int pff_test_write_ltp_run_validator(
     const char *filename,
     const char *level,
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
	               "python3 '%s' --level %s %s '%s' >/dev/null 2>&1",
	               validator_path,
	               level,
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
	PFF_TEST_UNREFERENCED_PARAMETER( level )
	PFF_TEST_UNREFERENCED_PARAMETER( arguments )

#endif /* defined( HAVE_STDLIB_H ) && !defined( WINAPI ) */

	return( 1 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

