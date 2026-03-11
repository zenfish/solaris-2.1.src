#
# The Tool Talk (Link Service 2.0) link tar
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = bin/lstar

include Makefile.conf

SOURCE_FILES = $(TTTAR_SOURCE_FILES)

all:: tttar

tttar: $$(OBJECT_FILES)
	$(LINKCLIENT.cc)

install::
	install -d $(TT_INSTALL_BIN)
	install tttar $(TT_INSTALL_BIN)

release:: release-source

include $(TT_DIR)/Makefile.master

IMPLIED_LIBS += -ldl

clean::
	$(RM) tttar

space::
	$(RM) tttar
