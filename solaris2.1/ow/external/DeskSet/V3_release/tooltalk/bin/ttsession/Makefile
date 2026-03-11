#
# The Tool Talk (Link Service 2.0) backbone server makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = bin/ttsession

include Makefile.conf

SOURCE_FILES = $(SERVER_SOURCE_FILES)

#
# The SVr4 version of C++ chokes the preprocessor #line hints sometimes,
# so leave out the hints for select files. (See bug 1053057.)
#
#mp_server.o := CPPFLAGS += $($(SVR4)_ACPP_BUG_FLAGS)

# $(SERVER_SOURCE_FILES:.cc=.o) := MODE = -g

all:: ttsession

ttsession: $$(OBJECT_FILES) $$(TT_LIBS)
	$(LINKSERVER.cc)

install::
	install -d $(TT_INSTALL_BIN)
	install ttsession $(TT_INSTALL_BIN)

release:: release-source

include $(TT_DIR)/Makefile.master

TT_AUX_LIBS += $(CE_LIB)
IMPLIED_LIBS += -ldl

clean::
	$(RM) ttsession

space::
	$(RM) ttsession
