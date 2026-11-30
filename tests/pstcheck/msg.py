# Strict validator for Personal Storage Table (PST) files, messaging layer
#
# Checks the messaging layer of a Unicode PST file against [MS-PST] section
# 2.4, 2.5, 2.6.3 and 2.7: the mandatory nodes, the message store, the
# name-to-id map, folders and their tables, messages, recipients and
# attachments. Written from the specification and from files written by
# Outlook; it shares no code with libpff.
#
# Copyright (C) 2026, grommunio GmbH
#
# Refer to AUTHORS for acknowledgements.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Lesser General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""Messaging layer checks for pstcheck.

check( ndb_file, report ) looks at the objects of an ndb.NdbFile that passed
the NDB level. The LTP level judges the heaps, property contexts and table
contexts as structures; this level reads them with a small reader of its own
and judges what they say:

    NODE        the nodes of [MS-PST] 2.7.1 and the template tables
    STORE       the message store (node 0x21) and the receive folder table
    EID         entry ids that name objects of this file
    NAME        the name-to-id map (node 0x61) and every named property id
    FOLDER      folder nodes, the folder tree, hierarchy and contents tables
    MESSAGE     messages, associated messages and embedded messages
    RECIPIENT   recipient tables
    ATTACHMENT  attachment tables and attachments

A context that this level needs and cannot read is NODE.UNREADABLE; the LTP
level tells what is wrong with it.
"""

import array
import bisect
import collections
import hashlib
import struct

import ndb

# Node identifiers, [MS-PST] 2.4.1

NID_TYPE_NORMAL_FOLDER = 0x02
NID_TYPE_SEARCH_FOLDER = 0x03
NID_TYPE_NORMAL_MESSAGE = 0x04
NID_TYPE_ATTACHMENT = 0x05
NID_TYPE_SEARCH_UPDATE_QUEUE = 0x06
NID_TYPE_SEARCH_CRITERIA = 0x07
NID_TYPE_ASSOC_MESSAGE = 0x08
# Not in [MS-PST] 2.2.2.1: the subnode with the data of an object that is
# no message
NID_TYPE_OBJECT_DATA = 0x09
NID_TYPE_HIERARCHY_TABLE = 0x0D
NID_TYPE_CONTENTS_TABLE = 0x0E
NID_TYPE_ASSOC_CONTENTS_TABLE = 0x0F
NID_TYPE_SEARCH_CONTENTS_TABLE = 0x10
NID_TYPE_LTP = 0x1F

NID_MESSAGE_STORE = 0x21
NID_NAME_TO_ID_MAP = 0x61
NID_ROOT_FOLDER = 0x122
NID_SEARCH_MANAGEMENT_QUEUE = 0x1E1
NID_SEARCH_ACTIVITY_LIST = 0x201
NID_HIERARCHY_TABLE_TEMPLATE = 0x60D
NID_CONTENTS_TABLE_TEMPLATE = 0x60E
NID_ASSOC_CONTENTS_TABLE_TEMPLATE = 0x60F
NID_SEARCH_CONTENTS_TABLE_TEMPLATE = 0x610
NID_RECEIVE_FOLDER_TABLE = 0x62B
NID_OUTGOING_QUEUE_TABLE = 0x64C
NID_ATTACHMENT_TABLE = 0x671
NID_RECIPIENT_TABLE = 0x692
NID_INTERNAL_TABLE_16 = 0x6B6
NID_INTERNAL_TABLE_17 = 0x6D7
NID_INTERNAL_TABLE_18 = 0x6F8
NID_ITEM_IDENTIFIER_MAP = 0xC01
NID_UPDATE_QUEUE = 0xEC1
NID_SPAM_SEARCH_FOLDER = 0x2223

# What a node holds by the type of its NID, as at the LTP level
_PC_NID_TYPES = frozenset((0x02, 0x03, 0x04, 0x05, 0x07, 0x08))
_TC_NID_TYPES = frozenset((0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10, 0x11, 0x12))
_RAW_NID_TYPES = frozenset((NID_TYPE_SEARCH_UPDATE_QUEUE, NID_TYPE_LTP))

# Property types, [MS-PST] 2.3.3.3 and 2.3.4.4.2
PTYPE_INTEGER32 = 0x0003
PTYPE_BOOLEAN = 0x000B
PTYPE_OBJECT = 0x000D
PTYPE_STRING8 = 0x001E
PTYPE_STRING = 0x001F
PTYPE_TIME = 0x0040
PTYPE_BINARY = 0x0102
PTYPE_MULTIPLE_STRING8 = 0x101E
PTYPE_MULTIPLE_BINARY = 0x1102

# Types whose value is in the record of a property context
_INLINE_SIZES = {0x0002: 2, 0x0003: 4, 0x0004: 4, 0x000A: 4, 0x000B: 1}
# Types whose value is in the row of a table context
_CELL_SIZES = {
    0x0002: 2,
    0x0003: 4,
    0x0004: 4,
    0x000A: 4,
    0x000B: 1,
    0x0005: 8,
    0x0006: 8,
    0x0007: 8,
    0x0014: 8,
    0x0040: 8,
}

# Properties, by identifier
PID_MESSAGE_CLASS = 0x001A
PID_SUBJECT = 0x0037
PID_CONVERSATION_TOPIC = 0x0070
PID_CONVERSATION_INDEX = 0x0071
PID_CONVERSATION_ID = 0x3013
PID_CONVERSATION_INDEX_TRACKING = 0x3016
PID_DISPLAY_BCC = 0x0E02
PID_DISPLAY_CC = 0x0E03
PID_DISPLAY_TO = 0x0E04
PID_RECIPIENT_TYPE = 0x0C15

# The size from which the row of a table shares the data block of a value
# with the object of the row
SHARED_VALUE_MIN_SIZE = 2048
PID_MESSAGE_FLAGS = 0x0E07
PID_MESSAGE_SIZE = 0x0E08
PID_MESSAGE_STATUS = 0x0E17
PID_ATTACH_SIZE = 0x0E20
PID_RECORD_KEY = 0x0FF9
PID_DISPLAY_NAME = 0x3001
PID_CREATION_TIME = 0x3007
PID_LAST_MODIFICATION_TIME = 0x3008
PID_SEARCH_KEY = 0x300B
PID_VALID_FOLDER_MASK = 0x35DF
PID_IPM_SUBTREE_ENTRY_ID = 0x35E0
PID_IPM_WASTEBASKET_ENTRY_ID = 0x35E3
PID_FINDER_ENTRY_ID = 0x35E7
PID_CONTENT_COUNT = 0x3602
PID_CONTENT_UNREAD_COUNT = 0x3603
PID_SUBFOLDERS = 0x360A
PID_CONTAINER_CLASS = 0x3613
PID_ADDITIONAL_REN_ENTRY_IDS = 0x36D8
PID_ADDITIONAL_REN_ENTRY_IDS_EX = 0x36D9
PID_ATTACH_DATA = 0x3701
PID_ATTACH_METHOD = 0x3705
PID_RENDERING_POSITION = 0x370B
PID_RECEIVE_FOLDER_NID = 0x6605
PID_BODY = 0x1000
PID_BODY_PREFIX = 0x6619

# The number of characters of PidTagBody that Outlook stores as property
# 0x6619001f of a message
BODY_PREFIX_LENGTH = 255

# The named properties that Outlook's object model reads of every message
# of a folder (Items of a MAPIFolder): ( property set, LID, name ). Outlook
# adds a column for them to a contents table that has none
GUID_COMMON = bytes.fromhex("0820060000000000c000000000000046")
VIEW_NAMES = (
    (GUID_COMMON, 0x8510, "PidLidSideEffects"),
    (GUID_COMMON, 0x8578, "PidLidHeaderItem"),
)

# The largest display name and container class of a folder that SCANPST
# accepts: 1023 UTF-16 characters
FOLDER_STRING_MAX_SIZE = 2046

MESSAGE_FLAG_READ = 0x01
MESSAGE_FLAG_SUBMIT = 0x04
MESSAGE_FLAG_HAS_ATTACH = 0x10
MESSAGE_FLAG_ASSOCIATED = 0x40

ATTACH_METHOD_EMBEDDED_MESSAGE = 5

# PidTagMessageSize and PidTagAttachSize are the lower 32 bits of the
# size: SCANPST computes both as 32-bit values
SIZE_MASK = 0xFFFFFFFF

# Bits of PidTagValidFolderMask and the entry id of the message store
# that each of them announces
_VALID_FOLDER_BITS = (
    (0x01, 0x35E0, "IPM subtree"),
    (0x04, 0x35E2, "outbox"),
    (0x08, 0x35E3, "wastebasket"),
    (0x10, 0x35E4, "sent items"),
    (0x20, 0x35E5, "views"),
    (0x40, 0x35E6, "common views"),
    (0x80, 0x35E7, "finder"),
)
VALID_FOLDER_INBOX = 0x02

# Entry ids of the message store that name a folder of this file
_STORE_ENTRY_IDS = frozenset(pid for _, pid, _ in _VALID_FOLDER_BITS)
# Entry ids of special folders that Outlook keeps in the root folder and
# in the inbox
_FOLDER_ENTRY_IDS = frozenset(range(0x36D0, 0x36D8))

# Name-to-id map, [MS-PST] 2.4.7
PID_NAMEID_BUCKET_COUNT = 0x0001
PID_NAMEID_STREAM_GUID = 0x0002
PID_NAMEID_STREAM_ENTRY = 0x0003
PID_NAMEID_STREAM_STRING = 0x0004
PID_NAMEID_BUCKET_BASE = 0x1000
NAMEID_BUCKET_COUNT = 251
NAMED_PROPERTY_FIRST = 0x8000
NAMED_PROPERTY_LAST = 0xFFFE

# Columns that every template and every table made from it has: property
# id -> the types of the column. They are the columns of [MS-PST] 2.4.4.4.1,
# 2.4.4.5.1, 2.4.4.6.1, 2.4.8.6.2.1, 2.4.6.1.1 and 2.4.5.3.1 in the form of
# the templates that Outlook writes, which is what the Inbox Repair Tool of
# Outlook (SCANPST) demands of a table: "TC (nid=...) missing required
# column (...)" for every column that is not there with this type.
# PidTagReplItemid is PtypInteger32 in [MS-PST] 2.4.4.4.1 and PtypBinary in
# these templates, PidTagContainerClass is PtypBinary in the table of
# 2.4.4.4.1 and PtypString in its sample and in the templates. Three
# columns are not in the lists of [MS-PST] at all, see OUTLOOK_COLUMNS
_ROW_COLUMNS = ((0x67F2, (0x0003,)), (0x67F3, (0x0003,)))

HIERARCHY_COLUMNS = _ROW_COLUMNS + (
    (0x0E30, (0x0102,)),
    (0x0E33, (0x0014,)),
    (0x0E34, (0x0102,)),
    (0x0E38, (0x0003,)),
    (0x3001, (0x001F,)),
    (0x3602, (0x0003,)),
    (0x3603, (0x0003,)),
    (0x360A, (0x000B,)),
    (0x3613, (0x001F,)),
    (0x6635, (0x0003,)),
    (0x6636, (0x0003,)),
)

CONTENTS_COLUMNS = _ROW_COLUMNS + (
    (0x0017, (0x0003,)),
    (0x001A, (0x001F,)),
    (0x0036, (0x0003,)),
    (0x0037, (0x001F,)),
    (0x0039, (0x0040,)),
    (0x0042, (0x001F,)),
    (0x0057, (0x000B,)),
    (0x0058, (0x000B,)),
    (0x0070, (0x001F,)),
    (0x0071, (0x0102,)),
    (0x0E03, (0x001F,)),
    (0x0E04, (0x001F,)),
    (0x0E06, (0x0040,)),
    (0x0E07, (0x0003,)),
    (0x0E08, (0x0003,)),
    (0x0E17, (0x0003,)),
    (0x0E30, (0x0102,)),
    (0x0E33, (0x0014,)),
    (0x0E34, (0x0102,)),
    (0x0E38, (0x0003,)),
    (0x0E3C, (0x0102,)),
    (0x0E3D, (0x0102,)),
    (0x1097, (0x0003,)),
    (0x3008, (0x0040,)),
    (0x3013, (0x0102,)),
    (0x65C6, (0x0003,)),
)

# SCANPST does not demand the columns 0x0e070003 and 0x0e170003 of an
# associated contents table; [MS-PST] 2.4.4.6.1 and the template of
# Outlook have them
ASSOC_CONTENTS_COLUMNS = _ROW_COLUMNS + (
    (0x001A, (0x001F,)),
    (0x0E07, (0x0003,)),
    (0x0E17, (0x0003,)),
    (0x3001, (0x001F,)),
    (0x6800, (0x001F,)),
    (0x6803, (0x000B,)),
    (0x6805, (0x1003,)),
    (0x682F, (0x001F,)),
    (0x7003, (0x0003,)),
    (0x7004, (0x0102,)),
    (0x7005, (0x0102,)),
    (0x7006, (0x001F,)),
    (0x7007, (0x0003,)),
)

SEARCH_CONTENTS_COLUMNS = _ROW_COLUMNS + (
    (0x0017, (0x0003,)),
    (0x001A, (0x001F,)),
    (0x0036, (0x0003,)),
    (0x0037, (0x001F,)),
    (0x0042, (0x001F,)),
    (0x0057, (0x000B,)),
    (0x0058, (0x000B,)),
    (0x0E03, (0x001F,)),
    (0x0E04, (0x001F,)),
    (0x0E05, (0x001F,)),
    (0x0E06, (0x0040,)),
    (0x0E07, (0x0003,)),
    (0x0E08, (0x0003,)),
    (0x0E17, (0x0003,)),
    (0x0E2A, (0x000B,)),
    (0x3008, (0x0040,)),
    (0x67F1, (0x0003,)),
)

# Columns of the templates of Outlook that the lists of [MS-PST] do not
# have and SCANPST demands: 0x30130102 of the contents table, 0x682f001f
# of the associated contents table and 0x0058000b of the search contents
# table: ( columns, property id )
OUTLOOK_COLUMNS = frozenset(
    (
        (CONTENTS_COLUMNS, 0x3013),
        (ASSOC_CONTENTS_COLUMNS, 0x682F),
        (SEARCH_CONTENTS_COLUMNS, 0x0058),
    )
)

ATTACHMENT_COLUMNS = _ROW_COLUMNS + (
    (0x0E20, (0x0003,)),
    (0x3704, (0x001F,)),
    (0x3705, (0x0003,)),
    (0x370B, (0x0003,)),
)

RECIPIENT_COLUMNS = _ROW_COLUMNS + (
    (0x0C15, (0x0003,)),
    (0x0E0F, (0x000B,)),
    (0x0FF9, (0x0102,)),
    (0x0FFE, (0x0003,)),
    (0x0FFF, (0x0102,)),
    (0x3001, (0x001F,)),
    (0x3002, (0x001F,)),
    (0x3003, (0x001F,)),
    (0x300B, (0x0102,)),
    (0x3900, (0x0003,)),
    (0x39FF, (0x001F,)),
    (0x3A40, (0x000B,)),
)

# Columns of the tables that [MS-PST] does not describe and that Outlook
# creates in every message store: the outgoing queue table and the tables
# of the NID types 0x16 to 0x18
OUTGOING_QUEUE_COLUMNS = _ROW_COLUMNS + (
    (0x0039, (0x0040,)),
    (0x0E10, (0x0003,)),
    (0x0E14, (0x0003,)),
)

INTERNAL_TABLE_16_COLUMNS = _ROW_COLUMNS + (
    (0x0E33, (0x0014,)),
    (0x0E37, (0x0102,)),
    (0x0E38, (0x0003,)),
)

INTERNAL_TABLE_17_COLUMNS = _ROW_COLUMNS + (
    (0x001A, (0x001F,)),
    (0x0E30, (0x0102,)),
    (0x0E31, (0x0102,)),
    (0x0E33, (0x0014,)),
    (0x0E34, (0x0102,)),
    (0x0E38, (0x0003,)),
    (0x0E3E, (0x0102,)),
)

INTERNAL_TABLE_18_COLUMNS = _ROW_COLUMNS + ((0x0E33, (0x0014,)), (0x3007, (0x0040,)))

# The nodes beyond [MS-PST] 2.7.1 that the Inbox Repair Tool of Outlook
# (SCANPST) demands: it reports "Receive folder table missing" for 0x62B,
# "Missing the outgoing queue", "Missing template (nid=6B6)" (also 6D7,
# 6F8), "HMP not found" for 0xC01 and "Search folder (nid=EC1) missing
# update queue" for a file without them
_OUTLOOK_TABLES = (
    (NID_OUTGOING_QUEUE_TABLE, "outgoing queue table", OUTGOING_QUEUE_COLUMNS),
    (
        NID_INTERNAL_TABLE_16,
        "table template of NID type 0x16",
        INTERNAL_TABLE_16_COLUMNS,
    ),
    (
        NID_INTERNAL_TABLE_17,
        "table template of NID type 0x17",
        INTERNAL_TABLE_17_COLUMNS,
    ),
    (
        NID_INTERNAL_TABLE_18,
        "table template of NID type 0x18",
        INTERNAL_TABLE_18_COLUMNS,
    ),
)

_OUTLOOK_NODES = (
    ((NID_RECEIVE_FOLDER_TABLE, "receive folder table"),)
    + tuple((nid, name) for nid, name, _ in _OUTLOOK_TABLES)
    + (
        (NID_ITEM_IDENTIFIER_MAP, "item identifier map"),
        (NID_UPDATE_QUEUE, "update queue 0xec1"),
    )
)

# Search update descriptors (SUD) of the search management queue 0x1E1 and
# of the update queue 0xEC1, [MS-PST] 2.4.8.1: wFlags, wSUDType and 16
# bytes of data, which start with the NID of the search folder for
# SUDT_SRCH_ADD ([MS-PST] 2.4.8.1.4)
SUD_SIZE = 20
SUDT_SRCH_ADD = 0x09

# The item identifier map: a heap with this client signature whose user
# root holds the HID of a BTree on heap from 16-byte item identifiers
# (the values of property 0x0e30) to NIDs
ITEM_MAP_CLIENT_SIGNATURE = 0x9C
ITEM_MAP_KEY_SIZE = 16
ITEM_MAP_ENTRY_SIZE = 4

_TEMPLATES = (
    (NID_HIERARCHY_TABLE_TEMPLATE, "hierarchy table template", HIERARCHY_COLUMNS),
    (NID_CONTENTS_TABLE_TEMPLATE, "contents table template", CONTENTS_COLUMNS),
    (
        NID_ASSOC_CONTENTS_TABLE_TEMPLATE,
        "associated contents table template",
        ASSOC_CONTENTS_COLUMNS,
    ),
    (
        NID_SEARCH_CONTENTS_TABLE_TEMPLATE,
        "search contents table template",
        SEARCH_CONTENTS_COLUMNS,
    ),
    (NID_ATTACHMENT_TABLE, "attachment table template", ATTACHMENT_COLUMNS),
    (NID_RECIPIENT_TABLE, "recipient table template", RECIPIENT_COLUMNS),
)

# The nodes of [MS-PST] 2.7.1 whose NID is fixed. The folders that the
# message store names and the tables of every folder are demanded where
# they are referred to
_MANDATORY_NODES = (
    (NID_MESSAGE_STORE, "message store"),
    (NID_NAME_TO_ID_MAP, "name-to-id map"),
    (NID_ROOT_FOLDER, "root folder"),
    (NID_SEARCH_MANAGEMENT_QUEUE, "search management queue"),
    (NID_SEARCH_ACTIVITY_LIST, "search activity list"),
) + tuple((nid, name) for nid, name, _ in _TEMPLATES)

# Properties that every object of a kind has, [MS-PST] 2.4.3.1, 2.4.4.1.1,
# 2.4.5.1.1 and 2.4.6.2.1. PidTagMessageStatus is not among them: it is
# kept in the contents table only ([MS-PST] 2.5.2.3, 3.13)
STORE_PROPERTIES = (
    (PID_RECORD_KEY, PTYPE_BINARY),
    (PID_DISPLAY_NAME, PTYPE_STRING),
    (PID_IPM_SUBTREE_ENTRY_ID, PTYPE_BINARY),
    (PID_IPM_WASTEBASKET_ENTRY_ID, PTYPE_BINARY),
    (PID_FINDER_ENTRY_ID, PTYPE_BINARY),
)

FOLDER_PROPERTIES = (
    (PID_DISPLAY_NAME, PTYPE_STRING),
    (PID_CONTENT_COUNT, PTYPE_INTEGER32),
    (PID_CONTENT_UNREAD_COUNT, PTYPE_INTEGER32),
    (PID_SUBFOLDERS, PTYPE_BOOLEAN),
)

# A folder without the counters is the tolerance FOLDER.PROPERTY-MISSING;
# one without a name is not: nothing can stand in for the name
_MISSING_CODES = {
    ("FOLDER", PID_DISPLAY_NAME): "FOLDER.NAME-MISSING",
}

MESSAGE_PROPERTIES = (
    (PID_MESSAGE_CLASS, PTYPE_STRING),
    (PID_MESSAGE_FLAGS, PTYPE_INTEGER32),
    (PID_MESSAGE_SIZE, PTYPE_INTEGER32),
    (PID_CREATION_TIME, PTYPE_TIME),
    (PID_LAST_MODIFICATION_TIME, PTYPE_TIME),
    (PID_SEARCH_KEY, PTYPE_BINARY),
)

ATTACHMENT_PROPERTIES = (
    (PID_ATTACH_SIZE, PTYPE_INTEGER32),
    (PID_ATTACH_METHOD, PTYPE_INTEGER32),
    (PID_RENDERING_POSITION, PTYPE_INTEGER32),
)

# Columns whose cells are not copies of a property of the object of the
# row: the row itself, the replication properties, which exist in tables
# only ([MS-PST] 2.5.2.2: SPGET_TABLE_ONLY), and what the provider
# computes ([MS-PST] 2.5.2.3: PidTagMessageStatus, PidTagSecureSubmitFlags).
# Column 0x30130102 of Outlook's contents table template is of that kind
# too: rows have it, no message has the property
_TABLE_ONLY = frozenset(
    (0x67F1, 0x67F2, 0x67F3, 0x0E30, 0x0E33, 0x0E34, 0x0E38, 0x0E3C, 0x0E3D)
)
_HIERARCHY_NOT_COPIED = _TABLE_ONLY
_CONTENTS_NOT_COPIED = _TABLE_ONLY | frozenset((PID_MESSAGE_STATUS, 0x65C6, 0x3013))
_ATTACHMENT_NOT_COPIED = _TABLE_ONLY

# The largest PidTagConversationTopic that PidTagConversationId is
# computed from, in characters, [MS-PST] 5.4
CONVERSATION_TOPIC_LENGTH = 255

# What conversation_id returns for a topic with a character whose upper
# case in Outlook is not known
CONVERSATION_ID_UNKNOWN = object()


def _upper_case_of_outlook(unit, next_unit):
    """Returns the upper case of a UTF-16 code unit as Outlook (the
    upper case mapping of Windows) computes it, or None if it is not
    known. SCANPST accepts a PidTagConversationId computed with this
    mapping for every character it knows; the mapping is not that of
    Unicode: the micro sign, the sharp s, the dotless i and the final
    sigma stay as they are."""
    if unit < 0x80:
        if unit == 0:
            return None
        return unit - 0x20 if 0x61 <= unit <= 0x7A else unit
    if unit < 0x100:
        if unit == 0xFF:
            return 0x178
        return unit - 0x20 if unit >= 0xE0 and unit != 0xF7 else unit
    if unit < 0x180:
        if unit in (0x130, 0x131, 0x138, 0x149, 0x178, 0x17F):
            return unit
        if unit < 0x138 or 0x149 < unit < 0x178:
            return unit - 1 if unit & 1 else unit
        return unit if unit & 1 else unit - 1
    if 0x2B0 <= unit <= 0x36F:
        return unit
    if 0x386 <= unit <= 0x3CE:
        if unit in (0x38B, 0x38D, 0x3A2):
            return None
        if unit == 0x3AC:
            return 0x386
        if 0x3AD <= unit <= 0x3AF:
            return unit - 0x25
        if 0x3B1 <= unit <= 0x3C1 or 0x3C3 <= unit <= 0x3CB:
            return unit - 0x20
        if unit == 0x3CC:
            return 0x38C
        if unit in (0x3CD, 0x3CE):
            return unit - 0x3F
        return unit
    if 0x400 <= unit <= 0x45F:
        if unit >= 0x450:
            return unit - 0x50
        return unit - 0x20 if unit >= 0x430 else unit
    if (
        0x591 <= unit <= 0x5C7
        or 0x5D0 <= unit <= 0x5EA
        or 0x5EF <= unit <= 0x5F4
        or (0x600 <= unit <= 0x6FF and unit != 0x61D)
        or 0x900 <= unit <= 0x97F
        or 0xE01 <= unit <= 0xE3A
        or 0xE3F <= unit <= 0xE5B
    ):
        return unit
    if 0x1E00 <= unit <= 0x1EFF:
        if not 0x1E96 <= unit <= 0x1E9F and unit & 1:
            return unit - 1
        return unit
    if 0x2000 <= unit <= 0x27BF:
        if (
            (unit <= 0x206F and unit not in (0x2028, 0x2029, 0x2065))
            or (0x2070 <= unit <= 0x209C and unit not in (0x2072, 0x2073, 0x208F))
            or 0x20A0 <= unit <= 0x20BF
            or (
                0x2100 <= unit <= 0x214F
                and unit not in (0x2126, 0x212A, 0x212B, 0x2132, 0x214E)
            )
            or (0x2190 <= unit <= 0x23FE and unit != 0x22FF)
            or (0x2500 <= unit and unit not in (0x25FF, 0x26FF))
        ):
            return unit
        return None
    if (
        (0x3000 <= unit <= 0x33FF and unit not in (0x3040, 0x3097, 0x3098))
        or 0x4E00 <= unit <= 0x9FFF
        or 0xAC00 <= unit <= 0xD7A3
        or 0xE000 <= unit <= 0xFAFF
        or 0xFE00 <= unit <= 0xFE0F
        or unit in (0xFEFF, 0xFFFC, 0xFFFD)
    ):
        return unit
    if 0xFF01 <= unit <= 0xFFDC:
        if (
            unit <= 0xFF5E
            or 0xFF61 <= unit <= 0xFFBE
            or 0xFFC2 <= unit <= 0xFFC7
            or 0xFFCA <= unit <= 0xFFCF
            or 0xFFD2 <= unit <= 0xFFD7
            or unit >= 0xFFDA
        ):
            return unit - 0x20 if 0xFF41 <= unit <= 0xFF5A else unit
        return None
    # The high surrogates of U+1F000 to U+1FAFF
    if (
        0xD83C <= unit <= 0xD83E
        and next_unit is not None
        and 0xDC00 <= next_unit <= 0xDFFF
        and (unit != 0xD83E or next_unit <= 0xDEFF)
    ):
        return unit
    return None


def _hex(data):
    """Returns data as hexadecimal digits."""
    return "".join("%02x" % value for value in bytearray(data))


def conversation_id(topic, index, tracking):
    """Returns PidTagConversationId as Outlook computes it, [MS-PST] 5.4,
    from the values of PidTagConversationTopic (PtypString),
    PidTagConversationIndex and PidTagConversationIndexTracking, each of
    which can be None: the 16 bytes, None if the message has none, or
    CONVERSATION_ID_UNKNOWN if the upper case of the topic is not
    known."""
    if (
        tracking
        and index is not None
        and len(index) >= 22
        and bytearray(index[:1]) == b"\x01"
    ):
        return bytes(index[6:22])
    if topic is None:
        return None
    if len(topic) % 2 or len(topic) > 2 * CONVERSATION_TOPIC_LENGTH:
        return None
    units = struct.unpack("<%dH" % (len(topic) // 2), bytes(topic))
    upper = []
    position = 0
    while position < len(units):
        unit = units[position]
        following = units[position + 1] if position + 1 < len(units) else None
        mapped = _upper_case_of_outlook(unit, following)
        if mapped is None:
            return CONVERSATION_ID_UNKNOWN
        upper.append(mapped)
        position += 1
        if 0xD800 <= unit <= 0xDBFF:
            upper.append(following)
            position += 1
    return hashlib.md5(struct.pack("<%dH" % len(upper), *upper)).digest()


MAX_EMBEDDING_DEPTH = (ndb.MAX_SUBNODE_DEPTH - 2) // 2
RECIPIENT_TYPE_MASK = 0x03
_PAGE_CACHE_SIZE = 16
_BTH_MAX_LEVELS = 8

# Named tolerances of this level, see Report in ndb.py
TOLERANCES = collections.OrderedDict(
    (
        (
            "NODE.TEMPLATE-COLUMNS",
            "a template table lacks a column of the templates that Outlook "
            "writes ([MS-PST] 2.4.4.4.1 and so on, and 0x30130102, 0x682f001f "
            'and 0x0058000b beyond it); SCANPST: "TC (nid=...) missing required '
            'column (...)". The templates of older Outlook versions have no '
            "replication columns (0x0e30 to 0x0e3d) and no 0x30130102",
        ),
        (
            "NODE.SEARCH-ACTIVITY-LIST",
            "the search activity list names a search folder that does not "
            "exist; the list is private to the search of Outlook",
        ),
        (
            "NODE.SEARCH-ACTIVITY-LIST-MISSING",
            "the search activity list does not name a search folder of the file "
            "and no SUDT_SRCH_ADD for it is queued ([MS-PST] 2.4.8.4.1); SCANPST: "
            '"SAL missing entry (nid=...)". Files of Outlook have a search '
            "folder 0x723 that the list does not name",
        ),
        (
            "NODE.OUTLOOK-MISSING",
            "the file lacks a node that [MS-PST] 2.7.1 does not demand and "
            "Outlook creates in every message store: receive folder table "
            "0x62b, outgoing queue table 0x64c, table templates 0x6b6, 0x6d7 and "
            "0x6f8, item identifier map 0xc01 or update queue 0xec1; SCANPST "
            "reports their absence as an error and adds them, older Outlook "
            "versions and other products omit some",
        ),
        (
            "EID.FOREIGN",
            "the entry id of a special folder has the record key of another "
            "store; the folder list was copied from there",
        ),
        (
            "NAME.STRING-ALIGNMENT",
            "a name of the name-to-id map does not start at a multiple of 4 in "
            "the string stream ([MS-PST] 2.4.7.4); readers follow the offset",
        ),
        (
            "NAME.DUPLICATE",
            "two entries of the name-to-id map have the same name; lookups find "
            "the first one",
        ),
        (
            "NAME.BUCKET-PLACE",
            "an entry of the name-to-id map is in another bucket than its hash "
            "names ([MS-PST] 2.4.7.5); a lookup by name does not find it, the "
            "entry stream is intact",
        ),
        (
            "FOLDER.PROPERTY-MISSING",
            "a folder lacks PidTagContentCount, PidTagContentUnreadCount or "
            "PidTagSubfolders ([MS-PST] 2.4.4.1.1); readers count for "
            "themselves",
        ),
        (
            "FOLDER.TABLE-COLUMNS",
            "a table of a folder lacks a column of its template as Outlook "
            'writes it; SCANPST: "TC (nid=...) missing required column (...)". '
            "Tables made from the templates of older Outlook versions have no "
            "replication columns (0x0e30 to 0x0e3d) and no 0x30130102",
        ),
        (
            "FOLDER.SEARCH-NODES",
            "a search folder lacks its search update queue, search criteria "
            "object or search contents table (NID types 0x06, 0x07 and 0x10, "
            '[MS-PST] 2.4.8.6); SCANPST: "Search folder (nid=...) missing '
            'update queue", "... missing criteria object"; it adds a missing '
            "table without a message and scans the file again. Files of Outlook "
            "have a search folder 0x723 without them, other products write the "
            "property context alone",
        ),
        (
            "FOLDER.VIEW-COLUMNS",
            "a contents table with rows has no column for PidLidSideEffects or "
            "PidLidHeaderItem (PSETID_Common 0x8510 and 0x8578, PtypInteger32), "
            "which Outlook's object model reads of every message of a folder; "
            "Outlook adds a missing column and writes all rows of the table "
            "again the first time the folder is listed, and fails to list the "
            "folder if the file cannot take the new rows. The contents table of "
            "a folder Outlook has shown has these columns; the table of a "
            "folder Outlook has only filled and tables of other products have "
            "the columns of the template",
        ),
        (
            "MESSAGE.ROW-STATUS",
            "a contents table row has no PidTagMessageStatus, which is kept "
            "there only ([MS-PST] 2.5.2.3); readers take 0",
        ),
        (
            "MESSAGE.ROW-CELL-MISSING",
            "a contents table row has no cell for a property that the message "
            "has; the list view shows it empty, the message is intact",
        ),
        (
            "MESSAGE.ROW-CELL-COPY",
            "a contents table row has a copy of a value of 2048 bytes or more "
            "of the message; Outlook keeps such a value in a subnode of the "
            "message and lets a subnode of the table refer to the same data "
            "block, which then has a reference count of 3 ([MS-PST] "
            "2.2.2.7.7.1). SCANPST reports the row otherwise, whatever it "
            'holds: "Contents Table for ..., row doesn\'t match sub-object" '
            "(not for PidTagDisplayTo and PidTagDisplayCc)",
        ),
        (
            "ATTACHMENT.ROW-CELL-COPY",
            "an attachment table row has a copy of a value of 2048 bytes or "
            "more of the attachment instead of a subnode that refers to the "
            "data block of the subnode of the attachment; SCANPST: "
            '"Attachment table for ..., row doesn\'t match sub-object"',
        ),
        (
            "FOLDER.HIERARCHY-CELL-MISSING",
            "a hierarchy table row has no cell for a property that the folder "
            "has; Outlook leaves the row of a search folder without the name "
            "and the counts of the folder",
        ),
        (
            "FOLDER.HIERARCHY-CELL-COPY",
            "a hierarchy table row has a copy of a value of 2048 bytes or more "
            "of the folder instead of a subnode that refers to the data block "
            "of the subnode of the folder",
        ),
        (
            "MESSAGE.ROW-SIZE",
            "PidTagMessageSize of a contents table row differs from the "
            "message; the size is recomputed when the message is saved",
        ),
        (
            "MESSAGE.SIZE",
            "PidTagMessageSize is not the size of the data of the node of the "
            "message and of all its subnodes, which is what Outlook stores; "
            'SCANPST accepts a difference of up to 10 percent (above: "Contents '
            "Table for ..., row doesn't match sub-object\", for an embedded "
            'message "has sub-object (tag=3701000D) with invalid size"), older '
            "Outlook versions and other products store other sums",
        ),
        (
            "MESSAGE.RECIPIENT-TABLE-MISSING",
            "a message has no recipient table ([MS-PST] 2.4.5.3 demands one); "
            "Outlook omits it for messages without recipients",
        ),
        (
            "MESSAGE.SUBMIT-FLAG",
            "PidTagMessageFlags has mfSubmit (0x04), the flag of a message "
            "that waits to be sent; SCANPST: \"Message flags shouldn't have "
            'MSGFLAG_SUBMIT"',
        ),
        (
            "RECIPIENT.DISPLAY-NAME",
            "a recipient table row has no cell 0x3001001f (PidTagDisplayName); "
            "SCANPST then determines another size of the message and reports "
            "\"Contents Table for ..., row doesn't match sub-object\" if "
            "PidTagMessageSize differs from it by more than 10 percent (an "
            "empty display name is accepted)",
        ),
        (
            "NODE.STRING8",
            "a property of the message store, of a folder, of a message or of "
            "an attachment has the type PtypString8 or PtypMultipleString8; a "
            "Unicode file stores all strings in Unicode ([MS-PST] 2.5), no file "
            "of Outlook that was examined has such a property; readers decode "
            "it with a code page they have to guess",
        ),
        (
            "MESSAGE.CONVERSATION-ID",
            "a message has property 0x3013 (PidTagConversationId), which "
            "Outlook keeps in the row of the contents table only, or cell "
            "0x30130102 of the row is not the value Outlook computes from "
            "PidTagConversationTopic, PidTagConversationIndex and "
            "PidTagConversationIndexTracking ([MS-PST] 5.4); the second scan "
            'of SCANPST drops a contents table with such a cell ("cell failed '
            'addref (tag=30130102)")',
        ),
        (
            "MESSAGE.SUBJECT-UNMARKED",
            "PidTagSubject does not start with U+0001 and the length of its "
            "prefix ([MS-PST] 2.5.3.1.1); readers then find the prefix "
            "themselves",
        ),
        (
            "MESSAGE.BODY-PREFIX",
            "property 0x6619001f of a message is not the first 255 characters "
            "of its PidTagBody, which is what Outlook stores with every message "
            "that has a body of type PtypString (no property without one); "
            "SCANPST reports the row of a message that has such a body and no "
            'cell 0x6619001f if the contents table has this column ("Contents '
            "Table for ..., row doesn't match sub-object\"). Outlook does not "
            "update the property when the body changes, other products do not "
            "store it",
        ),
        (
            "MESSAGE.DISPLAY-NAMES",
            "PidTagDisplayTo, PidTagDisplayCc or PidTagDisplayBcc is not the "
            'display names of the recipients of that type joined with "; ", '
            "which is what Outlook stores (no property or an empty one without "
            "such a recipient); SCANPST determines the size of a message with "
            "the names it collects from the recipient table, up to the first "
            'display name of more than 8176 bytes, and reports "Contents Table '
            "for ..., row doesn't match sub-object\" if PidTagMessageSize "
            "differs from it by more than 10 percent; other products store "
            "other strings",
        ),
        (
            "ATTACHMENT.SIZE",
            "PidTagAttachSize is not the sum of the sizes of the values of the "
            "attachment, its own 4 bytes included and with the size of the "
            "object in place of the 8 bytes of an object value, which is what "
            'Outlook stores (SCANPST: "missing or invalid PR_ATTACH_SIZE"); '
            "other products store other sums",
        ),
        (
            "ATTACHMENT.OBJECT-TYPE",
            "the data of an object that is no message (PidTagAttachMethod 6, "
            "OLE) is in a subnode of another NID type than 0x09; SCANPST reports "
            "an invalid NIDType, other products use type 0x1f",
        ),
        (
            "ATTACHMENT.TABLE-UNUSED",
            "a message has an attachment table and no attachment; Outlook "
            "keeps the table when the last attachment is removed",
        ),
    )
)

_UINT16 = struct.Struct("<H")
_UINT32 = struct.Struct("<I")
_HNHDR = struct.Struct("<HBBI")
_PC_RECORD = struct.Struct("<HHI")
_TCINFO = struct.Struct("<BB4HIII")
_TCOLDESC = struct.Struct("<IHBB")
_NAMEID = struct.Struct("<IHH")
_OBJECT = struct.Struct("<II")


class _Unreadable(Exception):
    """Raised when a structure of the LTP layer cannot be read."""


# ----------------------------------------------------------------------
# Reader of the LTP layer, [MS-PST] 2.3


class _Heap(object):
    """The heap on a node, [MS-PST] 2.3.1."""

    def __init__(self, ndb_file, data_bid):
        self.ndb = ndb_file
        if not data_bid:
            raise _Unreadable("the node has no data")
        try:
            self.blocks = ndb_file.data_blocks(data_bid)
        except ndb.NdbError as exception:
            raise _Unreadable(str(exception))
        if not self.blocks:
            raise _Unreadable("the node has no data")
        self._cache = collections.OrderedDict()
        data, _ = self._page(0)
        if len(data) < _HNHDR.size:
            raise _Unreadable("the first block is too small for an HNHDR")
        _, self.signature, self.client, self.user_root = _HNHDR.unpack_from(data, 0)

    def _page(self, index):
        """Returns ( data, rgibAlloc ) of a page."""
        entry = self._cache.get(index)
        if entry is not None:
            self._cache.move_to_end(index)
            return entry
        bid = self.blocks[index]
        try:
            data = self.ndb.decode(bid, self.ndb.read_block(bid))
        except ndb.NdbError as exception:
            raise _Unreadable(str(exception))
        size = len(data)
        if size < 6:
            raise _Unreadable("heap page %d is too small" % index)
        (position,) = _UINT16.unpack_from(data, 0)
        if position + 4 > size:
            raise _Unreadable(
                "the HNPAGEMAP of heap page %d is outside the page" % index
            )
        (count,) = _UINT16.unpack_from(data, position)
        if position + 4 + 2 * (count + 1) > size:
            raise _Unreadable(
                "the HNPAGEMAP of heap page %d is outside the page" % index
            )
        entry = (data, struct.unpack_from("<%dH" % (count + 1), data, position + 4))
        if len(self._cache) >= _PAGE_CACHE_SIZE:
            self._cache.popitem(last=False)
        self._cache[index] = entry
        return entry

    def read(self, hid):
        """Returns the bytes of an allocation."""
        page = hid >> 16
        index = (hid >> 5) & 0x7FF
        if hid & 0x1F or index == 0 or page >= len(self.blocks):
            raise _Unreadable("0x%x names no heap allocation" % hid)
        data, offsets = self._page(page)
        if index >= len(offsets):
            raise _Unreadable("0x%x names no heap allocation" % hid)
        start, end = offsets[index - 1], offsets[index]
        if start > end or end > len(data):
            raise _Unreadable("heap allocation 0x%x has no extent" % hid)
        return data[start:end]


def _walk_bth(heap, hid, key_size, entry_size):
    """Iterates over the records of a BTree on heap, [MS-PST] 2.3.2."""
    header = heap.read(hid)
    if (
        len(header) != 8
        or header[0] != 0xB5
        or header[1] != key_size
        or header[2] != entry_size
        or header[3] > _BTH_MAX_LEVELS
    ):
        raise _Unreadable(
            "heap allocation 0x%x is not the BTHHEADER of a BTree with "
            "keys of %d and data of %d bytes" % (hid, key_size, entry_size)
        )
    (root,) = _UINT32.unpack_from(header, 4)
    if not root:
        return
    # An allocation belongs to one place of one BTree: without this an
    # index record that names its own level is followed without end
    visited = set((hid,))
    pending = [(root, header[3])]
    while pending:
        hid, level = pending.pop()
        if hid in visited:
            raise _Unreadable(
                "the BTree on heap refers to heap allocation 0x%x more "
                "than once" % hid
            )
        visited.add(hid)
        data = heap.read(hid)
        if level == 0:
            size = key_size + entry_size
            for offset in range(0, len(data) - size + 1, size):
                yield data[offset : offset + size]
            continue
        size = key_size + 4
        children = []
        for offset in range(0, len(data) - size + 1, size):
            (child,) = _UINT32.unpack_from(data, offset + key_size)
            children.append((child, level - 1))
        if len(pending) + len(children) > 0x100000:
            raise _Unreadable("the BTree on heap has too many records")
        pending.extend(reversed(children))


class _Context(object):
    """What a property context and a table context have in common."""

    def __init__(self, ndb_file, data_bid, sub_nodes):
        self.ndb = ndb_file
        self.heap = _Heap(ndb_file, data_bid)
        # NID -> ( bidData, bidSub ) of the subnodes of the node
        self.sub_nodes = sub_nodes

    def data(self, hnid):
        """Returns the bytes that an HNID names, [MS-PST] 2.3.3.2."""
        if not hnid:
            return b""
        if not hnid & 0x1F:
            return bytes(self.heap.read(hnid))
        entry = self.sub_nodes.get(hnid)
        if entry is None:
            raise _Unreadable("the node has no subnode 0x%x" % hnid)
        try:
            return b"".join(self.ndb.read_data(entry[0]))
        except ndb.NdbError as exception:
            raise _Unreadable(str(exception))


class _PropertyContext(_Context):
    """A property context, [MS-PST] 2.3.3."""

    def __init__(self, ndb_file, data_bid, sub_nodes):
        super(_PropertyContext, self).__init__(ndb_file, data_bid, sub_nodes)
        # Property id -> ( type, dwValueHnid )
        self.records = {}
        for record in _walk_bth(self.heap, self.heap.user_root, 2, 6):
            identifier, ptype, value = _PC_RECORD.unpack(record)
            self.records[identifier] = (ptype, value)

    def type(self, identifier):
        """Returns the type of a property or None."""
        record = self.records.get(identifier)
        return None if record is None else record[0]

    def integer(self, identifier, ptype=PTYPE_INTEGER32):
        """Returns the value of a property that is kept in its record, or
        None if the property does not exist with this type."""
        record = self.records.get(identifier)
        if record is None or record[0] != ptype:
            return None
        return record[1] & ((1 << (8 * _INLINE_SIZES[ptype])) - 1)

    def in_heap(self, identifier):
        """Tells whether the value of a property is in the heap, where
        it has at most 3580 bytes."""
        ptype, value = self.records[identifier]
        return ptype in _INLINE_SIZES or not value & 0x1F

    def value(self, identifier):
        """Returns the bytes of the value of a property."""
        ptype, value = self.records[identifier]
        size = _INLINE_SIZES.get(ptype)
        if size is not None:
            return (value & ((1 << (8 * size)) - 1)).to_bytes(size, "little")
        return self.data(value)

    def head(self, identifier, size):
        """Returns the first bytes of the value of a property and the
        size of the value, without reading all of a value that is in a
        subnode."""
        ptype, value = self.records[identifier]
        entry = self.sub_nodes.get(value) if value & 0x1F else None
        if ptype in _INLINE_SIZES or entry is None:
            data = self.value(identifier)
            return data[:size], len(data)
        try:
            blocks = self.ndb.data_blocks(entry[0])
            data = b""
            total = 0
            for bid in blocks:
                block = self.ndb.block(bid)
                if block is None:
                    raise ndb.NdbError("block 0x%x is not in the BBT" % bid)
                total += block[1]
                if len(data) < size:
                    data += bytes(self.ndb.decode(bid, self.ndb.read_block(bid)))
        except ndb.NdbError as exception:
            raise _Unreadable(str(exception))
        return data[:size], total

    def data_bid(self, identifier):
        """Returns the BID of the data of the subnode that holds the value
        of a property, or None if the value is not in a subnode."""
        _, value = self.records[identifier]
        entry = self.sub_nodes.get(value) if value & 0x1F else None
        return None if entry is None else entry[0]

    def get(self, identifier, ptype):
        """Returns the bytes of the value of a property, or None if the
        property does not exist with this type."""
        if self.type(identifier) != ptype:
            return None
        return self.value(identifier)


class _TableContext(_Context):
    """A table context, [MS-PST] 2.3.4."""

    def __init__(self, ndb_file, data_bid, sub_nodes):
        super(_TableContext, self).__init__(ndb_file, data_bid, sub_nodes)
        info = self.heap.read(self.heap.user_root)
        if len(info) < _TCINFO.size or info[0] != 0x7C:
            raise _Unreadable(
                "heap allocation 0x%x is not a TCINFO" % self.heap.user_root
            )
        (
            _,
            count,
            _,
            _,
            self.ceb_offset,
            self.row_size,
            self.row_index,
            self.rows_hnid,
            _,
        ) = _TCINFO.unpack_from(info, 0)
        if len(info) < _TCINFO.size + _TCOLDESC.size * count:
            raise _Unreadable("the TCINFO is too small for its columns")
        if self.row_size < 8 or self.ceb_offset > self.row_size:
            raise _Unreadable("the TCINFO describes no row")
        bits = 8 * (self.row_size - self.ceb_offset)
        # Tag -> ( ibData, cbData, byte of the cell existence block,
        # mask in it )
        self.columns = {}
        # Property id -> tags
        self.tags = {}
        for number in range(count):
            tag, offset, size, bit = _TCOLDESC.unpack_from(
                info, _TCINFO.size + _TCOLDESC.size * number
            )
            wanted = _CELL_SIZES.get(tag & 0xFFFF, 4)
            if size != wanted or offset + size > self.ceb_offset or bit >= bits:
                raise _Unreadable("column 0x%08x has no valid place in the row" % tag)
            self.columns[tag] = (
                offset,
                size,
                self.ceb_offset + bit // 8,
                0x80 >> (bit % 8),
            )
            self.tags.setdefault(tag >> 16, []).append(tag)

    def number_of_rows(self):
        """Returns the number of rows, which is the number of records of
        the RowIndex ([MS-PST] 2.3.4.3)."""
        return sum(1 for _ in _walk_bth(self.heap, self.row_index, 4, 4))

    def rows(self):
        """Iterates over the rows in the order of the row matrix,
        [MS-PST] 2.3.4.4."""
        remaining = self.number_of_rows()
        if not remaining:
            return
        size = self.row_size
        if not self.rows_hnid:
            raise _Unreadable("the table has rows and no row matrix")
        if not self.rows_hnid & 0x1F:
            data = self.heap.read(self.rows_hnid)
            if len(data) < remaining * size:
                raise _Unreadable("the row matrix is too small")
            for offset in range(0, remaining * size, size):
                yield data[offset : offset + size]
            return
        entry = self.sub_nodes.get(self.rows_hnid)
        if entry is None:
            raise _Unreadable(
                "the node has no subnode 0x%x for the row matrix" % (self.rows_hnid)
            )
        try:
            blocks = self.ndb.data_blocks(entry[0])
        except ndb.NdbError as exception:
            raise _Unreadable(str(exception))
        per_block = ndb.BLOCK_MAX_DATA // size
        for bid in blocks:
            try:
                data = self.ndb.decode(bid, self.ndb.read_block(bid))
            except ndb.NdbError as exception:
                raise _Unreadable(str(exception))
            count = min(per_block, len(data) // size, remaining)
            for offset in range(0, count * size, size):
                yield data[offset : offset + size]
            remaining -= count
            if not remaining:
                return
        raise _Unreadable("the row matrix is too small")

    def is_set(self, row, tag):
        """Tells whether a row has a cell for a column."""
        _, _, position, mask = self.columns[tag]
        return bool(row[position] & mask)

    def cell_data_bid(self, row, tag):
        """Returns the BID of the data of the subnode that holds the value
        of a cell, or 0 if the value is not in a subnode. 0 is no BID,
        so that it differs from what _PropertyContext.data_bid() returns
        for a value that is not in a subnode either."""
        offset, _, position, mask = self.columns[tag]
        if not row[position] & mask:
            return 0
        (hnid,) = _UINT32.unpack_from(row, offset)
        entry = self.sub_nodes.get(hnid) if hnid & 0x1F else None
        return 0 if entry is None else entry[0]

    def cell(self, row, tag):
        """Returns the bytes of the value of a cell, or None if the row
        has none for this column. A value has the form that
        _PropertyContext.value() returns for it."""
        offset, size, position, mask = self.columns[tag]
        if not row[position] & mask:
            return None
        if (tag & 0xFFFF) in _CELL_SIZES:
            return bytes(row[offset : offset + size])
        return self.data(_UINT32.unpack_from(row, offset)[0])


def _recipient_names(table):
    """Returns the display names of the recipients of a recipient table as
    SCANPST collects them for PidTagDisplayTo, PidTagDisplayCc and
    PidTagDisplayBcc: recipient type (1 to 3) -> the names of the
    recipients of this type in the order of the rows, joined with "; ".
    The type of a recipient is the lower 2 bits of PidTagRecipientType, the
    other bits are flags such as MAPI_P1 (0x10000000) and MAPI_SUBMITTED
    (0x80000000). The first display name of more than 8176 bytes, the data
    of a block, ends all three."""
    names = {1: [], 2: [], 3: []}
    name_tag = (PID_DISPLAY_NAME << 16) | PTYPE_STRING
    type_tag = (PID_RECIPIENT_TYPE << 16) | PTYPE_INTEGER32
    if name_tag in table.columns and type_tag in table.columns:
        for row in table.rows():
            name = table.cell(row, name_tag)
            if name is not None and len(name) > ndb.BLOCK_MAX_DATA:
                break
            kind = table.cell(row, type_tag)
            if name and kind is not None:
                (kind,) = _UINT32.unpack(kind)
                kind &= RECIPIENT_TYPE_MASK
                if kind in names:
                    names[kind].append(name)
    return dict(
        (kind, "; ".encode("utf-16-le").join(items)) for kind, items in names.items()
    )


def _valid_message_class(value):
    """Tells whether a message class in UTF-16 has the form that SCANPST
    accepts in the receive folder table, [MS-OXCSTOR] 2.2.1.2.1.1:
    characters from 0x20 to 0x7e, no period at the start or at the end and
    no two periods in a row."""
    if len(value) % 2:
        return False
    units = struct.unpack("<%dH" % (len(value) // 2), value)
    if any(unit < 0x20 or unit > 0x7E for unit in units):
        return False
    name = "".join(chr(unit) for unit in units)
    return not (name.startswith(".") or name.endswith(".") or ".." in name)


def _context_shape(data):
    """Tells what the first block of a node of a type that [MS-PST] does
    not describe holds: "pc", "tc" or None."""
    if len(data) < _HNHDR.size or data[2] != 0xEC:
        return None
    if data[3] == 0xBC:
        return "pc"
    if data[3] == 0x7C:
        return "tc"
    return None


def _split_multiple_binary(data):
    """Returns the items of a multi-valued property with items of variable
    size, [MS-PST] 2.3.3.4.2, or None if it is malformed."""
    if len(data) < 4:
        return None
    (count,) = _UINT32.unpack_from(data, 0)
    if 4 + 4 * count > len(data):
        return None
    offsets = list(struct.unpack_from("<%dI" % count, data, 4))
    offsets.append(len(data))
    items = []
    for index in range(count):
        if offsets[index] > offsets[index + 1] or offsets[index + 1] > len(data):
            return None
        items.append(data[offsets[index] : offsets[index + 1]])
    return items


def _split_persist_data(data):
    """Returns the entry ids of a PidTagAdditionalRenEntryIdsEx value
    ([MS-OXOSFLD] 2.2.5: PersistData blocks of PersistElement blocks), or
    None if it is malformed."""
    result = []
    offset = 0
    while offset + 4 <= len(data):
        persist_id, size = struct.unpack_from("<HH", data, offset)
        offset += 4
        if persist_id == 0:
            break
        if offset + size > len(data):
            return None
        end = offset + size
        while offset + 4 <= end:
            element_id, element_size = struct.unpack_from("<HH", data, offset)
            offset += 4
            if element_id == 0:
                break
            if offset + element_size > end:
                return None
            if element_id == 1:
                result.append(data[offset : offset + element_size])
            offset += element_size
        offset = end
    return result


def _contains(values, value):
    """Tells whether a sorted array holds a value."""
    index = bisect.bisect_left(values, value)
    return index < len(values) and values[index] == value


# ----------------------------------------------------------------------
# Checks


class Checker(object):
    """Checks the messaging layer of a file."""

    def __init__(self, ndb_file, report):
        self.ndb = ndb_file
        self.report = report
        self.stats = collections.Counter()
        # PidTagRecordKey of the message store
        self.record_key = None
        # NID that PidTagIpmSubTreeEntryId names, for the measurements
        self.ipm_subtree = None
        # Number of entries of the name-to-id map, None if it is unknown
        self.named_properties = None
        # ( GUID of the property set, LID ) -> property id of the numeric
        # names of the name-to-id map
        self.named_numbers = {}
        self._unmapped = set()
        # Folder NID -> nidParent, for normal and search folders
        self.folders = {}
        # Folder NID -> NIDs of the folders whose nidParent it is
        self.children = {}
        # nidParent -> NIDs of the messages and of the associated messages
        self.messages = {}
        self.associated = {}

    # ------------------------------------------------------------------
    # Access

    def _sub_nodes(self, where, sub_bid):
        """Returns NID -> ( bidData, bidSub ) of a subnode tree."""
        if not sub_bid:
            return {}
        try:
            return dict(
                (nid, (data_bid, child_bid))
                for nid, data_bid, child_bid in self.ndb.sub_nodes(sub_bid)
            )
        except ndb.NdbError as exception:
            self._report(
                "NODE.UNREADABLE",
                where,
                "the subnode tree cannot be read: %s" % exception,
            )
            return {}

    def _data_size(self, data_bid):
        """Returns the size of the data of a data tree."""
        size = 0
        for leaf in self.ndb.data_blocks(data_bid):
            entry = self.ndb.block(leaf)
            if entry is None:
                raise ndb.NdbError("block 0x%x is not in the BBT" % leaf)
            size += entry[1]
        return size

    def _tree_size(self, data_bid, sub_bid, depth=0):
        """Returns the size of the data of a node and of the data of all
        its subnodes, or None if that cannot be read."""
        if depth > ndb.MAX_SUBNODE_DEPTH:
            return None
        try:
            size = self._data_size(data_bid)
            for _, child_data_bid, child_sub_bid in (
                self.ndb.sub_nodes(sub_bid) if sub_bid else ()
            ):
                child = self._tree_size(child_data_bid, child_sub_bid, depth + 1)
                if child is None:
                    return None
                size += child
        except ndb.NdbError:
            return None
        return size

    def _open(self, kind, where, data_bid, sub_nodes, what, quiet=False):
        """Returns the property or table context of a node, or None if it
        cannot be read."""
        try:
            if kind == "pc":
                context = _PropertyContext(self.ndb, data_bid, sub_nodes)
                self._check_named(where, context.records)
            else:
                context = _TableContext(self.ndb, data_bid, sub_nodes)
                self._check_named(where, context.tags)
            return context
        except _Unreadable as exception:
            if not quiet:
                self._report(
                    "NODE.UNREADABLE",
                    where,
                    "the %s cannot be read: %s" % (what, exception),
                )
            return None

    def _open_node(self, kind, nid, what):
        """Returns the context of a node of the NBT, or None if the node
        does not exist or cannot be read."""
        node = self.ndb.node(nid)
        if node is None:
            return None
        where = "node 0x%x" % nid
        return self._open(kind, where, node[0], self._sub_nodes(where, node[1]), what)

    def _report(self, code, where, message):
        """Reports a violated invariant: as a tolerance if it is one."""
        if code in TOLERANCES:
            self.report.warn(code, where, message)
        else:
            self.report.error(code, where, message)

    def _unreadable(self, where, what, exception):
        self._report(
            "NODE.UNREADABLE", where, "the %s cannot be read: %s" % (what, exception)
        )

    def _check_named(self, where, identifiers):
        """Checks that the name-to-id map has an entry for the named
        properties among the given ones, [MS-PST] 2.4.7."""
        count = self.named_properties
        if count is None:
            return
        limit = NAMED_PROPERTY_FIRST + count
        for identifier in identifiers:
            if (
                identifier < limit
                or identifier > NAMED_PROPERTY_LAST
                or (where, identifier) in self._unmapped
            ):
                continue
            self._unmapped.add((where, identifier))
            self._report(
                "NAME.UNMAPPED",
                where,
                "property 0x%04x is a named property, the name-to-id map "
                "has %d entries (0x8000 to 0x%04x)" % (identifier, count, limit - 1),
            )

    def _check_properties(self, code, where, context, properties, what):
        """Checks that a property context has the properties that its
        kind of object must have."""
        for identifier, ptype in properties:
            found = context.type(identifier)
            if found is None:
                self._report(
                    _MISSING_CODES.get((code, identifier), code + ".PROPERTY-MISSING"),
                    where,
                    "the %s has no property 0x%04x%04x" % (what, identifier, ptype),
                )
            elif found != ptype:
                self._report(
                    code + ".PROPERTY-TYPE",
                    where,
                    "property 0x%04x of the %s has type 0x%04x instead of "
                    "0x%04x" % (identifier, what, found, ptype),
                )
        # [MS-PST] 2.5: a Unicode file stores all strings in Unicode
        for identifier in sorted(context.records):
            ptype = context.records[identifier][0]
            if ptype in (PTYPE_STRING8, PTYPE_MULTIPLE_STRING8):
                self._report(
                    "NODE.STRING8",
                    where,
                    "property 0x%04x of the %s has type 0x%04x, a string "
                    "in the encoding of a code page" % (identifier, what, ptype),
                )

    def _check_columns(self, code, where, table, columns, what, source="[MS-PST]"):
        """Checks that a table has the columns of its template."""
        for identifier, ptypes in columns:
            tags = table.tags.get(identifier, ())
            if not any((tag & 0xFFFF) in ptypes for tag in tags):
                self._report(
                    code,
                    where,
                    "the %s has no column 0x%04x%04x, which %s "
                    "demands of it"
                    % (
                        what,
                        identifier,
                        ptypes[0],
                        (
                            "the template of Outlook"
                            if (columns, identifier) in OUTLOOK_COLUMNS
                            else source
                        ),
                    ),
                )

    def _compare_row(self, code, where, table, row, context, not_copied, what):
        """Checks that the cells of a row are the values of the object of
        the row, [MS-PST] 2.4.4.3 and 2.4.4.9."""
        for tag in table.columns:
            identifier = tag >> 16
            if identifier in not_copied:
                continue
            ptype = tag & 0xFFFF
            found = context.type(identifier)
            try:
                cell = table.cell(row, tag)
                value = None
                if cell is not None and found == ptype:
                    value = context.value(identifier)
            except _Unreadable as exception:
                self._unreadable(where, "value 0x%08x" % tag, exception)
                continue
            if cell is None:
                if found == ptype:
                    self._report(
                        code + "-MISSING",
                        where,
                        "the row has no cell 0x%08x, the %s has this "
                        "property" % (tag, what),
                    )
            elif found is None:
                self._report(
                    code,
                    where,
                    "the row has a cell 0x%08x, the %s has no such "
                    "property" % (tag, what),
                )
            elif found != ptype:
                self._report(
                    code,
                    where,
                    "the row has a cell 0x%08x, the %s has this property "
                    "with type 0x%04x" % (tag, what, found),
                )
            elif value != cell:
                # Only PidTagMessageSize itself is the size of
                # MESSAGE.ROW-SIZE: with another type the property is
                # not that number, and the cell is a wrong copy
                if (
                    tag == (PID_MESSAGE_SIZE << 16) | PTYPE_INTEGER32
                    and code == "MESSAGE.ROW-CELL"
                ):
                    self._report(
                        "MESSAGE.ROW-SIZE",
                        where,
                        "cell 0x%08x is %d, PidTagMessageSize of the %s "
                        "is %d"
                        % (
                            tag,
                            int.from_bytes(cell, "little"),
                            what,
                            context.integer(identifier),
                        ),
                    )
                    continue
                self._report(
                    code,
                    where,
                    "cell 0x%08x differs from the property of the %s" % (tag, what),
                )
            elif (
                ptype not in _CELL_SIZES
                and len(value) >= SHARED_VALUE_MIN_SIZE
                and table.cell_data_bid(row, tag) != context.data_bid(identifier)
            ):
                self._report(
                    code + "-COPY",
                    where,
                    "cell 0x%08x of %d bytes is a copy of the property of "
                    "the %s, not a subnode that refers to the data block "
                    "of its subnode" % (tag, len(value), what),
                )

    # ------------------------------------------------------------------
    # Run

    def run(self):
        """Checks the messaging layer."""
        self._index_nodes()
        self._check_mandatory_nodes()
        self._check_name_map()
        self._check_store()
        self._check_folders()
        self._check_messages()
        self._check_other_nodes()
        if self.ndb.options.get("measure"):
            self._print_measurements()

    def _print_measurements(self):
        stats = self.stats
        self.report.measure(
            "msg-counts",
            "folders %d search folders %d messages %d "
            "associated messages %d attachments %d embedded messages %d "
            "recipients %d named properties %d"
            % (
                stats["folders"],
                stats["search-folders"],
                stats["messages"],
                stats["associated"],
                stats["attachments"],
                stats["embedded"],
                stats["recipients"],
                self.named_properties or 0,
            ),
        )
        self.report.measure(
            "msg-tree",
            "folders below the root folder %d, messages in "
            "them %d, attachments of these messages %d"
            % (
                stats["tree-folders"],
                stats["tree-messages"],
                stats["tree-attachments"],
            ),
        )
        # What a reader shows that starts at the IPM subtree
        folders = 0
        messages = 0
        seen = set()
        pending = [self.ipm_subtree] if self.ipm_subtree else []
        while pending:
            nid = pending.pop()
            if nid in seen or nid not in self.folders:
                continue
            seen.add(nid)
            folders += 1
            messages += len(self.messages.get(nid, ()))
            pending.extend(self.children.get(nid, ()))
        self.report.measure(
            "msg-ipm-subtree",
            "folders below the IPM subtree %d, messages "
            "in them %d" % (folders, messages),
        )

    def _index_nodes(self):
        """Collects the folders and the messages of every folder."""
        for nid, _, _, parent in self.ndb.nodes():
            nid &= 0xFFFFFFFF
            nid_type = nid & 0x1F
            if nid_type in (NID_TYPE_NORMAL_FOLDER, NID_TYPE_SEARCH_FOLDER):
                self.folders[nid] = parent
                if nid != parent:
                    self.children.setdefault(parent, []).append(nid)
            elif nid_type == NID_TYPE_NORMAL_MESSAGE:
                self.messages.setdefault(parent, array.array("I")).append(nid)
            elif nid_type == NID_TYPE_ASSOC_MESSAGE:
                self.associated.setdefault(parent, array.array("I")).append(nid)

    # ------------------------------------------------------------------
    # Mandatory nodes, [MS-PST] 2.7.1

    def _check_mandatory_nodes(self):
        for nid, name in _MANDATORY_NODES:
            if self.ndb.node(nid) is None:
                self._report(
                    "NODE.MISSING", "node 0x%x" % nid, "the file has no %s" % name
                )
        if not any(
            nid & 0x1F == NID_TYPE_SEARCH_FOLDER
            for nid in self.children.get(NID_ROOT_FOLDER, ())
        ):
            self._report(
                "NODE.MISSING",
                "node 0x%x" % NID_SPAM_SEARCH_FOLDER,
                "the root folder has no search folder ([MS-PST] 2.7.1: "
                "spam search folder)",
            )
        for nid, name, columns in _TEMPLATES:
            table = self._open_node("tc", nid, name)
            if table is None:
                continue
            where = "node 0x%x" % nid
            self._check_columns("NODE.TEMPLATE-COLUMNS", where, table, columns, name)
            try:
                rows = table.number_of_rows()
            except _Unreadable as exception:
                self._unreadable(where, name, exception)
                continue
            if rows:
                self._report(
                    "NODE.TEMPLATE-ROWS",
                    where,
                    "the %s has %d rows, a template has none" % (name, rows),
                )
        node = self.ndb.node(NID_SEARCH_ACTIVITY_LIST)
        if node is not None:
            self._check_search_activity_list(node[0])
        self._check_outlook_nodes()

    def _check_outlook_nodes(self):
        """Checks the nodes beyond [MS-PST] 2.7.1 that SCANPST demands,
        as Outlook writes them."""
        for nid, name in _OUTLOOK_NODES:
            if self.ndb.node(nid) is None:
                self._report(
                    "NODE.OUTLOOK-MISSING",
                    "node 0x%x" % nid,
                    "the file has no %s, which Outlook creates in every "
                    "message store" % name,
                )
        for nid, name, columns in _OUTLOOK_TABLES:
            table = self._open_node("tc", nid, name)
            if table is not None:
                self._check_columns(
                    "NODE.OUTLOOK-COLUMNS",
                    "node 0x%x" % nid,
                    table,
                    columns,
                    name,
                    "Outlook",
                )
        node = self.ndb.node(NID_ITEM_IDENTIFIER_MAP)
        if node is not None:
            self._check_item_identifier_map(node[0])

    def _check_item_identifier_map(self, data_bid):
        """Checks the item identifier map (HMP in the log of SCANPST)."""
        where = "node 0x%x" % NID_ITEM_IDENTIFIER_MAP
        try:
            heap = _Heap(self.ndb, data_bid)
            if heap.signature != 0xEC or heap.client != ITEM_MAP_CLIENT_SIGNATURE:
                raise _Unreadable(
                    "bSig 0x%02x, bClientSig 0x%02x instead of 0xec, "
                    "0x%02x" % (heap.signature, heap.client, ITEM_MAP_CLIENT_SIGNATURE)
                )
            root = heap.read(heap.user_root)
            if len(root) != 4:
                raise _Unreadable(
                    "the user root has %d bytes instead of the HID of a "
                    "BTHHEADER" % len(root)
                )
            records = list(
                _walk_bth(
                    heap,
                    _UINT32.unpack(root)[0],
                    ITEM_MAP_KEY_SIZE,
                    ITEM_MAP_ENTRY_SIZE,
                )
            )
        except _Unreadable as exception:
            self._report(
                "NODE.ITEM-MAP",
                where,
                "the item identifier map cannot be read: %s" % exception,
            )
            return
        previous = None
        for record in records:
            key = record[:ITEM_MAP_KEY_SIZE]
            (nid,) = _UINT32.unpack_from(record, ITEM_MAP_KEY_SIZE)
            if previous is not None and key <= previous:
                self._report(
                    "NODE.ITEM-MAP",
                    where,
                    "the item identifiers %s and %s are not in ascending "
                    "order" % (previous.hex(), key.hex()),
                )
                return
            previous = key
            if self.ndb.node(nid) is None:
                self._report(
                    "NODE.ITEM-MAP-ENTRY",
                    where,
                    "item identifier %s names node 0x%x, which does not "
                    "exist" % (key.hex(), nid),
                )

    def _queued_search_folders(self):
        """Returns the NIDs of the search folders for which a
        SUDT_SRCH_ADD is queued: Outlook adds a search folder to the
        search activity list when it works off the queue."""
        queued = set()
        for nid in (NID_SEARCH_MANAGEMENT_QUEUE, NID_UPDATE_QUEUE):
            node = self.ndb.node(nid)
            if node is None or not node[0]:
                continue
            try:
                data = b"".join(self.ndb.read_data(node[0]))
            except ndb.NdbError:
                continue
            for offset in range(0, len(data) - SUD_SIZE + 1, SUD_SIZE):
                kind, folder = struct.unpack_from("<HI", data, offset + 2)
                if kind == SUDT_SRCH_ADD:
                    queued.add(folder)
        return queued

    def _check_search_activity_list(self, data_bid):
        """Checks the search activity list, an array of the NIDs of the
        search folders of the file ([MS-PST] 2.4.8.4.1)."""
        where = "node 0x%x" % NID_SEARCH_ACTIVITY_LIST
        data = b""
        if data_bid:
            try:
                data = b"".join(self.ndb.read_data(data_bid))
            except ndb.NdbError as exception:
                self._unreadable(where, "search activity list", exception)
                return
        if len(data) % 4:
            self._report(
                "NODE.SEARCH-ACTIVITY-LIST-SIZE",
                where,
                "the search activity list has %d bytes, which is not a "
                "multiple of 4" % len(data),
            )
            return
        listed = set()
        for (nid,) in struct.iter_unpack("<I", data):
            listed.add(nid)
            if nid & 0x1F != NID_TYPE_SEARCH_FOLDER or nid not in self.folders:
                self._report(
                    "NODE.SEARCH-ACTIVITY-LIST",
                    where,
                    "the search activity list names 0x%x, which is not a "
                    "search folder of this file" % nid,
                )
        missing = sorted(
            nid
            for nid in self.folders
            if nid & 0x1F == NID_TYPE_SEARCH_FOLDER and nid not in listed
        )
        if missing:
            queued = self._queued_search_folders()
            for nid in missing:
                if nid not in queued:
                    self._report(
                        "NODE.SEARCH-ACTIVITY-LIST-MISSING",
                        where,
                        "the search activity list does not name search "
                        "folder 0x%x" % nid,
                    )

    # ------------------------------------------------------------------
    # Name-to-id map, [MS-PST] 2.4.7

    def _check_name_map(self):
        where = "node 0x%x" % NID_NAME_TO_ID_MAP
        context = self._open_node("pc", NID_NAME_TO_ID_MAP, "name-to-id map")
        if context is None:
            return
        try:
            self._check_name_map_context(where, context)
        except _Unreadable as exception:
            self._unreadable(where, "name-to-id map", exception)

    def _check_name_map_context(self, where, context):
        buckets = context.integer(PID_NAMEID_BUCKET_COUNT)
        if buckets is None:
            self._report(
                "NAME.BUCKET-COUNT",
                where,
                "the name-to-id map has no property 0x00010003 "
                "(PidTagNameidBucketCount)",
            )
        elif buckets != NAMEID_BUCKET_COUNT:
            self._report(
                "NAME.BUCKET-COUNT",
                where,
                "PidTagNameidBucketCount is %d instead of %d"
                % (buckets, NAMEID_BUCKET_COUNT),
            )
        # A map without names is a PC with PidTagNameidBucketCount alone
        # ([MS-PST] 2.7.3.2); any other map has the three streams
        # ([MS-PST] 2.4.7.1), also if its entries happen to need none
        empty = all(
            context.type(identifier) is None
            for identifier in (
                PID_NAMEID_STREAM_GUID,
                PID_NAMEID_STREAM_ENTRY,
                PID_NAMEID_STREAM_STRING,
            )
        )
        streams = []
        for identifier, unit, name in (
            (PID_NAMEID_STREAM_GUID, 16, "GUID"),
            (PID_NAMEID_STREAM_ENTRY, 8, "entry"),
            (PID_NAMEID_STREAM_STRING, 1, "string"),
        ):
            ptype = context.type(identifier)
            data = b""
            if ptype is None:
                if not empty:
                    self._report(
                        "NAME.STREAM",
                        where,
                        "the name-to-id map has no property 0x%04x0102, "
                        "the %s stream ([MS-PST] 2.4.7.1)" % (identifier, name),
                    )
            elif ptype != PTYPE_BINARY:
                self._report(
                    "NAME.STREAM",
                    where,
                    "the %s stream has type 0x%04x instead of 0x0102" % (name, ptype),
                )
            else:
                data = context.value(identifier)
                if len(data) % unit:
                    self._report(
                        "NAME.STREAM",
                        where,
                        "the %s stream has %d bytes, which is not a "
                        "multiple of %d" % (name, len(data), unit),
                    )
                    data = data[: len(data) - len(data) % unit]
            streams.append(data)
        guids, entries, strings = streams
        count = len(entries) // 8
        self.named_properties = count
        if NAMED_PROPERTY_FIRST + count - 1 > NAMED_PROPERTY_LAST:
            self._report(
                "NAME.STREAM",
                where,
                "the entry stream has %d entries, more than there are "
                "named property ids" % count,
            )

        # Per entry: ( hash base, guid and kind ) of its bucket record
        records = []
        names = {}
        for index in range(count):
            value, kind, number = _NAMEID.unpack_from(entries, 8 * index)
            what = "entry %d (0x%04x)" % (index, NAMED_PROPERTY_FIRST + index)
            if number != index:
                self._report(
                    "NAME.ENTRY-INDEX", where, "%s has wPropIdx %d" % (what, number)
                )
            guid = kind >> 1
            if guid == 0 or (guid >= 3 and 16 * (guid - 2) > len(guids)):
                self._report(
                    "NAME.ENTRY-GUID",
                    where,
                    "%s has wGuid %d, the GUID stream has %d GUIDs"
                    % (what, guid, len(guids) // 16),
                )
            base = value
            name = value
            if kind & 1:
                size = None
                if value + 4 <= len(strings):
                    (size,) = _UINT32.unpack_from(strings, value)
                if size is None or value + 4 + size > len(strings):
                    self._report(
                        "NAME.STRING-OFFSET",
                        where,
                        "%s names a string at offset %d of the string "
                        "stream of %d bytes, where none is"
                        % (what, value, len(strings)),
                    )
                    records.append(None)
                    continue
                if value % 4:
                    self._report(
                        "NAME.STRING-ALIGNMENT",
                        where,
                        "the name of %s is at offset %d of the string "
                        "stream, which is not a multiple of 4" % (what, value),
                    )
                name = strings[value + 4 : value + 4 + size]
                if size == 0 or size % 2:
                    self._report(
                        "NAME.STRING-OFFSET",
                        where,
                        "the name of %s has %d bytes, which is not a "
                        "string" % (what, size),
                    )
                base = ndb.compute_crc(name)
            if not kind & 1 and guid >= 3 and 16 * (guid - 2) <= len(guids):
                self.named_numbers.setdefault(
                    (bytes(guids[16 * (guid - 3) : 16 * (guid - 2)]), value),
                    NAMED_PROPERTY_FIRST + index,
                )
            other = names.setdefault((kind, name), index)
            if other != index:
                self._report(
                    "NAME.DUPLICATE",
                    where,
                    "%s has the name of entry %d" % (what, other),
                )
            records.append((base, kind))

        if not buckets:
            return
        found = bytearray(count)
        for identifier in sorted(context.records):
            if identifier < PID_NAMEID_BUCKET_BASE:
                continue
            bucket = identifier - PID_NAMEID_BUCKET_BASE
            what = "bucket %d (property 0x%04x)" % (bucket, identifier)
            ptype = context.type(identifier)
            if bucket >= buckets or ptype != PTYPE_BINARY:
                self._report(
                    "NAME.BUCKET",
                    where,
                    "%s of type 0x%04x is none of the %d buckets"
                    % (what, ptype, buckets),
                )
                continue
            data = context.value(identifier)
            if not data or len(data) % 8:
                self._report(
                    "NAME.BUCKET",
                    where,
                    "%s has %d bytes; a bucket has one or more records of "
                    "8 bytes, an empty bucket does not exist" % (what, len(data)),
                )
            for base, kind, number in struct.iter_unpack(
                "<IHH", data[: len(data) & ~7]
            ):
                if number < count and records[number] is None:
                    # The name of the entry is unknown, so is its hash
                    continue
                if number >= count or records[number] != (base, kind):
                    self._report(
                        "NAME.BUCKET-RECORD",
                        where,
                        "%s has the record { 0x%08x, 0x%04x, %d }, which "
                        "is not the record of an entry" % (what, base, kind, number),
                    )
                    continue
                if found[number]:
                    self._report(
                        "NAME.BUCKET-RECORD",
                        where,
                        "%s has the record of entry %d, which another "
                        "bucket record names as well" % (what, number),
                    )
                    continue
                found[number] = 1
                if (base ^ kind) % buckets != bucket:
                    self._report(
                        "NAME.BUCKET-PLACE",
                        where,
                        "entry %d (0x%04x) is in %s, its hash puts it "
                        "into bucket %d"
                        % (
                            number,
                            NAMED_PROPERTY_FIRST + number,
                            what,
                            (base ^ kind) % buckets,
                        ),
                    )
        for index in range(count):
            if not found[index] and records[index] is not None:
                self._report(
                    "NAME.BUCKET-MISSING",
                    where,
                    "entry %d (0x%04x) is in no bucket; its hash puts it "
                    "into bucket %d"
                    % (
                        index,
                        NAMED_PROPERTY_FIRST + index,
                        (records[index][0] ^ records[index][1]) % buckets,
                    ),
                )

    # ------------------------------------------------------------------
    # Message store, [MS-PST] 2.4.3

    def _check_store(self):
        where = "node 0x%x" % NID_MESSAGE_STORE
        context = self._open_node("pc", NID_MESSAGE_STORE, "message store")
        if context is None:
            return
        self._check_properties(
            "STORE", where, context, STORE_PROPERTIES, "message store"
        )
        try:
            key = context.get(PID_RECORD_KEY, PTYPE_BINARY)
            if key is not None and len(key) != 16:
                self._report(
                    "STORE.RECORD-KEY",
                    where,
                    "PidTagRecordKey has %d bytes instead of 16" % len(key),
                )
            elif key is not None:
                self.record_key = key
            value = context.get(PID_IPM_SUBTREE_ENTRY_ID, PTYPE_BINARY)
            if value is not None and len(value) == 24:
                (self.ipm_subtree,) = _UINT32.unpack_from(value, 20)
            for identifier in sorted(context.records):
                if context.type(identifier) != PTYPE_BINARY or not context.in_heap(
                    identifier
                ):
                    continue
                self._check_entry_id(
                    where,
                    "property 0x%04x0102" % identifier,
                    context.value(identifier),
                    "store" if identifier in _STORE_ENTRY_IDS else None,
                )
        except _Unreadable as exception:
            self._unreadable(where, "message store", exception)
        inbox = self._check_receive_folders()
        mask = context.integer(PID_VALID_FOLDER_MASK)
        if mask is None:
            return
        for bit, identifier, name in _VALID_FOLDER_BITS:
            present = context.type(identifier) is not None
            if bool(mask & bit) != present:
                self._report(
                    "STORE.VALID-FOLDER-MASK",
                    where,
                    "PidTagValidFolderMask 0x%02x has bit 0x%02x (%s) %s, "
                    "the entry id 0x%04x0102 is %s"
                    % (
                        mask,
                        bit,
                        name,
                        "set" if mask & bit else "clear",
                        identifier,
                        "present" if present else "absent",
                    ),
                )
        if inbox is not None and bool(mask & VALID_FOLDER_INBOX) != inbox:
            self._report(
                "STORE.VALID-FOLDER-MASK",
                where,
                "PidTagValidFolderMask 0x%02x has bit 0x02 (inbox) %s, the "
                "receive folder table names %s inbox"
                % (
                    mask,
                    "set" if mask & VALID_FOLDER_INBOX else "clear",
                    "an" if inbox else "no",
                ),
            )

    def _check_receive_folders(self):
        """Checks the receive folder table, which Outlook keeps in node
        0x62B: one row per message class with the NID of its folder.
        Returns whether a folder other than the root folder receives
        the messages of class "" or "IPM", None if that is unknown."""
        name = "receive folder table"
        where = "node 0x%x" % NID_RECEIVE_FOLDER_TABLE
        table = self._open_node("tc", NID_RECEIVE_FOLDER_TABLE, name)
        if table is None:
            return None
        class_tag = (PID_MESSAGE_CLASS << 16) | PTYPE_STRING
        folder_tag = (PID_RECEIVE_FOLDER_NID << 16) | PTYPE_INTEGER32
        if class_tag not in table.columns or folder_tag not in table.columns:
            self._report(
                "STORE.RECEIVE-FOLDER",
                where,
                "the receive folder table lacks the columns 0x001a001f "
                "and 0x66050003",
            )
            return None
        inbox = False
        default = False
        try:
            for row in table.rows():
                (row_id,) = _UINT32.unpack_from(row, 0)
                # SCANPST: "Receive folder table row (...), missing
                # message class", and it removes the row
                if not table.is_set(row, class_tag):
                    self._report(
                        "STORE.RECEIVE-FOLDER",
                        where,
                        "row 0x%x has no cell 0x001a001f, the message "
                        "class" % row_id,
                    )
                    continue
                message_class = table.cell(row, class_tag) or b""
                if not message_class:
                    default = True
                elif not _valid_message_class(message_class):
                    # SCANPST: "Receive folder table row (...), bad
                    # message class (...)", and it removes the row
                    self._report(
                        "STORE.RECEIVE-FOLDER",
                        where,
                        "row 0x%x has a message class with a character "
                        "outside of 0x20 to 0x7e, with a period at its start "
                        "or end or with two periods in a row" % row_id,
                    )
                    continue
                folder = table.cell(row, folder_tag)
                if folder is None:
                    self._report(
                        "STORE.RECEIVE-FOLDER",
                        where,
                        "row 0x%x names no folder" % row_id,
                    )
                    continue
                (folder,) = _UINT32.unpack(folder)
                if folder not in self.folders:
                    self._report(
                        "STORE.RECEIVE-FOLDER",
                        where,
                        "row 0x%x names 0x%x, which is not a folder of "
                        "this file" % (row_id, folder),
                    )
                    continue
                if folder != NID_ROOT_FOLDER and message_class.decode(
                    "utf-16-le", "replace"
                ).upper() in ("", "IPM"):
                    inbox = True
        except _Unreadable as exception:
            self._unreadable(where, name, exception)
            return None
        if not default:
            # SCANPST: "Receive folder table missing default message
            # class"
            self._report(
                "STORE.RECEIVE-FOLDER",
                where,
                "the receive folder table has no row for the empty "
                "message class, the default of all message classes",
            )
        return inbox

    def _check_entry_id(self, where, what, value, kind):
        """Checks an entry id, [MS-PST] 2.4.3.2: 4 bytes of flags, the
        record key of the message store and the NID of the object.

        kind tells what the value is: "store" an entry id of the message
        store that names a folder of this file, "folder" the entry id of
        a special folder, which has this form if the folder is in this
        file, None any other value, which is checked if it has the form
        and the record key of this file.
        """
        if len(value) != 24 or value[0:4] != b"\0\0\0\0":
            if kind == "store":
                self._report(
                    "EID.FORM",
                    where,
                    "%s is not an entry id: %d bytes, an entry id has 4 "
                    "zero bytes, the record key and a NID" % (what, len(value)),
                )
            return
        if self.record_key is None:
            return
        if value[4:20] != self.record_key:
            if kind is not None:
                self._report(
                    "EID.RECORD-KEY" if kind == "store" else "EID.FOREIGN",
                    where,
                    "%s does not have the record key of the message store" % what,
                )
            return
        (nid,) = _UINT32.unpack_from(value, 20)
        if self.ndb.node(nid) is None:
            self._report(
                "EID.NODE",
                where,
                "%s names node 0x%x, which does not exist" % (what, nid),
            )
        elif kind is not None and nid not in self.folders:
            self._report(
                "EID.NODE",
                where,
                "%s names node 0x%x, which is not a folder" % (what, nid),
            )

    def _check_folder_entry_ids(self, where, context):
        """Checks the entry ids of special folders in a folder, which
        Outlook keeps in the root folder and in the inbox."""
        for identifier in sorted(context.records):
            ptype = context.type(identifier)
            if identifier in _FOLDER_ENTRY_IDS and ptype == PTYPE_BINARY:
                value = context.value(identifier)
                if value:
                    self._check_entry_id(
                        where, "property 0x%04x0102" % identifier, value, "folder"
                    )
            elif (
                identifier == PID_ADDITIONAL_REN_ENTRY_IDS
                and ptype == PTYPE_MULTIPLE_BINARY
            ):
                items = _split_multiple_binary(context.value(identifier))
                for index, value in enumerate(items or ()):
                    if value:
                        self._check_entry_id(
                            where,
                            "item %d of property 0x36d81102" % index,
                            value,
                            "folder",
                        )
            elif (
                identifier == PID_ADDITIONAL_REN_ENTRY_IDS_EX and ptype == PTYPE_BINARY
            ):
                items = _split_persist_data(context.value(identifier))
                if items is None:
                    self._report(
                        "EID.PERSIST-DATA",
                        where,
                        "property 0x36d90102 is not a sequence of "
                        "PersistData blocks ([MS-OXOSFLD] 2.2.5)",
                    )
                for index, value in enumerate(items or ()):
                    if value:
                        self._check_entry_id(
                            where,
                            "entry id %d of property 0x36d90102" % (index),
                            value,
                            "folder",
                        )

    # ------------------------------------------------------------------
    # Folders, [MS-PST] 2.4.4

    def _check_folders(self):
        folders = self.folders
        for nid in sorted(folders):
            parent = folders[nid]
            where = "node 0x%x" % nid
            if nid == NID_ROOT_FOLDER:
                if parent != nid:
                    self._report(
                        "FOLDER.PARENT",
                        where,
                        "nidParent of the root folder is 0x%x instead of "
                        "0x%x" % (parent, nid),
                    )
            elif (
                parent not in folders
                or parent & 0x1F != NID_TYPE_NORMAL_FOLDER
                or parent == nid
            ):
                self._report(
                    "FOLDER.PARENT",
                    where,
                    "nidParent 0x%x of the folder is not a folder" % parent,
                )
        # The folders that the root folder reaches
        reached = set()
        pending = [NID_ROOT_FOLDER] if NID_ROOT_FOLDER in folders else []
        while pending:
            nid = pending.pop()
            if nid in reached:
                continue
            reached.add(nid)
            pending.extend(self.children.get(nid, ()))
        for nid in sorted(folders):
            if nid in reached or nid == NID_ROOT_FOLDER:
                continue
            # A folder that the root folder does not reach has an
            # ancestor without valid parent, which was reported, or
            # is its own ancestor
            seen = set()
            current = nid
            while current is not None and current not in seen:
                seen.add(current)
                parent = folders[current]
                if (
                    parent == current
                    or parent not in folders
                    or parent & 0x1F != NID_TYPE_NORMAL_FOLDER
                ):
                    current = None
                else:
                    current = parent
            if current is not None:
                self._report(
                    "FOLDER.PARENT-CYCLE",
                    "node 0x%x" % nid,
                    "the folder is not below the root folder: folder "
                    "0x%x is its own ancestor" % current,
                )
        self.reached = reached

        for nid, _, _, parent in self.ndb.nodes():
            nid &= 0xFFFFFFFF
            nid_type = nid & 0x1F
            if nid_type not in (
                NID_TYPE_HIERARCHY_TABLE,
                NID_TYPE_CONTENTS_TABLE,
                NID_TYPE_ASSOC_CONTENTS_TABLE,
            ):
                continue
            if nid in (
                NID_HIERARCHY_TABLE_TEMPLATE,
                NID_CONTENTS_TABLE_TEMPLATE,
                NID_ASSOC_CONTENTS_TABLE_TEMPLATE,
            ):
                continue
            if (nid & ~0x1F) | NID_TYPE_NORMAL_FOLDER not in folders:
                self._report(
                    "FOLDER.TABLE-ORPHAN",
                    "node 0x%x" % nid,
                    "the table belongs to folder 0x%x, which does not "
                    "exist" % ((nid & ~0x1F) | NID_TYPE_NORMAL_FOLDER),
                )
            elif parent:
                self._report(
                    "FOLDER.TABLE-PARENT",
                    "node 0x%x" % nid,
                    "nidParent of the table is 0x%x instead of 0 "
                    "([MS-PST] 2.2.2.7.7.4: the parent of a folder is in "
                    "the node of its property context)" % parent,
                )

        for nid in sorted(folders):
            self._check_folder(nid)

        for kind, index in (
            ("message", self.messages),
            ("associated message", self.associated),
        ):
            for parent in sorted(index):
                if parent in folders and parent & 0x1F == NID_TYPE_NORMAL_FOLDER:
                    continue
                for nid in index[parent]:
                    self._report(
                        "MESSAGE.PARENT",
                        "node 0x%x" % nid,
                        "nidParent 0x%x of the %s is not a folder" % (parent, kind),
                    )

    def _check_folder_strings(self, where, context):
        """Checks the length of the strings of a folder that are columns
        of the hierarchy table: SCANPST reports the row of a folder whose
        display name or container class has 1024 characters or more ("row
        doesn't match sub-object"), also a row that it has made itself."""
        for identifier, name in (
            (PID_DISPLAY_NAME, "display name"),
            (PID_CONTAINER_CLASS, "container class"),
        ):
            if context.type(identifier) != PTYPE_STRING:
                continue
            size = len(context.value(identifier))
            if size > FOLDER_STRING_MAX_SIZE:
                self._report(
                    "FOLDER.STRING-LENGTH",
                    where,
                    "the %s of the folder has %d characters, the Inbox "
                    "Repair Tool accepts %d"
                    % (name, size // 2, FOLDER_STRING_MAX_SIZE // 2),
                )

    def _check_folder(self, nid):
        where = "node 0x%x" % nid
        normal = nid & 0x1F == NID_TYPE_NORMAL_FOLDER
        self.stats["folders" if normal else "search-folders"] += 1
        if nid in self.reached:
            self.stats["tree-folders"] += 1
        context = self._open_node("pc", nid, "folder")
        if context is not None:
            self._check_properties(
                "FOLDER", where, context, FOLDER_PROPERTIES, "folder"
            )
            try:
                self._check_folder_entry_ids(where, context)
                self._check_folder_strings(where, context)
            except _Unreadable as exception:
                self._unreadable(where, "folder", exception)
        if not normal:
            self._check_search_folder(nid)
            return
        base = nid & ~0x1F
        tables = []
        for nid_type, name, columns in (
            (NID_TYPE_HIERARCHY_TABLE, "hierarchy table", HIERARCHY_COLUMNS),
            (NID_TYPE_CONTENTS_TABLE, "contents table", CONTENTS_COLUMNS),
            (
                NID_TYPE_ASSOC_CONTENTS_TABLE,
                "associated contents table",
                ASSOC_CONTENTS_COLUMNS,
            ),
        ):
            table_nid = base | nid_type
            if self.ndb.node(table_nid) is None:
                self._report(
                    "FOLDER.TABLE-MISSING",
                    where,
                    "the folder has no %s, node 0x%x" % (name, table_nid),
                )
                tables.append(None)
                continue
            table = self._open_node("tc", table_nid, name)
            if table is not None:
                self._check_columns(
                    "FOLDER.TABLE-COLUMNS",
                    "node 0x%x" % table_nid,
                    table,
                    columns,
                    name,
                )
            tables.append(table)

        children = self.children.get(nid, [])
        if tables[0] is not None:
            self._check_hierarchy(base | NID_TYPE_HIERARCHY_TABLE, tables[0], children)
        counts = None
        if tables[1] is not None:
            counts = self._check_contents(
                base | NID_TYPE_CONTENTS_TABLE,
                tables[1],
                self.messages.get(nid, ()),
                "message",
            )
            if nid in self.reached:
                self.stats["tree-messages"] += len(self.messages.get(nid, ()))
        if tables[2] is not None:
            self._check_contents(
                base | NID_TYPE_ASSOC_CONTENTS_TABLE,
                tables[2],
                self.associated.get(nid, ()),
                "associated message",
            )
        if counts is not None and counts[0]:
            self._check_view_columns(
                "node 0x%x" % (base | NID_TYPE_CONTENTS_TABLE), tables[1], counts[0]
            )
        if context is None:
            return
        if counts is not None:
            rows, unread = counts
            value = context.integer(PID_CONTENT_COUNT)
            if value is not None and value != rows:
                self._report(
                    "FOLDER.CONTENT-COUNT",
                    where,
                    "PidTagContentCount is %d, the contents table has %d "
                    "rows" % (value, rows),
                )
            value = context.integer(PID_CONTENT_UNREAD_COUNT)
            if value is not None and value != unread:
                self._report(
                    "FOLDER.UNREAD-COUNT",
                    where,
                    "PidTagContentUnreadCount is %d, the contents table "
                    "has %d rows of unread messages" % (value, unread),
                )
        value = context.integer(PID_SUBFOLDERS, PTYPE_BOOLEAN)
        if value is not None and bool(value) != bool(children):
            self._report(
                "FOLDER.SUBFOLDERS",
                where,
                "PidTagSubfolders is %d, the folder has %d subfolders"
                % (value, len(children)),
            )

    def _check_search_folder(self, nid):
        """Checks the nodes of a search folder besides its property
        context, [MS-PST] 2.4.8.6: the search update queue, the search
        criteria object and the search contents table."""
        where = "node 0x%x" % nid
        base = nid & ~0x1F
        for nid_type, name in (
            (NID_TYPE_SEARCH_UPDATE_QUEUE, "search update queue"),
            (NID_TYPE_SEARCH_CRITERIA, "search criteria object"),
            (NID_TYPE_SEARCH_CONTENTS_TABLE, "search contents table"),
        ):
            if self.ndb.node(base | nid_type) is None:
                self._report(
                    "FOLDER.SEARCH-NODES",
                    where,
                    "the search folder has no %s, node 0x%x" % (name, base | nid_type),
                )
        table_nid = base | NID_TYPE_SEARCH_CONTENTS_TABLE
        node = self.ndb.node(table_nid)
        if node is None:
            return
        # Outlook keeps private structures in nodes of this type as well
        # (node 0x730 of its files): the LTP level judges a heap that is
        # no table context
        try:
            blocks = self.ndb.data_blocks(node[0])
            shape = (
                _context_shape(
                    self.ndb.decode(blocks[0], self.ndb.read_block(blocks[0]))
                )
                if blocks
                else None
            )
        except ndb.NdbError:
            shape = None
        if shape != "tc":
            return
        name = "search contents table"
        table = self._open_node("tc", table_nid, name)
        if table is not None:
            self._check_columns(
                "FOLDER.TABLE-COLUMNS",
                "node 0x%x" % table_nid,
                table,
                SEARCH_CONTENTS_COLUMNS,
                name,
            )

    def _check_view_columns(self, where, table, rows):
        """Checks that a contents table with rows has the columns that
        Outlook's object model reads of every message, see VIEW_NAMES."""
        if self.named_properties is None:
            return
        # A name-to-id map that cannot be relied on has been reported:
        # a name that it lacks says nothing then
        damaged = any(
            code.startswith("NAME.")
            for code in (
                list(self.report.violation_codes) + list(self.report.warning_codes)
            )
        )
        for guid, number, name in VIEW_NAMES:
            identifier = self.named_numbers.get((guid, number))
            if identifier is None and damaged:
                continue
            if (
                identifier is not None
                and ((identifier << 16) | PTYPE_INTEGER32) in table.columns
            ):
                continue
            self._report(
                "FOLDER.VIEW-COLUMNS",
                where,
                "the contents table has %d rows and no column for %s "
                "(PSETID_Common 0x%04x, PtypInteger32%s); Outlook adds the "
                "column and writes all rows again when it lists the "
                "folder"
                % (
                    rows,
                    name,
                    number,
                    (
                        ", which the name-to-id map does not have"
                        if identifier is None
                        else ", property 0x%04x" % identifier
                    ),
                ),
            )

    def _check_hierarchy(self, table_nid, table, children):
        """Checks that the rows of a hierarchy table are the folders
        whose nidParent is the folder, [MS-PST] 2.4.4.4."""
        where = "node 0x%x" % table_nid
        wanted = set(children)
        try:
            for row in table.rows():
                (child,) = _UINT32.unpack_from(row, 0)
                if child not in wanted:
                    self._report(
                        "FOLDER.HIERARCHY-ROW-STALE",
                        where,
                        "row 0x%x is not a folder whose nidParent is this "
                        "folder" % child,
                    )
                    continue
                wanted.discard(child)
                context = self._open_node("pc", child, "folder")
                if context is not None:
                    self._compare_row(
                        "FOLDER.HIERARCHY-CELL",
                        "%s row 0x%x" % (where, child),
                        table,
                        row,
                        context,
                        _HIERARCHY_NOT_COPIED,
                        "folder",
                    )
        except _Unreadable as exception:
            self._unreadable(where, "hierarchy table", exception)
            return
        for child in sorted(wanted):
            self._report(
                "FOLDER.HIERARCHY-ROW-MISSING",
                where,
                "the table has no row for folder 0x%x, whose nidParent is "
                "this folder" % child,
            )

    def _check_contents(self, table_nid, table, messages, what):
        """Checks that the rows of a contents table are the messages
        whose nidParent is the folder, [MS-PST] 2.4.4.5. Returns the
        number of rows and the number of rows of unread messages, or
        None if the table cannot be read."""
        where = "node 0x%x" % table_nid
        flags_tag = (PID_MESSAGE_FLAGS << 16) | PTYPE_INTEGER32
        status_tag = (PID_MESSAGE_STATUS << 16) | PTYPE_INTEGER32
        has_flags = flags_tag in table.columns
        has_status = status_tag in table.columns
        rows = 0
        unread = 0
        found = array.array("I")
        try:
            for row in table.rows():
                rows += 1
                (nid,) = _UINT32.unpack_from(row, 0)
                row_where = "%s row 0x%x" % (where, nid)
                flags = None
                if has_flags and table.is_set(row, flags_tag):
                    (flags,) = _UINT32.unpack(table.cell(row, flags_tag))
                if not _contains(messages, nid):
                    self._report(
                        "FOLDER.CONTENTS-ROW-STALE",
                        where,
                        "row 0x%x is not a%s %s whose nidParent is this "
                        "folder" % (nid, "n" if what[0] == "a" else "", what),
                    )
                else:
                    found.append(nid)
                    if has_status and not table.is_set(row, status_tag):
                        self._report(
                            "MESSAGE.ROW-STATUS",
                            row_where,
                            "the row has no cell 0x0e170003 "
                            "(PidTagMessageStatus), which exists in the "
                            "contents table only",
                        )
                    context = self._open_node("pc", nid, what)
                    if context is not None:
                        self._compare_row(
                            "MESSAGE.ROW-CELL",
                            row_where,
                            table,
                            row,
                            context,
                            _CONTENTS_NOT_COPIED,
                            what,
                        )
                        self._check_conversation_id(row_where, table, row, context)
                        if flags is None:
                            flags = context.integer(PID_MESSAGE_FLAGS)
                if not (flags or 0) & MESSAGE_FLAG_READ:
                    unread += 1
        except _Unreadable as exception:
            self._unreadable(where, "contents table", exception)
            return None
        if len(found) != len(messages):
            present = set(found)
            for nid in messages:
                if nid not in present:
                    self._report(
                        "FOLDER.CONTENTS-ROW-MISSING",
                        where,
                        "the table has no row for %s 0x%x, whose nidParent "
                        "is this folder" % (what, nid),
                    )
        return rows, unread

    # ------------------------------------------------------------------
    # Messages, [MS-PST] 2.4.5

    def _check_messages(self):
        for nid, data_bid, sub_bid, parent in self.ndb.nodes():
            nid &= 0xFFFFFFFF
            if nid & 0x1F == NID_TYPE_NORMAL_MESSAGE:
                self.stats["messages"] += 1
            elif nid & 0x1F == NID_TYPE_ASSOC_MESSAGE:
                self.stats["associated"] += 1
            else:
                continue
            counted = nid & 0x1F == NID_TYPE_NORMAL_MESSAGE and parent in self.reached
            self._check_message("node 0x%x" % nid, nid, data_bid, sub_bid, 0, counted)

    def _check_recipient_rows(self, where, table):
        """Checks that every row of a recipient table has a display name,
        [MS-PST] 2.4.5.3."""
        name_tag = (PID_DISPLAY_NAME << 16) | PTYPE_STRING
        if name_tag not in table.columns:
            return
        for row in table.rows():
            if not table.is_set(row, name_tag):
                self._report(
                    "RECIPIENT.DISPLAY-NAME",
                    where,
                    "row 0x%x has no cell 0x3001001f, the display name"
                    % _UINT32.unpack_from(row, 0),
                )

    def _check_display_names(self, where, context, names, what):
        """Checks PidTagDisplayTo, PidTagDisplayCc and PidTagDisplayBcc
        against the display names of the recipients: recipient type ->
        names, see _recipient_names()."""
        for kind, identifier, name in (
            (1, PID_DISPLAY_TO, "PidTagDisplayTo"),
            (2, PID_DISPLAY_CC, "PidTagDisplayCc"),
            (3, PID_DISPLAY_BCC, "PidTagDisplayBcc"),
        ):
            if context.type(identifier) not in (None, PTYPE_STRING):
                continue
            stored = context.get(identifier, PTYPE_STRING) or b""
            wanted = names.get(kind, b"")
            if stored != wanted:
                self._report(
                    "MESSAGE.DISPLAY-NAMES",
                    where,
                    "property 0x%04x (%s) of the %s has %d bytes and is not "
                    "the display names of its recipients of type %d, "
                    "which have %d bytes"
                    % (identifier, name, what, len(stored), kind, len(wanted)),
                )

    def _check_message(self, where, nid, data_bid, sub_bid, depth, counted=False):
        """Checks a message. Returns its PidTagMessageSize or None."""
        embedded = depth > 0
        what = "embedded message" if embedded else "message"
        sub_nodes = self._sub_nodes(where, sub_bid)
        context = self._open("pc", where, data_bid, sub_nodes, what)
        flags = None
        size = None
        if context is not None:
            self._check_properties("MESSAGE", where, context, MESSAGE_PROPERTIES, what)
            flags = context.integer(PID_MESSAGE_FLAGS)
            size = context.integer(PID_MESSAGE_SIZE)
            associated = not embedded and nid & 0x1F == NID_TYPE_ASSOC_MESSAGE
            if (
                flags is not None
                and bool(flags & MESSAGE_FLAG_ASSOCIATED) != associated
            ):
                self._report(
                    "MESSAGE.FAI-FLAG",
                    where,
                    "PidTagMessageFlags 0x%x has mfFAI %s, the %s is %s "
                    "associated message"
                    % (
                        flags,
                        "set" if flags & MESSAGE_FLAG_ASSOCIATED else "clear",
                        what,
                        "an" if associated else "no",
                    ),
                )
            if flags is not None and flags & MESSAGE_FLAG_SUBMIT:
                self._report(
                    "MESSAGE.SUBMIT-FLAG",
                    where,
                    "PidTagMessageFlags 0x%x of the %s has mfSubmit" % (flags, what),
                )
            try:
                self._check_subject(where, context)
                self._check_body_prefix(where, context, what)
            except _Unreadable as exception:
                self._unreadable(where, what, exception)

        # Recipients, [MS-PST] 2.4.5.3
        entry = sub_nodes.get(NID_RECIPIENT_TABLE)
        names = {}
        if entry is None:
            self._report(
                "MESSAGE.RECIPIENT-TABLE-MISSING",
                where,
                "the %s has no recipient table, subnode 0x%x"
                % (what, NID_RECIPIENT_TABLE),
            )
        else:
            table_where = "%s/0x%x" % (where, NID_RECIPIENT_TABLE)
            table = self._open(
                "tc",
                table_where,
                entry[0],
                self._sub_nodes(table_where, entry[1]),
                "recipient table",
            )
            if table is not None:
                self._check_columns(
                    "RECIPIENT.COLUMNS",
                    table_where,
                    table,
                    RECIPIENT_COLUMNS,
                    "recipient table",
                )
                try:
                    self.stats["recipients"] += table.number_of_rows()
                    self._check_recipient_rows(table_where, table)
                    names = _recipient_names(table)
                except _Unreadable as exception:
                    names = None
                    self._unreadable(table_where, "recipient table", exception)
        if context is not None and names is not None:
            try:
                self._check_display_names(where, context, names, what)
            except _Unreadable as exception:
                self._unreadable(where, what, exception)

        # Attachments, [MS-PST] 2.4.6
        attachments = sorted(
            number for number in sub_nodes if number & 0x1F == NID_TYPE_ATTACHMENT
        )
        self.stats["attachments"] += len(attachments)
        if counted:
            self.stats["tree-attachments"] += len(attachments)
        entry = sub_nodes.get(NID_ATTACHMENT_TABLE)
        table = None
        table_where = "%s/0x%x" % (where, NID_ATTACHMENT_TABLE)
        if entry is None:
            if attachments:
                self._report(
                    "ATTACHMENT.TABLE-MISSING",
                    where,
                    "the %s has %d attachments and no attachment table, "
                    "subnode 0x%x" % (what, len(attachments), NID_ATTACHMENT_TABLE),
                )
        else:
            if not attachments:
                self._report(
                    "ATTACHMENT.TABLE-UNUSED",
                    where,
                    "the %s has an attachment table and no attachment" % (what),
                )
            table = self._open(
                "tc",
                table_where,
                entry[0],
                self._sub_nodes(table_where, entry[1]),
                "attachment table",
            )
        if flags is not None and bool(flags & MESSAGE_FLAG_HAS_ATTACH) != bool(
            attachments
        ):
            self._report(
                "MESSAGE.HAS-ATTACH",
                where,
                "PidTagMessageFlags 0x%x has mfHasAttach %s, the %s has "
                "%d attachments"
                % (
                    flags,
                    "set" if flags & MESSAGE_FLAG_HAS_ATTACH else "clear",
                    what,
                    len(attachments),
                ),
            )
        contexts = {}
        for number in attachments:
            contexts[number] = self._check_attachment(
                "%s/0x%x" % (where, number), sub_nodes[number], depth
            )
        if table is not None:
            self._check_columns(
                "ATTACHMENT.COLUMNS",
                table_where,
                table,
                ATTACHMENT_COLUMNS,
                "attachment table",
            )
            wanted = set(attachments)
            try:
                for row in table.rows():
                    (number,) = _UINT32.unpack_from(row, 0)
                    if number not in wanted:
                        self._report(
                            "ATTACHMENT.ROW-STALE",
                            table_where,
                            "row 0x%x is not an attachment of the %s" % (number, what),
                        )
                        continue
                    wanted.discard(number)
                    if contexts[number] is not None:
                        self._compare_row(
                            "ATTACHMENT.ROW-CELL",
                            "%s row 0x%x" % (table_where, number),
                            table,
                            row,
                            contexts[number],
                            _ATTACHMENT_NOT_COPIED,
                            "attachment",
                        )
                for number in sorted(wanted):
                    self._report(
                        "ATTACHMENT.ROW-MISSING",
                        table_where,
                        "the table has no row for attachment 0x%x" % number,
                    )
            except _Unreadable as exception:
                self._unreadable(table_where, "attachment table", exception)

        for number in sorted(sub_nodes):
            if (
                number in (NID_RECIPIENT_TABLE, NID_ATTACHMENT_TABLE)
                or number & 0x1F == NID_TYPE_ATTACHMENT
            ):
                continue
            self._scan(
                "%s/0x%x" % (where, number), number, sub_nodes[number], 2 * depth + 1
            )
        if size is not None:
            actual = self._tree_size(data_bid, sub_bid)
            if actual is not None and size != actual & SIZE_MASK:
                self._report(
                    "MESSAGE.SIZE",
                    where,
                    "PidTagMessageSize is %d, the data of the node of the "
                    "%s and of its subnodes has %d bytes" % (size, what, actual),
                )
        return size

    def _check_body_prefix(self, where, context, what):
        """Checks property 0x6619001f against PidTagBody: the first 255
        characters of a body of type PtypString, as written by Outlook."""
        has_body = context.type(PID_BODY) == PTYPE_STRING
        found = context.type(PID_BODY_PREFIX)
        if not has_body:
            if found is not None:
                self._report(
                    "MESSAGE.BODY-PREFIX",
                    where,
                    "the %s has property 0x6619%04x (start of the body) "
                    "and no PidTagBody of type 0x001f" % (what, found),
                )
            return
        if found != PTYPE_STRING:
            self._report(
                "MESSAGE.BODY-PREFIX",
                where,
                "the %s has a PidTagBody of type 0x001f and %s"
                % (
                    what,
                    (
                        "no property 0x6619001f (start of the body)"
                        if found is None
                        else "property 0x6619 with type 0x%04x" % found
                    ),
                ),
            )
            return
        size = 2 * BODY_PREFIX_LENGTH
        head, total = context.head(PID_BODY, size)
        head = bytes(head[: len(head) & ~1])
        stored = context.value(PID_BODY_PREFIX)
        # A prefix does not end between the two halves of a surrogate
        # pair
        if stored != head and not (
            len(head) == size
            and stored == head[: size - 2]
            and head[size - 1] & 0xFC == 0xD8
        ):
            self._report(
                "MESSAGE.BODY-PREFIX",
                where,
                "property 0x6619001f of the %s has %d bytes and is not "
                "the first %d characters of its PidTagBody of %d bytes"
                % (what, len(stored), min(BODY_PREFIX_LENGTH, total // 2), total),
            )

    def _check_conversation_id(self, where, table, row, context):
        """Checks cell 0x30130102 of a row of a contents table against
        the message, [MS-PST] 5.4. A row without the cell is accepted:
        Outlook computes the value when it needs it."""
        tag = (PID_CONVERSATION_ID << 16) | PTYPE_BINARY
        if context.type(PID_CONVERSATION_ID) is not None:
            self._report(
                "MESSAGE.CONVERSATION-ID",
                where,
                "the message has property 0x3013, which Outlook keeps in "
                "the row only",
            )
        if tag not in table.columns or not table.is_set(row, tag):
            return
        expected = conversation_id(
            context.get(PID_CONVERSATION_TOPIC, PTYPE_STRING),
            context.get(PID_CONVERSATION_INDEX, PTYPE_BINARY),
            context.integer(PID_CONVERSATION_INDEX_TRACKING, PTYPE_BOOLEAN),
        )
        if expected is CONVERSATION_ID_UNKNOWN:
            return
        found = bytes(table.cell(row, tag))
        if expected is None:
            self._report(
                "MESSAGE.CONVERSATION-ID",
                where,
                "cell 0x30130102 is set, the message has no conversation "
                "topic of at most %d characters and no tracked "
                "conversation index" % CONVERSATION_TOPIC_LENGTH,
            )
        elif found != expected:
            self._report(
                "MESSAGE.CONVERSATION-ID",
                where,
                "cell 0x30130102 is %s, the value computed from the "
                "message is %s" % (_hex(found), _hex(expected)),
            )

    def _check_subject(self, where, context):
        """Checks the form of PidTagSubject, [MS-PST] 2.5.3.1.1: the
        character U+0001, the length of the prefix plus one, the
        subject."""
        value = context.get(PID_SUBJECT, PTYPE_STRING)
        if not value:
            return
        if len(value) < 4 or value[0:2] != b"\x01\x00":
            self._report(
                "MESSAGE.SUBJECT-UNMARKED",
                where,
                "PidTagSubject does not start with U+0001 and the length "
                "of its prefix",
            )
            return
        (length,) = _UINT16.unpack_from(value, 2)
        if length < 1 or length - 1 > (len(value) - 4) // 2:
            self._report(
                "MESSAGE.SUBJECT-MARKER",
                where,
                "PidTagSubject announces a prefix of %d characters, the "
                "subject has %d" % (length - 1, (len(value) - 4) // 2),
            )

    def _check_attachment(self, where, entry, depth):
        """Checks an attachment, [MS-PST] 2.4.6.2. Returns its property
        context or None."""
        sub_nodes = self._sub_nodes(where, entry[1])
        context = self._open("pc", where, entry[0], sub_nodes, "attachment")
        embedded = None
        if context is not None:
            self._check_properties(
                "ATTACHMENT", where, context, ATTACHMENT_PROPERTIES, "attachment"
            )
            try:
                embedded = self._check_attachment_object(
                    where, context, sub_nodes, depth
                )
                self._check_attachment_size(where, context, sub_nodes)
            except _Unreadable as exception:
                self._unreadable(where, "attachment", exception)
        for number in sorted(sub_nodes):
            if number != embedded:
                self._scan(
                    "%s/0x%x" % (where, number),
                    number,
                    sub_nodes[number],
                    2 * depth + 2,
                )
        return context

    def _check_attachment_size(self, where, context, sub_nodes):
        """Checks PidTagAttachSize: the sum of the sizes of all values of
        the attachment as Outlook stores it, with the size of the object
        (ulSize, [MS-PST] 2.3.3.5) in place of an object value."""
        stored = context.integer(PID_ATTACH_SIZE)
        if stored is None:
            return
        total = 0
        for identifier, (ptype, value) in context.records.items():
            size = _INLINE_SIZES.get(ptype)
            if size is not None:
                total += size
            elif not value:
                continue
            elif value & 0x1F:
                entry = sub_nodes.get(value)
                if entry is None:
                    raise _Unreadable("the node has no subnode 0x%x" % value)
                try:
                    total += self._data_size(entry[0])
                except ndb.NdbError as exception:
                    raise _Unreadable(str(exception))
            elif ptype == PTYPE_OBJECT:
                data = context.heap.read(value)
                if len(data) != _OBJECT.size:
                    return
                total += _OBJECT.unpack(data)[1]
            else:
                total += len(context.heap.read(value))
        if stored != total & SIZE_MASK:
            self._report(
                "ATTACHMENT.SIZE",
                where,
                "PidTagAttachSize is %d, the values of the attachment "
                "have %d bytes" % (stored, total),
            )

    def _check_attachment_object_data(self, where, context, sub_nodes):
        """Checks the object of an attachment that is no message, such as
        an OLE object: its data is a subnode of NID type 0x09, which
        [MS-PST] does not describe and which is the only type SCANPST
        takes ("has sub-object (tag=3701000D) with invalid NIDType")."""
        if context.type(PID_ATTACH_DATA) != PTYPE_OBJECT:
            return
        value = context.value(PID_ATTACH_DATA)
        if len(value) != _OBJECT.size:
            self._report(
                "ATTACHMENT.OBJECT",
                where,
                "the value of property 0x3701000d has %d bytes instead of "
                "8" % len(value),
            )
            return
        nid, size = _OBJECT.unpack(value)
        entry = sub_nodes.get(nid)
        if entry is None:
            self._report(
                "ATTACHMENT.OBJECT",
                where,
                "property 0x3701000d names 0x%x, which is not a subnode "
                "of the attachment" % nid,
            )
            return
        if nid & 0x1F != NID_TYPE_OBJECT_DATA:
            self._report(
                "ATTACHMENT.OBJECT-TYPE",
                where,
                "property 0x3701000d names subnode 0x%x of NID type 0x%02x, "
                "object data is in a subnode of type 0x%02x"
                % (nid, nid & 0x1F, NID_TYPE_OBJECT_DATA),
            )
        try:
            actual = self._data_size(entry[0])
        except ndb.NdbError as exception:
            raise _Unreadable(str(exception))
        if size != actual:
            self._report(
                "ATTACHMENT.OBJECT-SIZE",
                where,
                "property 0x3701000d has ulSize %d, the data of subnode "
                "0x%x has %d bytes" % (size, nid, actual),
            )

    def _check_attachment_object(self, where, context, sub_nodes, depth):
        """Checks the message that an attachment embeds, [MS-PST]
        2.4.6.2.2. Returns the NID of its subnode or None."""
        if context.integer(PID_ATTACH_METHOD) != (ATTACH_METHOD_EMBEDDED_MESSAGE):
            self._check_attachment_object_data(where, context, sub_nodes)
            return None
        if context.type(PID_ATTACH_DATA) != PTYPE_OBJECT:
            self._report(
                "ATTACHMENT.OBJECT",
                where,
                "PidTagAttachMethod is 5 (embedded message), the "
                "attachment has no property 0x3701000d",
            )
            return None
        value = context.value(PID_ATTACH_DATA)
        if len(value) != _OBJECT.size:
            self._report(
                "ATTACHMENT.OBJECT",
                where,
                "the value of property 0x3701000d has %d bytes instead of "
                "8" % len(value),
            )
            return None
        nid, size = _OBJECT.unpack(value)
        entry = sub_nodes.get(nid)
        if nid & 0x1F != NID_TYPE_NORMAL_MESSAGE or entry is None:
            self._report(
                "ATTACHMENT.OBJECT",
                where,
                "property 0x3701000d names 0x%x, which is not a subnode "
                "of the attachment that holds a message" % nid,
            )
            return None
        self.stats["embedded"] += 1
        if depth >= MAX_EMBEDDING_DEPTH:
            return nid
        found = self._check_message(
            "%s/0x%x" % (where, nid), nid, entry[0], entry[1], depth + 1
        )
        if found is not None and found != size:
            self._report(
                "ATTACHMENT.OBJECT-SIZE",
                where,
                "property 0x3701000d has ulSize %d, PidTagMessageSize of "
                "the embedded message is %d" % (size, found),
            )
        return nid

    # ------------------------------------------------------------------
    # Named properties in everything else

    def _kind(self, nid, data_bid, top):
        nid_type = nid & 0x1F
        if nid_type in _PC_NID_TYPES or (
            top and nid in (NID_MESSAGE_STORE, NID_NAME_TO_ID_MAP)
        ):
            return "pc"
        if nid_type in _TC_NID_TYPES:
            return "tc"
        if nid_type in _RAW_NID_TYPES or not data_bid:
            return None
        try:
            blocks = self.ndb.data_blocks(data_bid)
            if not blocks:
                return None
            return _context_shape(
                self.ndb.decode(blocks[0], self.ndb.read_block(blocks[0]))
            )
        except ndb.NdbError:
            return None

    def _scan(self, where, nid, entry, depth, top=False):
        """Checks the named property ids of a node that no other check
        looks at, and of its subnodes."""
        data_bid, sub_bid = entry
        sub_nodes = {}
        if sub_bid:
            try:
                sub_nodes = dict(
                    (number, (child_data, child_sub))
                    for number, child_data, child_sub in self.ndb.sub_nodes(sub_bid)
                )
            except ndb.NdbError:
                pass
        kind = self._kind(nid, data_bid, top)
        if kind is not None and data_bid:
            self._open(kind, where, data_bid, sub_nodes, "", quiet=True)
        if depth >= ndb.MAX_SUBNODE_DEPTH:
            return
        for number in sorted(sub_nodes):
            self._scan(
                "%s/0x%x" % (where, number), number, sub_nodes[number], depth + 1
            )

    def _check_other_nodes(self):
        for nid, data_bid, sub_bid, _ in self.ndb.nodes():
            nid &= 0xFFFFFFFF
            if nid & 0x1F in (NID_TYPE_NORMAL_MESSAGE, NID_TYPE_ASSOC_MESSAGE):
                continue
            self._scan("node 0x%x" % nid, nid, (data_bid, sub_bid), 0, True)


def check(ndb_file, report):
    """Runs the messaging level on an NdbFile that passed the NDB level."""
    Checker(ndb_file, report).run()
