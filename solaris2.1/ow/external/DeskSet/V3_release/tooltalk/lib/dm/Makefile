#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = lib/dm

IN_LIB = LIB

include Makefile.conf

SOURCE_FILES = $(DM_SOURCE_FILES)

$(DM_UTIL_FILES:.cc=.o) := OPT += -O $(PG) $(INLINE_WARNING)

all:: dm.a $$($$(TT_SHARED)PICLIB)

dm.a: $$(OBJECT_FILES)
	$(MAKELIB)

release:: release-source

TEST_PROGS = $(DM_TEST_SOURCES:.cc=)

include $(TT_DIR)/Makefile.master

utest: dm.a $(TEST_PROGS)

$(TEST_PROGS) : $$@.cc $$(TT_LIBS)
	$(LINK.cc) -o $@ $@.cc $(TT_LIBS) $(NETISAM_LIB)

clean::
	$(RM) dm.a

space::
	$(RM) dm.a
