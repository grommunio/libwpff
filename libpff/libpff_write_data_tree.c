/*
 * The write data tree functions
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

#include "libpff_definitions.h"
#include "libpff_libcerror.h"
#include "libpff_write_block_index.h"
#include "libpff_write_data_tree.h"
#include "libpff_write_definitions.h"
#include "libpff_write_ndb.h"
#include "libpff_write_transaction.h"

#include "pff_array.h"

/* Creates a data tree
 * Make sure the value data_tree is referencing, is set to NULL
 * The NDB and the transaction are not owned by the data tree,
 * the transaction can be NULL for blocks that are permanent
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_initialize(
     libpff_write_data_tree_t **data_tree,
     libpff_write_ndb_t *ndb,
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_initialize";

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( *data_tree != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid data tree value already set.",
		 function );

		return( -1 );
	}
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
	*data_tree = memory_allocate_structure(
	              libpff_write_data_tree_t );

	if( *data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create data tree.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *data_tree,
	     0,
	     sizeof( libpff_write_data_tree_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear data tree.",
		 function );

		goto on_error;
	}
	( *data_tree )->ndb         = ndb;
	( *data_tree )->transaction = transaction;
	( *data_tree )->mode        = LIBPFF_WRITE_DATA_TREE_MODE_UNSET;

	return( 1 );

on_error:
	if( *data_tree != NULL )
	{
		memory_free(
		 *data_tree );

		*data_tree = NULL;
	}
	return( -1 );
}

/* Frees a data tree
 * The blocks that were written are not affected
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_free(
     libpff_write_data_tree_t **data_tree,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_free";

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( *data_tree != NULL )
	{
		/* The ndb and transaction references are freed elsewhere
		 */
		if( ( *data_tree )->leaf_data != NULL )
		{
			memory_free(
			 ( *data_tree )->leaf_data );
		}
		if( ( *data_tree )->leaf_identifiers != NULL )
		{
			memory_free(
			 ( *data_tree )->leaf_identifiers );
		}
		if( ( *data_tree )->branch_identifiers != NULL )
		{
			memory_free(
			 ( *data_tree )->branch_identifiers );
		}
		if( ( *data_tree )->array_data != NULL )
		{
			memory_free(
			 ( *data_tree )->array_data );
		}
		memory_free(
		 *data_tree );

		*data_tree = NULL;
	}
	return( 1 );
}

/* Writes the data of a data array, also see [MS-PST] 2.2.2.8.3.2
 * A data array of level 1 (XBLOCK) contains the identifiers of data blocks,
 * one of level 2 (XXBLOCK) the identifiers of data arrays of level 1
 * The data size must be at least 8 + ( 8 x number of identifiers )
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_write_array_data(
     uint8_t *data,
     size_t data_size,
     uint8_t level,
     const uint64_t *identifiers,
     uint16_t number_of_identifiers,
     uint32_t total_data_size,
     size_t *array_data_size,
     libcerror_error_t **error )
{
	static char *function        = "libpff_write_data_tree_write_array_data";
	size_t data_offset           = 0;
	size_t safe_array_data_size  = 0;
	uint16_t identifier_index    = 0;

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
	if( ( level != 1 )
	 && ( level != 2 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported level: %" PRIu8 ".",
		 function,
		 level );

		return( -1 );
	}
	if( identifiers == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid identifiers.",
		 function );

		return( -1 );
	}
	if( ( number_of_identifiers == 0 )
	 || ( number_of_identifiers > LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid number of identifiers value out of bounds.",
		 function );

		return( -1 );
	}
	if( array_data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid array data size.",
		 function );

		return( -1 );
	}
	safe_array_data_size = sizeof( pff_array_t ) + ( (size_t) number_of_identifiers * 8 );

	if( data_size < safe_array_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid data size value too small.",
		 function );

		return( -1 );
	}
	( (pff_array_t *) data )->signature           = 0x01;
	( (pff_array_t *) data )->array_entries_level = level;

	byte_stream_copy_from_uint16_little_endian(
	 ( (pff_array_t *) data )->number_of_entries,
	 number_of_identifiers );

	byte_stream_copy_from_uint32_little_endian(
	 ( (pff_array_t *) data )->total_data_size,
	 total_data_size );

	data_offset = sizeof( pff_array_t );

	for( identifier_index = 0;
	     identifier_index < number_of_identifiers;
	     identifier_index++ )
	{
		byte_stream_copy_from_uint64_little_endian(
		 &( data[ data_offset ] ),
		 identifiers[ identifier_index ] );

		data_offset += 8;
	}
	*array_data_size = safe_array_data_size;

	return( 1 );
}

/* Writes a data array as an internal block
 * The data of the data array is created in a buffer of the data tree,
 * that is allocated if needed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_write_array(
     libpff_write_data_tree_t *data_tree,
     uint8_t level,
     const uint64_t *identifiers,
     uint16_t number_of_identifiers,
     uint32_t total_data_size,
     uint64_t *identifier,
     libcerror_error_t **error )
{
	static char *function  = "libpff_write_data_tree_write_array";
	size_t array_data_size = 0;

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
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
	if( data_tree->array_data == NULL )
	{
		data_tree->array_data = (uint8_t *) memory_allocate(
		                                     sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

		if( data_tree->array_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create array data.",
			 function );

			return( -1 );
		}
	}
	if( libpff_write_data_tree_write_array_data(
	     data_tree->array_data,
	     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
	     level,
	     identifiers,
	     number_of_identifiers,
	     total_data_size,
	     &array_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to write data array data.",
		 function );

		return( -1 );
	}
	if( libpff_write_ndb_write_block(
	     data_tree->ndb,
	     data_tree->transaction,
	     data_tree->array_data,
	     (uint16_t) array_data_size,
	     1,
	     identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write data array block.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Checks if data of a certain size can be appended in a specific mode
 * Nothing is changed or written by this function
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_check_append(
     libpff_write_data_tree_t *data_tree,
     uint8_t mode,
     size64_t data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_check_append";

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( data_tree->is_finalized != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid data tree - already finalized.",
		 function );

		return( -1 );
	}
	if( ( mode != LIBPFF_WRITE_DATA_TREE_MODE_STREAM )
	 && ( mode != LIBPFF_WRITE_DATA_TREE_MODE_BLOCK )
	 && ( mode != LIBPFF_WRITE_DATA_TREE_MODE_LIST ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported mode: %" PRIu8 ".",
		 function,
		 mode );

		return( -1 );
	}
	if( ( data_tree->mode != LIBPFF_WRITE_DATA_TREE_MODE_UNSET )
	 && ( data_tree->mode != mode ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid data tree - mode: %" PRIu8 " cannot be mixed with mode: %" PRIu8 ".",
		 function,
		 mode,
		 data_tree->mode );

		return( -1 );
	}
	/* The total data size is stored in 32 bits
	 */
	if( ( data_tree->total_data_size > (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE )
	 || ( data_size > ( (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE - data_tree->total_data_size ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	/* The next leaf needs another data array (XBLOCK) while
	 * the data array of data arrays (XXBLOCK) would be full
	 */
	if( ( mode != LIBPFF_WRITE_DATA_TREE_MODE_STREAM )
	 && ( data_tree->number_of_leaf_identifiers >= LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES )
	 && ( data_tree->number_of_branch_identifiers >= ( LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES - 1 ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of blocks value exceeds maximum.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Writes the leaf identifiers as a data array (XBLOCK)
 * The identifier of the data array is added to the branch identifiers
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_flush_leaf_identifiers(
     libpff_write_data_tree_t *data_tree,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_flush_leaf_identifiers";
	uint64_t identifier   = 0;

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( ( data_tree->leaf_identifiers == NULL )
	 || ( data_tree->number_of_leaf_identifiers == 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid data tree - missing leaf identifiers.",
		 function );

		return( -1 );
	}
	if( data_tree->number_of_branch_identifiers >= LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data tree - number of data arrays value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( data_tree->branch_identifiers == NULL )
	{
		data_tree->branch_identifiers = (uint64_t *) memory_allocate(
		                                              sizeof( uint64_t ) * LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES );

		if( data_tree->branch_identifiers == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create branch identifiers.",
			 function );

			return( -1 );
		}
	}
	if( libpff_write_data_tree_write_array(
	     data_tree,
	     1,
	     data_tree->leaf_identifiers,
	     data_tree->number_of_leaf_identifiers,
	     data_tree->leaf_identifiers_data_size,
	     &identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write data array.",
		 function );

		return( -1 );
	}
	data_tree->branch_identifiers[ data_tree->number_of_branch_identifiers ] = identifier;

	data_tree->number_of_branch_identifiers += 1;
	data_tree->number_of_leaf_identifiers    = 0;
	data_tree->leaf_identifiers_data_size    = 0;

	return( 1 );
}

/* Makes sure the memory needed to add a number of leaves and
 * to finalize the data tree afterwards is available
 * This allows a function to allocate all the memory it needs before
 * it changes the data tree or writes a block: adding the leaves and
 * finalizing the data tree afterwards does not allocate memory in the data tree
 * A data tree of more than 1 leaf is finalized with a data array (XBLOCK),
 * one of more than 1021 leaves with a data array of data arrays (XXBLOCK),
 * also see [MS-PST] 2.2.2.8.3.2
 * The data tree itself is not changed if the memory cannot be allocated
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_reserve_memory(
     libpff_write_data_tree_t *data_tree,
     uint64_t number_of_leaves,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_reserve_memory";

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( number_of_leaves == 0 )
	{
		return( 1 );
	}
	if( data_tree->leaf_identifiers == NULL )
	{
		data_tree->leaf_identifiers = (uint64_t *) memory_allocate(
		                                            sizeof( uint64_t ) * LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES );

		if( data_tree->leaf_identifiers == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create leaf identifiers.",
			 function );

			return( -1 );
		}
	}
	/* Adding the leaves fills the current data array (XBLOCK), which
	 * has to be written to make room for the remaining leaves
	 */
	if( number_of_leaves > (uint64_t) LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES )
	{
		number_of_leaves = (uint64_t) LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES + 1;
	}
	if( ( ( (uint64_t) data_tree->number_of_leaf_identifiers + number_of_leaves ) > (uint64_t) LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES )
	 && ( data_tree->branch_identifiers == NULL ) )
	{
		data_tree->branch_identifiers = (uint64_t *) memory_allocate(
		                                              sizeof( uint64_t ) * LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES );

		if( data_tree->branch_identifiers == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create branch identifiers.",
			 function );

			return( -1 );
		}
	}
	/* A data tree of more than 1 leaf contains at least one data array,
	 * which is written when it is full or when the data tree is finalized
	 */
	if( ( ( data_tree->number_of_branch_identifiers > 0 )
	  ||  ( ( (uint64_t) data_tree->number_of_leaf_identifiers + number_of_leaves ) > 1 ) )
	 && ( data_tree->array_data == NULL ) )
	{
		data_tree->array_data = (uint8_t *) memory_allocate(
		                                     sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

		if( data_tree->array_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create array data.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Makes sure the identifier of another leaf can be stored
 * A full data array (XBLOCK) is written first
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_reserve_leaf(
     libpff_write_data_tree_t *data_tree,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_reserve_leaf";

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( data_tree->number_of_leaf_identifiers > LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data tree - number of leaf identifiers value out of bounds.",
		 function );

		return( -1 );
	}
	if( libpff_write_data_tree_reserve_memory(
	     data_tree,
	     1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to reserve memory.",
		 function );

		return( -1 );
	}
	if( data_tree->number_of_leaf_identifiers >= LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES )
	{
		/* The data array of data arrays (XXBLOCK) must be able to
		 * contain the data array of the next leaf as well
		 */
		if( data_tree->number_of_branch_identifiers >= ( LIBPFF_WRITE_DATA_ARRAY_MAXIMUM_ENTRIES - 1 ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
			 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
			 "%s: invalid number of blocks value exceeds maximum.",
			 function );

			return( -1 );
		}
		if( libpff_write_data_tree_flush_leaf_identifiers(
		     data_tree,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write leaf identifiers.",
			 function );

			return( -1 );
		}
	}
	return( 1 );
}

/* Writes a buffer of data in stream mode
 * The data is stored in (leaf) blocks of the maximum block data size,
 * the last block, that can be smaller, is written on finalize
 * Nothing is written if the total data size would exceed its maximum
 * The memory that is needed is allocated before any of the data is used,
 * an error after that changes the state of the NDB into failed, since
 * part of the data has become part of the data tree
 * Returns the number of bytes written or -1 on error
 */
ssize_t libpff_write_data_tree_write_buffer(
         libpff_write_data_tree_t *data_tree,
         const uint8_t *buffer,
         size_t buffer_size,
         libcerror_error_t **error )
{
	const uint8_t *leaf_data  = NULL;
	static char *function     = "libpff_write_data_tree_write_buffer";
	size_t buffer_offset      = 0;
	size_t copy_size          = 0;
	uint64_t identifier       = 0;
	uint64_t number_of_leaves = 0;

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( data_tree->ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid data tree - missing NDB.",
		 function );

		return( -1 );
	}
	if( buffer == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid buffer.",
		 function );

		return( -1 );
	}
	if( buffer_size > (size_t) SSIZE_MAX )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid buffer size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( libpff_write_data_tree_check_append(
	     data_tree,
	     LIBPFF_WRITE_DATA_TREE_MODE_STREAM,
	     (size64_t) buffer_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append data in stream mode.",
		 function );

		return( -1 );
	}
	if( data_tree->leaf_data == NULL )
	{
		data_tree->leaf_data = (uint8_t *) memory_allocate(
		                                    sizeof( uint8_t ) * LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE );

		if( data_tree->leaf_data == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
			 "%s: unable to create leaf data.",
			 function );

			return( -1 );
		}
		data_tree->leaf_data_size = 0;
	}
	if( data_tree->leaf_data_size >= LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid data tree - leaf data size value out of bounds.",
		 function );

		return( -1 );
	}
	/* Allocate the memory needed for the (leaf) blocks that are
	 * completed by the buffer before any of its data is used
	 */
	number_of_leaves = ( (uint64_t) data_tree->leaf_data_size + (uint64_t) buffer_size ) / LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;

	if( libpff_write_data_tree_reserve_memory(
	     data_tree,
	     number_of_leaves,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to reserve memory.",
		 function );

		return( -1 );
	}
	data_tree->mode = LIBPFF_WRITE_DATA_TREE_MODE_STREAM;

	while( buffer_offset < buffer_size )
	{
		if( ( data_tree->leaf_data_size == 0 )
		 && ( ( buffer_size - buffer_offset ) >= LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) )
		{
			/* Write a full block directly from the buffer
			 */
			leaf_data = &( buffer[ buffer_offset ] );

			buffer_offset += LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
		}
		else
		{
			copy_size = LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE - data_tree->leaf_data_size;

			if( copy_size > ( buffer_size - buffer_offset ) )
			{
				copy_size = buffer_size - buffer_offset;
			}
			if( memory_copy(
			     &( data_tree->leaf_data[ data_tree->leaf_data_size ] ),
			     &( buffer[ buffer_offset ] ),
			     copy_size ) == NULL )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_MEMORY,
				 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
				 "%s: unable to copy buffer to leaf data.",
				 function );

				goto on_error;
			}
			data_tree->leaf_data_size  += copy_size;
			data_tree->total_data_size += copy_size;
			buffer_offset              += copy_size;

			if( data_tree->leaf_data_size < LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE )
			{
				break;
			}
			leaf_data = data_tree->leaf_data;
		}
		if( libpff_write_data_tree_reserve_leaf(
		     data_tree,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to reserve leaf.",
			 function );

			goto on_error;
		}
		if( libpff_write_ndb_write_block(
		     data_tree->ndb,
		     data_tree->transaction,
		     leaf_data,
		     LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE,
		     0,
		     &identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write data block.",
			 function );

			goto on_error;
		}
		data_tree->leaf_identifiers[ data_tree->number_of_leaf_identifiers ] = identifier;

		data_tree->number_of_leaf_identifiers += 1;
		data_tree->leaf_identifiers_data_size += LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;

		if( leaf_data == data_tree->leaf_data )
		{
			data_tree->leaf_data_size = 0;
		}
		else
		{
			data_tree->total_data_size += LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE;
		}
	}
	return( (ssize_t) buffer_size );

on_error:
	/* Data of the buffer can have been added to the data tree,
	 * which therefore must not be used any further
	 */
	if( data_tree->ndb->state == LIBPFF_WRITE_STATE_WRITING )
	{
		data_tree->ndb->state = LIBPFF_WRITE_STATE_FAILED;
	}
	return( -1 );
}

/* Appends a (leaf) block in block mode
 * The data is written as a data block as given
 * Nothing is written if a maximum would be exceeded
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_append_block(
     libpff_write_data_tree_t *data_tree,
     const uint8_t *data,
     uint16_t data_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_data_tree_append_block";
	uint64_t identifier   = 0;

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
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
	if( libpff_write_data_tree_check_append(
	     data_tree,
	     LIBPFF_WRITE_DATA_TREE_MODE_BLOCK,
	     (size64_t) data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append data in block mode.",
		 function );

		return( -1 );
	}
	if( libpff_write_data_tree_reserve_leaf(
	     data_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to reserve leaf.",
		 function );

		return( -1 );
	}
	data_tree->mode = LIBPFF_WRITE_DATA_TREE_MODE_BLOCK;

	if( libpff_write_ndb_write_block(
	     data_tree->ndb,
	     data_tree->transaction,
	     data,
	     data_size,
	     0,
	     &identifier,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_IO,
		 LIBCERROR_IO_ERROR_WRITE_FAILED,
		 "%s: unable to write data block.",
		 function );

		return( -1 );
	}
	data_tree->leaf_identifiers[ data_tree->number_of_leaf_identifiers ] = identifier;

	data_tree->number_of_leaf_identifiers += 1;
	data_tree->leaf_identifiers_data_size += data_size;
	data_tree->total_data_size            += data_size;

	return( 1 );
}

/* Appends the identifier of a (leaf) block in list mode
 * The block must be a data block that was written before with the data size
 * Nothing is written if a maximum would be exceeded
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_append_block_identifier(
     libpff_write_data_tree_t *data_tree,
     uint64_t identifier,
     uint16_t data_size,
     libcerror_error_t **error )
{
	static char *function    = "libpff_write_data_tree_append_block_identifier";
	uint16_t block_data_size = 0;

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( data_tree->ndb == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_MISSING,
		 "%s: invalid data tree - missing NDB.",
		 function );

		return( -1 );
	}
	if( ( identifier & (uint64_t) LIBPFF_OFFSET_INDEX_IDENTIFIER_FLAG_INTERNAL ) != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: unsupported identifier: %" PRIu64 " (0x%08" PRIx64 ") - not a data block.",
		 function,
		 identifier,
		 identifier );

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
	if( libpff_write_block_index_get_data_size_by_identifier(
	     data_tree->ndb->block_index,
	     identifier,
	     &block_data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_GET_FAILED,
		 "%s: unable to retrieve data size of block: %" PRIu64 " (0x%08" PRIx64 ").",
		 function,
		 identifier,
		 identifier );

		return( -1 );
	}
	if( data_size != block_data_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: mismatch in data size of block: %" PRIu64 " (0x%08" PRIx64 ") (%" PRIu16 " != %" PRIu16 ").",
		 function,
		 identifier,
		 identifier,
		 data_size,
		 block_data_size );

		return( -1 );
	}
	if( libpff_write_data_tree_check_append(
	     data_tree,
	     LIBPFF_WRITE_DATA_TREE_MODE_LIST,
	     (size64_t) data_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to append data in list mode.",
		 function );

		return( -1 );
	}
	if( libpff_write_data_tree_reserve_leaf(
	     data_tree,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
		 "%s: unable to reserve leaf.",
		 function );

		return( -1 );
	}
	data_tree->mode = LIBPFF_WRITE_DATA_TREE_MODE_LIST;

	data_tree->leaf_identifiers[ data_tree->number_of_leaf_identifiers ] = identifier;

	data_tree->number_of_leaf_identifiers += 1;
	data_tree->leaf_identifiers_data_size += data_size;
	data_tree->total_data_size            += data_size;

	return( 1 );
}

/* Finalizes the data tree
 * In stream mode the remaining data is written as the last (leaf) block
 * The data identifier is: 0 if there is no data, that of the data block
 * if there is 1 block, that of a data array (XBLOCK) for up to 1021 blocks
 * or that of a data array of data arrays (XXBLOCK) otherwise
 * Returns 1 if successful or -1 on error
 */
int libpff_write_data_tree_finalize(
     libpff_write_data_tree_t *data_tree,
     uint64_t *data_identifier,
     uint64_t *data_size,
     libcerror_error_t **error )
{
	static char *function         = "libpff_write_data_tree_finalize";
	uint64_t identifier           = 0;
	uint64_t safe_data_identifier = 0;

	if( data_tree == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data tree.",
		 function );

		return( -1 );
	}
	if( data_tree->is_finalized != 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid data tree - already finalized.",
		 function );

		return( -1 );
	}
	if( data_tree->total_data_size > (uint64_t) LIBPFF_WRITE_MAXIMUM_NODE_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data tree - total data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( data_identifier == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data identifier.",
		 function );

		return( -1 );
	}
	if( data_size == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data size.",
		 function );

		return( -1 );
	}
	if( ( data_tree->mode == LIBPFF_WRITE_DATA_TREE_MODE_STREAM )
	 && ( data_tree->leaf_data_size > 0 ) )
	{
		if( ( data_tree->leaf_data == NULL )
		 || ( data_tree->leaf_data_size > LIBPFF_WRITE_BLOCK_MAXIMUM_DATA_SIZE ) )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
			 "%s: invalid data tree - leaf data size value out of bounds.",
			 function );

			return( -1 );
		}
		if( libpff_write_data_tree_reserve_leaf(
		     data_tree,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_RUNTIME,
			 LIBCERROR_RUNTIME_ERROR_APPEND_FAILED,
			 "%s: unable to reserve leaf.",
			 function );

			return( -1 );
		}
		if( libpff_write_ndb_write_block(
		     data_tree->ndb,
		     data_tree->transaction,
		     data_tree->leaf_data,
		     (uint16_t) data_tree->leaf_data_size,
		     0,
		     &identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write last data block.",
			 function );

			return( -1 );
		}
		data_tree->leaf_identifiers[ data_tree->number_of_leaf_identifiers ] = identifier;

		data_tree->number_of_leaf_identifiers += 1;
		data_tree->leaf_identifiers_data_size += (uint32_t) data_tree->leaf_data_size;
		data_tree->leaf_data_size              = 0;
	}
	if( data_tree->number_of_branch_identifiers == 0 )
	{
		if( data_tree->number_of_leaf_identifiers == 1 )
		{
			safe_data_identifier = data_tree->leaf_identifiers[ 0 ];
		}
		else if( data_tree->number_of_leaf_identifiers > 1 )
		{
			if( libpff_write_data_tree_write_array(
			     data_tree,
			     1,
			     data_tree->leaf_identifiers,
			     data_tree->number_of_leaf_identifiers,
			     data_tree->leaf_identifiers_data_size,
			     &safe_data_identifier,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write data array.",
				 function );

				return( -1 );
			}
		}
	}
	else
	{
		if( data_tree->number_of_leaf_identifiers > 0 )
		{
			if( libpff_write_data_tree_flush_leaf_identifiers(
			     data_tree,
			     error ) != 1 )
			{
				libcerror_error_set(
				 error,
				 LIBCERROR_ERROR_DOMAIN_IO,
				 LIBCERROR_IO_ERROR_WRITE_FAILED,
				 "%s: unable to write last data array.",
				 function );

				return( -1 );
			}
		}
		if( libpff_write_data_tree_write_array(
		     data_tree,
		     2,
		     data_tree->branch_identifiers,
		     data_tree->number_of_branch_identifiers,
		     (uint32_t) data_tree->total_data_size,
		     &safe_data_identifier,
		     error ) != 1 )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_IO,
			 LIBCERROR_IO_ERROR_WRITE_FAILED,
			 "%s: unable to write data array of data arrays.",
			 function );

			return( -1 );
		}
	}
	data_tree->is_finalized = 1;

	*data_identifier = safe_data_identifier;
	*data_size       = data_tree->total_data_size;

	return( 1 );
}

