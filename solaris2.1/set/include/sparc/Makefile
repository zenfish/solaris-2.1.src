#
#
# @(#)Makefile 1.4 92/03/23 SMI
#
#
#
DESTDIR=
INSTALL= install
STD= floatingpoint.h math.h sunmath.h sys/ieeefp.h

INCDIR=../../inc/common

all: ${STD}

install install_unbundled: $(STD) $(INCDIR)/stab.h
	install -d $(DESTDIR)/include/cc/sys
	$(INSTALL) -f $(DESTDIR)/include/cc math.h
	$(INSTALL) -f $(DESTDIR)/include/cc sunmath.h
	$(INSTALL) -f $(DESTDIR)/include/cc floatingpoint.h
	$(INSTALL) -f $(DESTDIR)/include/cc/sys sys/ieeefp.h
	$(INSTALL) -f $(DESTDIR)/include/cc $(INCDIR)/stab.h

install_cross: $(STD) $(INCDIR)/stab.h
	install -d $(DESTDIR)/include/sys
	$(INSTALL) math.h $(DESTDIR)/include
	$(INSTALL) sunmath.h $(DESTDIR)/include
	$(INSTALL) floatingpoint.h $(DESTDIR)/include
	$(INSTALL) sys/ieeefp.h $(DESTDIR)/include/sys
	$(INSTALL) $(INCDIR)/stab.h $(DESTDIR)/include

