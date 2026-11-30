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


#if !defined( _LIBPFF_WRITE_CONVERSATION_H )
#define _LIBPFF_WRITE_CONVERSATION_H

#include <common.h>
#include <types.h>

#include "libpff_libcerror.h"

#if defined( __cplusplus )
extern "C" {
#endif

/* The size of a conversation identifier
 */
#define LIBPFF_WRITE_CONVERSATION_IDENTIFIER_SIZE		16

/* The maximum number of characters of a conversation topic
 * a conversation identifier is calculated of
 */
#define LIBPFF_WRITE_CONVERSATION_TOPIC_MAXIMUM_LENGTH		255

int libpff_write_conversation_calculate_md5(
     const uint8_t *data,
     size_t data_size,
     uint8_t *hash,
     size_t hash_size,
     libcerror_error_t **error );

int libpff_write_conversation_copy_topic_to_upper_case(
     const uint8_t *topic,
     size_t topic_size,
     uint8_t *upper_case_topic,
     size_t upper_case_topic_size,
     libcerror_error_t **error );

int libpff_write_conversation_get_identifier_from_index(
     const uint8_t *conversation_index,
     size_t conversation_index_size,
     uint8_t *identifier,
     size_t identifier_size,
     libcerror_error_t **error );

int libpff_write_conversation_get_identifier_from_topic(
     const uint8_t *topic,
     size_t topic_size,
     uint8_t *identifier,
     size_t identifier_size,
     libcerror_error_t **error );

#if defined( __cplusplus )
}
#endif

#endif /* !defined( _LIBPFF_WRITE_CONVERSATION_H ) */

