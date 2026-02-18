/*
 * Block and page trailer write functions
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

#include "libpff_checksum.h"
#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_trailer.h"

#include "pff_allocation_table.h"
#include "pff_block.h"

/* Calculates the signature of a block or page
 * The signature is calculated from the lower 32-bit of the file offset
 * and the identifier, also see [MS-PST] 5.5
 * Returns 1 if successful or -1 on error
 */
int libpff_write_trailer_calculate_signature(
     uint64_t file_offset,
     uint64_t identifier,
     uint16_t *signature,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_trailer_calculate_signature";
	uint32_t value_32bit  = 0;

	if( signature == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid signature.",
		 function );

		return( -1 );
	}
	value_32bit = (uint32_t) ( ( file_offset ^ identifier ) & 0xffffffffUL );

	*signature = (uint16_t) ( ( ( value_32bit >> 16 ) ^ value_32bit ) & 0xffffUL );

	return( 1 );
}

/* Writes the padding and trailer of a block
 * The block data buffer must contain the data, in the form it is stored,
 * at offset 0 and must be large enough to hold the padding, that aligns
 * the block to a multiple of 64 bytes, and the trailer
 * Also see [MS-PST] 2.2.2.8.1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_trailer_write_block_data(
     uint8_t *block_data,
     size_t block_data_size,
     uint16_t data_size,
     uint64_t file_offset,
     uint64_t identifier,
     size_t *block_size,
     libcerror_error_t **error )
{
	pff_block_footer_64bit_t *block_footer = NULL;
	static char *function                  = "libpff_write_trailer_write_block_data";
	size_t block_footer_offset             = 0;
	size_t safe_block_size                 = 0;
	uint32_t calculated_checksum           = 0;
	uint16_t signature                     = 0;

	if( block_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block data.",
		 function );

		return( -1 );
	}
	if( block_data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid block data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( ( data_size == 0 )
	 || ( data_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data size value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( file_offset % LIBPFF_WRITE_SLOT_SIZE ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid file offset value out of bounds.",
		 function );

		return( -1 );
	}
	if( block_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid block size.",
		 function );

		return( -1 );
	}
	safe_block_size  = (size_t) data_size + LIBPFF_WRITE_BLOCK_TRAILER_SIZE + LIBPFF_WRITE_SLOT_SIZE - 1;
	safe_block_size -= safe_block_size % LIBPFF_WRITE_SLOT_SIZE;

	if( block_data_size < safe_block_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid block data size value too small.",
		 function );

		return( -1 );
	}
	if( libpff_write_trailer_calculate_signature(
	     file_offset,
	     identifier,
	     &signature,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to calculate signature.",
		 function );

		return( -1 );
	}
	/* The checksum does not include the padding
	 */
	if( libpff_checksum_calculate_weak_crc32(
	     &calculated_checksum,
	     block_data,
	     (size_t) data_size,
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to calculate weak CRC-32.",
		 function );

		return( -1 );
	}
	block_footer_offset = safe_block_size - sizeof( pff_block_footer_64bit_t );

	if( block_footer_offset > (size_t) data_size )
	{
		if( memory_set(
		     &( block_data[ data_size ] ),
		     0,
		     block_footer_offset - (size_t) data_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_SET_FAILED,
			 "%s: unable to clear block padding.",
			 function );

			return( -1 );
		}
	}
	block_footer = (pff_block_footer_64bit_t *) &( block_data[ block_footer_offset ] );

	byte_stream_copy_from_uint16_little_endian(
	 block_footer->data_size,
	 data_size );

	byte_stream_copy_from_uint16_little_endian(
	 block_footer->signature,
	 signature );

	byte_stream_copy_from_uint32_little_endian(
	 block_footer->checksum,
	 calculated_checksum );

	byte_stream_copy_from_uint64_little_endian(
	 block_footer->back_pointer,
	 identifier );

	*block_size = safe_block_size;

	return( 1 );
}

/* Writes the trailer of a page
 * The page data buffer must contain the 496 bytes of page data at offset 0
 * The signature is only calculated for index and density list pages, the trailer
 * of allocation table and free map pages contains a 0 signature and
 * the file offset as identifier
 * Also see [MS-PST] 2.2.2.7.1
 * Returns 1 if successful or -1 on error
 */
int libpff_write_trailer_write_page_data(
     uint8_t *page_data,
     size_t page_data_size,
     uint8_t page_type,
     uint64_t file_offset,
     uint64_t identifier,
     uint8_t with_signature,
     libcerror_error_t **error )
{
	pff_allocation_table_64bit_t *page = NULL;
	static char *function              = "libpff_write_trailer_write_page_data";
	uint32_t calculated_checksum       = 0;
	uint16_t signature                 = 0;

	if( page_data == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid page data.",
		 function );

		return( -1 );
	}
	if( page_data_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid page data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( page_data_size < sizeof( pff_allocation_table_64bit_t ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid page data size value too small.",
		 function );

		return( -1 );
	}
	if( ( page_type != LIBPFF_INDEX_TYPE_OFFSET )
	 && ( page_type != LIBPFF_INDEX_TYPE_DESCRIPTOR )
	 && ( page_type != LIBPFF_FREE_MAP_TYPE_PAGE )
	 && ( page_type != LIBPFF_ALLOCATION_TABLE_TYPE_PAGE )
	 && ( page_type != LIBPFF_ALLOCATION_TABLE_TYPE_DATA )
	 && ( page_type != LIBPFF_FREE_MAP_TYPE_DATA )
	 && ( page_type != LIBPFF_PAGE_TYPE_DENSITY_LIST ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported page type: 0x%02" PRIx8 ".",
		 function,
		 page_type );

		return( -1 );
	}
	if( ( file_offset % LIBPFF_WRITE_PAGE_SIZE ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid file offset value out of bounds.",
		 function );

		return( -1 );
	}
	if( with_signature != 0 )
	{
		if( libpff_write_trailer_calculate_signature(
		     file_offset,
		     identifier,
		     &signature,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GENERIC,
			 "%s: unable to calculate signature.",
			 function );

			return( -1 );
		}
	}
	/* All 64-bit page types share the layout of 496 bytes of data followed by the trailer
	 */
	page = (pff_allocation_table_64bit_t *) page_data;

	if( libpff_checksum_calculate_weak_crc32(
	     &calculated_checksum,
	     page->data,
	     sizeof( page->data ),
	     0,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to calculate weak CRC-32.",
		 function );

		return( -1 );
	}
	page->type      = page_type;
	page->type_copy = page_type;

	byte_stream_copy_from_uint16_little_endian(
	 page->signature,
	 signature );

	byte_stream_copy_from_uint32_little_endian(
	 page->checksum,
	 calculated_checksum );

	byte_stream_copy_from_uint64_little_endian(
	 page->back_pointer,
	 identifier );

	return( 1 );
}

