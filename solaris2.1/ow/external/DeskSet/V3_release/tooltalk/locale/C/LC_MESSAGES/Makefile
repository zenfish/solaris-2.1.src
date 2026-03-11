#
# The Tool Talk (Link Service 2.0) backbone source makefile
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

TT_DIR = ../../..

THIS_DIR = locale/C/LC_MESSAGES

include Makefile.conf

MESSAGE_CATALOGS = $(CATALOG_SOURCES:.po=.mo)

all:: $(MESSAGE_CATALOGS)

install::
	install -d $(TT_INSTALL_LOCALE)/C/LC_MESSAGES
	install -m 444 $(MESSAGE_CATALOGS) $(TT_INSTALL_LOCALE)/C/LC_MESSAGES

release:: release-source

include $(TT_DIR)/Makefile.master

clean::
	$(RM) $(MESSAGE_CATALOGS)
