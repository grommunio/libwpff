/*
 * Write transaction functions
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

#include "libpff_libcerror.h"
#include "libpff_write_transaction.h"

/* The initial number of ranges memory is allocated for
 */
#define LIBPFF_WRITE_TRANSACTION_INITIAL_CAPACITY	4

/* The maximum number of ranges
 */
#define LIBPFF_WRITE_TRANSACTION_MAXIMUM_NUMBER_OF_RANGES \
	( (int) ( INT_MAX / 2 ) )

/* Creates a transaction
 * Make sure the value transaction is referencing, is set to NULL
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_initialize(
     libpff_write_transaction_t **transaction,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_transaction_initialize";

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( *transaction != NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_ALREADY_SET,
		 "%s: invalid transaction value already set.",
		 function );

		return( -1 );
	}
	*transaction = memory_allocate_structure(
	                libpff_write_transaction_t );

	if( *transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to create transaction.",
		 function );

		goto on_error;
	}
	if( memory_set(
	     *transaction,
	     0,
	     sizeof( libpff_write_transaction_t ) ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear transaction.",
		 function );

		goto on_error;
	}
	return( 1 );

on_error:
	if( *transaction != NULL )
	{
		memory_free(
		 *transaction );

		*transaction = NULL;
	}
	return( -1 );
}

/* Frees a transaction
 * The blocks of the transaction are not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_free(
     libpff_write_transaction_t **transaction,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_transaction_free";

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( *transaction != NULL )
	{
		if( ( *transaction )->ranges != NULL )
		{
			memory_free(
			 ( *transaction )->ranges );
		}
		memory_free(
		 *transaction );

		*transaction = NULL;
	}
	return( 1 );
}

/* Clears a transaction
 * All the ranges are dropped, which makes the blocks of the transaction permanent
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_clear(
     libpff_write_transaction_t *transaction,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_transaction_clear";

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	transaction->number_of_ranges = 0;

	return( 1 );
}

/* Resizes a transaction so that it can store at least a specific number of ranges
 * The ranges of the transaction are not changed
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_resize(
     libpff_write_transaction_t *transaction,
     int number_of_ranges,
     libcerror_error_t **error )
{
	uint64_t *reallocation = NULL;
	static char *function  = "libpff_write_transaction_resize";
	int new_capacity       = 0;

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( ( transaction->capacity < 0 )
	 || ( transaction->capacity > LIBPFF_WRITE_TRANSACTION_MAXIMUM_NUMBER_OF_RANGES ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid transaction - capacity value out of bounds.",
		 function );

		return( -1 );
	}
	if( number_of_ranges < 0 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_LESS_THAN_ZERO,
		 "%s: invalid number of ranges value less than zero.",
		 function );

		return( -1 );
	}
	if( ( number_of_ranges > LIBPFF_WRITE_TRANSACTION_MAXIMUM_NUMBER_OF_RANGES )
	 || ( (size_t) number_of_ranges > ( (size_t) SSIZE_MAX / ( 2 * sizeof( uint64_t ) ) ) ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of ranges value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( number_of_ranges <= transaction->capacity )
	{
		return( 1 );
	}
	/* Double the capacity to limit the number of reallocations
	 */
	new_capacity = transaction->capacity;

	if( new_capacity == 0 )
	{
		new_capacity = LIBPFF_WRITE_TRANSACTION_INITIAL_CAPACITY;
	}
	while( new_capacity < number_of_ranges )
	{
		if( new_capacity > ( LIBPFF_WRITE_TRANSACTION_MAXIMUM_NUMBER_OF_RANGES / 2 ) )
		{
			new_capacity = number_of_ranges;

			break;
		}
		new_capacity *= 2;
	}
	if( (size_t) new_capacity > ( (size_t) SSIZE_MAX / ( 2 * sizeof( uint64_t ) ) ) )
	{
		new_capacity = number_of_ranges;
	}
	reallocation = (uint64_t *) memory_reallocate(
	                             transaction->ranges,
	                             sizeof( uint64_t ) * 2 * (size_t) new_capacity );

	if( reallocation == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_INSUFFICIENT,
		 "%s: unable to resize ranges.",
		 function );

		return( -1 );
	}
	transaction->ranges   = reallocation;
	transaction->capacity = new_capacity;

	return( 1 );
}

/* Adds a block to the transaction
 * The last range is extended if the block directly follows it,
 * otherwise a new range is added
 * On error the transaction is left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_add_block(
     libpff_write_transaction_t *transaction,
     uint64_t entry_index,
     libcerror_error_t **error )
{
	uint64_t *last_range  = NULL;
	static char *function = "libpff_write_transaction_add_block";

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( ( transaction->number_of_ranges < 0 )
	 || ( transaction->number_of_ranges > transaction->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid transaction - number of ranges value out of bounds.",
		 function );

		return( -1 );
	}
	if( transaction->number_of_ranges > 0 )
	{
		last_range = &( transaction->ranges[ 2 * ( transaction->number_of_ranges - 1 ) ] );

		if( entry_index == ( last_range[ 0 ] + last_range[ 1 ] ) )
		{
			last_range[ 1 ] += 1;

			return( 1 );
		}
	}
	if( transaction->number_of_ranges >= LIBPFF_WRITE_TRANSACTION_MAXIMUM_NUMBER_OF_RANGES )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of ranges value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( libpff_write_transaction_resize(
	     transaction,
	     transaction->number_of_ranges + 1,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
		 "%s: unable to resize transaction.",
		 function );

		return( -1 );
	}
	transaction->ranges[ 2 * transaction->number_of_ranges ]         = entry_index;
	transaction->ranges[ ( 2 * transaction->number_of_ranges ) + 1 ] = 1;

	transaction->number_of_ranges += 1;

	return( 1 );
}

/* Merges the source transaction into the transaction
 * All the ranges of the source are moved, after which the source is empty
 * The first range of the source is combined with the last range of
 * the transaction if it directly follows it
 * On error the transaction and the source are left unchanged
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_merge(
     libpff_write_transaction_t *transaction,
     libpff_write_transaction_t *source,
     libcerror_error_t **error )
{
	uint64_t *last_range   = NULL;
	static char *function  = "libpff_write_transaction_merge";
	int source_range_index = 0;

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( ( transaction->number_of_ranges < 0 )
	 || ( transaction->number_of_ranges > transaction->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid transaction - number of ranges value out of bounds.",
		 function );

		return( -1 );
	}
	if( source == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid source.",
		 function );

		return( -1 );
	}
	if( source == transaction )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_UNSUPPORTED_VALUE,
		 "%s: invalid source - same as transaction.",
		 function );

		return( -1 );
	}
	if( ( source->number_of_ranges < 0 )
	 || ( source->number_of_ranges > source->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid source - number of ranges value out of bounds.",
		 function );

		return( -1 );
	}
	if( source->number_of_ranges == 0 )
	{
		return( 1 );
	}
	if( source->number_of_ranges > ( LIBPFF_WRITE_TRANSACTION_MAXIMUM_NUMBER_OF_RANGES - transaction->number_of_ranges ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid number of ranges value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( libpff_write_transaction_resize(
	     transaction,
	     transaction->number_of_ranges + source->number_of_ranges,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_RESIZE_FAILED,
		 "%s: unable to resize transaction.",
		 function );

		return( -1 );
	}
	if( transaction->number_of_ranges > 0 )
	{
		last_range = &( transaction->ranges[ 2 * ( transaction->number_of_ranges - 1 ) ] );

		if( source->ranges[ 0 ] == ( last_range[ 0 ] + last_range[ 1 ] ) )
		{
			last_range[ 1 ] += source->ranges[ 1 ];

			source_range_index = 1;
		}
	}
	if( source_range_index < source->number_of_ranges )
	{
		if( memory_copy(
		     &( transaction->ranges[ 2 * transaction->number_of_ranges ] ),
		     &( source->ranges[ 2 * source_range_index ] ),
		     sizeof( uint64_t ) * 2 * (size_t) ( source->number_of_ranges - source_range_index ) ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy ranges.",
			 function );

			/* Undo the change of the last range
			 */
			if( source_range_index != 0 )
			{
				last_range[ 1 ] -= source->ranges[ 1 ];
			}
			return( -1 );
		}
		transaction->number_of_ranges += source->number_of_ranges - source_range_index;
	}
	source->number_of_ranges = 0;

	return( 1 );
}

/* Retrieves the number of ranges
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_get_number_of_ranges(
     libpff_write_transaction_t *transaction,
     int *number_of_ranges,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_transaction_get_number_of_ranges";

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( number_of_ranges == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of ranges.",
		 function );

		return( -1 );
	}
	*number_of_ranges = transaction->number_of_ranges;

	return( 1 );
}

/* Retrieves a specific range
 * Returns 1 if successful or -1 on error
 */
int libpff_write_transaction_get_range(
     libpff_write_transaction_t *transaction,
     int range_index,
     uint64_t *first_entry_index,
     uint64_t *number_of_entries,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_transaction_get_range";

	if( transaction == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid transaction.",
		 function );

		return( -1 );
	}
	if( ( transaction->number_of_ranges < 0 )
	 || ( transaction->number_of_ranges > transaction->capacity ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid transaction - number of ranges value out of bounds.",
		 function );

		return( -1 );
	}
	if( ( range_index < 0 )
	 || ( range_index >= transaction->number_of_ranges ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid range index value out of bounds.",
		 function );

		return( -1 );
	}
	if( first_entry_index == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid first entry index.",
		 function );

		return( -1 );
	}
	if( number_of_entries == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid number of entries.",
		 function );

		return( -1 );
	}
	*first_entry_index = transaction->ranges[ 2 * range_index ];
	*number_of_entries = transaction->ranges[ ( 2 * range_index ) + 1 ];

	return( 1 );
}

