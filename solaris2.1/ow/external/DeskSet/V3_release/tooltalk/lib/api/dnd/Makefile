#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../../..

THIS_DIR = lib/api/dnd

IN_LIB = LIB

include Makefile.conf

C_SOURCE_FILES = $(DND_API_SOURCE_FILES)

all:: ttdnd.a $$($$(TT_SHARED)PICLIB)

ttdnd.a: $$(OBJECT_FILES)
	$(MAKELIB)

install::
	install -d $(TT_INSTALL_INCLUDE)
	install -m 444 $(DND_API_HEADER_FILES) $(TT_INSTALL_INCLUDE)

release:: release-source

include $(TT_DIR)/Makefile.master

clean::
	$(RM) ttdnd.a

space::
	$(RM) ttdnd.a
