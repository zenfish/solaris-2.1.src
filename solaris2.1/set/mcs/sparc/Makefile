#
# @(#)Makefile 1.4 91/12/11 SMI
#

DEFLIST	= -D$(ARFORMAT) -DELF

include ../src/Makefile.common

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) mcs
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin mcs


