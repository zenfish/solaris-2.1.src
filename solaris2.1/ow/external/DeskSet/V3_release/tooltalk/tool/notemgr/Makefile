#
#
#	Makefile
#
#	Copyright (c) 1990 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = tool/notemgr

# Default target
all::

include Makefile.conf

GUIDE_CC_FILES = $(GUIDE_SOURCE_FILES:.G=_ui.cc)

SOURCE_FILES =  $(NOTEMGR_SOURCE_FILES) \
		$(GUIDE_SOURCE_FILES:.G=.cc) \
		$(GUIDE_CC_FILES)

HEADERS = $(GUIDE_SOURCE_FILES:%.G=%_ui.H)

CPPFLAGS += -I$(TT_DIR)/lib/api/c
LINKFLAGS += -L$(GUIDEHOME)/lib
LDLIBS += -lguide -lguidexv -lxview -lolgx -lX

all::	$(HEADERS) notemgr

notemgr: $$(OBJECT_FILES)
	$(LINKCLIENT.cc) $(LDLIBS)

install::
	install -d $(TT_INSTALL_EXAMPLES)/notemgr
	install -m 444 $(RELEASE_FILES) $(TT_INSTALL_EXAMPLES)/notemgr
	install -m 444 Makefile.example $(TT_INSTALL_EXAMPLES)/notemgr/Makefile
	install -d $(TT_INSTALL_DEMO)
	install notemgr $(TT_INSTALL_DEMO)

include $(TT_DIR)/Makefile.master
