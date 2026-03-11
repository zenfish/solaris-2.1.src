#
# @(#)Makefile 1.5 91/12/11 SMI
#

DEFLIST = -DELF

include ../src/Makefile.common

install_unbundled install:	all
	$(INSTALL) -d $(DESTDIR)/tools
	$(STRIP) m4
	$(INSTALL) -f $(DESTDIR)/tools m4

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) m4
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin m4


