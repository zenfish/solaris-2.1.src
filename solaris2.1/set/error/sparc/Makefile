#
# @(#)Makefile 1.4 92/03/02 SMI
#

CFLAGS	=  -O $(DEFLIST)
DEFLIST = -DELF

include ../src/Makefile.common

install_unbundled install: all
	install -d $(DESTDIR)/tools
	$(STRIP) error
	$(INSTALL) -f $(DESTDIR)/tools error

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) error
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin error

