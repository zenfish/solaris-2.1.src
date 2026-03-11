#
# The Tool Talk (Link Service 2.0) Man page makefile
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

TT_DIR = ../..

THIS_DIR = man/man1

include Makefile.conf

MAN_FILES = $(MAN_PAGES:%=%.1)

all::

$(MAN_PAGES): FRC
	man -t -M .. $@

install::
	install -d $(TT_INSTALL_MAN1)
	install -m 444 $(MAN_FILES) $(TT_INSTALL_MAN1)

release:: release-source

include $(TT_DIR)/Makefile.master
