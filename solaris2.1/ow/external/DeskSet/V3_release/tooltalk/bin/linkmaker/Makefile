#
# The Tool Talk (Link Service 2.0) link maker
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = bin/linkmaker

include Makefile.conf

SOURCE_FILES = $(LINKMAKER_SOURCE_FILES)

all:: linkmaker

linkmaker: $$(OBJECT_FILES)
	$(LINKCLIENT.cc)

install::
#	install -d $(TT_INSTALL_BIN)
#	install linkmaker $(TT_INSTALL_BIN)
#	install -d $(TT_INSTALL_TYPES)
#	install -m 444 Sun_Link.types $(TT_INSTALL_TYPES)/linkmaker.types

release:: release-source

include $(TT_DIR)/Makefile.master

clean::
	$(RM) linkmaker

space::
	$(RM) linkmaker
