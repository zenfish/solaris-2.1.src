#
# @(#)Makefile 1.6 91/12/11 SMI
#

DEFLIST	= -D$(ARFORMAT) -DSPARC -DBROWSER -DELF
HFILES	= $(MACHINC)/sgs.h $(MACHINC)/rel_common.h \
SOURCES	= $(SRC)/ar.c $(SRC)/sbfocus_enter.c
OBJECTS	= ar.o sbfocus_enter.o


include ../src/Makefile.common

install_bundled : all	
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) ar
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin ar


