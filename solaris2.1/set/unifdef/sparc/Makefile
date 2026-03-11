#
# @(#)Makefile 1.4 91/12/11 SMI
#



CC	= cc     
CFLAGS	= -DELF_OBJ -O -DELF
LIBELF	= -lintl -lelf

include ../src/Makefile.common

install install_unbundled: unifdef
	install -d $(DESTDIR)/tools
	$(STRIP) unifdef
	$(INSTALL) -f $(DESTDIR)/tools unifdef


install_bundled: unifdef
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) unifdef
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin unifdef
