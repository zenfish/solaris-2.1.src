#
# @(#)Makefile 1.5 92/03/02 SMI
#



CC	= cc     
CFLAGS	= -DELF_OBJ -O -DELF
LIBELF	= -lelf

include ../src/Makefile.common

install install_unbundled: symorder
	install -d $(DESTDIR)/tools
	$(STRIP) symorder
	$(INSTALL) -f $(DESTDIR)/tools symorder 

install_bundled : symorder
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) symorder
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin symorder

