# pstcheck

Strict, independent validator for Unicode PST files, written from [MS-PST].
The tests of the libpff write support run it on every file they produce if
the environment variable `PFF_TEST_PSTCHECK` is set, see below.

    python3 pstcheck.py [--level ndb|ltp|msg] [--tolerant] [--measure] FILE

One line is printed per violated invariant (`E CODE location: description`),
the exit status is the number of violations (capped at 100), 0 for a clean
file. A level includes the levels below it:

* `ndb` header, allocation pages, density list, node and block BTrees, blocks,
  data trees, subnode trees, reference counts
* `ltp` heaps, BTrees on heaps, property contexts, table contexts
* `msg` message store, folders, messages, attachments, recipients

[MS-PST] does not state everything that Outlook demands of a file. What the
Inbox Repair Tool of Outlook (SCANPST) reports as an error although [MS-PST]
allows it is a violation here as well:

* `K.XBLOCK-FILL` (ndb): every block of a data tree but the last one holds
  8176 bytes and every XBLOCK below an XXBLOCK but the last one 1021 entries
  (SCANPST: "Middle page not full"). For a heap this means that every page
  but the last one is filled with zeros behind its HNPAGEMAP; only a last
  page with such bytes, or bytes that are not zero, are `HN.PAGE-SLACK` (ltp).
* `H.FMAP-LOW`, `P.FMAP-LOW` (ndb): no byte of the FMap, rgbFM of the header
  for the first 128 AMaps and the FMap pages for the others, is below the
  longest run of free slots of its AMap, counted up to 255 (SCANPST: "AMap
  page <@17408> has csFree of 254, but should have 255"). A byte that is too
  high is accepted, 0xFF included; that the bytes are 0xFF in the header
  and the run in a page is `H.FMAP-CONTENT` and `P.FMAP-CONTENT`. SCANPST
  reports two more values of the header that files of Outlook get wrong:
  cbAMapFree (`H.AMAP-FREE`, "Computed cbAMapFree of ..., but header has
  ...") and a counter of rgnid that is below the NID of a subnode
  (`H.NID-COUNTER-SUBNODE`, "Header NID high-water mark has incorrect
  value").
* `HN.FREE-MISMATCH` (ltp): cFree of the HNPAGEMAP of a heap page is the
  number of allocations of 0 bytes of that page, the freed ones (SCANPST:
  "HN (nid=...) free alloc count doesn't match (computed=2, expected=0)",
  computed being the allocations of 0 bytes and expected cFree; it then
  takes the heap for damaged and, for a table, reports every column as
  missing). A new file has neither (`HN.FREE-COUNT`, `HN.ALLOC-EMPTY`).
* `NODE.OUTLOOK-MISSING`, `NODE.OUTLOOK-COLUMNS`, `NODE.ITEM-MAP`,
  `NODE.ITEM-MAP-ENTRY` (msg): the nodes beyond [MS-PST] 2.7.1 that Outlook
  creates in every message store: the receive folder table 0x62b, the
  outgoing queue table 0x64c, the table templates 0x6b6, 0x6d7 and 0x6f8, the
  item identifier map 0xc01 (a heap with client signature 0x9c and a BTree
  on heap from the 16-byte values of property 0x0e30 to NIDs; "HMP" in the
  log of SCANPST) and the update queue 0xec1 (SCANPST: "Receive folder table
  missing", "Missing the outgoing queue", "Missing template", "HMP not
  found", "Search folder (nid=EC1) missing update queue").
* `STORE.RECEIVE-FOLDER` (msg): every row of the receive folder table has
  a message class and names a folder, and one row is that of the empty
  message class (SCANPST: "Receive folder table row (0), missing message
  class", "Receive folder table missing default message class"). A message
  class consists of characters from 0x20 to 0x7e and has no period at its
  start or end and no two periods in a row ([MS-OXCSTOR] 2.2.1.2.1.1;
  SCANPST: "Receive folder table row (3), bad message class (...)").
* `NODE.TEMPLATE-COLUMNS`, `FOLDER.TABLE-COLUMNS`, `RECIPIENT.COLUMNS`,
  `ATTACHMENT.COLUMNS` (msg): a table has the columns of its template as
  Outlook writes it, with the types of that template (SCANPST: "TC
  (nid=...) missing required column (...)"). These are the columns of
  [MS-PST] 2.4.4.4.1, 2.4.4.5.1, 2.4.4.6.1, 2.4.8.6.2.1, 2.4.6.1.1 and
  2.4.5.3.1 with PidTagReplItemid as PtypBinary (0x0e300102) and
  PidTagContainerClass as PtypString, and three columns that [MS-PST] does
  not list: 0x30130102 of the contents table, 0x682f001f of the associated
  contents table and 0x0058000b of the search contents table. SCANPST
  demands all of them but the row id and the row version, and of an
  associated contents table not 0x0e070003 and 0x0e170003 either; it prints
  the whole list for a table whose TCINFO it rejects ("TCINFO (nid=...)
  invalid type for tag"). The contents table of a search folder is checked
  like the tables of a folder.
* `FOLDER.SEARCH-NODES` (msg): a search folder has a search update queue, a
  search criteria object and a search contents table (NID types 0x06, 0x07
  and 0x10 with the nidIndex of the folder, [MS-PST] 2.4.8.6; SCANPST:
  "Search folder (nid=2226) missing update queue", "Search folder (nid=2227)
  missing criteria object"; a missing table it adds without a message, and
  it then scans the file again as after every repair).
* `NODE.SEARCH-ACTIVITY-LIST-MISSING` (msg): the search activity list names
  every search folder of the file ([MS-PST] 2.4.8.4.1; SCANPST: "SAL
  missing entry (nid=2223)"), unless a SUDT_SRCH_ADD for the folder is
  still queued in node 0x1e1 or 0xec1, which is how Outlook leaves a file
  it has just created.
* `FOLDER.STRING-LENGTH` (msg): the display name and the container class of a
  folder have at most 1023 characters (SCANPST: "Hierarchy Table for ..., row
  doesn't match sub-object" for a longer one).
* `MESSAGE.SIZE` (msg): PidTagMessageSize of a message, embedded messages
  included, is the size of the data of its node and of the data of all its
  subnodes, at any depth: property context, recipient and attachment table,
  attachments, values kept in subnodes; of a size of 4 GiB and more the
  lower 32 bits. That is the value Outlook stores for the sizes that were
  seen. SCANPST computes the size the same way, as a 32-bit value, and
  reports a message whose PidTagMessageSize is more than 10 percent off as
  "Contents Table for ..., row doesn't match sub-object", an embedded
  message as "has sub-object (tag=3701000D) with invalid size
  (computed=..., actual=...)".
* `MESSAGE.CONVERSATION-ID` (msg): PidTagConversationId (0x3013) is a value
  of the row of a message in the contents table only, no message of Outlook
  has the property. A cell 0x30130102 that is set holds what Outlook computes
  ([MS-PST] 5.4): bytes 6 to 21 of PidTagConversationIndex if
  PidTagConversationIndexTracking is true and the index has at least 22
  bytes and starts with 0x01, otherwise the MD5 of the upper-cased UTF-16
  PidTagConversationTopic of at most 255 characters; a message without
  either has no value, a row without the cell is accepted (Outlook fills it
  in). The upper case is that of Windows, not that of Unicode: the micro
  sign, the sharp s, the dotless i and the final sigma stay as they are. It
  was determined with SCANPST for the characters listed in
  `msg._upper_case_of_outlook`; a topic with another character is not judged.
  SCANPST checks the cell in its second scan only, which it runs after any
  repair, and then drops the contents table ("Row matrix ... cell failed
  addref (tag=30130102)", "TC ... missing required column", "Adding message
  ... back").
* `NODE.STRING8` (msg): a property of the type PtypString8 (0x001e) or
  PtypMultipleString8 (0x101e). A Unicode file stores all strings in Unicode
  ([MS-PST] 2.5); none of the files of Outlook that were examined has such a
  property.
* `MESSAGE.DISPLAY-NAMES` (msg): PidTagDisplayTo, PidTagDisplayCc and
  PidTagDisplayBcc of a message, embedded messages included, are the display
  names of its recipients of type 1, 2 and 3 in the order of the recipient
  table, joined with "; ". The type is the lower 2 bits of
  PidTagRecipientType, the other bits are flags such as MAPI_P1 (0x10000000)
  and MAPI_SUBMITTED (0x80000000). A message without such a recipient has no
  such property, or an empty one. That is what Outlook stores, PidTagDisplayBcc
  included, although [MS-PST] 2.5.2.3 says that it is not stored. SCANPST
  collects these names itself, stops at the first display name of more than
  8176 bytes (the data of one block), whatever the type of that recipient,
  and determines the size of the message with its strings in place of the
  stored ones: a message without PidTagDisplayBcc for its recipients of type
  3, with strings that were cut or with other strings is reported as
  "Contents Table for ..., row doesn't match sub-object" as soon as its
  PidTagMessageSize is more than 10 percent off.
* `RECIPIENT.DISPLAY-NAME` (msg): every row of a recipient table has a cell
  for PidTagDisplayName, which can be empty. SCANPST determines another size
  for a message with a row without the cell and reports it like a message
  with other display names.
* `MESSAGE.SUBMIT-FLAG` (msg): PidTagMessageFlags of a message does not have
  mfSubmit (0x04), the flag of a message that waits to be sent (SCANPST:
  "Message flags shouldn't have MSGFLAG_SUBMIT").
* `MESSAGE.ROW-CELL-COPY`, `ATTACHMENT.ROW-CELL-COPY`,
  `FOLDER.HIERARCHY-CELL-COPY` (msg): a value of 2048 bytes or more that is
  a column of the contents, associated contents, attachment or hierarchy
  table is stored once: in a subnode of the object, and the cell of the row
  is a subnode of the table that refers to the same data block, whose
  reference count is 3 ([MS-PST] 2.2.2.7.7.1). Outlook stores such values
  this way (and keeps every value of more than about 1020 bytes in a
  subnode). SCANPST reports a row with a copy of such a value, also a
  shortened or an empty one, as "Contents Table for ..., row doesn't match
  sub-object" ("Associated Contents Table", "Attachment table"); it does so
  for the message class, subject, sender name, conversation topic and
  conversation index of a message, the columns of the associated contents
  table and the file name of an attachment, not for PidTagDisplayTo and
  PidTagDisplayCc. `PC.VALUE-SUBNODE-SMALL` and `TC.CELL-SUBNODE-SMALL`
  (ltp) therefore accept a value in a subnode from 2048 bytes on.
* `FOLDER.VIEW-COLUMNS` (msg): a contents table with rows has a column for
  the named properties PidLidSideEffects and PidLidHeaderItem (PSETID_Common
  0x8510 and 0x8578, PtypInteger32), which Outlook's object model reads of
  every message of a folder. Outlook adds the columns a view or a client
  asks for to a contents table that lacks them and writes all rows of the
  table again to do so: the contents table of a folder it has shown has
  59 columns (those of the template of [MS-PST] 2.4.4.5.1 and 31 more), and
  every contents table of a folder Outlook has listed has these two (a
  folder it has only filled keeps the columns it was created with, hence
  the tolerance). With the columns of the template only, the first
  access to the folder costs a copy of the whole table, and Outlook fails to
  count or list the folder (Items.Count of the object model) if the file
  cannot take the new rows, for instance at the size limit of the file.
* `MESSAGE.BODY-PREFIX` (msg): a message, embedded messages included, with
  a PidTagBody of type PtypString has property 0x6619001f, the first 255
  characters of the body (254 if the 255th is the first half of a surrogate
  pair); a message without such a body has no such property. Outlook stores
  it with every message and shows it as the preview of the message list.
  SCANPST reports the row of a message that has such a body and no cell
  0x6619001f, if the contents table has that column, as "Contents Table for
  ..., row doesn't match sub-object"; it does not compare the text.
* `ATTACHMENT.SIZE` (msg): PidTagAttachSize is the sum of the sizes of the
  values of the attachment as Outlook stores it: its own 4 bytes included,
  and ulSize of an object value ([MS-PST] 2.3.3.5) in place of its 8 bytes;
  of a sum of 4 GiB and more the lower 32 bits, which is the value SCANPST
  computes: it reports 0x7fffffff for an attachment of 2 GiB and more
  (SCANPST: "Attachment (nid=...) missing or invalid PR_ATTACH_SIZE" and
  "Attachment table for ..., row doesn't match sub-object").
* `ATTACHMENT.OBJECT-TYPE`, `ATTACHMENT.OBJECT-SIZE` (msg): the data of an
  object that is no message (PidTagAttachMethod 6) is a subnode of NID type
  0x09, a type [MS-PST] 2.2.2.1 does not list, and ulSize is the size of its
  data (SCANPST: "has sub-object (tag=3701000D) with invalid NIDType" for
  every other type but that of a message).
* `PC.VALUE-TYPE-REJECTED`, `TC.COLUMN-TYPE-REJECTED` (ltp): no property has
  type 0x00fb, 0x00fd or 0x00fe (SCANPST: "PC ... invalid HNID (FFFFFFFF)")
  or 0x000a (an error is no value and Outlook stores none: SCANPST repairs a
  folder or a message that has one without a message in its log and scans
  the file again, and does not count it in the size of an attachment:
  "Attachment (nid=...) missing or invalid PR_ATTACH_SIZE"), and no column
  has one of these types ("TCINFO ... invalid type for tag") or 0x0004
  (SCANPST takes the cells for HNIDs: "cell failed addref").
* `PC.VALUE-MULTI-EMPTY`, `TC.CELL-MULTI-EMPTY` (ltp): a multi-valued
  property with variable size items (0x101e, 0x101f, 0x1102) without items is
  a value with ulCount 0, not HNID 0 (SCANPST: "invalid HNID (0)", "cell
  failed HNID validation").
* `TC.ROW-COUNT` (ltp): a table has at most 65535 rows. SCANPST counts the
  records of a RowIndex in 16 bits ("Row matrix (nidTC=808E, hnidRM=3F) bad
  row count (cRow=65536, cRowBTH=0)", the number of rows modulo 65536),
  drops such a table, adds every message of the folder back and reports the
  table it has written itself the same way in its next scan. Outlook lists
  and opens all items of such a folder, so that this is a tolerance: a
  writer can only keep a folder below 65536 messages.

SCANPST does not report an object with property 0x0e30 that the item
identifier map lacks, or a record of the map with another identifier: this
is not checked. Files of Outlook have a record for every such object.

What SCANPST reports and the codes that find the same fault ("consequence"
is a line that follows from another one of the same scan):

| Message of SCANPST | Codes |
|---|---|
| AMap page <@...> has csFree of ..., but should have ... | `H.FMAP-LOW`, `P.FMAP-LOW` |
| Computed cbAMapFree of ..., but header has ... | `H.AMAP-FREE` |
| Header NID high-water mark has incorrect value | `H.NID-COUNTER`, `H.NID-COUNTER-SUBNODE` |
| Couldn't find BBT entry in the RBT (...) | `B.UNREFERENCED`, `B.ORPHAN` |
| Invalid block (...): XBLOCK has invalid cbTotal | `K.XBLOCK-FILL`, `K.XBLOCK-TOTAL` |
| Invalid node (...): Block size does not match parent's. Middle page not full | `K.XBLOCK-FILL` |
| HN (nid=...) bad signature (bSig=..., bClientSig=...) | `HN.SIGNATURE`, `HN.CLIENT-SIGNATURE` |
| HN (nid=...) free alloc count doesn't match (computed=..., expected=...) | `HN.FREE-MISMATCH` |
| PC (nid=..., prop=...) invalid HNID (FFFFFFFF) | `PC.VALUE-TYPE-REJECTED` |
| PC (nid=..., prop=...) invalid HNID (0) | `PC.VALUE-MULTI-EMPTY` |
| TCINFO (nid=...) invalid type for tag (...) | `TC.COLUMN-TYPE-REJECTED` |
| Row matrix (...) row (...) cell failed addref (tag=...) | `TC.COLUMN-TYPE-REJECTED`; in the second scan, for tag 30130102: `MESSAGE.CONVERSATION-ID` |
| Row matrix (...) row (...) cell failed HNID validation (hnid=0) | `TC.CELL-MULTI-EMPTY` |
| Row matrix (...) bad row count (cRow=..., cRowBTH=...) | `TC.ROW-COUNT` |
| TC (nid=...) missing required column (...) | `NODE.TEMPLATE-COLUMNS`, `NODE.OUTLOOK-COLUMNS`, `FOLDER.TABLE-COLUMNS`, `RECIPIENT.COLUMNS`, `ATTACHMENT.COLUMNS`, `STORE.RECEIVE-FOLDER`; consequence of a line about the heap (HN), the TCINFO or the row matrix of the same table |
| Missing the outgoing queue; Missing template (nid=...); HMP not found - creating; Search folder (nid=EC1) missing update queue; Receive folder table missing | `NODE.OUTLOOK-MISSING` |
| Receive folder table missing default message class; Receive folder table row (...), missing message class; Receive folder table row (...), bad message class (...); Receive folder table row (...) bad, removing | `STORE.RECEIVE-FOLDER` |
| Search folder (nid=...) missing update queue; ... missing criteria object | `FOLDER.SEARCH-NODES` |
| SAL missing entry (nid=...) | `NODE.SEARCH-ACTIVITY-LIST-MISSING` |
| Folder ("...", nid=...): Missing PR_SUBFOLDERS, PR_CONTENT_COUNT, PR_CONTENT_UNREAD | `FOLDER.PROPERTY-MISSING` |
| Folder ("...", nid=...): Invalid PR_CONTENT_COUNT, PR_CONTENT_UNREAD, PR_SUBFOLDERS (computed=..., actual=...) | `FOLDER.CONTENT-COUNT`, `FOLDER.UNREAD-COUNT`, `FOLDER.SUBFOLDERS`; consequence of a table that SCANPST has dropped |
| Hierarchy Table for ..., row doesn't match sub-object | `FOLDER.STRING-LENGTH`, `FOLDER.HIERARCHY-CELL`, `FOLDER.HIERARCHY-CELL-COPY` |
| Contents Table for ..., row doesn't match sub-object; Associated Contents Table for ... | `MESSAGE.SIZE`, `MESSAGE.DISPLAY-NAMES`, `RECIPIENT.DISPLAY-NAME`, `MESSAGE.BODY-PREFIX`, `MESSAGE.ROW-CELL`, `MESSAGE.ROW-CELL-COPY`, `MESSAGE.ROW-SIZE`; consequence of a line about an attachment or about the flags of the message |
| Message (nid=...): Missing PR_MESSAGE_CLASS, PR_MESSAGE_FLAGS, PR_SEARCH_KEY, PR_CREATION_TIME | `MESSAGE.PROPERTY-MISSING`, `MESSAGE.PROPERTY-TYPE` |
| Message flags shouldn't have MSGFLAG_SUBMIT | `MESSAGE.SUBMIT-FLAG` |
| Attachment (nid=...) missing or invalid PR_ATTACH_SIZE | `ATTACHMENT.SIZE`, `ATTACHMENT.PROPERTY-MISSING`, `PC.VALUE-TYPE-REJECTED`; consequence of an object the size of which SCANPST does not take |
| Attachment table for ..., row doesn't match sub-object | `ATTACHMENT.SIZE`, `ATTACHMENT.ROW-CELL`, `ATTACHMENT.ROW-CELL-COPY` |
| Object (nid=...) has sub-object (tag=3701000D) with invalid size (computed=..., actual=...) | `MESSAGE.SIZE`, `ATTACHMENT.OBJECT-SIZE` |
| Object (nid=...) has sub-object (tag=3701000D) with invalid NIDType (...) | `ATTACHMENT.OBJECT-TYPE` |
| Adding message (nid=...) back to the database; Adding folder (nid=...) back to the database; Adding attachment (nid=...) back to message (nid=...) | `FOLDER.CONTENTS-ROW-MISSING`, `FOLDER.HIERARCHY-ROW-MISSING`, `ATTACHMENT.ROW-MISSING`; consequence of a table that SCANPST has dropped |

An "AMap page" line in the second scan of a file is about the AMap page
that the repair of SCANPST has appended, also for files of Outlook.

A file is judged as a newly written file. Use `--tolerant` for files written
by Outlook or other products: the deviations they are known to leave behind
are then reported as warnings (`W CODE ...`). `pstcheck.py --help` lists all
options, `--list-levels` the levels that are implemented.

Exit statuses above 100 say nothing about the file: 124 the requested level
is not implemented, 125 wrong arguments (including an `--allow` code that is
not one of the tolerances of `--list-tolerances`) or an unreadable file, 126
the check itself failed.

The write tests call pstcheck when the environment variable
`PFF_TEST_PSTCHECK` contains the path of `pstcheck.py` and `python3` is
available; otherwise that step is skipped. Every exit status of pstcheck
other than 0 fails the test, 124 and 126 included. `make check-pstcheck` in
the tests directory runs the tests of pstcheck itself and the library tests
with the validator.

The `ltp` level takes what a node holds from the type of its NID: property
contexts (folders, messages, attachments, search criteria, nodes 0x21 and
0x61) and table contexts (hierarchy, contents, attachment, recipient, receive
folder tables and so on), also as subnodes at any depth. Nodes of types that
[MS-PST] does not describe are checked if their data is a heap with a
property or table context: by its signatures or, so that a wrong signature
does not hide the node, by the structure of its page map and user root. The
codes of the level start with `HN.` (heap on node: headers, page maps, fill
levels, allocations), `BTH.` (BTree on heap), `PC.` (values of a property
context by type), `TC.` (TCINFO, columns, RowIndex, row matrix, cells) and
`LTP.` (the node itself). `--measure` adds the number of contexts, rows and
heap pages and how many fill levels are up to date.

The `msg` level reads the property and table contexts with a reader of its
own and judges what they say ([MS-PST] 2.4 to 2.7). Its codes start with
`NODE.` (the nodes of [MS-PST] 2.7.1, the template tables), `STORE.` (message
store, PidTagValidFolderMask, receive folder table), `EID.` (entry ids that
name objects of this file: in the message store and the special folder ids
of any folder), `NAME.` (name-to-id map: streams, hash buckets, and that
every property id from 0x8000 in any property context or table column has an
entry), `FOLDER.` (the four nodes of a folder, the folder tree, hierarchy
and contents table rows against the folders and messages that exist, cells
against the values of the object, PidTagContentCount,
PidTagContentUnreadCount, PidTagSubfolders), `MESSAGE.` (mandatory
properties, contents table cells against the message, mfHasAttach, mfFAI,
form of PidTagSubject), `RECIPIENT.` and `ATTACHMENT.` (tables against the
attachment subnodes and their values, embedded messages at any depth).
`--measure` adds the number of folders, messages, attachments, embedded
messages, recipients and named properties, and the numbers that a reader
finds that walks down from the root folder or from the IPM subtree.

Self tests: `python3 test_ndb.py`, `python3 test_ltp.py`,
`python3 test_msg.py` (one file per level). With `PSTCHECK_SAMPLE_FILES` set
to a list of files written by Outlook or other products, the tests check
that these files have no violations in tolerant mode.

pstcheck does not replace opening a written file with Outlook, checking it
with SCANPST or importing it into Exchange.
