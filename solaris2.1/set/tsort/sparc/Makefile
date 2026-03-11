#
# @(#)Makefile 1.5 91/12/11 SMI
#

DEFLIST	= -DELF

include ../src/Makefile.common

install_unbundled install:	all
	install -d $(DESTDIR)/tools
	$(STRIP) tsort
	$(INSTALL) -f $(DESTDIR)/tools tsort


install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) tsort
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin tsort


