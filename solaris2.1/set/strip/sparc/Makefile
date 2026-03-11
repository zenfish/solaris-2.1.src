#
# @(#)Makefile 1.3 91/02/22 SMI
#

STRIP	= /usr/ccs/bin/strip
include ../src/Makefile.common

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) strip
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin strip


