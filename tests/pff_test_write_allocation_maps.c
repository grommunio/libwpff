/*
 * Library write allocation maps functions test program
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
#include <types.h>

#if defined( HAVE_STDLIB_H ) || defined( WINAPI )
#include <stdlib.h>
#endif

#include "pff_test_libbfio.h"
#include "pff_test_libcdata.h"
#include "pff_test_libcerror.h"
#include "pff_test_libpff.h"
#include "pff_test_macros.h"
#include "pff_test_memory.h"
#include "pff_test_unused.h"
#include "pff_test_write_sparse_io.h"

#include "../libpff/libpff_allocation_table.h"
#include "../libpff/libpff_checksum.h"
#include "../libpff/libpff_definitions.h"
#include "../libpff/libpff_write_allocation_maps.h"
#include "../libpff/libpff_write_allocator.h"
#include "../libpff/libpff_write_block_index.h"
#include "../libpff/libpff_write_definitions.h"
#include "../libpff/libpff_write_index_tree.h"
#include "../libpff/libpff_write_io.h"
#include "../libpff/libpff_write_trailer.h"

#define PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, 1 ); \
	PFF_TEST_ASSERT_IS_NULL( "error", error );

#define PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE( result, error ) \
	PFF_TEST_ASSERT_EQUAL_INT( "result", result, -1 ); \
	PFF_TEST_ASSERT_IS_NOT_NULL( "error", error ); \
	libcerror_error_free( &error );

/* The offset and the size of a section
 */
#define PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( section ) \
	( (off64_t) 0x4400 + ( (off64_t) ( section ) * 0x3e000 ) )

#define PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_SIZE	0x3e000

/* The trailer of the density list of an empty file written by Outlook
 * Which has the (page) identifier 0x17f, the 496 bytes before it are 0
 */
uint8_t pff_test_write_allocation_maps_density_list_trailer1[ 16 ] = {
	0x86, 0x86, 0x7f, 0x43, 0x00, 0x00, 0x00, 0x00, 0x7f, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

typedef struct pff_test_write_allocation_maps_tracking_io pff_test_write_allocation_maps_tracking_io_t;

struct pff_test_write_allocation_maps_tracking_io
{
	/* The file IO handle the data is passed to
	 * The handle is not owned by the tracking IO
	 */
	libbfio_handle_t *file_io_handle;

	/* The current offset
	 */
	off64_t current_offset;

	/* The offset of the first byte after the data of the last write call
	 */
	off64_t last_write_end_offset;

	/* The number of write calls
	 */
	int number_of_writes;

	/* The number of write calls at an offset before the end of
	 * the data of the previous write call
	 */
	int number_of_backward_writes;
};

typedef struct pff_test_write_allocation_maps_environment pff_test_write_allocation_maps_environment_t;

struct pff_test_write_allocation_maps_environment
{
	/* The file IO handle
	 */
	libbfio_handle_t *file_io_handle;

	/* The tracking IO, which is owned by the tracking file IO handle
	 */
	pff_test_write_allocation_maps_tracking_io_t *tracking_io;

	/* The tracking file IO handle, which passes the data on to the file IO handle
	 * and keeps track of the order of the write calls
	 */
	libbfio_handle_t *tracking_file_io_handle;

	/* The write IO
	 */
	libpff_write_io_t *io;

	/* The allocator
	 */
	libpff_write_allocator_t *allocator;

	/* The block index
	 */
	libpff_write_block_index_t *block_index;

	/* The page extents
	 */
	libpff_write_page_extents_t *page_extents;

	/* The number of sections
	 */
	uint32_t number_of_sections;

	/* The expected bitmaps of the allocation tables, 496 bytes per section,
	 * which are determined independent of the library
	 */
	uint8_t *expected_bitmaps;

	/* The state of the pseudo random number generator
	 */
	uint32_t random_state;
};

/* Retrieves a pseudo random number
 * Returns the number
 */
uint32_t pff_test_write_allocation_maps_get_random_number(
          pff_test_write_allocation_maps_environment_t *environment )
{
	environment->random_state = ( environment->random_state * 1103515245UL ) + 12345UL;

	return( ( environment->random_state >> 8 ) & 0x00ffffffUL );
}

/* Determines the size of the pages at the start of a section
 * Returns the size
 */
uint32_t pff_test_write_allocation_maps_get_prefix_size(
          uint32_t section )
{
	uint32_t prefix_size = 0x200;

	if( ( section % 8 ) == 0 )
	{
		prefix_size += 0x200;
	}
	if( ( section >= 128 )
	 && ( ( ( section - 128 ) % 496 ) == 0 ) )
	{
		prefix_size += 0x200;
	}
	if( ( section >= 8192 )
	 && ( ( ( section - 8192 ) % 31744 ) == 0 ) )
	{
		prefix_size += 0x400;
	}
	return( prefix_size );
}

/* Marks a range of the file as allocated in the expected bitmaps
 */
void pff_test_write_allocation_maps_mark_expected(
      pff_test_write_allocation_maps_environment_t *environment,
      off64_t offset,
      uint32_t size )
{
	uint64_t slot = 0;

	for( slot = (uint64_t) ( offset - 0x4400 ) / 64;
	     slot < ( (uint64_t) ( offset - 0x4400 + size ) / 64 );
	     slot++ )
	{
		environment->expected_bitmaps[ slot >> 3 ] |= (uint8_t) ( 0x80 >> ( slot & 7 ) );
	}
}

/* Determines the number of free slots and the longest run of free slots, limited to 255,
 * of a section in the expected bitmaps
 */
void pff_test_write_allocation_maps_get_expected_free_values(
      pff_test_write_allocation_maps_environment_t *environment,
      uint32_t section,
      uint32_t *number_of_free_slots,
      uint8_t *longest_free_run )
{
	const uint8_t *bitmap    = NULL;
	uint32_t free_run        = 0;
	uint32_t longest_run     = 0;
	uint32_t number_of_slots = 0;
	uint32_t slot            = 0;

	bitmap = &( environment->expected_bitmaps[ (size_t) section * 496 ] );

	for( slot = 0;
	     slot < 3968;
	     slot++ )
	{
		if( ( bitmap[ slot >> 3 ] & ( 0x80 >> ( slot & 7 ) ) ) != 0 )
		{
			free_run = 0;

			continue;
		}
		number_of_slots++;
		free_run++;

		if( free_run > longest_run )
		{
			longest_run = free_run;
		}
	}
	*number_of_free_slots = number_of_slots;
	*longest_free_run     = (uint8_t) ( ( longest_run > 255 ) ? 255 : longest_run );
}

/* Frees a tracking IO
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_allocation_maps_tracking_io_free(
     pff_test_write_allocation_maps_tracking_io_t **tracking_io,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	if( ( tracking_io != NULL )
	 && ( *tracking_io != NULL ) )
	{
		memory_free(
		 *tracking_io );

		*tracking_io = NULL;
	}
	return( 1 );
}

/* Opens a tracking IO, the file IO handle it passes the data to must be open
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_allocation_maps_tracking_io_open(
     pff_test_write_allocation_maps_tracking_io_t *tracking_io,
     int access_flags PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error )
{
	PFF_TEST_UNREFERENCED_PARAMETER( access_flags )

	tracking_io->current_offset = 0;

	return( libbfio_handle_is_open(
	         tracking_io->file_io_handle,
	         error ) );
}

/* Closes a tracking IO, the file IO handle it passes the data to remains open
 * Returns 0 if successful or -1 on error
 */
int pff_test_write_allocation_maps_tracking_io_close(
     pff_test_write_allocation_maps_tracking_io_t *tracking_io PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( tracking_io )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	return( 0 );
}

/* Reads data at the current offset of a tracking IO
 * Returns the number of bytes read or -1 on error
 */
ssize_t pff_test_write_allocation_maps_tracking_io_read(
         pff_test_write_allocation_maps_tracking_io_t *tracking_io,
         uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	ssize_t read_count = 0;

	read_count = libbfio_handle_read_buffer_at_offset(
	              tracking_io->file_io_handle,
	              buffer,
	              size,
	              tracking_io->current_offset,
	              error );

	if( read_count > 0 )
	{
		tracking_io->current_offset += read_count;
	}
	return( read_count );
}

/* Writes data at the current offset of a tracking IO
 * Returns the number of bytes written or -1 on error
 */
ssize_t pff_test_write_allocation_maps_tracking_io_write(
         pff_test_write_allocation_maps_tracking_io_t *tracking_io,
         const uint8_t *buffer,
         size_t size,
         libcerror_error_t **error )
{
	ssize_t write_count = 0;

	tracking_io->number_of_writes += 1;

	if( tracking_io->current_offset < tracking_io->last_write_end_offset )
	{
		tracking_io->number_of_backward_writes += 1;
	}
	write_count = libbfio_handle_write_buffer_at_offset(
	               tracking_io->file_io_handle,
	               buffer,
	               size,
	               tracking_io->current_offset,
	               error );

	if( write_count > 0 )
	{
		tracking_io->current_offset += write_count;
	}
	tracking_io->last_write_end_offset = tracking_io->current_offset;

	return( write_count );
}

/* Seeks an offset in a tracking IO
 * Returns the offset if successful or -1 on error
 */
off64_t pff_test_write_allocation_maps_tracking_io_seek_offset(
         pff_test_write_allocation_maps_tracking_io_t *tracking_io,
         off64_t offset,
         int whence,
         libcerror_error_t **error )
{
	size64_t size = 0;

	if( whence == SEEK_CUR )
	{
		offset += tracking_io->current_offset;
	}
	else if( whence == SEEK_END )
	{
		if( libbfio_handle_get_size(
		     tracking_io->file_io_handle,
		     &size,
		     error ) != 1 )
		{
			return( -1 );
		}
		offset += (off64_t) size;
	}
	else if( whence != SEEK_SET )
	{
		return( -1 );
	}
	if( offset < 0 )
	{
		return( -1 );
	}
	tracking_io->current_offset = offset;

	return( offset );
}

/* Determines if the file of a tracking IO exists
 * Returns 1 if the file exists or -1 on error
 */
int pff_test_write_allocation_maps_tracking_io_exists(
     pff_test_write_allocation_maps_tracking_io_t *tracking_io PFF_TEST_ATTRIBUTE_UNUSED,
     libcerror_error_t **error PFF_TEST_ATTRIBUTE_UNUSED )
{
	PFF_TEST_UNREFERENCED_PARAMETER( tracking_io )
	PFF_TEST_UNREFERENCED_PARAMETER( error )

	return( 1 );
}

/* Determines if a tracking IO is open
 * Returns 1 if open, 0 if not or -1 on error
 */
int pff_test_write_allocation_maps_tracking_io_is_open(
     pff_test_write_allocation_maps_tracking_io_t *tracking_io,
     libcerror_error_t **error )
{
	return( libbfio_handle_is_open(
	         tracking_io->file_io_handle,
	         error ) );
}

/* Retrieves the size of the file of a tracking IO
 * Returns 1 if successful or -1 on error
 */
int pff_test_write_allocation_maps_tracking_io_get_size(
     pff_test_write_allocation_maps_tracking_io_t *tracking_io,
     size64_t *size,
     libcerror_error_t **error )
{
	return( libbfio_handle_get_size(
	         tracking_io->file_io_handle,
	         size,
	         error ) );
}

/* Creates the environment of the allocation maps: a file IO handle that stores the data
 * that was written in memory, a tracking file IO handle on top of it that keeps track of
 * the order of the write calls, a write IO, an allocator, a block index, page extents
 * and the expected bitmaps in which the pages at the start of the sections are marked
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_environment_open(
     pff_test_write_allocation_maps_environment_t *environment,
     uint32_t number_of_sections )
{
	libcerror_error_t *error = NULL;
	uint32_t section         = 0;
	int result               = 0;

	memory_set(
	 environment,
	 0,
	 sizeof( pff_test_write_allocation_maps_environment_t ) );

	environment->number_of_sections = number_of_sections;
	environment->random_state       = number_of_sections;

	environment->expected_bitmaps = (uint8_t *) memory_allocate(
	                                             (size_t) number_of_sections * 496 );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "environment->expected_bitmaps",
	 environment->expected_bitmaps );

	memory_set(
	 environment->expected_bitmaps,
	 0,
	 (size_t) number_of_sections * 496 );

	for( section = 0;
	     section < number_of_sections;
	     section++ )
	{
		pff_test_write_allocation_maps_mark_expected(
		 environment,
		 PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( section ),
		 pff_test_write_allocation_maps_get_prefix_size(
		  section ) );
	}
	result = pff_test_write_sparse_io_initialize(
	          &( environment->file_io_handle ),
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          environment->file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	environment->tracking_io = (pff_test_write_allocation_maps_tracking_io_t *) memory_allocate(
	                                                                             sizeof( pff_test_write_allocation_maps_tracking_io_t ) );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "environment->tracking_io",
	 environment->tracking_io );

	memory_set(
	 environment->tracking_io,
	 0,
	 sizeof( pff_test_write_allocation_maps_tracking_io_t ) );

	environment->tracking_io->file_io_handle = environment->file_io_handle;

	result = libbfio_handle_initialize(
	          &( environment->tracking_file_io_handle ),
	          (intptr_t *) environment->tracking_io,
	          (int (*)(intptr_t **, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_free,
	          NULL,
	          (int (*)(intptr_t *, int, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_open,
	          (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_close,
	          (ssize_t (*)(intptr_t *, uint8_t *, size_t, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_read,
	          (ssize_t (*)(intptr_t *, const uint8_t *, size_t, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_write,
	          (off64_t (*)(intptr_t *, off64_t, int, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_seek_offset,
	          (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_exists,
	          (int (*)(intptr_t *, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_is_open,
	          (int (*)(intptr_t *, size64_t *, libcerror_error_t **)) pff_test_write_allocation_maps_tracking_io_get_size,
	          LIBBFIO_FLAG_IO_HANDLE_MANAGED,
	          &error );

	if( result != 1 )
	{
		memory_free(
		 environment->tracking_io );

		environment->tracking_io = NULL;
	}
	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libbfio_handle_open(
	          environment->tracking_file_io_handle,
	          LIBBFIO_OPEN_READ_WRITE_TRUNCATE,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_io_initialize(
	          &( environment->io ),
	          environment->tracking_file_io_handle,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocator_initialize(
	          &( environment->allocator ),
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_block_index_initialize(
	          &( environment->block_index ),
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_page_extents_initialize(
	          &( environment->page_extents ),
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Frees the environment of the allocation maps
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_environment_close(
     pff_test_write_allocation_maps_environment_t *environment )
{
	if( environment->page_extents != NULL )
	{
		libpff_write_page_extents_free(
		 &( environment->page_extents ),
		 NULL );
	}
	if( environment->block_index != NULL )
	{
		libpff_write_block_index_free(
		 &( environment->block_index ),
		 NULL );
	}
	if( environment->allocator != NULL )
	{
		libpff_write_allocator_free(
		 &( environment->allocator ),
		 NULL );
	}
	if( environment->io != NULL )
	{
		libpff_write_io_free(
		 &( environment->io ),
		 NULL );
	}
	if( environment->tracking_file_io_handle != NULL )
	{
		libbfio_handle_close(
		 environment->tracking_file_io_handle,
		 NULL );

		libbfio_handle_free(
		 &( environment->tracking_file_io_handle ),
		 NULL );

		environment->tracking_io = NULL;
	}
	if( environment->file_io_handle != NULL )
	{
		libbfio_handle_close(
		 environment->file_io_handle,
		 NULL );

		libbfio_handle_free(
		 &( environment->file_io_handle ),
		 NULL );
	}
	if( environment->expected_bitmaps != NULL )
	{
		memory_free(
		 environment->expected_bitmaps );

		environment->expected_bitmaps = NULL;
	}
	return( 1 );
}

/* Adds a block to the block index and, if it is not deleted, to the expected bitmaps
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_add_block(
     pff_test_write_allocation_maps_environment_t *environment,
     uint16_t data_size,
     uint8_t is_deleted )
{
	libcerror_error_t *error = NULL;
	off64_t block_offset     = 0;
	uint64_t identifier      = 0;
	uint32_t block_size      = 0;
	int result               = 0;

	block_size = ( ( (uint32_t) data_size + 16 + 63 ) / 64 ) * 64;

	result = libpff_write_allocator_allocate(
	          environment->allocator,
	          block_size,
	          64,
	          &block_offset,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_block_index_append(
	          environment->block_index,
	          block_offset,
	          data_size,
	          (uint8_t) ( data_size & 1 ),
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	if( is_deleted != 0 )
	{
		result = libpff_write_block_index_mark_deleted(
		          environment->block_index,
		          ( identifier >> 2 ) - 1,
		          1,
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );
	}
	else
	{
		pff_test_write_allocation_maps_mark_expected(
		 environment,
		 block_offset,
		 block_size );
	}
	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Adds a page to the page extents and to the expected bitmaps
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_add_page(
     pff_test_write_allocation_maps_environment_t *environment )
{
	libcerror_error_t *error = NULL;
	off64_t page_offset      = 0;
	int result               = 0;

	result = libpff_write_allocator_allocate(
	          environment->allocator,
	          512,
	          512,
	          &page_offset,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_page_extents_append_page(
	          environment->page_extents,
	          page_offset,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	pff_test_write_allocation_maps_mark_expected(
	 environment,
	 page_offset,
	 512 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Fills the sections with a synthetic layout of blocks, of which some are deleted, and pages
 * A section is left empty, is filled partially, is filled up to less than a block or
 * is filled completely
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_fill_sections(
     pff_test_write_allocation_maps_environment_t *environment,
     uint32_t maximum_number_of_allocations )
{
	off64_t section_end_offset     = 0;
	off64_t section_offset         = 0;
	uint32_t allocation_index      = 0;
	uint32_t number_of_allocations = 0;
	uint32_t random_number         = 0;
	uint32_t remaining_size        = 0;
	uint32_t section               = 0;
	uint32_t section_type          = 0;
	int result                     = 0;

	for( section = 0;
	     section < environment->number_of_sections;
	     section++ )
	{
		section_offset     = PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( section );
		section_end_offset = section_offset + PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_SIZE;

		if( environment->allocator->cursor < section_offset )
		{
			environment->allocator->cursor = section_offset;
		}
		section_type = pff_test_write_allocation_maps_get_random_number(
		                environment ) % 16;

		if( section_type == 0 )
		{
			/* An empty section
			 */
			continue;
		}
		if( section_type == 1 )
		{
			/* A section without free slots
			 */
			environment->allocator->cursor = section_offset + pff_test_write_allocation_maps_get_prefix_size(
			                                                   section );

			while( ( section_end_offset - environment->allocator->cursor ) >= 8192 )
			{
				result = pff_test_write_allocation_maps_add_block(
				          environment,
				          8176,
				          0 );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );
			}
			remaining_size = (uint32_t) ( section_end_offset - environment->allocator->cursor );

			if( remaining_size > 0 )
			{
				result = pff_test_write_allocation_maps_add_block(
				          environment,
				          (uint16_t) ( remaining_size - 16 ),
				          0 );

				PFF_TEST_ASSERT_EQUAL_INT(
				 "result",
				 result,
				 1 );
			}
			PFF_TEST_ASSERT_EQUAL_UINT64(
			 "environment->allocator->cursor",
			 (uint64_t) environment->allocator->cursor,
			 (uint64_t) section_end_offset );

			continue;
		}
		if( section_type < 4 )
		{
			/* A section that is filled until an allocation could leave the section
			 */
			number_of_allocations = 0xffffffffUL;
		}
		else
		{
			number_of_allocations = 1 + ( pff_test_write_allocation_maps_get_random_number(
			                               environment ) % maximum_number_of_allocations );
		}
		for( allocation_index = 0;
		     allocation_index < number_of_allocations;
		     allocation_index++ )
		{
			if( ( section_end_offset - environment->allocator->cursor ) < ( 8192 + 512 ) )
			{
				break;
			}
			random_number = pff_test_write_allocation_maps_get_random_number(
			                 environment );

			if( ( random_number % 8 ) == 0 )
			{
				result = pff_test_write_allocation_maps_add_page(
				          environment );
			}
			else
			{
				result = pff_test_write_allocation_maps_add_block(
				          environment,
				          (uint16_t) ( 1 + ( ( random_number >> 3 ) % 8176 ) ),
				          (uint8_t) ( ( ( random_number >> 16 ) % 8 ) == 0 ) );
			}
			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );
		}
	}
	return( 1 );

on_error:
	return( 0 );
}

/* Reads a page and checks its trailer
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_read_page(
     pff_test_write_allocation_maps_environment_t *environment,
     off64_t page_offset,
     uint8_t page_type,
     uint64_t page_identifier,
     uint16_t signature,
     uint8_t *page_data )
{
	libcerror_error_t *error     = NULL;
	ssize_t read_count           = 0;
	uint64_t stored_identifier   = 0;
	uint32_t calculated_checksum = 0;
	uint32_t stored_checksum     = 0;
	uint16_t stored_signature    = 0;
	int result                   = 0;

	read_count = libbfio_handle_read_buffer_at_offset(
	              environment->file_io_handle,
	              page_data,
	              512,
	              page_offset,
	              &error );

	PFF_TEST_ASSERT_EQUAL_SSIZE(
	 "read_count",
	 read_count,
	 (ssize_t) 512 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "page_data[ 496 ]",
	 page_data[ 496 ],
	 page_type );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "page_data[ 497 ]",
	 page_data[ 497 ],
	 page_type );

	byte_stream_copy_to_uint16_little_endian(
	 &( page_data[ 498 ] ),
	 stored_signature );

	byte_stream_copy_to_uint32_little_endian(
	 &( page_data[ 500 ] ),
	 stored_checksum );

	byte_stream_copy_to_uint64_little_endian(
	 &( page_data[ 504 ] ),
	 stored_identifier );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "stored_signature",
	 stored_signature,
	 signature );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "stored_identifier",
	 stored_identifier,
	 page_identifier );

	result = libpff_checksum_calculate_weak_crc32(
	          &calculated_checksum,
	          page_data,
	          496,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "stored_checksum",
	 stored_checksum,
	 calculated_checksum );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	fprintf(
	 stdout,
	 "page type: 0x%02" PRIx8 " at offset: 0x%08" PRIx64 "\n",
	 page_type,
	 (uint64_t) page_offset );

	return( 0 );
}

/* Checks the maps that were written against the expected bitmaps
 * Every allocation table is also read with libpff_allocation_table_read_file_io_handle
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_check_maps(
     pff_test_write_allocation_maps_environment_t *environment,
     uint64_t free_data_size,
     const libpff_write_density_list_t *density_list,
     uint64_t density_list_identifier,
     uint32_t options )
{
	uint8_t bitmap[ 496 ];
	uint8_t page_data[ 512 ];

	libcdata_range_list_t *unallocated_block_list = NULL;
	libcerror_error_t *error                      = NULL;
	uint32_t *section_free_slots                  = NULL;
	uint8_t *section_longest_free_runs            = NULL;
	intptr_t *range_value                         = NULL;
	off64_t section_offset                        = 0;
	uint64_t expected_free_data_size              = 0;
	uint64_t range_size                           = 0;
	uint64_t range_start                          = 0;
	uint64_t slot                                 = 0;
	uint32_t best_section                         = 0;
	uint32_t current_page                         = 0;
	uint32_t entry_value                          = 0;
	uint32_t map_index                            = 0;
	uint32_t number_of_sections                   = 0;
	uint32_t section                              = 0;
	uint16_t signature                            = 0;
	int entry_index                               = 0;
	int expected_number_of_entries                = 0;
	int number_of_ranges                          = 0;
	int range_index                               = 0;
	int result                                    = 0;

	number_of_sections = environment->number_of_sections;

	section_free_slots = (uint32_t *) memory_allocate(
	                                   sizeof( uint32_t ) * number_of_sections );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "section_free_slots",
	 section_free_slots );

	section_longest_free_runs = (uint8_t *) memory_allocate(
	                                         sizeof( uint8_t ) * number_of_sections );

	PFF_TEST_ASSERT_IS_NOT_NULL(
	 "section_longest_free_runs",
	 section_longest_free_runs );

	for( section = 0;
	     section < number_of_sections;
	     section++ )
	{
		section_offset = PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( section );

		pff_test_write_allocation_maps_get_expected_free_values(
		 environment,
		 section,
		 &( section_free_slots[ section ] ),
		 &( section_longest_free_runs[ section ] ) );

		expected_free_data_size += (uint64_t) section_free_slots[ section ] * 64;

		/* The (data) allocation table
		 */
		result = pff_test_write_allocation_maps_read_page(
		          environment,
		          section_offset,
		          0x84,
		          (uint64_t) section_offset,
		          0,
		          page_data );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		result = memory_compare(
		          page_data,
		          &( environment->expected_bitmaps[ (size_t) section * 496 ] ),
		          496 );

		if( result != 0 )
		{
			fprintf(
			 stdout,
			 "%s:%d allocation table of section: %" PRIu32 " does not match\n",
			 __FILE__,
			 __LINE__,
			 section );

			goto on_error;
		}
		/* Read the (data) allocation table with the library and
		 * create a bitmap of the unallocated blocks
		 */
		result = libcdata_range_list_initialize(
		          &unallocated_block_list,
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_allocation_table_read_file_io_handle(
		          unallocated_block_list,
		          environment->file_io_handle,
		          section_offset,
		          LIBPFF_FILE_TYPE_64BIT,
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );

		result = libcdata_range_list_get_number_of_elements(
		          unallocated_block_list,
		          &number_of_ranges,
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );

		memory_set(
		 bitmap,
		 0xff,
		 496 );

		for( range_index = 0;
		     range_index < number_of_ranges;
		     range_index++ )
		{
			result = libcdata_range_list_get_range_by_index(
			          unallocated_block_list,
			          range_index,
			          &range_start,
			          &range_size,
			          &range_value,
			          &error );

			PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
			 result,
			 error );

			if( ( range_start < (uint64_t) section_offset )
			 || ( ( range_start + range_size ) > (uint64_t) ( section_offset + PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_SIZE ) )
			 || ( ( range_start % 64 ) != 0 )
			 || ( ( range_size % 64 ) != 0 ) )
			{
				fprintf(
				 stdout,
				 "%s:%d unallocated range: 0x%08" PRIx64 " size: %" PRIu64 " of section: %" PRIu32 " out of bounds\n",
				 __FILE__,
				 __LINE__,
				 range_start,
				 range_size,
				 section );

				goto on_error;
			}
			for( slot = ( range_start - (uint64_t) section_offset ) / 64;
			     slot < ( ( range_start + range_size - (uint64_t) section_offset ) / 64 );
			     slot++ )
			{
				bitmap[ slot >> 3 ] &= (uint8_t) ~( 0x80 >> ( slot & 7 ) );
			}
		}
		result = libcdata_range_list_free(
		          &unallocated_block_list,
		          NULL,
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );

		result = memory_compare(
		          bitmap,
		          &( environment->expected_bitmaps[ (size_t) section * 496 ] ),
		          496 );

		if( result != 0 )
		{
			fprintf(
			 stdout,
			 "%s:%d unallocated blocks of section: %" PRIu32 " do not match\n",
			 __FILE__,
			 __LINE__,
			 section );

			goto on_error;
		}
		/* The page allocation table
		 */
		if( ( section % 8 ) == 0 )
		{
			result = pff_test_write_allocation_maps_read_page(
			          environment,
			          section_offset + 0x200,
			          0x83,
			          (uint64_t) section_offset + 0x200,
			          0,
			          page_data );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			for( map_index = 0;
			     map_index < 496;
			     map_index++ )
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "page_data[ map_index ]",
				 page_data[ map_index ],
				 0xff );
			}
			result = libcdata_range_list_initialize(
			          &unallocated_block_list,
			          &error );

			PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
			 result,
			 error );

			result = libpff_allocation_table_read_file_io_handle(
			          unallocated_block_list,
			          environment->file_io_handle,
			          section_offset + 0x200,
			          LIBPFF_FILE_TYPE_64BIT,
			          &error );

			PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
			 result,
			 error );

			result = libcdata_range_list_get_number_of_elements(
			          unallocated_block_list,
			          &number_of_ranges,
			          &error );

			PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
			 result,
			 error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "number_of_ranges",
			 number_of_ranges,
			 0 );

			result = libcdata_range_list_free(
			          &unallocated_block_list,
			          NULL,
			          &error );

			PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
			 result,
			 error );
		}
		/* The page free map and the reserved page that follows it
		 */
		if( ( section >= 8192 )
		 && ( ( ( section - 8192 ) % 31744 ) == 0 ) )
		{
			result = pff_test_write_allocation_maps_read_page(
			          environment,
			          section_offset + 0x400,
			          0x85,
			          (uint64_t) section_offset + 0x400,
			          0,
			          page_data );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 1 );

			for( map_index = 0;
			     map_index < 496;
			     map_index++ )
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "page_data[ map_index ]",
				 page_data[ map_index ],
				 0xff );
			}
			result = (int) libbfio_handle_read_buffer_at_offset(
			                environment->file_io_handle,
			                page_data,
			                512,
			                section_offset + 0x600,
			                &error );

			PFF_TEST_ASSERT_EQUAL_INT(
			 "result",
			 result,
			 512 );

			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			for( map_index = 0;
			     map_index < 512;
			     map_index++ )
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "page_data[ map_index ]",
				 page_data[ map_index ],
				 0 );
			}
			/* The first 4 pages (32 slots) of the section are allocated
			 */
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "expected_bitmaps[ 3 ]",
			 environment->expected_bitmaps[ ( (size_t) section * 496 ) + 3 ],
			 0xff );
		}
	}
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "free_data_size",
	 free_data_size,
	 expected_free_data_size );

	/* The (data) free maps
	 */
	for( section = 128;
	     section < number_of_sections;
	     section += 496 )
	{
		section_offset = PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( section );

		result = pff_test_write_allocation_maps_read_page(
		          environment,
		          section_offset + 0x400,
		          0x82,
		          (uint64_t) section_offset + 0x400,
		          0,
		          page_data );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );

		for( map_index = 0;
		     map_index < 496;
		     map_index++ )
		{
			if( ( section + map_index ) < number_of_sections )
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "page_data[ map_index ]",
				 page_data[ map_index ],
				 section_longest_free_runs[ section + map_index ] );
			}
			else
			{
				PFF_TEST_ASSERT_EQUAL_UINT8(
				 "page_data[ map_index ]",
				 page_data[ map_index ],
				 0 );
			}
		}
	}
	/* The density list
	 */
	result = (int) libbfio_handle_read_buffer_at_offset(
	                environment->file_io_handle,
	                page_data,
	                512,
	                0x4200,
	                &error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 512 );

	PFF_TEST_ASSERT_IS_NULL(
	 "error",
	 error );

	result = libpff_write_trailer_calculate_signature(
	          0x4200,
	          density_list_identifier,
	          &signature,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_allocation_maps_read_page(
	          environment,
	          0x4200,
	          0x86,
	          density_list_identifier,
	          signature,
	          page_data );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	if( ( number_of_sections == 1 )
	 || ( ( options & LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY ) != 0 ) )
	{
		for( map_index = 0;
		     map_index < 496;
		     map_index++ )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "page_data[ map_index ]",
			 page_data[ map_index ],
			 0 );
		}
	}
	else
	{
		/* The backfill complete flag
		 */
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "page_data[ 0 ]",
		 page_data[ 0 ],
		 0x01 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "page_data[ 2 ]",
		 page_data[ 2 ],
		 0 );

		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "page_data[ 3 ]",
		 page_data[ 3 ],
		 0 );

		byte_stream_copy_to_uint32_little_endian(
		 &( page_data[ 4 ] ),
		 current_page );

		PFF_TEST_ASSERT_EQUAL_UINT32(
		 "current_page",
		 current_page,
		 number_of_sections - 1 );

		/* Determine the expected entries by repeatedly selecting the section with
		 * the most free slots, of the sections with the same number of free slots
		 * the first one, the last section is not part of the density list
		 */
		for( entry_index = 0;
		     entry_index < 119;
		     entry_index++ )
		{
			best_section = number_of_sections;

			for( section = 0;
			     section < ( number_of_sections - 1 );
			     section++ )
			{
				if( section_free_slots[ section ] == 0 )
				{
					continue;
				}
				if( ( best_section == number_of_sections )
				 || ( section_free_slots[ section ] > section_free_slots[ best_section ] ) )
				{
					best_section = section;
				}
			}
			if( best_section == number_of_sections )
			{
				break;
			}
			byte_stream_copy_to_uint32_little_endian(
			 &( page_data[ 8 + ( entry_index * 4 ) ] ),
			 entry_value );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "entry_value",
			 entry_value,
			 ( best_section | ( section_free_slots[ best_section ] << 20 ) ) );

			PFF_TEST_ASSERT_EQUAL_UINT32(
			 "density_list->sections[ entry_index ]",
			 density_list->sections[ entry_index ],
			 best_section );

			PFF_TEST_ASSERT_EQUAL_UINT16(
			 "density_list->number_of_free_slots[ entry_index ]",
			 density_list->number_of_free_slots[ entry_index ],
			 (uint16_t) section_free_slots[ best_section ] );

			section_free_slots[ best_section ] = 0;

			expected_number_of_entries++;
		}
		PFF_TEST_ASSERT_EQUAL_UINT8(
		 "page_data[ 1 ]",
		 page_data[ 1 ],
		 (uint8_t) expected_number_of_entries );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "density_list->number_of_entries",
		 density_list->number_of_entries,
		 expected_number_of_entries );

		for( map_index = 8 + ( (uint32_t) expected_number_of_entries * 4 );
		     map_index < 496;
		     map_index++ )
		{
			PFF_TEST_ASSERT_EQUAL_UINT8(
			 "page_data[ map_index ]",
			 page_data[ map_index ],
			 0 );
		}
	}
	memory_free(
	 section_longest_free_runs );

	memory_free(
	 section_free_slots );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	if( unallocated_block_list != NULL )
	{
		libcdata_range_list_free(
		 &unallocated_block_list,
		 NULL,
		 NULL );
	}
	if( section_longest_free_runs != NULL )
	{
		memory_free(
		 section_longest_free_runs );
	}
	if( section_free_slots != NULL )
	{
		memory_free(
		 section_free_slots );
	}
	return( 0 );
}

/* Tests writing the allocation maps of a file of a specific number of sections
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_write_with_number_of_sections(
     uint32_t number_of_sections,
     uint32_t maximum_number_of_allocations,
     uint32_t options )
{
	libpff_write_density_list_t density_list;
	pff_test_write_allocation_maps_environment_t environment;

	libcerror_error_t *error         = NULL;
	uint64_t density_list_identifier = 0;
	uint64_t free_data_size          = 0;
	uint32_t number_of_pages         = 0;
	int result                       = 0;

	result = pff_test_write_allocation_maps_environment_open(
	          &environment,
	          number_of_sections );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_allocation_maps_fill_sections(
	          &environment,
	          maximum_number_of_allocations );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* The file must have the size of the sections
	 */
	result = libpff_write_io_append_zero_bytes(
	          environment.io,
	          (size64_t) PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( number_of_sections ) - 512,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          number_of_sections,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_io_append_zero_bytes(
	          environment.io,
	          512,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	/* The maps must be written in ascending order of file offset,
	 * one write call per page
	 */
	result = libpff_write_io_flush(
	          environment.io,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	environment.tracking_io->last_write_end_offset     = 0;
	environment.tracking_io->number_of_writes          = 0;
	environment.tracking_io->number_of_backward_writes = 0;

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          number_of_sections,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "environment.tracking_io->number_of_backward_writes",
	 environment.tracking_io->number_of_backward_writes,
	 0 );

	/* A (data) allocation table per section, a page allocation table per 8 sections,
	 * a (data) free map per 496 sections from section 128 and
	 * a page free map per 31744 sections from section 8192
	 */
	number_of_pages = number_of_sections + ( ( number_of_sections + 7 ) / 8 );

	if( number_of_sections > 128 )
	{
		number_of_pages += ( ( number_of_sections - 128 ) + 495 ) / 496;
	}
	if( number_of_sections > 8192 )
	{
		number_of_pages += ( ( number_of_sections - 8192 ) + 31743 ) / 31744;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "environment.tracking_io->number_of_writes",
	 environment.tracking_io->number_of_writes,
	 (int) number_of_pages );

	PFF_TEST_ASSERT_EQUAL_INT64(
	 "environment.tracking_io->last_write_end_offset",
	 (int64_t) environment.tracking_io->last_write_end_offset,
	 (int64_t) PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( number_of_sections - 1 ) + 512
	 + ( ( ( ( number_of_sections - 1 ) % 8 ) == 0 ) ? 512 : 0 )
	 + ( ( ( number_of_sections > 128 ) && ( ( ( number_of_sections - 129 ) % 496 ) == 0 ) ) ? 512 : 0 )
	 + ( ( ( number_of_sections > 8192 ) && ( ( ( number_of_sections - 8193 ) % 31744 ) == 0 ) ) ? 512 : 0 ) );

	density_list_identifier = 0x1000 + number_of_sections;

	result = libpff_write_allocation_maps_write_density_list(
	          environment.io,
	          &density_list,
	          number_of_sections,
	          density_list_identifier,
	          options,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "environment.io->size",
	 (uint64_t) environment.io->size,
	 (uint64_t) PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( number_of_sections ) );

	result = pff_test_write_allocation_maps_check_maps(
	          &environment,
	          free_data_size,
	          &density_list,
	          density_list_identifier,
	          options );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = pff_test_write_allocation_maps_environment_close(
	          &environment );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	fprintf(
	 stdout,
	 "number of sections: %" PRIu32 ", options: 0x%08" PRIx32 "\n",
	 number_of_sections,
	 options );

	pff_test_write_allocation_maps_environment_close(
	 &environment );

	return( 0 );
}

/* Tests the libpff_write_allocation_maps_write function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_write(
     void )
{
	uint32_t numbers_of_sections[ 14 ] = { 1, 2, 3, 9, 121, 128, 129, 130, 200, 623, 624, 625, 1000, 1121 };

	int number_index = 0;
	int result       = 0;

	for( number_index = 0;
	     number_index < 14;
	     number_index++ )
	{
		result = pff_test_write_allocation_maps_write_with_number_of_sections(
		          numbers_of_sections[ number_index ],
		          60,
		          0 );

		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 1 );
	}
	/* Test the variant of the density list
	 */
	result = pff_test_write_allocation_maps_write_with_number_of_sections(
	          200,
	          60,
	          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_allocation_maps_write function with 8200 sections,
 * a file of 2 GiB that contains a page free map
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_write_large(
     void )
{
	int result = 0;

	result = pff_test_write_allocation_maps_write_with_number_of_sections(
	          8200,
	          12,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	return( 0 );
}

/* Tests the libpff_write_allocation_maps_mark_range function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_mark_range(
     void )
{
	uint8_t bitmap_data[ 496 ];
	uint8_t expected_bitmap_data[ 496 ];

	libcerror_error_t *error = NULL;
	int result               = 0;

	memory_set(
	 bitmap_data,
	 0,
	 496 );

	memory_set(
	 expected_bitmap_data,
	 0,
	 496 );

	/* Test regular cases
	 */
	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          0,
	          8,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          9,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          21,
	          13,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          3967,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	/* The most significant bit of a byte represents the first slot
	 */
	expected_bitmap_data[ 0 ]   = 0xff;
	expected_bitmap_data[ 1 ]   = 0x40;
	expected_bitmap_data[ 2 ]   = 0x07;
	expected_bitmap_data[ 3 ]   = 0xff;
	expected_bitmap_data[ 4 ]   = 0xc0;
	expected_bitmap_data[ 495 ] = 0x01;

	result = memory_compare(
	          bitmap_data,
	          expected_bitmap_data,
	          496 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = libpff_write_allocation_maps_mark_range(
	          NULL,
	          496,
	          100,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          495,
	          100,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          3968,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          100,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          3900,
	          69,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* A range that contains a slot that is already marked leaves the bitmap unchanged
	 */
	result = libpff_write_allocation_maps_mark_range(
	          bitmap_data,
	          496,
	          15,
	          7,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = memory_compare(
	          bitmap_data,
	          expected_bitmap_data,
	          496 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_allocation_maps_get_free_values function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_get_free_values(
     void )
{
	uint8_t bitmap_data[ 496 ];

	libcerror_error_t *error      = NULL;
	uint32_t number_of_free_slots = 0;
	uint8_t longest_free_run      = 0;
	int result                    = 0;

	/* Test regular cases
	 */
	memory_set(
	 bitmap_data,
	 0,
	 496 );

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 3968 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 255 );

	memory_set(
	 bitmap_data,
	 0xff,
	 496 );

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 0 );

	/* Free runs of 3 slots, of 2 + 8 + 5 = 15 slots, of 1 slot and of 4 slots at the end
	 */
	bitmap_data[ 0 ]   = 0x8f;
	bitmap_data[ 10 ]  = 0xfc;
	bitmap_data[ 11 ]  = 0x00;
	bitmap_data[ 12 ]  = 0x05;
	bitmap_data[ 495 ] = 0xf0;

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 3 + 15 + 1 + 4 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 15 );

	/* Free runs of 2 + ( 31 * 8 ) = 250, 4 + ( 31 * 8 ) + 1 = 253, 255 and 256 slots,
	 * the longest free run is limited to 255
	 */
	memory_set(
	 bitmap_data,
	 0xff,
	 496 );

	bitmap_data[ 99 ] = 0xfc;

	memory_set(
	 &( bitmap_data[ 100 ] ),
	 0,
	 31 );

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 250 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 250 );

	bitmap_data[ 99 ]  = 0xf0;
	bitmap_data[ 131 ] = 0x7f;

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 253 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 253 );

	bitmap_data[ 131 ] = 0x1f;

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 255 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 255 );

	bitmap_data[ 131 ] = 0x0f;

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "number_of_free_slots",
	 number_of_free_slots,
	 256 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "longest_free_run",
	 longest_free_run,
	 255 );

	/* Test error cases
	 */
	result = libpff_write_allocation_maps_get_free_values(
	          NULL,
	          496,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          512,
	          &number_of_free_slots,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          NULL,
	          &longest_free_run,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_get_free_values(
	          bitmap_data,
	          496,
	          &number_of_free_slots,
	          NULL,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_density_list_insert_entry function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_density_list_insert_entry(
     void )
{
	libpff_write_density_list_t density_list;

	libcerror_error_t *error = NULL;
	uint32_t section         = 0;
	int entry_index          = 0;
	int result               = 0;

	memory_set(
	 &density_list,
	 0,
	 sizeof( libpff_write_density_list_t ) );

	/* Test regular cases
	 */
	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          7,
	          100,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          9,
	          3960,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          11,
	          100,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          3,
	          100,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          0x000fffffUL,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "density_list.number_of_entries",
	 density_list.number_of_entries,
	 5 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 0 ]",
	 density_list.sections[ 0 ],
	 9 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 1 ]",
	 density_list.sections[ 1 ],
	 3 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 2 ]",
	 density_list.sections[ 2 ],
	 7 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 3 ]",
	 density_list.sections[ 3 ],
	 11 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 4 ]",
	 density_list.sections[ 4 ],
	 (uint32_t) 0x000fffffUL );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "density_list.number_of_free_slots[ 0 ]",
	 density_list.number_of_free_slots[ 0 ],
	 3960 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "density_list.number_of_free_slots[ 4 ]",
	 density_list.number_of_free_slots[ 4 ],
	 1 );

	/* The density list keeps the 119 entries with the most free slots
	 */
	for( section = 1000;
	     section < 1200;
	     section++ )
	{
		result = libpff_write_density_list_insert_entry(
		          &density_list,
		          section,
		          200 + ( section % 50 ),
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "density_list.number_of_entries",
	 density_list.number_of_entries,
	 119 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 0 ]",
	 density_list.sections[ 0 ],
	 9 );

	/* The sections 1049, 1099, 1149 and 1199 have 249 free slots
	 */
	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 1 ]",
	 density_list.sections[ 1 ],
	 1049 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 4 ]",
	 density_list.sections[ 4 ],
	 1199 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 5 ]",
	 density_list.sections[ 5 ],
	 1048 );

	for( entry_index = 1;
	     entry_index < 119;
	     entry_index++ )
	{
		if( ( density_list.number_of_free_slots[ entry_index ] > density_list.number_of_free_slots[ entry_index - 1 ] )
		 || ( ( density_list.number_of_free_slots[ entry_index ] == density_list.number_of_free_slots[ entry_index - 1 ] )
		  &&  ( density_list.sections[ entry_index ] <= density_list.sections[ entry_index - 1 ] ) ) )
		{
			fprintf(
			 stdout,
			 "%s:%d density list entry: %d out of order\n",
			 __FILE__,
			 __LINE__,
			 entry_index );

			goto on_error;
		}
	}
	/* 1 + ( 29 * 4 ) + 2 entries: the last entries have 220 free slots
	 */
	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "density_list.number_of_free_slots[ 118 ]",
	 density_list.number_of_free_slots[ 118 ],
	 220 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 118 ]",
	 density_list.sections[ 118 ],
	 1070 );

	/* Test error cases
	 */
	result = libpff_write_density_list_insert_entry(
	          NULL,
	          1,
	          100,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          0x00100000UL,
	          100,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          1,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          1,
	          3969,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	density_list.number_of_entries = 120;

	result = libpff_write_density_list_insert_entry(
	          &density_list,
	          1,
	          100,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_density_list_write_data function
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_density_list_write_data(
     void )
{
	uint8_t data[ 512 ];
	uint8_t expected_data[ 512 ];

	libpff_write_density_list_t density_list;

	libcerror_error_t *error = NULL;
	uint32_t value_32bit     = 0;
	int result               = 0;

	memory_set(
	 &density_list,
	 0,
	 sizeof( libpff_write_density_list_t ) );

	/* Test regular cases: reproduce the density list of an empty file written by Outlook
	 */
	memory_set(
	 data,
	 0xa5,
	 512 );

	memory_set(
	 expected_data,
	 0,
	 496 );

	memory_copy(
	 &( expected_data[ 496 ] ),
	 pff_test_write_allocation_maps_density_list_trailer1,
	 16 );

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          1,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = memory_compare(
	          data,
	          expected_data,
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* A density list of a file of 10 sections with 2 entries
	 */
	density_list.sections[ 0 ]             = 5;
	density_list.number_of_free_slots[ 0 ] = 3960;
	density_list.sections[ 1 ]             = 2;
	density_list.number_of_free_slots[ 1 ] = 17;
	density_list.number_of_entries         = 2;

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 0 ]",
	 data[ 0 ],
	 0x01 );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 1 ]",
	 data[ 1 ],
	 2 );

	byte_stream_copy_to_uint32_little_endian(
	 &( data[ 4 ] ),
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "current_page",
	 value_32bit,
	 9 );

	byte_stream_copy_to_uint32_little_endian(
	 &( data[ 8 ] ),
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry: 0",
	 value_32bit,
	 (uint32_t) 0xf7800005UL );

	byte_stream_copy_to_uint32_little_endian(
	 &( data[ 12 ] ),
	 value_32bit );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "entry: 1",
	 value_32bit,
	 (uint32_t) 0x01100002UL );

	PFF_TEST_ASSERT_EQUAL_UINT8(
	 "data[ 496 ]",
	 data[ 496 ],
	 0x86 );

	/* The variant without flags and entries equals the density list of a file of 1 section
	 */
	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          10,
	          0x17f,
	          LIBPFF_WRITE_OPTION_DENSITY_LIST_EMPTY,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = memory_compare(
	          data,
	          expected_data,
	          512 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 0 );

	/* Test error cases
	 */
	result = libpff_write_density_list_write_data(
	          NULL,
	          data,
	          512,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_write_data(
	          &density_list,
	          NULL,
	          512,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          (size_t) SSIZE_MAX + 1,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          511,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          0,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* The last section, the current page, cannot be an entry
	 */
	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          6,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	density_list.number_of_free_slots[ 1 ] = 0;

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	density_list.number_of_entries = 120;

	result = libpff_write_density_list_write_data(
	          &density_list,
	          data,
	          512,
	          10,
	          0x17f,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	return( 1 );

on_error:
	if( error != NULL )
	{
		libcerror_error_free(
		 &error );
	}
	return( 0 );
}

/* Tests the libpff_write_allocation_maps_write function error cases
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_write_error_cases(
     void )
{
	uint8_t free_map_data[ 512 ];
	uint8_t page_data[ 512 ];

	libpff_write_density_list_t density_list;
	pff_test_write_allocation_maps_environment_t environment;

	libcerror_error_t *error     = NULL;
	uint64_t free_data_size      = 0;
	uint64_t identifier          = 0;
	int maximum_number_of_writes = 0;
	int number_of_failures       = 0;
	int result                   = 0;

	result = pff_test_write_allocation_maps_environment_open(
	          &environment,
	          2 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_io_append_zero_bytes(
	          environment.io,
	          (size64_t) PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( 2 ),
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_allocation_maps_add_block(
	          &environment,
	          1000,
	          0 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	/* Test error cases
	 */
	memory_set(
	 page_data,
	 0,
	 512 );

	memory_set(
	 free_map_data,
	 0,
	 512 );

	memory_set(
	 &density_list,
	 0,
	 sizeof( libpff_write_density_list_t ) );

	result = libpff_write_allocation_maps_write_section_pages(
	          NULL,
	          page_data,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write_section_pages(
	          environment.io,
	          NULL,
	          NULL,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* A section without a (data) free map
	 */
	result = libpff_write_allocation_maps_write_section_pages(
	          environment.io,
	          page_data,
	          free_map_data,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write_section_pages(
	          environment.io,
	          page_data,
	          free_map_data,
	          127,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* A section with a (data) free map
	 */
	result = libpff_write_allocation_maps_write_section_pages(
	          environment.io,
	          page_data,
	          NULL,
	          128,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write_section_pages(
	          environment.io,
	          page_data,
	          NULL,
	          624,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* A section after the end of the file
	 */
	result = libpff_write_allocation_maps_write_section_pages(
	          environment.io,
	          page_data,
	          NULL,
	          2,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          NULL,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          NULL,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          NULL,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          0,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          NULL,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          NULL,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* The number of sections does not match the size of the file
	 */
	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          1,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          3,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write_density_list(
	          NULL,
	          &density_list,
	          2,
	          1,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	result = libpff_write_allocation_maps_write_density_list(
	          environment.io,
	          NULL,
	          2,
	          1,
	          0,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* Test libpff_write_allocation_maps_write with a page that overlaps with a block
	 */
	result = libpff_write_page_extents_append_page(
	          environment.page_extents,
	          0x4600,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	environment.page_extents->number_of_extents = 0;

	/* Test libpff_write_allocation_maps_write with a page that overlaps with
	 * the page allocation table of the first section
	 */
	result = libpff_write_page_extents_append_page(
	          environment.page_extents,
	          0x4400 + 0x200,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	environment.page_extents->number_of_extents = 0;

	/* Test libpff_write_allocation_maps_write with a page stored after the last section
	 */
	result = libpff_write_page_extents_append_page(
	          environment.page_extents,
	          PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( 2 ) + 0x200,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	environment.page_extents->number_of_extents = 0;

	/* Test libpff_write_allocation_maps_write with a block that overlaps with
	 * the allocation table of the second section, one that crosses the end of
	 * the first section and one stored after the last section
	 */
	result = libpff_write_block_index_append(
	          environment.block_index,
	          PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( 1 ) + 0x1c0,
	          100,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	environment.block_index->number_of_entries = 1;

	result = libpff_write_block_index_append(
	          environment.block_index,
	          PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( 1 ) - 0x40,
	          100,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	environment.block_index->number_of_entries = 1;

	result = libpff_write_block_index_append(
	          environment.block_index,
	          PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( 2 ) + 0x400,
	          100,
	          0,
	          &identifier,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* A deleted block stored after the last section is ignored
	 */
	result = libpff_write_block_index_mark_deleted(
	          environment.block_index,
	          1,
	          1,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          2,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	/* 2 sections of 3968 slots, of which 16 are used by the allocation tables,
	 * 8 by the page allocation table and 16 by the block
	 */
	PFF_TEST_ASSERT_EQUAL_UINT64(
	 "free_data_size",
	 free_data_size,
	 (uint64_t) ( ( 2 * 3968 ) - 16 - 8 - 16 ) * 64 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "density_list.number_of_entries",
	 density_list.number_of_entries,
	 1 );

	PFF_TEST_ASSERT_EQUAL_UINT32(
	 "density_list.sections[ 0 ]",
	 density_list.sections[ 0 ],
	 0 );

	PFF_TEST_ASSERT_EQUAL_UINT16(
	 "density_list.number_of_free_slots[ 0 ]",
	 density_list.number_of_free_slots[ 0 ],
	 3968 - 8 - 8 - 16 );

	/* Test libpff_write_allocation_maps_write with write failures
	 * The write IO was flushed, the 2 allocation tables and
	 * the page allocation table are written separately
	 */
	for( maximum_number_of_writes = 0;
	     maximum_number_of_writes < 8;
	     maximum_number_of_writes++ )
	{
		result = pff_test_write_sparse_io_set_maximum_number_of_writes(
		          environment.file_io_handle,
		          maximum_number_of_writes,
		          &error );

		PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
		 result,
		 error );

		result = libpff_write_allocation_maps_write(
		          environment.io,
		          environment.block_index,
		          environment.page_extents,
		          2,
		          &free_data_size,
		          &density_list,
		          &error );

		if( result == 1 )
		{
			result = libpff_write_allocation_maps_write_density_list(
			          environment.io,
			          &density_list,
			          2,
			          1,
			          0,
			          &error );
		}
		if( result == 1 )
		{
			PFF_TEST_ASSERT_IS_NULL(
			 "error",
			 error );

			break;
		}
		PFF_TEST_ASSERT_EQUAL_INT(
		 "result",
		 result,
		 -1 );

		PFF_TEST_ASSERT_IS_NOT_NULL(
		 "error",
		 error );

		libcerror_error_free(
		 &error );

		number_of_failures++;
	}
	PFF_TEST_ASSERT_EQUAL_INT(
	 "number_of_failures",
	 number_of_failures,
	 4 );

	result = pff_test_write_allocation_maps_environment_close(
	          &environment );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	pff_test_write_allocation_maps_environment_close(
	 &environment );

	return( 0 );
}

#if defined( HAVE_PFF_TEST_MEMORY )

/* Tests the libpff_write_allocation_maps_write function with a memory allocation failure
 * The (data) allocation tables of the sections that share a (data) free map
 * are kept in memory, which is allocated if there are more than 128 sections
 * Returns 1 if successful or 0 if not
 */
int pff_test_write_allocation_maps_write_memory_failure(
     void )
{
	libpff_write_density_list_t density_list;
	pff_test_write_allocation_maps_environment_t environment;

	libcerror_error_t *error = NULL;
	uint64_t free_data_size  = 0;
	int result               = 0;

	result = pff_test_write_allocation_maps_environment_open(
	          &environment,
	          130 );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	result = libpff_write_io_append_zero_bytes(
	          environment.io,
	          (size64_t) PFF_TEST_WRITE_ALLOCATION_MAPS_SECTION_OFFSET( 130 ),
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = libpff_write_io_flush(
	          environment.io,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	environment.tracking_io->number_of_writes = 0;

	pff_test_malloc_attempts_before_fail = 0;

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          130,
	          &free_data_size,
	          &density_list,
	          &error );

	if( pff_test_malloc_attempts_before_fail != -1 )
	{
		pff_test_malloc_attempts_before_fail = -1;

		fprintf(
		 stdout,
		 "%s:%d memory was not allocated\n",
		 __FILE__,
		 __LINE__ );

		goto on_error;
	}
	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_FAILURE(
	 result,
	 error );

	/* Nothing was written
	 */
	PFF_TEST_ASSERT_EQUAL_INT(
	 "environment.tracking_io->number_of_writes",
	 environment.tracking_io->number_of_writes,
	 0 );

	result = libpff_write_allocation_maps_write(
	          environment.io,
	          environment.block_index,
	          environment.page_extents,
	          130,
	          &free_data_size,
	          &density_list,
	          &error );

	PFF_TEST_WRITE_ALLOCATION_MAPS_ASSERT_SUCCESS(
	 result,
	 error );

	result = pff_test_write_allocation_maps_environment_close(
	          &environment );

	PFF_TEST_ASSERT_EQUAL_INT(
	 "result",
	 result,
	 1 );

	return( 1 );

on_error:
	pff_test_malloc_attempts_before_fail = -1;

	if( error != NULL )
	{
		PFF_TEST_FPRINT_ERROR(
		 error );

		libcerror_error_free(
		 &error );
	}
	pff_test_write_allocation_maps_environment_close(
	 &environment );

	return( 0 );
}

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

/* The main program
 */
#if defined( HAVE_WIDE_SYSTEM_CHARACTER )
int wmain(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     wchar_t * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#else
int main(
     int argc PFF_TEST_ATTRIBUTE_UNUSED,
     char * const argv[] PFF_TEST_ATTRIBUTE_UNUSED )
#endif
{
	PFF_TEST_UNREFERENCED_PARAMETER( argc )
	PFF_TEST_UNREFERENCED_PARAMETER( argv )

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

	PFF_TEST_RUN(
	 "libpff_write_allocation_maps_mark_range",
	 pff_test_write_allocation_maps_mark_range );

	PFF_TEST_RUN(
	 "libpff_write_allocation_maps_get_free_values",
	 pff_test_write_allocation_maps_get_free_values );

	PFF_TEST_RUN(
	 "libpff_write_density_list_insert_entry",
	 pff_test_write_density_list_insert_entry );

	PFF_TEST_RUN(
	 "libpff_write_density_list_write_data",
	 pff_test_write_density_list_write_data );

	PFF_TEST_RUN(
	 "libpff_write_allocation_maps_write",
	 pff_test_write_allocation_maps_write );

	PFF_TEST_RUN(
	 "libpff_write_allocation_maps_write_large",
	 pff_test_write_allocation_maps_write_large );

	PFF_TEST_RUN(
	 "libpff_write_allocation_maps_write_error_cases",
	 pff_test_write_allocation_maps_write_error_cases );

#if defined( HAVE_PFF_TEST_MEMORY )

	PFF_TEST_RUN(
	 "libpff_write_allocation_maps_write_memory_failure",
	 pff_test_write_allocation_maps_write_memory_failure );

#endif /* defined( HAVE_PFF_TEST_MEMORY ) */

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */

	return( EXIT_SUCCESS );

#if defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT )

on_error:
	return( EXIT_FAILURE );

#endif /* defined( __GNUC__ ) && !defined( LIBPFF_DLL_IMPORT ) */
}

