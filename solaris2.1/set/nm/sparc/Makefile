#
# @(#)Makefile 1.6 91/12/13 SMI
#

CPU = sparc
COPTS  = -O
CFLAGS = $(COPTS) -DTARGET=SPARC -DSPARC=1

LIBMANGLE = ../../c++/demangler/$(CPU)/dem.o

include ../src/Makefile.common

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) nm
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin nm


