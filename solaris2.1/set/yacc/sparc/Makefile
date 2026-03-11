#
# @(#)Makefile 6.12 92/03/02 SMI
#

CC	= cc
CFLAGS	= -O  -DELF
CPU	= sparc
LIBS	= -lw
OBJECTS	= y1.o y2.o y3.o y4.o whatdir.o
OBJDIR	= ../../yacc/$(CPU)
SOURCES	= $(SRC)/y1.c $(SRC)/y2.c $(SRC)/y3.c $(SRC)/y4.c

include ../src/Makefile.common

install_unbundled install:	all lintlib
	install -d $(DESTDIR)/tools
	$(STRIP) yacc
	$(INSTALL) -f $(DESTDIR)/tools yacc
	$(INSTALL) -f $(DESTDIR)/tools $(SRC)/yaccpar
	$(INSTALL) -f $(DESTDIR) liby.a
	$(INSTALL) -f $(DESTDIR) llib-ly.ln

install_bundled : all lintlib
	install -d $(DESTDIR)/usr/ccs/bin
	install -d $(DESTDIR)/usr/ccs/lib
	$(STRIP) yacc
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin yacc
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin $(SRC)/yaccpar
	$(INSTALL) -f $(DESTDIR)/usr/ccs/lib liby.a
	$(INSTALL) -f $(DESTDIR)/usr/ccs/lib llib-ly.ln



$(SRC)/yaccpar:	$(HDRS) 
	sccs get -s $@ -G$@



