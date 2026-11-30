/*
 * Functions to create an offsets index (BBT) of the blocks written by the write NDB layer for testing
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
#include <memory.h>
#include <types.h>

#if defined( HAVE_STDIO_H ) || defined( WINAPI )
#include <stdio.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcerror.h"
#include "pff_test_write_offsets_index.h"

#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_io_handle.h"
#include "../libpff/libpff_offsets_index.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_ndb.h"
#include "../libpff/libpff_write_trailer.h"

/* The functions in this file use internal functions of the library,
 * which are not available when the library is used as a DLL
 */
#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

/* The number of entries of an offsets index page and the size of an entry
 */
#define PFF_TEST_WRITE_OFFSETS_INDEX_PAGE_ENTRIES	20
#define PFF_TEST_WRITE_OFFSETS_INDEX_ENTRY_SIZE		24

/* Writes an offsets index page
 * The page data must contain the entries
 * Returns 1 if successful or -1 on error
 */
static int pff_test_write_offsets_index_write_page(
            libbfio_handle_t *file_io_handle,
            uint8_t *page_data,
            uint8_t level,
            uint8_t number_of_entries,
            off64_t page_offset,
            uint64_t page_identifier,
            libcerror_error_t **error )
{
	static char *function = "pff_test_write_offsets_index_write_page";
	ssize_t write_count   = 0;

	/* The entries are followed by: the number of entries, the maximum number of entries,
	 * the entry size, the level and 4 bytes of padding
	 */
	page_data[ 488 ] = number_of_entries;
	page_data[ 489 ] = PFF_TEST_WRITE_OFFSETS_INDEX_PAGE_ENTRIES;
	page_data[ 490 ] = PFF_TEST_WRITE_OFFSETS_INDEX_ENTRY_SIZE;
	page_data[ 491 ] = level;
	page_data[ 492 ] = 0;
	page_data[ 493 ] = 0;
	page_data[ 494 ] = 0;
	page_data[ 495 ] = 0;

	if( libpff_write_trailer_write_page_data(
	     page_data,
	     LIBPFF_WRITE_PAGE_SIZE,
	     LIBPFF_INDEX_TYPE_OFFSET,
	     (uint64_t) page_offset,
	     page_identifier,
	     1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write page trailer.",
		 function );

		return( -1 );
	}
	if( libbfio_handle_seek_offset(
	     file_io_handle,
	     page_offset,
	     SEEK_SET,
	     error ) == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_SEEK_FAILED,
		 "%s: unable to seek page offset: %" PRIi64 ".",
		 function,
		 page_offset );

		return( -1 );
	}
	write_count = libbfio_handle_write_buffer(
	               file_io_handle,
	               page_data,
	               LIBPFF_WRITE_PAGE_SIZE,
	               error );

	if( write_count != (ssize_t) LIBPFF_WRITE_PAGE_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write page.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     page_data,
	     0,
	     LIBPFF_WRITE_PAGE_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear page data.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Creates an offsets index of the blocks of the NDB that were not deleted
 * The data of the NDB is flushed and the pages of the offsets index are written
 * at a distance behind it, hence the NDB should not be used to write more blocks
 * The file type, encryption type and file size of the IO handle are set
 * Make sure the value offsets_index is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_offsets_index_create(
     libpff_offsets_index_t **offsets_index,
     libpff_io_handle_t *io_handle,
     libpff_write_ndb_t *ndb,
     libbfio_handle_t *file_io_handle,
     libcerror_error_t **error )
{
	uint8_t page_data[ LIBPFF_WRITE_PAGE_SIZE ];

	off64_t *page_offsets          = NULL;
	uint64_t *page_identifiers     = NULL;
	uint64_t *page_keys            = NULL;
	uint8_t *entry_data            = NULL;
	static char *function          = "pff_test_write_offsets_index_create";
	off64_t file_offset            = 0;
	off64_t page_offset            = 0;
	size64_t file_size             = 0;
	size_t maximum_number_of_pages = 0;
	size_t new_number_of_pages     = 0;
	size_t number_of_pages         = 0;
	size_t page_index              = 0;
	uint64_t entry_index           = 0;
	uint64_t first_key             = 0;
	uint64_t identifier            = 0;
	uint64_t page_identifier       = 1;
	uint16_t data_size             = 0;
	uint8_t flags                  = 0;
	uint8_t level                  = 0;
	uint8_t number_of_entries      = 0;

	if( offsets_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid offsets index.",
		 function );

		return( -1 );
	}
	if( io_handle == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid IO handle.",
		 function );

		return( -1 );
	}
	if( ( ndb == NULL )
	 || ( ndb->io == NULL )
	 || ( ndb->block_index == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( libpff_write_io_flush(
	     ndb->io,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to flush write IO.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     page_data,
	     0,
	     LIBPFF_WRITE_PAGE_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear page data.",
		 function );

		return( -1 );
	}
	maximum_number_of_pages = (size_t) ( ndb->block_index->number_of_entries / PFF_TEST_WRITE_OFFSETS_INDEX_PAGE_ENTRIES ) + 1;

	page_keys = (uint64_t *) memory_allocate(
	                          sizeof( uint64_t ) * maximum_number_of_pages );

	page_identifiers = (uint64_t *) memory_allocate(
	                                 sizeof( uint64_t ) * maximum_number_of_pages );

	page_offsets = (off64_t *) memory_allocate(
	                            sizeof( off64_t ) * maximum_number_of_pages );

	if( ( page_keys == NULL )
	 || ( page_identifiers == NULL )
	 || ( page_offsets == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create page values.",
		 function );

		goto on_error;
	}
	page_offset  = ndb->io->size + LIBPFF_WRITE_PAGE_SIZE - 1;
	page_offset -= page_offset % LIBPFF_WRITE_PAGE_SIZE;
	page_offset += (off64_t) PFF_TEST_WRITE_OFFSETS_INDEX_DISTANCE;

	/* Write the leaf pages
	 */
	for( entry_index = 0;
	     entry_index < ndb->block_index->number_of_entries;
	     entry_index++ )
	{
		if( libpff_write_block_index_get_entry(
		     ndb->block_index,
		     entry_index,
		     &identifier,
		     &file_offset,
		     &data_size,
		     &flags,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve block index entry: %" PRIu64 ".",
			 function,
			 entry_index );

			goto on_error;
		}
		if( ( flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) != 0 )
		{
			continue;
		}
		if( number_of_entries == 0 )
		{
			first_key = identifier;
		}
		entry_data = &( page_data[ (size_t) number_of_entries * PFF_TEST_WRITE_OFFSETS_INDEX_ENTRY_SIZE ] );

		byte_stream_copy_from_uint64_little_endian(
		 entry_data,
		 identifier );

		byte_stream_copy_from_uint64_little_endian(
		 &( entry_data[ 8 ] ),
		 (uint64_t) file_offset );

		byte_stream_copy_from_uint16_little_endian(
		 &( entry_data[ 16 ] ),
		 data_size );

		/* The reference count
		 */
		entry_data[ 18 ] = 2;

		number_of_entries++;

		if( number_of_entries == PFF_TEST_WRITE_OFFSETS_INDEX_PAGE_ENTRIES )
		{
			if( pff_test_write_offsets_index_write_page(
			     file_io_handle,
			     page_data,
			     0,
			     number_of_entries,
			     page_offset,
			     page_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write leaf page.",
				 function );

				goto on_error;
			}
			page_keys[ number_of_pages ]        = first_key;
			page_identifiers[ number_of_pages ] = page_identifier;
			page_offsets[ number_of_pages ]     = page_offset;

			number_of_pages  += 1;
			page_identifier  += 1;
			page_offset      += LIBPFF_WRITE_PAGE_SIZE;
			number_of_entries = 0;
		}
	}
	if( ( number_of_entries > 0 )
	 || ( number_of_pages == 0 ) )
	{
		if( pff_test_write_offsets_index_write_page(
		     file_io_handle,
		     page_data,
		     0,
		     number_of_entries,
		     page_offset,
		     page_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write leaf page.",
			 function );

			goto on_error;
		}
		page_keys[ number_of_pages ]        = first_key;
		page_identifiers[ number_of_pages ] = page_identifier;
		page_offsets[ number_of_pages ]     = page_offset;

		number_of_pages  += 1;
		page_identifier  += 1;
		page_offset      += LIBPFF_WRITE_PAGE_SIZE;
		number_of_entries = 0;
	}
	/* Write the branch pages, level by level
	 */
	while( number_of_pages > 1 )
	{
		level              += 1;
		new_number_of_pages = 0;

		for( page_index = 0;
		     page_index < number_of_pages;
		     page_index++ )
		{
			if( number_of_entries == 0 )
			{
				first_key = page_keys[ page_index ];
			}
			entry_data = &( page_data[ (size_t) number_of_entries * PFF_TEST_WRITE_OFFSETS_INDEX_ENTRY_SIZE ] );

			byte_stream_copy_from_uint64_little_endian(
			 entry_data,
			 page_keys[ page_index ] );

			byte_stream_copy_from_uint64_little_endian(
			 &( entry_data[ 8 ] ),
			 page_identifiers[ page_index ] );

			byte_stream_copy_from_uint64_little_endian(
			 &( entry_data[ 16 ] ),
			 (uint64_t) page_offsets[ page_index ] );

			number_of_entries++;

			if( ( number_of_entries == PFF_TEST_WRITE_OFFSETS_INDEX_PAGE_ENTRIES )
			 || ( page_index == ( number_of_pages - 1 ) ) )
			{
				if( pff_test_write_offsets_index_write_page(
				     file_io_handle,
				     page_data,
				     level,
				     number_of_entries,
				     page_offset,
				     page_identifier,
				     error ) != 1 )
				{
					libcerror_error_set(
					 error,
					 LIBCERROR_ERROR_DOMAIN_IO,
					 LIBCERROR_IO_ERROR_WRITE_FAILED,
					 "%s: unable to write branch page.",
					 function );

					goto on_error;
				}
				/* The values of the pages of the previous level
				 * that were already used are overwritten
				 */
				page_keys[ new_number_of_pages ]        = first_key;
				page_identifiers[ new_number_of_pages ] = page_identifier;
				page_offsets[ new_number_of_pages ]     = page_offset;

				new_number_of_pages += 1;
				page_identifier     += 1;
				page_offset         += LIBPFF_WRITE_PAGE_SIZE;
				number_of_entries    = 0;
			}
		}
		number_of_pages = new_number_of_pages;
	}
	if( libbfio_handle_get_size(
	     file_io_handle,
	     &file_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve file size.",
		 function );

		goto on_error;
	}
	io_handle->file_type       = LIBPFF_FILE_TYPE_64BIT;
	io_handle->encryption_type = ndb->encryption_type;
	io_handle->file_size       = file_size;

	if( libpff_offsets_index_initialize(
	     offsets_index,
	     page_offsets[ 0 ],
	     page_identifiers[ 0 ],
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
	memory_free(
	 page_offsets );

	memory_free(
	 page_identifiers );

	memory_free(
	 page_keys );

	return( 1 );

on_error:
	if( page_offsets != NULL )
	{
		memory_free(
		 page_offsets );
	}
	if( page_identifiers != NULL )
	{
		memory_free(
		 page_identifiers );
	}
	if( page_keys != NULL )
	{
		memory_free(
		 page_keys );
	}
	return( -1 );
}

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

