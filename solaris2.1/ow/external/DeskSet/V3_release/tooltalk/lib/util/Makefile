#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = lib/util

IN_LIB = LIB

include Makefile.conf

SOURCE_FILES = $(UTIL_SOURCE_FILES)

OTHER_SOURCE_FILES = $(TEST_SOURCES)

#
# compile utilities -O to save on symbol space and dbx time
#
OPT=-O $(PG) $(INLINE_WARNING)

OWV2_I18N_DEFINES =  -DNO_I18N
tt_gettext.o := DEFINES += $($(OWV2)_I18N_DEFINES)
tt_string.o := MODE=-O4
pic/tt_string.o := MODE=-O4
all:: util.a $$($$(TT_SHARED)PICLIB)

util.a: $$(OBJECT_FILES)
	$(MAKELIB)

release:: release-source

TEST_PROGS = $(TEST_SOURCES:.cc=)

utest: $(TEST_PROGS)

$(TEST_PROGS) : $$(LDLIBS) $$@.cc
	$(LINK.cc) -o $@ $@.cc $(LDLIBS)


include $(TT_DIR)/Makefile.master

.INIT::	${TT_DIR}/lib/api/c/tt_c.h \
	${TT_DIR}/lib/mp/mp_rpc_implement.h \
	${TT_DIR}/lib/mp/mp_mp.h \
	${TT_DIR}/lib/dm/dm_oid_utils.h \
	${TT_DIR}/lib/mp/mp_global.h \
	${TT_DIR}/lib/mp/mp_session_utils.h \
	${TT_DIR}/lib/mp/mp_file_utils.h \
	${TT_DIR}/lib/mp/mp_procid.h \
	${TT_DIR}/lib/mp/mp_procid_utils.h \
	${TT_DIR}/lib/mp/mp_pattern_utils.h \
	${TT_DIR}/lib/mp/mp_node_utils.h \
	${TT_DIR}/lib/mp/mp_ptype_utils.h \
	${TT_DIR}/lib/mp/mp_otype_utils.h \
	${TT_DIR}/lib/mp/mp_signature_utils.h \
	${TT_DIR}/lib/mp/mp_xdr_functions.h \
	${TT_DIR}/lib/dm/dm_enums.h \
	${TT_DIR}/lib/mp/mp_stream_socket_utils.h \
	${TT_DIR}/lib/mp/mp_message_utils.h \
	${TT_DIR}/lib/mp/mp_xdr_functions.h

clean::
	$(RM) util.a $(TEST_PROGS)

space::
	$(RM) util.a $(TEST_PROGS)
