/*
 * File header write functions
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
#include "libpff_io_handle.h"
#include "libpff_libcerror.h"
#include "libpff_write_definitions.h"
#include "libpff_write_file_header.h"

#include "pff_file_header.h"

/* The data version (wVer) of an Unicode PST file
 */
#define LIBPFF_WRITE_FILE_HEADER_DATA_VERSION			23

/* The content (client) version (wVerClient)
 */
#define LIBPFF_WRITE_FILE_HEADER_CONTENT_VERSION		19

/* The value to indicate the allocation tables are valid (VALID_AMAP2)
 */
#define LIBPFF_WRITE_FILE_HEADER_ALLOCATION_TABLES_VALID	0x02

/* Writes the file header of an Unicode (64-bit) PST file
 * The header consists of 564 bytes, also see [MS-PST] 2.2.2.6 and 2.2.2.5
 * Values that are not provided by the file header are set to
 * the value mandated for a newly created file
 * Returns 1 if successful or -1 on error
 */
int libpff_write_file_header_write_data(
     const libpff_write_file_header_t *file_header,
     uint8_t *data,
     size_t data_size,
     libcerror_error_t **error )
{
	pff_file_header_data_64bit_t *file_header_data = NULL;
	pff_file_header_t *file_header_start           = NULL;
	static char *function                          = "libpff_write_file_header_write_data";
	size_t data_offset                             = 0;
	uint32_t calculated_checksum                   = 0;
	int counter_index                              = 0;

	if( file_header == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid file header.",
		 function );

		return( -1 );
	}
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
	if( data_size < ( sizeof( pff_file_header_t ) + sizeof( pff_file_header_data_64bit_t ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid data size value too small.",
		 function );

		return( -1 );
	}
	if( ( file_header->encryption_type != LIBPFF_ENCRYPTION_TYPE_NONE )
	 && ( file_header->encryption_type != LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE )
	 && ( file_header->encryption_type != LIBPFF_ENCRYPTION_TYPE_HIGH ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported encryption type: 0x%02" PRIx8 ".",
		 function,
		 file_header->encryption_type );

		return( -1 );
	}
	/* All reserved and unused values must be 0 in a newly created file
	 */
	if( memory_set(
	     data,
	     0,
	     sizeof( pff_file_header_t ) + sizeof( pff_file_header_data_64bit_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear file header data.",
		 function );

		return( -1 );
	}
	file_header_start = (pff_file_header_t *) data;
	file_header_data  = (pff_file_header_data_64bit_t *) &( data[ sizeof( pff_file_header_t ) ] );

	if( memory_copy(
	     file_header_start->signature,
	     pff_file_signature,
	     4 ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy file signature.",
		 function );

		return( -1 );
	}
	byte_stream_copy_from_uint16_little_endian(
	 file_header_start->content_type,
	 PFF_FILE_HEADER_CONTENT_TYPE_PST );

	byte_stream_copy_from_uint16_little_endian(
	 file_header_start->data_version,
	 LIBPFF_WRITE_FILE_HEADER_DATA_VERSION );

	byte_stream_copy_from_uint16_little_endian(
	 file_header_start->content_version,
	 LIBPFF_WRITE_FILE_HEADER_CONTENT_VERSION );

	file_header_start->creation_platform = 0x01;
	file_header_start->access_platform   = 0x01;

	/* bidNextP
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->next_index_back_pointer,
	 file_header->next_page_identifier );

	/* dwUnique
	 */
	byte_stream_copy_from_uint32_little_endian(
	 file_header_data->seed_value,
	 file_header->unique_value );

	/* rgnid
	 */
	for( counter_index = 0;
	     counter_index < 32;
	     counter_index++ )
	{
		byte_stream_copy_from_uint32_little_endian(
		 &( file_header_data->descriptors_index_high_water_marks[ data_offset ] ),
		 file_header->node_identifier_counters[ counter_index ] );

		data_offset += 4;
	}
	/* ibFileEof
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->file_size,
	 file_header->file_size );

	/* ibAMapLast
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->last_data_allocation_table_offset,
	 file_header->last_allocation_table_offset );

	/* cbAMapFree
	 * cbPMapFree remains 0
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->total_available_data_size,
	 file_header->free_data_size );

	/* BREFNBT
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->descriptors_index_back_pointer,
	 file_header->descriptors_index_root_identifier );

	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->descriptors_index_root_node_offset,
	 file_header->descriptors_index_root_offset );

	/* BREFBBT
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->offsets_index_back_pointer,
	 file_header->offsets_index_root_identifier );

	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->offsets_index_root_node_offset,
	 file_header->offsets_index_root_offset );

	/* fAMapValid
	 */
	file_header_data->allocation_table_validation_type = LIBPFF_WRITE_FILE_HEADER_ALLOCATION_TABLES_VALID;

	/* rgbFM and rgbFP, the deprecated initial free maps
	 */
	if( memory_set(
	     file_header_data->initial_data_free_map,
	     0xff,
	     128 ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to set initial data free map.",
		 function );

		return( -1 );
	}
	if( memory_set(
	     file_header_data->initial_page_free_map,
	     0xff,
	     128 ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to set initial page free map.",
		 function );

		return( -1 );
	}
	file_header_data->sentinel        = 0x80;
	file_header_data->encryption_type = file_header->encryption_type;

	/* bidNextB
	 */
	byte_stream_copy_from_uint64_little_endian(
	 file_header_data->next_index_pointer,
	 file_header->next_block_identifier );

	/* The checksums are calculated last
	 * dwCRCPartial covers the 471 bytes and dwCRCFull the 516 bytes
	 * that follow the first checksum
	 */
	if( libpff_checksum_calculate_weak_crc32(
	     &calculated_checksum,
	     &( data[ 8 ] ),
	     471,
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
	byte_stream_copy_from_uint32_little_endian(
	 file_header_start->checksum,
	 calculated_checksum );

	if( libpff_checksum_calculate_weak_crc32(
	     &calculated_checksum,
	     &( data[ 8 ] ),
	     516,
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
	byte_stream_copy_from_uint32_little_endian(
	 file_header_data->checksum,
	 calculated_checksum );

	return( 1 );
}

