/*
 * Write node database (NDB) layer functions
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
#include <memory.h>
#include <types.h>

#include "libpff_definitions.h"
#include "libpff_encryption.h"
#include "libpff_libbfio.h"
#include "libpff_libcerror.h"
#include "libpff_write_allocation_maps.h"
#include "libpff_write_allocator.h"
#include "libpff_write_block_index.h"
#include "libpff_write_definitions.h"
#include "libpff_write_file_header.h"
#include "libpff_write_index_tree.h"
#include "libpff_write_io.h"
#include "libpff_write_ndb.h"
#include "libpff_write_node_index.h"
#include "libpff_write_trailer.h"
#include "libpff_write_transaction.h"

/* Creates a node database (NDB) layer
 * Make sure the value ndb is referencing, is set to NULL
 * The file IO handle must be open for writing and is not owned by the NDB
 * The space of the file header and the density list is written as 0-byte values
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_initialize(
     libpff_write_ndb_t **ndb,
     libbfio_handle_t *file_io_handle,
     uint8_t encryption_type,
     uint32_t options,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_ndb_initialize";
	int node_type         = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( *ndb != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid NDB value already set.",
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
	if( ( encryption_type != LIBPFF_ENCRYPTION_TYPE_NONE )
	 && ( encryption_type != LIBPFF_ENCRYPTION_TYPE_COMPRESSIBLE )
	 && ( encryption_type != LIBPFF_ENCRYPTION_TYPE_HIGH ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported encryption type: 0x%02" PRIx8 ".",
		 function,
		 encryption_type );

		return( -1 );
	}
	*ndb = memory_allocate_structure(
	        libpff_write_ndb_t );

	if( *ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create NDB.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *ndb,
	     0,
	     sizeof( libpff_write_ndb_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear NDB.",
		 function );

		memory_free(
		 *ndb );

		*ndb = NULL;

		return( -1 );
	}
	if( libpff_write_io_initialize(
	     &( ( *ndb )->io ),
	     file_io_handle,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create write IO.",
		 function );

		goto on_error;
	}
	if( libpff_write_allocator_initialize(
	     &( ( *ndb )->allocator ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create allocator.",
		 function );

		goto on_error;
	}
	if( libpff_write_block_index_initialize(
	     &( ( *ndb )->block_index ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create block index.",
		 function );

		goto on_error;
	}
	if( libpff_write_node_index_initialize(
	     &( ( *ndb )->node_index ),
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create node index.",
		 function );

		goto on_error;
	}
	( *ndb )->block_buffer = (uint8_t *) memory_allocate(
	                                      sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE );

	if( ( *ndb )->block_buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create block buffer.",
		 function );

		goto on_error;
	}
	/* The file header and the density list are written last,
	 * a file that was not finalized therefore has no signature
	 */
	if( libpff_write_io_append_zero_bytes(
	     ( *ndb )->io,
	     (size64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to append 0-byte values.",
		 function );

		goto on_error;
	}
	/* The start values of the node identifier counters, also see [MS-PST] 2.2.2.6
	 */
	for( node_type = 0;
	     node_type < 32;
	     node_type++ )
	{
		( *ndb )->node_identifier_counters[ node_type ] = LIBPFF_WRITE_NODE_INDEX_START_DEFAULT;
	}
	( *ndb )->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SEARCH_FOLDER ]      = LIBPFF_WRITE_NODE_INDEX_START_SEARCH_FOLDER;
	( *ndb )->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_MESSAGE ]            = LIBPFF_WRITE_NODE_INDEX_START_MESSAGE;
	( *ndb )->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_ASSOCIATED_CONTENT ] = LIBPFF_WRITE_NODE_INDEX_START_ASSOCIATED;

	( *ndb )->encryption_type      = encryption_type;
	( *ndb )->next_page_identifier = 1;
	( *ndb )->next_unique_value    = 1;
	( *ndb )->state                = LIBPFF_WRITE_STATE_WRITING;
	( *ndb )->options              = options;

	return( 1 );

on_error:
	if( *ndb != NULL )
	{
		if( ( *ndb )->block_buffer != NULL )
		{
			memory_free(
			 ( *ndb )->block_buffer );
		}
		if( ( *ndb )->node_index != NULL )
		{
			libpff_write_node_index_free(
			 &( ( *ndb )->node_index ),
			 NULL );
		}
		if( ( *ndb )->block_index != NULL )
		{
			libpff_write_block_index_free(
			 &( ( *ndb )->block_index ),
			 NULL );
		}
		if( ( *ndb )->allocator != NULL )
		{
			libpff_write_allocator_free(
			 &( ( *ndb )->allocator ),
			 NULL );
		}
		if( ( *ndb )->io != NULL )
		{
			libpff_write_io_free(
			 &( ( *ndb )->io ),
			 NULL );
		}
		memory_free(
		 *ndb );

		*ndb = NULL;
	}
	return( -1 );
}

/* Frees a node database (NDB) layer
 * Data that was not written to the file IO handle is discarded
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_free(
     libpff_write_ndb_t **ndb,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_ndb_free";
	int result            = 1;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( *ndb != NULL )
	{
		if( ( *ndb )->block_buffer != NULL )
		{
			memory_free(
			 ( *ndb )->block_buffer );
		}
		if( ( *ndb )->node_index != NULL )
		{
			if( libpff_write_node_index_free(
			     &( ( *ndb )->node_index ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free node index.",
				 function );

				result = -1;
			}
		}
		if( ( *ndb )->block_index != NULL )
		{
			if( libpff_write_block_index_free(
			     &( ( *ndb )->block_index ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free block index.",
				 function );

				result = -1;
			}
		}
		if( ( *ndb )->allocator != NULL )
		{
			if( libpff_write_allocator_free(
			     &( ( *ndb )->allocator ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free allocator.",
				 function );

				result = -1;
			}
		}
		if( ( *ndb )->io != NULL )
		{
			if( libpff_write_io_free(
			     &( ( *ndb )->io ),
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
				 "%s: unable to free write IO.",
				 function );

				result = -1;
			}
		}
		memory_free(
		 *ndb );

		*ndb = NULL;
	}
	return( result );
}

/* Writes a block
 * This function is the only place where a block identifier (BID) is created,
 * hence the order of the block index, of the identifiers and of the file offsets
 * of the blocks is the same
 * The data of a block that is not internal is encrypted, the key is
 * the lower 32-bit of the identifier
 * The block is added to the transaction if one is provided, a block
 * written without transaction is permanent
 * An error after the arguments were validated changes the state into failed
 * Also see [MS-PST] 2.2.2.8
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_write_block(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     const uint8_t *data,
     uint16_t data_size,
     uint8_t is_internal,
     uint64_t *identifier,
     libcerror_error_t **error )
{
	static char *function    = "libpff_write_ndb_write_block";
	size_t block_size        = 0;
	size_t stored_block_size = 0;
	ssize_t process_count    = 0;
	off64_t block_offset     = 0;
	uint64_t safe_identifier = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( ndb->io == NULL )
	 || ( ndb->block_buffer == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid NDB - missing write IO or block buffer.",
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
	if( ( is_internal != 0 )
	 && ( is_internal != 1 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported is internal value: %" PRIu8 ".",
		 function,
		 is_internal );

		return( -1 );
	}
	if( identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid identifier.",
		 function );

		return( -1 );
	}
	block_size  = (size_t) data_size + LIBPFF_WRITE_BLOCK_TRAILER_SIZE + LIBPFF_WRITE_SLOT_SIZE - 1;
	block_size -= block_size % LIBPFF_WRITE_SLOT_SIZE;

	if( libpff_write_allocator_allocate(
	     ndb->allocator,
	     (uint32_t) block_size,
	     LIBPFF_WRITE_SLOT_SIZE,
	     &block_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to allocate block.",
		 function );

		goto on_error;
	}
	/* The end of the file is kept equal to the cursor of the allocator:
	 * the space that was skipped, such as that of the allocation tables
	 * which are written last, is written as 0-byte values
	 */
	if( block_offset < ndb->io->size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid block offset value out of bounds.",
		 function );

		goto on_error;
	}
	if( block_offset > ndb->io->size )
	{
		if( libpff_write_io_append_zero_bytes(
		     ndb->io,
		     (size64_t) ( block_offset - ndb->io->size ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to append 0-byte values.",
			 function );

			goto on_error;
		}
	}
	if( libpff_write_block_index_append(
	     ndb->block_index,
	     block_offset,
	     data_size,
	     is_internal,
	     &safe_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append block to block index.",
		 function );

		goto on_error;
	}
	if( memory_copy(
	     ndb->block_buffer,
	     data,
	     (size_t) data_size ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy data to block buffer.",
		 function );

		goto on_error;
	}
	if( is_internal == 0 )
	{
		process_count = libpff_encryption_encrypt(
		                 ndb->encryption_type,
		                 (uint32_t) ( safe_identifier & 0xffffffffUL ),
		                 ndb->block_buffer,
		                 (size_t) data_size,
		                 error );

		if( process_count != (ssize_t) data_size )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ENCRYPTION,
			 LIBCERROR_ENCRYPTION_ERROR_ENCRYPT_FAILED,
			 "%s: unable to encrypt block data.",
			 function );

			goto on_error;
		}
	}
	/* The checksum in the block trailer is that of the data as stored
	 */
	if( libpff_write_trailer_write_block_data(
	     ndb->block_buffer,
	     LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE,
	     data_size,
	     (uint64_t) block_offset,
	     safe_identifier,
	     &stored_block_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write block padding and trailer.",
		 function );

		goto on_error;
	}
	if( stored_block_size != block_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid stored block size value out of bounds.",
		 function );

		goto on_error;
	}
	if( libpff_write_io_append(
	     ndb->io,
	     ndb->block_buffer,
	     block_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to append block: %" PRIu64 " (0x%08" PRIx64 ") at offset: %" PRIi64 " (0x%08" PRIx64 ").",
		 function,
		 safe_identifier,
		 safe_identifier,
		 block_offset,
		 block_offset );

		goto on_error;
	}
	if( transaction != NULL )
	{
		if( libpff_write_transaction_add_block(
		     transaction,
		     ( safe_identifier >> 2 ) - 1,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to add block to transaction.",
			 function );

			goto on_error;
		}
	}
	*identifier = safe_identifier;

	return( 1 );

on_error:
	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

/* Rolls back a transaction
 * The blocks of the transaction are marked as deleted, after which
 * the transaction is empty
 * Nothing of the blocks remains in the file: the blocks at the end of
 * the file are removed from the block index, the allocator continues at
 * the first of them and what is written next replaces them, the data of
 * the other blocks is overwritten with 0-byte values, their file space
 * remains unallocated
 * The file IO handle is not truncated: libpff_write_ndb_finalize pads the file
 * with 0-byte values up to the largest size it had
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_rollback(
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error )
{
	static char *function              = "libpff_write_ndb_rollback";
	off64_t block_offset               = 0;
	off64_t range_offset               = 0;
	uint64_t first_entry_index         = 0;
	uint64_t identifier                = 0;
	uint64_t number_of_entries         = 0;
	uint64_t number_of_removed_entries = 0;
	uint64_t range_size                = 0;
	uint16_t data_size                 = 0;
	uint8_t flags                      = 0;
	int number_of_ranges               = 0;
	int range_index                    = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( libpff_write_transaction_get_number_of_ranges(
	     transaction,
	     &number_of_ranges,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve number of ranges.",
		 function );

		return( -1 );
	}
	/* Validate the ranges first so that either all or none of the blocks are marked
	 */
	for( range_index = 0;
	     range_index < number_of_ranges;
	     range_index++ )
	{
		if( libpff_write_transaction_get_range(
		     transaction,
		     range_index,
		     &first_entry_index,
		     &number_of_entries,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve range: %d.",
			 function,
			 range_index );

			return( -1 );
		}
		if( ( first_entry_index > ndb->block_index->number_of_entries )
		 || ( number_of_entries > ( ndb->block_index->number_of_entries - first_entry_index ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid transaction - range: %d value out of bounds.",
			 function,
			 range_index );

			return( -1 );
		}
	}
	for( range_index = 0;
	     range_index < number_of_ranges;
	     range_index++ )
	{
		if( libpff_write_transaction_get_range(
		     transaction,
		     range_index,
		     &first_entry_index,
		     &number_of_entries,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve range: %d.",
			 function,
			 range_index );

			goto on_error;
		}
		if( libpff_write_block_index_mark_deleted(
		     ndb->block_index,
		     first_entry_index,
		     number_of_entries,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to mark blocks of range: %d as deleted.",
			 function,
			 range_index );

			goto on_error;
		}
	}
	/* The blocks at the end of the file are removed
	 */
	if( libpff_write_block_index_remove_last_deleted_entries(
	     ndb->block_index,
	     &number_of_removed_entries,
	     &block_offset,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_REMOVE_FAILED,
		 "%s: unable to remove last deleted blocks from block index.",
		 function );

		goto on_error;
	}
	if( number_of_removed_entries > 0 )
	{
		if( ( block_offset < (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET )
		 || ( block_offset > ndb->io->size )
		 || ( block_offset > ndb->allocator->cursor ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid block offset value out of bounds.",
			 function );

			goto on_error;
		}
		if( libpff_write_io_truncate(
		     ndb->io,
		     block_offset,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
			 "%s: unable to truncate write IO.",
			 function );

			goto on_error;
		}
		ndb->allocator->cursor = block_offset;
	}
	/* The data of the blocks that remain in the block index is overwritten
	 * The blocks of a range follow each other in the file, in between them
	 * is space that was not allocated
	 */
	for( range_index = 0;
	     range_index < number_of_ranges;
	     range_index++ )
	{
		if( libpff_write_transaction_get_range(
		     transaction,
		     range_index,
		     &first_entry_index,
		     &number_of_entries,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve range: %d.",
			 function,
			 range_index );

			goto on_error;
		}
		if( first_entry_index >= ndb->block_index->number_of_entries )
		{
			continue;
		}
		if( number_of_entries > ( ndb->block_index->number_of_entries - first_entry_index ) )
		{
			number_of_entries = ndb->block_index->number_of_entries - first_entry_index;
		}
		if( number_of_entries == 0 )
		{
			continue;
		}
		if( libpff_write_block_index_get_entry(
		     ndb->block_index,
		     first_entry_index,
		     &identifier,
		     &range_offset,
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
			 first_entry_index );

			goto on_error;
		}
		if( libpff_write_block_index_get_entry(
		     ndb->block_index,
		     first_entry_index + number_of_entries - 1,
		     &identifier,
		     &block_offset,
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
			 first_entry_index + number_of_entries - 1 );

			goto on_error;
		}
		range_size  = (uint64_t) data_size + LIBPFF_WRITE_BLOCK_TRAILER_SIZE + LIBPFF_WRITE_SLOT_SIZE - 1;
		range_size -= range_size % LIBPFF_WRITE_SLOT_SIZE;

		if( ( block_offset < range_offset )
		 || ( range_offset > ndb->io->size )
		 || ( ( (uint64_t) ( block_offset - range_offset ) + range_size ) > (uint64_t) ( ndb->io->size - range_offset ) ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid range: %d - file offset value out of bounds.",
			 function,
			 range_index );

			goto on_error;
		}
		range_size += (uint64_t) ( block_offset - range_offset );

		if( libpff_write_io_write_zero_bytes_at_offset(
		     ndb->io,
		     range_offset,
		     (size64_t) range_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to overwrite blocks of range: %d.",
			 function,
			 range_index );

			goto on_error;
		}
	}
	if( libpff_write_transaction_clear(
	     transaction,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to clear transaction.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

/* Adds a (top-level) node
 * The data identifier must be 0, for a node without data, or that of a block that
 * was written, the sub nodes identifier must be 0, for a node without sub nodes,
 * or that of an internal block that was written
 * The state is not changed on error
 * Also see [MS-PST] 2.2.2.7.7.4
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_add_node(
     libpff_write_ndb_t *ndb,
     uint32_t identifier,
     uint32_t parent_identifier,
     uint64_t data_identifier,
     uint64_t sub_nodes_identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_ndb_add_node";
	uint16_t data_size    = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( data_identifier != 0 )
	{
		if( libpff_write_block_index_get_data_size_by_identifier(
		     ndb->block_index,
		     data_identifier,
		     &data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid data identifier: %" PRIu64 " (0x%08" PRIx64 ").",
			 function,
			 data_identifier,
			 data_identifier );

			return( -1 );
		}
	}
	if( sub_nodes_identifier != 0 )
	{
		if( ( sub_nodes_identifier & LIBPFF_OFFSET_INDEX_IDENTIFIER_FLAG_INTERNAL ) == 0 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid sub nodes identifier: %" PRIu64 " (0x%08" PRIx64 ") - not an internal block.",
			 function,
			 sub_nodes_identifier,
			 sub_nodes_identifier );

			return( -1 );
		}
		if( libpff_write_block_index_get_data_size_by_identifier(
		     ndb->block_index,
		     sub_nodes_identifier,
		     &data_size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
			 "%s: invalid sub nodes identifier: %" PRIu64 " (0x%08" PRIx64 ").",
			 function,
			 sub_nodes_identifier,
			 sub_nodes_identifier );

			return( -1 );
		}
	}
	if( libpff_write_node_index_append(
	     ndb->node_index,
	     identifier,
	     parent_identifier,
	     data_identifier,
	     sub_nodes_identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append node: %" PRIu32 " (0x%08" PRIx32 ") to node index.",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	return( 1 );
}

/* Allocates a node identifier (NID) of a specific node (identifier) type
 * The index of the identifier is the incremented counter of the type
 * Also see [MS-PST] 2.2.2.1 and 2.2.2.6
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_allocate_node_identifier(
     libpff_write_ndb_t *ndb,
     uint8_t node_type,
     uint32_t *identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_ndb_allocate_node_identifier";

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( node_type > 0x1f )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported node type: 0x%02" PRIx8 ".",
		 function,
		 node_type );

		return( -1 );
	}
	if( identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid identifier.",
		 function );

		return( -1 );
	}
	if( ndb->node_identifier_counters[ node_type ] >= LIBPFF_WRITE_MAXIMUM_NODE_INDEX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid node identifier counter of node type: 0x%02" PRIx8 " value exceeds maximum.",
		 function,
		 node_type );

		return( -1 );
	}
	ndb->node_identifier_counters[ node_type ] += 1;

	*identifier = ( ndb->node_identifier_counters[ node_type ] << 5 ) | node_type;

	return( 1 );
}

/* Allocates a folder identifier
 * The counters of the folder (0x02), sub folders (0x0d), sub messages (0x0e) and
 * sub associated contents (0x0f) node (identifier) types are set to the same value,
 * so that the identifiers of the tables of the folder share the index of the folder
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_allocate_folder_identifier(
     libpff_write_ndb_t *ndb,
     uint32_t *identifier,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_ndb_allocate_folder_identifier";
	uint32_t node_index   = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid identifier.",
		 function );

		return( -1 );
	}
	/* The counters are equal unless an identifier of one of the types was allocated separately
	 */
	node_index = ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER ];

	if( node_index < ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_FOLDERS ] )
	{
		node_index = ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_FOLDERS ];
	}
	if( node_index < ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_MESSAGES ] )
	{
		node_index = ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_MESSAGES ];
	}
	if( node_index < ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_ASSOCIATED_CONTENTS ] )
	{
		node_index = ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_ASSOCIATED_CONTENTS ];
	}
	if( node_index >= LIBPFF_WRITE_MAXIMUM_NODE_INDEX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid node identifier counter of folders value exceeds maximum.",
		 function );

		return( -1 );
	}
	node_index += 1;

	ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER ]                  = node_index;
	ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_FOLDERS ]             = node_index;
	ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_MESSAGES ]            = node_index;
	ndb->node_identifier_counters[ LIBPFF_NODE_IDENTIFIER_TYPE_SUB_ASSOCIATED_CONTENTS ] = node_index;

	*identifier = ( node_index << 5 ) | LIBPFF_NODE_IDENTIFIER_TYPE_FOLDER;

	return( 1 );
}

/* Retrieves the next unique value
 * The first unique value is 1
 * Running out of unique values changes the state into failed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_get_unique_value(
     libpff_write_ndb_t *ndb,
     uint32_t *unique_value,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_ndb_get_unique_value";

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( unique_value == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid unique value.",
		 function );

		return( -1 );
	}
	/* The next unique value is stored in the file header
	 * and must be greater than every unique value used
	 */
	if( ndb->next_unique_value == 0xffffffffUL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid next unique value exceeds maximum.",
		 function );

		ndb->state = LIBPFF_WRITE_STATE_FAILED;

		return( -1 );
	}
	*unique_value = ndb->next_unique_value;

	ndb->next_unique_value += 1;

	return( 1 );
}

/* Retrieves the amount of memory used by the NDB
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_get_memory_usage(
     libpff_write_ndb_t *ndb,
     size64_t *memory_usage,
     libcerror_error_t **error )
{
	static char *function             = "libpff_write_ndb_get_memory_usage";
	size64_t block_index_memory_usage = 0;
	size64_t node_index_memory_usage  = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( memory_usage == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid memory usage.",
		 function );

		return( -1 );
	}
	if( libpff_write_block_index_get_memory_usage(
	     ndb->block_index,
	     &block_index_memory_usage,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve memory usage of block index.",
		 function );

		return( -1 );
	}
	if( libpff_write_node_index_get_memory_usage(
	     ndb->node_index,
	     &node_index_memory_usage,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve memory usage of node index.",
		 function );

		return( -1 );
	}
	*memory_usage = (size64_t) sizeof( libpff_write_ndb_t )
	              + (size64_t) sizeof( libpff_write_io_t )
	              + (size64_t) LIBPFF_WRITE_IO_BUFFER_SIZE
	              + (size64_t) sizeof( libpff_write_allocator_t )
	              + (size64_t) LIBPFF_WRITE_BLOCK_MAXIMUM_SIZE
	              + block_index_memory_usage
	              + node_index_memory_usage;

	return( 1 );
}

/* Retrieves the estimated final size of the file
 * Which is the size of the data that was written plus an upper bound of the size
 * of the descriptors index (NBT) and the offsets index (BBT), rounded up to
 * the end of a section
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_get_estimated_final_size(
     libpff_write_ndb_t *ndb,
     size64_t *size,
     libcerror_error_t **error )
{
	static char *function       = "libpff_write_ndb_get_estimated_final_size";
	uint64_t number_of_nodes    = 0;
	uint64_t number_of_pages    = 0;
	uint64_t number_of_sections = 0;
	uint64_t safe_size          = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ( ndb->io == NULL )
	 || ( ndb->allocator == NULL )
	 || ( ndb->block_index == NULL )
	 || ( ndb->node_index == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid NDB - missing write IO, allocator, block index or node index.",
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
	if( ndb->state == LIBPFF_WRITE_STATE_FINALIZED )
	{
		*size = (size64_t) ndb->io->size;

		return( 1 );
	}
	if( libpff_write_node_index_get_number_of_entries(
	     ndb->node_index,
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
	/* The leaf pages, to which 7 percent is added for the branch pages and
	 * the pages at the start of the sections the index pages are stored in
	 */
	number_of_pages = ( ndb->block_index->number_of_entries / LIBPFF_WRITE_OFFSETS_INDEX_LEAF_FILL )
	                + ( number_of_nodes / LIBPFF_WRITE_DESCRIPTORS_INDEX_LEAF_FILL );

	number_of_pages += ( ( number_of_pages * 7 ) / 100 ) + 16;

	safe_size = (uint64_t) ndb->allocator->cursor + ( number_of_pages * LIBPFF_WRITE_PAGE_SIZE );

	/* The file is not smaller than the largest size it had
	 */
	if( safe_size < (uint64_t) ndb->io->maximum_size )
	{
		safe_size = (uint64_t) ndb->io->maximum_size;
	}

	number_of_sections = ( ( safe_size - 1 - LIBPFF_WRITE_FIRST_SECTION_OFFSET ) / LIBPFF_WRITE_SECTION_SIZE ) + 1;

	*size = (size64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (size64_t) number_of_sections * LIBPFF_WRITE_SECTION_SIZE );

	return( 1 );
}

/* Finalizes the NDB
 * The descriptors index (NBT) and the offsets index (BBT) are written, the file is
 * padded with 0-byte values up to the end of the last section, which is that of
 * the largest size the file had, after which the allocation maps,
 * the density list and finally the file header are written
 * Every node must have been added and no block can be written afterwards
 * On error the state is changed into failed and the file has no file header:
 * the signature, the first 4 bytes of the file, is written last
 * Returns 1 if successful or -1 on error
 */
int libpff_write_ndb_finalize(
     libpff_write_ndb_t *ndb,
     libcerror_error_t **error )
{
	uint8_t file_header_data[ LIBPFF_WRITE_FILE_HEADER_SIZE ];

	libpff_write_density_list_t density_list;
	libpff_write_file_header_t file_header;
	libpff_write_node_index_iterator_t node_index_iterator;

	libpff_write_index_tree_t *index_tree      = NULL;
	libpff_write_page_extents_t *page_extents  = NULL;
	static char *function                      = "libpff_write_ndb_finalize";
	off64_t block_offset                       = 0;
	off64_t descriptors_index_root_offset      = 0;
	off64_t offsets_index_root_offset          = 0;
	size64_t file_size                         = 0;
	uint64_t block_identifier                  = 0;
	uint64_t data_identifier                   = 0;
	uint64_t descriptors_index_root_identifier = 0;
	uint64_t entry_index                       = 0;
	uint64_t free_data_size                    = 0;
	uint64_t number_of_sections                = 0;
	uint64_t offsets_index_root_identifier     = 0;
	uint64_t sub_nodes_identifier              = 0;
	uint32_t node_identifier                   = 0;
	uint32_t parent_node_identifier            = 0;
	uint16_t block_data_size                   = 0;
	uint8_t block_flags                        = 0;
	uint8_t root_level                         = 0;
	uint8_t use_full_pages                     = 0;
	int node_type                              = 0;
	int result                                 = 0;

	if( ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid NDB.",
		 function );

		return( -1 );
	}
	if( ndb->state == LIBPFF_WRITE_STATE_FAILED )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - write failed earlier.",
		 function );

		return( -1 );
	}
	if( ndb->state != LIBPFF_WRITE_STATE_WRITING )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid NDB - unsupported state.",
		 function );

		return( -1 );
	}
	if( ( ndb->io == NULL )
	 || ( ndb->allocator == NULL )
	 || ( ndb->block_index == NULL )
	 || ( ndb->node_index == NULL ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid NDB - missing write IO, allocator, block index or node index.",
		 function );

		return( -1 );
	}
	if( ( ndb->options & LIBPFF_WRITE_OPTION_INDEX_FULL_PAGES ) != 0 )
	{
		use_full_pages = 1;
	}
	if( libpff_write_node_index_sort(
	     ndb->node_index,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GENERIC,
		 "%s: unable to sort node index.",
		 function );

		goto on_error;
	}
	if( libpff_write_page_extents_initialize(
	     &page_extents,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create page extents.",
		 function );

		goto on_error;
	}
	/* The descriptors index (NBT)
	 */
	if( libpff_write_index_tree_initialize(
	     &index_tree,
	     LIBPFF_INDEX_TYPE_DESCRIPTOR,
	     use_full_pages,
	     ndb->io,
	     ndb->allocator,
	     &( ndb->next_page_identifier ),
	     page_extents,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create descriptors index tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_node_index_iterator_initialize(
	     &node_index_iterator,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to initialize node index iterator.",
		 function );

		goto on_error;
	}
	do
	{
		result = libpff_write_node_index_get_next_entry(
		          ndb->node_index,
		          &node_index_iterator,
		          &node_identifier,
		          &parent_node_identifier,
		          &data_identifier,
		          &sub_nodes_identifier,
		          error );

		if( result == -1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
			 "%s: unable to retrieve next node index entry.",
			 function );

			goto on_error;
		}
		else if( result != 0 )
		{
			if( libpff_write_index_tree_append_descriptor(
			     index_tree,
			     node_identifier,
			     data_identifier,
			     sub_nodes_identifier,
			     parent_node_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_RUNTIME,
				 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
				 "%s: unable to append node: %" PRIu32 " (0x%08" PRIx32 ") to descriptors index tree.",
				 function,
				 node_identifier,
				 node_identifier );

				goto on_error;
			}
		}
	}
	while( result != 0 );

	if( libpff_write_index_tree_finish(
	     index_tree,
	     &descriptors_index_root_identifier,
	     &descriptors_index_root_offset,
	     &root_level,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finish descriptors index tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_index_tree_free(
	     &index_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free descriptors index tree.",
		 function );

		goto on_error;
	}
	/* The offsets index (BBT)
	 * The index pages are no blocks and are not part of the offsets index
	 */
	if( libpff_write_index_tree_initialize(
	     &index_tree,
	     LIBPFF_INDEX_TYPE_OFFSET,
	     use_full_pages,
	     ndb->io,
	     ndb->allocator,
	     &( ndb->next_page_identifier ),
	     page_extents,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_INITIALIZE_FAILED,
		 "%s: unable to create offsets index tree.",
		 function );

		goto on_error;
	}
	for( entry_index = 0;
	     entry_index < ndb->block_index->number_of_entries;
	     entry_index++ )
	{
		if( libpff_write_block_index_get_entry(
		     ndb->block_index,
		     entry_index,
		     &block_identifier,
		     &block_offset,
		     &block_data_size,
		     &block_flags,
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
		if( ( block_flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_DELETED ) != 0 )
		{
			continue;
		}
		/* The reference count of a block with a single reference is 2
		 * and that of a block that is shared 3, also see [MS-PST] 2.2.2.7.7.1
		 */
		if( libpff_write_index_tree_append_offset(
		     index_tree,
		     block_identifier,
		     block_offset,
		     block_data_size,
		     (uint16_t) ( ( ( block_flags & LIBPFF_WRITE_BLOCK_INDEX_ENTRY_FLAG_SHARED ) != 0 ) ? 3 : 2 ),
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to append block: %" PRIu64 " (0x%08" PRIx64 ") to offsets index tree.",
			 function,
			 block_identifier,
			 block_identifier );

			goto on_error;
		}
	}
	if( libpff_write_index_tree_finish(
	     index_tree,
	     &offsets_index_root_identifier,
	     &offsets_index_root_offset,
	     &root_level,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to finish offsets index tree.",
		 function );

		goto on_error;
	}
	if( libpff_write_index_tree_free(
	     &index_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free offsets index tree.",
		 function );

		goto on_error;
	}
	/* Pad the file up to the end of the last section
	 */
	if( ( ndb->io->size <= (off64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET )
	 || ( ndb->io->size != ndb->allocator->cursor ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid file size value out of bounds.",
		 function );

		goto on_error;
	}
	/* The file IO handle is not truncated: if blocks were rolled back the file
	 * was larger, the part after the last block or page is unallocated space
	 */
	file_size = (size64_t) ndb->io->size;

	if( file_size < (size64_t) ndb->io->maximum_size )
	{
		file_size = (size64_t) ndb->io->maximum_size;
	}
	number_of_sections = ( ( (uint64_t) file_size - 1 - LIBPFF_WRITE_FIRST_SECTION_OFFSET ) / LIBPFF_WRITE_SECTION_SIZE ) + 1;

	if( number_of_sections > (uint64_t) UINT32_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of sections value exceeds maximum.",
		 function );

		goto on_error;
	}
	file_size = (size64_t) LIBPFF_WRITE_FIRST_SECTION_OFFSET + ( (size64_t) number_of_sections * LIBPFF_WRITE_SECTION_SIZE );

	if( file_size > (size64_t) ndb->io->size )
	{
		if( libpff_write_io_append_zero_bytes(
		     ndb->io,
		     file_size - (size64_t) ndb->io->size,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to append 0-byte values.",
			 function );

			goto on_error;
		}
	}
	ndb->allocator->cursor = (off64_t) file_size;

	/* The allocation maps are written in ascending order of file offset,
	 * followed by the density list and finally the file header,
	 * a file without file header was not finalized
	 */
	if( libpff_write_allocation_maps_write(
	     ndb->io,
	     ndb->block_index,
	     page_extents,
	     (uint32_t) number_of_sections,
	     &free_data_size,
	     &density_list,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write allocation maps.",
		 function );

		goto on_error;
	}
	if( libpff_write_allocation_maps_write_density_list(
	     ndb->io,
	     &density_list,
	     (uint32_t) number_of_sections,
	     ndb->next_page_identifier,
	     ndb->options,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write density list.",
		 function );

		goto on_error;
	}
	if( libpff_write_page_extents_free(
	     &page_extents,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_FINALIZE_FAILED,
		 "%s: unable to free page extents.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     &file_header,
	     0,
	     sizeof( libpff_write_file_header_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear file header.",
		 function );

		goto on_error;
	}
	file_header.next_page_identifier = ndb->next_page_identifier;
	file_header.unique_value         = ndb->next_unique_value;

	for( node_type = 0;
	     node_type < 32;
	     node_type++ )
	{
		file_header.node_identifier_counters[ node_type ] = ndb->node_identifier_counters[ node_type ];
	}
	file_header.file_size                         = (uint64_t) file_size;
	file_header.last_allocation_table_offset      = (uint64_t) file_size - LIBPFF_WRITE_SECTION_SIZE;
	file_header.free_data_size                    = free_data_size;
	file_header.descriptors_index_root_identifier = descriptors_index_root_identifier;
	file_header.descriptors_index_root_offset     = (uint64_t) descriptors_index_root_offset;
	file_header.offsets_index_root_identifier     = offsets_index_root_identifier;
	file_header.offsets_index_root_offset         = (uint64_t) offsets_index_root_offset;
	file_header.encryption_type                   = ndb->encryption_type;
	file_header.next_block_identifier             = ( ndb->block_index->number_of_entries + 1 ) << 2;

	if( libpff_write_file_header_write_data(
	     &file_header,
	     file_header_data,
	     LIBPFF_WRITE_FILE_HEADER_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write file header data.",
		 function );

		goto on_error;
	}
	/* The signature is written last: if the file header cannot be written
	 * completely the file has no signature
	 */
	if( libpff_write_io_write_at_offset(
	     ndb->io,
	     LIBPFF_WRITE_FILE_HEADER_SIGNATURE_SIZE,
	     &( file_header_data[ LIBPFF_WRITE_FILE_HEADER_SIGNATURE_SIZE ] ),
	     LIBPFF_WRITE_FILE_HEADER_SIZE - LIBPFF_WRITE_FILE_HEADER_SIGNATURE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write file header.",
		 function );

		goto on_error;
	}
	if( libpff_write_io_write_at_offset(
	     ndb->io,
	     0,
	     file_header_data,
	     LIBPFF_WRITE_FILE_HEADER_SIGNATURE_SIZE,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write signature of file header.",
		 function );

		goto on_error;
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

		goto on_error;
	}
	ndb->state = LIBPFF_WRITE_STATE_FINALIZED;

	return( 1 );

on_error:
	if( index_tree != NULL )
	{
		libpff_write_index_tree_free(
		 &index_tree,
		 NULL );
	}
	if( page_extents != NULL )
	{
		libpff_write_page_extents_free(
		 &page_extents,
		 NULL );
	}
	ndb->state = LIBPFF_WRITE_STATE_FAILED;

	return( -1 );
}

