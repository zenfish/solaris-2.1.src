#
#	Copyright (c) 1988-1992 Sun Microsystems Inc
#	All Rights Reserved.
#
#	@(#)Makefile	1.5	92/04/21 SMI
#
# lib/nsswitch/nis
#
LIBRARY= libnswnis.a
VERS= .1

OBJECTS= bootparams_getbyname.o ether_addr.o getgrent.o \
		gethostent.o getnetent.o getnetgrent.o \
		getprotoent.o getpwnam.o getrpcent.o getservent.o innetgr.o \
		getspent.o switch_err.o

# include library definitions, do not change the order of include and DYNLIB
include ../../Makefile.lib

DYNLIB= nswnis.so$(VERS)
LIBLINKS= nswnis.so

LINTFLAGS=
LDLIBS = -lnsl -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
