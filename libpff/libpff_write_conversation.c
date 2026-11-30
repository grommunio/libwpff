/*
 * Conversation identifier functions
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

#include "libpff_libcerror.h"
#include "libpff_write_conversation.h"

/* The size of the largest data the MD5 is calculated of and
 * the size of that data with its padding
 */
#define LIBPFF_WRITE_CONVERSATION_MD5_MAXIMUM_DATA_SIZE		( LIBPFF_WRITE_CONVERSATION_TOPIC_MAXIMUM_LENGTH * 2 )
#define LIBPFF_WRITE_CONVERSATION_MD5_BUFFER_SIZE		576

/* The offset and the minimum size of a conversation index that contains
 * a conversation identifier, also see [MS-PST] 5.4
 */
#define LIBPFF_WRITE_CONVERSATION_INDEX_IDENTIFIER_OFFSET	6
#define LIBPFF_WRITE_CONVERSATION_INDEX_MINIMUM_SIZE		22

/* The number of bits the values of the rounds of the MD5 are rotated by
 */
static const uint8_t libpff_write_conversation_md5_shifts[ 64 ] = {
	7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22, 7, 12, 17, 22,
	5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20, 5,  9, 14, 20,
	4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23, 4, 11, 16, 23,
	6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21, 6, 10, 15, 21 };

/* The constants of the rounds of the MD5: the integer part of
 * 2^32 times the absolute value of the sine of the round number
 */
static const uint32_t libpff_write_conversation_md5_constants[ 64 ] = {
	0xd76aa478UL, 0xe8c7b756UL, 0x242070dbUL, 0xc1bdceeeUL, 0xf57c0fafUL, 0x4787c62aUL, 0xa8304613UL, 0xfd469501UL,
	0x698098d8UL, 0x8b44f7afUL, 0xffff5bb1UL, 0x895cd7beUL, 0x6b901122UL, 0xfd987193UL, 0xa679438eUL, 0x49b40821UL,
	0xf61e2562UL, 0xc040b340UL, 0x265e5a51UL, 0xe9b6c7aaUL, 0xd62f105dUL, 0x02441453UL, 0xd8a1e681UL, 0xe7d3fbc8UL,
	0x21e1cde6UL, 0xc33707d6UL, 0xf4d50d87UL, 0x455a14edUL, 0xa9e3e905UL, 0xfcefa3f8UL, 0x676f02d9UL, 0x8d2a4c8aUL,
	0xfffa3942UL, 0x8771f681UL, 0x6d9d6122UL, 0xfde5380cUL, 0xa4beea44UL, 0x4bdecfa9UL, 0xf6bb4b60UL, 0xbebfbc70UL,
	0x289b7ec6UL, 0xeaa127faUL, 0xd4ef3085UL, 0x04881d05UL, 0xd9d4d039UL, 0xe6db99e5UL, 0x1fa27cf8UL, 0xc4ac5665UL,
	0xf4292244UL, 0x432aff97UL, 0xab9423a7UL, 0xfc93a039UL, 0x655b59c3UL, 0x8f0ccc92UL, 0xffeff47dUL, 0x85845dd1UL,
	0x6fa87e4fUL, 0xfe2ce6e0UL, 0xa3014314UL, 0x4e0811a1UL, 0xf7537e82UL, 0xbd3af235UL, 0x2ad7d2bbUL, 0xeb86d391UL };

/* Calculates the MD5 of data, also see RFC 1321
 * The data cannot be larger than an upper case conversation topic
 * Returns 1 if successful or -1 on error
 */
int libpff_write_conversation_calculate_md5(
     const uint8_t *data,
     size_t data_size,
     uint8_t *hash,
     size_t hash_size,
     libcerror_error_t **error )
{
	uint8_t buffer[ LIBPFF_WRITE_CONVERSATION_MD5_BUFFER_SIZE ];
	uint32_t block_values[ 16 ];
	uint32_t hash_values[ 4 ];

	static char *function = "libpff_write_conversation_calculate_md5";
	size_t buffer_offset  = 0;
	size_t buffer_size    = 0;
	uint32_t value_a      = 0;
	uint32_t value_b      = 0;
	uint32_t value_c      = 0;
	uint32_t value_d      = 0;
	uint32_t value_f      = 0;
	uint32_t value_sum    = 0;
	int round_index       = 0;
	int value_index       = 0;

	if( ( data == NULL )
	 && ( data_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid data.",
		 function );

		return( -1 );
	}
	if( data_size > (size_t) LIBPFF_WRITE_CONVERSATION_MD5_MAXIMUM_DATA_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_EXCEEDS_MAXIMUM,
		 "%s: invalid data size value exceeds maximum.",
		 function );

		return( -1 );
	}
	if( hash == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid hash.",
		 function );

		return( -1 );
	}
	if( hash_size < 16 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid hash size value too small.",
		 function );

		return( -1 );
	}
	/* The data is padded with a 1-bit, 0-bits up to 8 bytes before the end
	 * of a block of 64 bytes and the number of bits of the data
	 */
	buffer_size = ( ( data_size + 8 ) / 64 ) * 64 + 64;

	if( memory_set(
	     buffer,
	     0,
	     LIBPFF_WRITE_CONVERSATION_MD5_BUFFER_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_SET_FAILED,
		 "%s: unable to clear buffer.",
		 function );

		return( -1 );
	}
	if( data_size > 0 )
	{
		if( memory_copy(
		     buffer,
		     data,
		     data_size ) == NULL )
		{
			libcerror_error_set(
			 error,
			 LIBCERROR_ERROR_DOMAIN_MEMORY,
			 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
			 "%s: unable to copy data.",
			 function );

			return( -1 );
		}
	}
	buffer[ data_size ] = 0x80;

	byte_stream_copy_from_uint32_little_endian(
	 &( buffer[ buffer_size - 8 ] ),
	 (uint32_t) ( data_size * 8 ) );

	hash_values[ 0 ] = 0x67452301UL;
	hash_values[ 1 ] = 0xefcdab89UL;
	hash_values[ 2 ] = 0x98badcfeUL;
	hash_values[ 3 ] = 0x10325476UL;

	for( buffer_offset = 0;
	     buffer_offset < buffer_size;
	     buffer_offset += 64 )
	{
		for( value_index = 0;
		     value_index < 16;
		     value_index++ )
		{
			byte_stream_copy_to_uint32_little_endian(
			 &( buffer[ buffer_offset + ( value_index * 4 ) ] ),
			 block_values[ value_index ] );
		}
		value_a = hash_values[ 0 ];
		value_b = hash_values[ 1 ];
		value_c = hash_values[ 2 ];
		value_d = hash_values[ 3 ];

		for( round_index = 0;
		     round_index < 64;
		     round_index++ )
		{
			if( round_index < 16 )
			{
				value_f     = ( value_b & value_c ) | ( ~value_b & value_d );
				value_index = round_index;
			}
			else if( round_index < 32 )
			{
				value_f     = ( value_d & value_b ) | ( ~value_d & value_c );
				value_index = ( ( 5 * round_index ) + 1 ) % 16;
			}
			else if( round_index < 48 )
			{
				value_f     = value_b ^ value_c ^ value_d;
				value_index = ( ( 3 * round_index ) + 5 ) % 16;
			}
			else
			{
				value_f     = value_c ^ ( value_b | ~value_d );
				value_index = ( 7 * round_index ) % 16;
			}
			value_sum  = value_a + value_f + libpff_write_conversation_md5_constants[ round_index ] + block_values[ value_index ];
			value_sum &= 0xffffffffUL;
			value_a    = value_d;
			value_d    = value_c;
			value_c    = value_b;
			value_b   += ( value_sum << libpff_write_conversation_md5_shifts[ round_index ] )
			           | ( value_sum >> ( 32 - libpff_write_conversation_md5_shifts[ round_index ] ) );
			value_b   &= 0xffffffffUL;
		}
		hash_values[ 0 ] = ( hash_values[ 0 ] + value_a ) & 0xffffffffUL;
		hash_values[ 1 ] = ( hash_values[ 1 ] + value_b ) & 0xffffffffUL;
		hash_values[ 2 ] = ( hash_values[ 2 ] + value_c ) & 0xffffffffUL;
		hash_values[ 3 ] = ( hash_values[ 3 ] + value_d ) & 0xffffffffUL;
	}
	for( value_index = 0;
	     value_index < 4;
	     value_index++ )
	{
		byte_stream_copy_from_uint32_little_endian(
		 &( hash[ value_index * 4 ] ),
		 hash_values[ value_index ] );
	}
	return( 1 );
}

/* Copies a conversation topic, an UTF-16 little-endian string without
 * end-of-string character, to upper case
 * The upper case is that of Outlook, which is not the upper case of Unicode:
 * it leaves characters such as the micro sign, the sharp s, the dotless i
 * and the final sigma unchanged. The Inbox Repair Tool of Outlook accepts
 * a conversation identifier that was calculated of the result for every
 * character this function supports: Basic Latin, Latin-1 Supplement,
 * Latin Extended-A, Latin Extended Additional, Spacing Modifier Letters,
 * Combining Diacritical Marks, Greek (U+0386 up to U+03ce),
 * Cyrillic (U+0400 up to U+045f), Hebrew, Arabic, Devanagari, Thai,
 * punctuation and symbols, CJK, Hangul syllables, the private use area,
 * halfwidth and fullwidth forms and the emoticons and pictographs
 * (U+1f000 up to U+1faff)
 * Returns 1 if successful, 0 if the topic contains a character of which
 * the upper case is not known or -1 on error
 */
int libpff_write_conversation_copy_topic_to_upper_case(
     const uint8_t *topic,
     size_t topic_size,
     uint8_t *upper_case_topic,
     size_t upper_case_topic_size,
     libcerror_error_t **error )
{
	static char *function    = "libpff_write_conversation_copy_topic_to_upper_case";
	size_t topic_offset      = 0;
	uint16_t character       = 0;
	uint16_t low_surrogate   = 0;
	uint8_t is_known         = 0;

	if( ( topic == NULL )
	 && ( topic_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid topic.",
		 function );

		return( -1 );
	}
	if( ( topic_size > (size_t) SSIZE_MAX )
	 || ( ( topic_size % 2 ) != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_OUT_OF_BOUNDS,
		 "%s: invalid topic size value out of bounds.",
		 function );

		return( -1 );
	}
	if( upper_case_topic == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid upper case topic.",
		 function );

		return( -1 );
	}
	if( upper_case_topic_size < topic_size )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid upper case topic size value too small.",
		 function );

		return( -1 );
	}
	for( topic_offset = 0;
	     topic_offset < topic_size;
	     topic_offset += 2 )
	{
		byte_stream_copy_to_uint16_little_endian(
		 &( topic[ topic_offset ] ),
		 character );

		is_known = 0;

		if( character < 0x0080 )
		{
			/* An end-of-string character ends the topic for Outlook
			 */
			if( character != 0 )
			{
				is_known = 1;
			}
			if( ( character >= 0x0061 )
			 && ( character <= 0x007a ) )
			{
				character -= 0x20;
			}
		}
		else if( character < 0x0100 )
		{
			is_known = 1;

			if( character == 0x00ff )
			{
				character = 0x0178;
			}
			else if( ( character >= 0x00e0 )
			      && ( character != 0x00f7 ) )
			{
				character -= 0x20;
			}
		}
		else if( character < 0x0180 )
		{
			is_known = 1;

			if( ( character == 0x0130 )
			 || ( character == 0x0131 )
			 || ( character == 0x0138 )
			 || ( character == 0x0149 )
			 || ( character == 0x0178 )
			 || ( character == 0x017f ) )
			{
				/* Unchanged
				 */
			}
			else if( ( character < 0x0138 )
			      || ( ( character > 0x0149 )
			       &&  ( character < 0x0178 ) ) )
			{
				if( ( character & 0x0001 ) != 0 )
				{
					character -= 1;
				}
			}
			else if( ( character & 0x0001 ) == 0 )
			{
				character -= 1;
			}
		}
		else if( ( character >= 0x02b0 )
		      && ( character <= 0x036f ) )
		{
			is_known = 1;
		}
		else if( ( character >= 0x0386 )
		      && ( character <= 0x03ce ) )
		{
			if( ( character != 0x038b )
			 && ( character != 0x038d )
			 && ( character != 0x03a2 ) )
			{
				is_known = 1;
			}
			if( character == 0x03ac )
			{
				character = 0x0386;
			}
			else if( ( character >= 0x03ad )
			      && ( character <= 0x03af ) )
			{
				character -= 0x25;
			}
			else if( ( ( character >= 0x03b1 )
			       &&  ( character <= 0x03c1 ) )
			      || ( ( character >= 0x03c3 )
			       &&  ( character <= 0x03cb ) ) )
			{
				character -= 0x20;
			}
			else if( character == 0x03cc )
			{
				character = 0x038c;
			}
			else if( ( character == 0x03cd )
			      || ( character == 0x03ce ) )
			{
				character -= 0x3f;
			}
		}
		else if( ( character >= 0x0400 )
		      && ( character <= 0x045f ) )
		{
			is_known = 1;

			if( character >= 0x0450 )
			{
				character -= 0x50;
			}
			else if( character >= 0x0430 )
			{
				character -= 0x20;
			}
		}
		else if( ( ( character >= 0x0591 )
		       &&  ( character <= 0x05c7 ) )
		      || ( ( character >= 0x05d0 )
		       &&  ( character <= 0x05ea ) )
		      || ( ( character >= 0x05ef )
		       &&  ( character <= 0x05f4 ) )
		      || ( ( character >= 0x0600 )
		       &&  ( character <= 0x06ff )
		       &&  ( character != 0x061d ) )
		      || ( ( character >= 0x0900 )
		       &&  ( character <= 0x097f ) )
		      || ( ( character >= 0x0e01 )
		       &&  ( character <= 0x0e3a ) )
		      || ( ( character >= 0x0e3f )
		       &&  ( character <= 0x0e5b ) ) )
		{
			is_known = 1;
		}
		else if( ( character >= 0x1e00 )
		      && ( character <= 0x1eff ) )
		{
			is_known = 1;

			if( ( ( character < 0x1e96 )
			  ||  ( character > 0x1e9f ) )
			 && ( ( character & 0x0001 ) != 0 ) )
			{
				character -= 1;
			}
		}
		else if( ( character >= 0x2000 )
		      && ( character <= 0x27bf ) )
		{
			if( ( ( character <= 0x206f )
			  &&  ( character != 0x2028 )
			  &&  ( character != 0x2029 )
			  &&  ( character != 0x2065 ) )
			 || ( ( character >= 0x2070 )
			  &&  ( character <= 0x209c )
			  &&  ( character != 0x2072 )
			  &&  ( character != 0x2073 )
			  &&  ( character != 0x208f ) )
			 || ( ( character >= 0x20a0 )
			  &&  ( character <= 0x20bf ) )
			 || ( ( character >= 0x2100 )
			  &&  ( character <= 0x214f )
			  &&  ( character != 0x2126 )
			  &&  ( character != 0x212a )
			  &&  ( character != 0x212b )
			  &&  ( character != 0x2132 )
			  &&  ( character != 0x214e ) )
			 || ( ( character >= 0x2190 )
			  &&  ( character <= 0x23fe )
			  &&  ( character != 0x22ff ) )
			 || ( ( character >= 0x2500 )
			  &&  ( character <= 0x27bf )
			  &&  ( character != 0x25ff )
			  &&  ( character != 0x26ff ) ) )
			{
				is_known = 1;
			}
		}
		else if( ( ( character >= 0x3000 )
		       &&  ( character <= 0x33ff )
		       &&  ( character != 0x3040 )
		       &&  ( character != 0x3097 )
		       &&  ( character != 0x3098 ) )
		      || ( ( character >= 0x4e00 )
		       &&  ( character <= 0x9fff ) )
		      || ( ( character >= 0xac00 )
		       &&  ( character <= 0xd7a3 ) )
		      || ( ( character >= 0xe000 )
		       &&  ( character <= 0xfaff ) )
		      || ( ( character >= 0xfe00 )
		       &&  ( character <= 0xfe0f ) )
		      || ( character == 0xfeff )
		      || ( character == 0xfffc )
		      || ( character == 0xfffd ) )
		{
			is_known = 1;
		}
		else if( ( character >= 0xff01 )
		      && ( character <= 0xffdc ) )
		{
			if( ( character <= 0xff5e )
			 || ( ( character >= 0xff61 )
			  &&  ( character <= 0xffbe ) )
			 || ( ( character >= 0xffc2 )
			  &&  ( character <= 0xffc7 ) )
			 || ( ( character >= 0xffca )
			  &&  ( character <= 0xffcf ) )
			 || ( ( character >= 0xffd2 )
			  &&  ( character <= 0xffd7 ) )
			 || ( character >= 0xffda ) )
			{
				is_known = 1;
			}
			if( ( character >= 0xff41 )
			 && ( character <= 0xff5a ) )
			{
				character -= 0x20;
			}
		}
		else if( ( character >= 0xd83c )
		      && ( character <= 0xd83e )
		      && ( ( topic_offset + 2 ) < topic_size ) )
		{
			/* The surrogate pairs of U+1f000 up to U+1faff
			 */
			byte_stream_copy_to_uint16_little_endian(
			 &( topic[ topic_offset + 2 ] ),
			 low_surrogate );

			if( ( low_surrogate >= 0xdc00 )
			 && ( low_surrogate <= 0xdfff )
			 && ( ( character != 0xd83e )
			  ||  ( low_surrogate <= 0xdeff ) ) )
			{
				byte_stream_copy_from_uint16_little_endian(
				 &( upper_case_topic[ topic_offset ] ),
				 character );

				topic_offset += 2;
				character     = low_surrogate;
				is_known      = 1;
			}
		}
		if( is_known == 0 )
		{
			return( 0 );
		}
		byte_stream_copy_from_uint16_little_endian(
		 &( upper_case_topic[ topic_offset ] ),
		 character );
	}
	return( 1 );
}

/* Retrieves the conversation identifier (0x3013) of a conversation index
 * (0x0071), also see [MS-PST] 5.4
 * Which is the conversation identifier of a message of which the conversation
 * index is tracked (0x3016)
 * Returns 1 if successful, 0 if the conversation index contains no
 * conversation identifier or -1 on error
 */
int libpff_write_conversation_get_identifier_from_index(
     const uint8_t *conversation_index,
     size_t conversation_index_size,
     uint8_t *identifier,
     size_t identifier_size,
     libcerror_error_t **error )
{
	static char *function = "libpff_write_conversation_get_identifier_from_index";

	if( ( conversation_index == NULL )
	 && ( conversation_index_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid conversation index.",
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
	if( identifier_size < LIBPFF_WRITE_CONVERSATION_IDENTIFIER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid identifier size value too small.",
		 function );

		return( -1 );
	}
	if( ( conversation_index_size < LIBPFF_WRITE_CONVERSATION_INDEX_MINIMUM_SIZE )
	 || ( conversation_index[ 0 ] != 0x01 ) )
	{
		return( 0 );
	}
	if( memory_copy(
	     identifier,
	     &( conversation_index[ LIBPFF_WRITE_CONVERSATION_INDEX_IDENTIFIER_OFFSET ] ),
	     LIBPFF_WRITE_CONVERSATION_IDENTIFIER_SIZE ) == NULL )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_MEMORY,
		 LIBCERROR_MEMORY_ERROR_COPY_FAILED,
		 "%s: unable to copy identifier.",
		 function );

		return( -1 );
	}
	return( 1 );
}

/* Retrieves the conversation identifier (0x3013) of a conversation topic
 * (0x0070), as Outlook calculates it, also see [MS-PST] 5.4
 * Which is the conversation identifier of a message without a tracked
 * conversation index that contains one: the MD5 of the topic in upper case
 * The topic is an UTF-16 little-endian string without end-of-string character
 * A topic of 256 characters and more has no conversation identifier,
 * for a topic of which the upper case is not known none is retrieved:
 * Outlook calculates the conversation identifier of such a message itself
 * The Inbox Repair Tool of Outlook reports a row of a contents table
 * with another conversation identifier ("cell failed addref")
 * Returns 1 if successful, 0 if no conversation identifier was retrieved
 * or -1 on error
 */
int libpff_write_conversation_get_identifier_from_topic(
     const uint8_t *topic,
     size_t topic_size,
     uint8_t *identifier,
     size_t identifier_size,
     libcerror_error_t **error )
{
	uint8_t upper_case_topic[ LIBPFF_WRITE_CONVERSATION_TOPIC_MAXIMUM_LENGTH * 2 ];

	static char *function = "libpff_write_conversation_get_identifier_from_topic";
	int result            = 0;

	if( ( topic == NULL )
	 && ( topic_size != 0 ) )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_INVALID_VALUE,
		 "%s: invalid topic.",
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
	if( identifier_size < LIBPFF_WRITE_CONVERSATION_IDENTIFIER_SIZE )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_ARGUMENTS,
		 LIBCERROR_ARGUMENT_ERROR_VALUE_TOO_SMALL,
		 "%s: invalid identifier size value too small.",
		 function );

		return( -1 );
	}
	if( ( ( topic_size % 2 ) != 0 )
	 || ( topic_size > (size_t) ( LIBPFF_WRITE_CONVERSATION_TOPIC_MAXIMUM_LENGTH * 2 ) ) )
	{
		return( 0 );
	}
	result = libpff_write_conversation_copy_topic_to_upper_case(
	          topic,
	          topic_size,
	          upper_case_topic,
	          LIBPFF_WRITE_CONVERSATION_TOPIC_MAXIMUM_LENGTH * 2,
	          error );

	if( result == -1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_COPY_FAILED,
		 "%s: unable to copy topic to upper case.",
		 function );

		return( -1 );
	}
	else if( result == 0 )
	{
		return( 0 );
	}
	if( libpff_write_conversation_calculate_md5(
	     upper_case_topic,
	     topic_size,
	     identifier,
	     identifier_size,
	     error ) != 1 )
	{
		libcerror_error_set(
		 error,
		 LIBCERROR_ERROR_DOMAIN_RUNTIME,
		 LIBCERROR_RUNTIME_ERROR_SET_FAILED,
		 "%s: unable to calculate MD5 of topic.",
		 function );

		return( -1 );
	}
	return( 1 );
}

