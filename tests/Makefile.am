AUTOMAKE_OPTIONS = subdir-objects

AM_CPPFLAGS = \
	-I../include -I$(top_srcdir)/include \
	-I../common -I$(top_srcdir)/common \
	@LIBCERROR_CPPFLAGS@ \
	@LIBCTHREADS_CPPFLAGS@ \
	@LIBCDATA_CPPFLAGS@ \
	@LIBCLOCALE_CPPFLAGS@ \
	@LIBCNOTIFY_CPPFLAGS@ \
	@LIBCSPLIT_CPPFLAGS@ \
	@LIBUNA_CPPFLAGS@ \
	@LIBCFILE_CPPFLAGS@ \
	@LIBCPATH_CPPFLAGS@ \
	@LIBBFIO_CPPFLAGS@ \
	@LIBFCACHE_CPPFLAGS@ \
	@LIBFDATA_CPPFLAGS@ \
	@LIBFDATETIME_CPPFLAGS@ \
	@LIBFGUID_CPPFLAGS@ \
	@LIBFWNT_CPPFLAGS@ \
	@LIBFMAPI_CPPFLAGS@ \
	@ZLIB_CPPFLAGS@ \
	@PTHREAD_CPPFLAGS@ \
	@LIBPFF_DLL_IMPORT@

BUILT_SOURCES = package.m4

check_AUTOTESTS = \
	test_library \
	test_manpages \
	test_tools

if HAVE_PYTHON_TESTS
check_AUTOTESTS += test_python_module
endif

check_SCRIPTS = \
	pypff_test_attachment.py \
	pypff_test_file.py \
	pypff_test_folder.py \
	pypff_test_item.py \
	pypff_test_message.py \
	pypff_test_recipients.py \
	pypff_test_record_entry.py \
	pypff_test_record_set.py \
	pypff_test_support.py

check_PROGRAMS = \
	pff_test_allocation_table \
	pff_test_attached_file_io_handle \
	pff_test_attachment \
	pff_test_bit_stream \
	pff_test_block_descriptor \
	pff_test_block_tree \
	pff_test_block_tree_node \
	pff_test_checksum \
	pff_test_column_definition \
	pff_test_compression \
	pff_test_data_array \
	pff_test_data_array_entry \
	pff_test_data_block \
	pff_test_deflate \
	pff_test_descriptors_index \
	pff_test_encryption \
	pff_test_error \
	pff_test_file \
	pff_test_file_header \
	pff_test_folder \
	pff_test_free_map \
	pff_test_huffman_tree \
	pff_test_index \
	pff_test_index_node \
	pff_test_index_value \
	pff_test_io_handle \
	pff_test_item \
	pff_test_item_descriptor \
	pff_test_item_tree \
	pff_test_item_values \
	pff_test_local_descriptor_value \
	pff_test_local_descriptors \
	pff_test_local_descriptors_node \
	pff_test_local_descriptors_tree \
	pff_test_mapi_value \
	pff_test_message \
	pff_test_multi_value \
	pff_test_name_to_id_map_entry \
	pff_test_notify \
	pff_test_offsets_index \
	pff_test_read_items \
	pff_test_record_entry \
	pff_test_record_set \
	pff_test_reference_descriptor \
	pff_test_support \
	pff_test_table \
	pff_test_table_block_index \
	pff_test_table_header \
	pff_test_table_index_value \
	pff_test_tools_info_handle \
	pff_test_tools_output \
	pff_test_tools_signal \
	pff_test_value_type \
	pff_test_write_allocation_maps \
	pff_test_write_allocator \
	pff_test_write_api \
	pff_test_write_attachment \
	pff_test_write_block_index \
	pff_test_write_bth \
	pff_test_write_columns \
	pff_test_write_data_tree \
	pff_test_write_file \
	pff_test_write_file_header \
	pff_test_write_heap \
	pff_test_write_index_tree \
	pff_test_write_io \
	pff_test_write_message \
	pff_test_write_name_to_id_map \
	pff_test_write_ndb \
	pff_test_write_ndb_file \
	pff_test_write_node_index \
	pff_test_write_property_context \
	pff_test_write_property_set \
	pff_test_write_read \
	pff_test_write_stress \
	pff_test_write_sub_node_tree \
	pff_test_write_table_context \
	pff_test_write_trailer \
	pff_test_write_transaction \
	pff_test_write_value \
	pff_test_write_variants

pff_test_allocation_table_SOURCES = \
	pff_test_allocation_table.c \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_allocation_table_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_attached_file_io_handle_SOURCES = \
	pff_test_attached_file_io_handle.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_attached_file_io_handle_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_attachment_SOURCES = \
	pff_test_attachment.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_attachment_LDADD = \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_bit_stream_SOURCES = \
	pff_test_bit_stream.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_bit_stream_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_block_descriptor_SOURCES = \
	pff_test_block_descriptor.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_block_descriptor_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_block_tree_SOURCES = \
	pff_test_block_tree.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_block_tree_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_block_tree_node_SOURCES = \
	pff_test_block_tree_node.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_block_tree_node_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_checksum_SOURCES = \
	pff_test_checksum.c \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_checksum_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_column_definition_SOURCES = \
	pff_test_column_definition.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_column_definition_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_compression_SOURCES = \
	pff_test_compression.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_compression_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_data_array_SOURCES = \
	pff_test_data_array.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_data_array_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_data_array_entry_SOURCES = \
	pff_test_data_array_entry.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_data_array_entry_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_data_block_SOURCES = \
	pff_test_data_block.c \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_data_block_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_deflate_SOURCES = \
	pff_test_deflate.c \
	pff_test_libcerror.h \
	pff_test_libcnotify.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_deflate_LDADD = \
	@LIBCNOTIFY_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_descriptors_index_SOURCES = \
	pff_test_descriptors_index.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_descriptors_index_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_encryption_SOURCES = \
	pff_test_encryption.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_encryption_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_error_SOURCES = \
	pff_test_error.c \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_error_LDADD = \
	../libpff/libwpff.la

pff_test_file_SOURCES = \
	pff_test_file.c \
	pff_test_functions.c pff_test_functions.h \
	pff_test_getopt.c pff_test_getopt.h \
	pff_test_libcerror.h \
	pff_test_libclocale.h \
	pff_test_libcnotify.h \
	pff_test_libpff.h \
	pff_test_libuna.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_file_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCTHREADS_LIBADD@ \
	@LIBCERROR_LIBADD@ \
	@PTHREAD_LIBADD@

pff_test_file_header_SOURCES = \
	pff_test_file_header.c \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_file_header_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_folder_SOURCES = \
	pff_test_folder.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h

pff_test_folder_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_free_map_SOURCES = \
	pff_test_free_map.c \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_free_map_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_huffman_tree_SOURCES = \
	pff_test_huffman_tree.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_huffman_tree_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_index_SOURCES = \
	pff_test_index.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_index_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_index_node_SOURCES = \
	pff_test_index_node.c \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_index_node_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_index_value_SOURCES = \
	pff_test_index_value.c \
	pff_test_libcerror.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_index_value_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_io_handle_SOURCES = \
	pff_test_io_handle.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_io_handle_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_item_SOURCES = \
	pff_test_item.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_item_LDADD = \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_item_descriptor_SOURCES = \
	pff_test_item_descriptor.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_item_descriptor_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_item_tree_SOURCES = \
	pff_test_item_tree.c \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_item_tree_LDADD = \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_item_values_SOURCES = \
	pff_test_item_values.c \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_item_values_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_local_descriptor_value_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_local_descriptor_value.c \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_local_descriptor_value_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_local_descriptors_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_local_descriptors.c \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_local_descriptors_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_local_descriptors_node_SOURCES = \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_local_descriptors_node.c \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_local_descriptors_node_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_local_descriptors_tree_SOURCES = \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_local_descriptors_tree.c \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h

pff_test_local_descriptors_tree_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_mapi_value_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_mapi_value.c \
	pff_test_unused.h

pff_test_mapi_value_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_message_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_message.c \
	pff_test_unused.h

pff_test_message_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_multi_value_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_multi_value.c \
	pff_test_unused.h

pff_test_multi_value_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_name_to_id_map_entry_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.h \
	pff_test_name_to_id_map_entry.c \
	pff_test_unused.h

pff_test_name_to_id_map_entry_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_notify_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_notify.c \
	pff_test_unused.h

pff_test_notify_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_offsets_index_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_offsets_index.c \
	pff_test_unused.h

pff_test_offsets_index_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_read_items_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_read_items.c

pff_test_read_items_LDADD = \
	../libpff/libwpff.la \
	@LIBCLOCALE_LIBADD@ \
	@LIBCERROR_LIBADD@

pff_test_record_entry_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_record_entry.c \
	pff_test_unused.h

pff_test_record_entry_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_record_set_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_record_set.c \
	pff_test_unused.h

pff_test_record_set_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_reference_descriptor_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_reference_descriptor.c \
	pff_test_unused.h

pff_test_reference_descriptor_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_support_SOURCES = \
	pff_test_getopt.c pff_test_getopt.h \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libclocale.h \
	pff_test_libcnotify.h \
	pff_test_libpff.h \
	pff_test_libuna.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_support.c \
	pff_test_unused.h

pff_test_support_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_table_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_table.c \
	pff_test_unused.h

pff_test_table_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_table_block_index_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_table_block_index.c \
	pff_test_unused.h

pff_test_table_block_index_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_table_header_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_table_header.c \
	pff_test_unused.h

pff_test_table_header_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_table_index_value_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_table_index_value.c \
	pff_test_unused.h

pff_test_table_index_value_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_tools_info_handle_SOURCES = \
	../pfftools/info_handle.c ../pfftools/info_handle.h \
	pff_test_libcerror.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_tools_info_handle.c \
	pff_test_unused.h

pff_test_tools_info_handle_LDADD = \
	@LIBFDATETIME_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_tools_output_SOURCES = \
	../pfftools/pfftools_output.c ../pfftools/pfftools_output.h \
	pff_test_libcerror.h \
	pff_test_macros.h \
	pff_test_tools_output.c \
	pff_test_unused.h

pff_test_tools_output_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@ \
	@LIBINTL@

pff_test_tools_signal_SOURCES = \
	../pfftools/pfftools_signal.c ../pfftools/pfftools_signal.h \
	pff_test_libcerror.h \
	pff_test_macros.h \
	pff_test_tools_signal.c \
	pff_test_unused.h

pff_test_tools_signal_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_value_type_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_value_type.c

pff_test_value_type_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_allocation_maps_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_allocation_maps.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_allocation_maps_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_allocator_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_allocator.c

pff_test_write_allocator_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_api_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_api.c \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_api_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_attachment_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_attachment.c \
	pff_test_write_functions.c pff_test_write_functions.h

pff_test_write_attachment_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_block_index_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_block_index.c

pff_test_write_block_index_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_bth_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_bth.c \
	pff_test_write_ltp.c pff_test_write_ltp.h \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_bth_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_columns_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_columns.c

pff_test_write_columns_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_data_tree_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_data_tree.c \
	pff_test_write_offsets_index.c pff_test_write_offsets_index.h \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_data_tree_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_file_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_file.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_file_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_file_header_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_file_header.c

pff_test_write_file_header_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_heap_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_heap.c \
	pff_test_write_ltp.c pff_test_write_ltp.h \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_heap_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_index_tree_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_index_tree.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_index_tree_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_io_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_io.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_io_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_message_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_message.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_message_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_name_to_id_map_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_ltp.c pff_test_write_ltp.h \
	pff_test_write_name_to_id_map.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_name_to_id_map_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_ndb_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_ndb.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_ndb_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_ndb_file_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_ndb_file.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_ndb_file_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_node_index_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_node_index.c

pff_test_write_node_index_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_property_context_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_ltp.c pff_test_write_ltp.h \
	pff_test_write_property_context.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_property_context_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_property_set_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_ltp.c pff_test_write_ltp.h \
	pff_test_write_property_set.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_property_set_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_read_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_read.c

pff_test_write_read_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_stress_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_stress.c

pff_test_write_stress_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_sub_node_tree_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_sub_node_tree.c \
	pff_test_write_offsets_index.c pff_test_write_offsets_index.h \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_sub_node_tree_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_table_context_SOURCES = \
	pff_test_libbfio.h \
	pff_test_libcdata.h \
	pff_test_libcerror.h \
	pff_test_libfcache.h \
	pff_test_libfdata.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_ltp.c pff_test_write_ltp.h \
	pff_test_write_table_context.c \
	pff_test_write_sparse_io.c pff_test_write_sparse_io.h

pff_test_write_table_context_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_trailer_SOURCES = \
	pff_test_functions.c pff_test_functions.h \
	pff_test_libbfio.h \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_trailer.c

pff_test_write_trailer_LDADD = \
	@LIBBFIO_LIBADD@ \
	@LIBCPATH_LIBADD@ \
	@LIBCFILE_LIBADD@ \
	@LIBUNA_LIBADD@ \
	@LIBCSPLIT_LIBADD@ \
	@LIBCNOTIFY_LIBADD@ \
	@LIBCLOCALE_LIBADD@ \
	@LIBCDATA_LIBADD@ \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_transaction_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_transaction.c

pff_test_write_transaction_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_value_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_memory.c pff_test_memory.h \
	pff_test_unused.h \
	pff_test_write_value.c

pff_test_write_value_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

pff_test_write_variants_SOURCES = \
	pff_test_libcerror.h \
	pff_test_libpff.h \
	pff_test_macros.h \
	pff_test_unused.h \
	pff_test_write_functions.c pff_test_write_functions.h \
	pff_test_write_variants.c

pff_test_write_variants_LDADD = \
	../libpff/libwpff.la \
	@LIBCERROR_LIBADD@

AUTOM4TE = autom4te
AUTOTEST = $(AUTOM4TE) --language=autotest

SUFFIXES = .at

.at:
	$(AM_V_GEN)rm -f $@ $@.tmp; \
	$(AUTOTEST) -I '$(srcdir)' -o $@.tmp $< && \
	mv $@.tmp $@

atconfig: $(top_builddir)/config.status
	cd $(top_builddir) && $(SHELL) ./config.status tests/$@

check-build: $(check_PROGRAMS)

# Not part of the check target, since it compiles all the test sources again
check-dll-import: test_dll_import.sh
	@CC="$(CC)" NM="$(NM)" CPPFLAGS="$(DEFS) $(DEFAULT_INCLUDES) $(AM_CPPFLAGS) $(CPPFLAGS)" $(SHELL) $(srcdir)/test_dll_import.sh "$(srcdir)" . || test $$? -eq 77

# Runs the pstcheck tests and the library tests with pstcheck and the large
# folder tests enabled, requires python3
check-pstcheck: $(check_AUTOTESTS)
	python3 -m unittest discover -s "$(srcdir)/pstcheck" -p 'test_*.py'
	@fail=0; \
	for test_suite in $(check_AUTOTESTS); do \
		PFF_TEST_PSTCHECK="$(abs_srcdir)/pstcheck/pstcheck.py" PFF_TEST_WRITE_LARGE_FOLDER=1 $(AM_TESTS_ENVIRONMENT) $(SHELL) "./$$test_suite" $(TESTSUITEFLAGS) || fail=1; \
		echo ""; \
	done; \
	exit $$fail

check-local: $(check_AUTOTESTS)
	@fail=0; \
	for test_suite in $(check_AUTOTESTS); do \
		$(AM_TESTS_ENVIRONMENT) $(SHELL) "./$$test_suite" $(TESTSUITEFLAGS) || fail=1; \
		echo ""; \
	done; \
	exit $$fail

clean-local:
	for test_suite in $(check_AUTOTESTS); do \
		test ! -f "$$test_suite" || $(SHELL) "./$$test_suite" --clean; \
	done

package.m4: $(top_srcdir)/configure.ac
	$(AM_V_GEN):; \
	{ \
	  echo 'm4_define([AT_PACKAGE_NAME], [$(PACKAGE_NAME)])' ; \
	  echo 'm4_define([AT_PACKAGE_TARNAME], [$(PACKAGE_TARNAME)])' ; \
	  echo 'm4_define([AT_PACKAGE_VERSION], [$(PACKAGE_VERSION)])' ; \
	  echo 'm4_define([AT_PACKAGE_STRING], [$(PACKAGE_STRING)])' ; \
	  echo 'm4_define([AT_PACKAGE_BUGREPORT], [$(PACKAGE_BUGREPORT)])' ; \
	} > $@

test_inputs_libpff.at: generate_test_inputs.sh
	$(SHELL) $(srcdir)/generate_test_inputs.sh $(PACKAGE_NAME) libpff

test_inputs_pypff.at: generate_test_inputs.sh
	$(SHELL) $(srcdir)/generate_test_inputs.sh $(PACKAGE_NAME) pypff

test_inputs_pffexport.at: generate_test_inputs.sh
	$(SHELL) $(srcdir)/generate_test_inputs.sh $(PACKAGE_NAME) pffexport

test_inputs_pffexport_recovered.at: generate_test_inputs.sh
	$(SHELL) $(srcdir)/generate_test_inputs.sh $(PACKAGE_NAME) pffexport_recovered

test_inputs_pffinfo.at: generate_test_inputs.sh
	$(SHELL) $(srcdir)/generate_test_inputs.sh $(PACKAGE_NAME) pffinfo

test_library: \
	package.m4 \
	test_inputs_libpff.at \
	test_library.at \
	test_macros.at

test_manpages: \
	package.m4 \
	test_manpages.at

test_python_module: \
	package.m4 \
	test_inputs_pypff.at \
	test_macros.at \
	test_python_module.at

test_tools: \
	package.m4 \
	test_inputs_pffexport.at \
	test_inputs_pffexport_recovered.at \
	test_inputs_pffinfo.at \
	test_macros.at \
	test_tools.at

EXTRA_DIST = \
	$(check_SCRIPTS) \
	data/write_contents_table.1 \
	data/write_name_to_id_map.1 \
	data/write_property_context.1 \
	data/write_receive_folder_table.1 \
	data/write_table_context.1 \
	data/write_table_template.1 \
	data/write_table_template.2 \
	data/write_table_template.3 \
	data/write_table_template.4 \
	data/write_table_template.5 \
	data/write_table_template.6 \
	generate_test_inputs.sh \
	package.m4 \
	pstcheck/README.md \
	pstcheck/ltp.py \
	pstcheck/msg.py \
	pstcheck/ndb.py \
	pstcheck/pstcheck.py \
	pstcheck/test_ltp.py \
	pstcheck/test_msg.py \
	pstcheck/test_ndb.py \
	test_dll_import.sh \
	test_library.at \
	test_macros.at \
	test_manpages.at \
	test_python_module.at \
	test_tools.at

CLEANFILES = \
	$(check_AUTOTESTS) \
	*.exe \
	*.tmp \
	notify_stream.log \
	test_inputs_*.at

DISTCLEANFILES = \
	*.log \
	atconfig \
	Makefile \
	Makefile.in

