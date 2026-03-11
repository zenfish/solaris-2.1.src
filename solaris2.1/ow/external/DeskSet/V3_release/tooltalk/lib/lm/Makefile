#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = lib/lm

IN_LIB = LIB

include Makefile.conf

SOURCE_FILES = $(LM_SOURCE_FILES)

all:: lm.a $$($$(TT_SHARED)PICLIB)

lm.a: $$(OBJECT_FILES)
	$(MAKELIB)

release:: release-source

include $(TT_DIR)/Makefile.master

clean::
	$(RM) lm.a

space::
	$(RM) lm.a
