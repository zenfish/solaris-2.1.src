#
#	Copyright (c) 1988-1992 Sun Microsystems Inc
#	All Rights Reserved.
#
#	@(#)Makefile	1.4	92/04/21 SMI
#
# lib/nsswitch/files
#
LIBRARY= libnswfiles.a
VERS= .1

OBJECTS= bootparams_getbyname.o ether_addr.o getgrent.o gethostent.o \
	getnetent.o getprotoent.o getpwnam.o getrpcent.o getservent.o \
	getspent.o

# include library definitions, do not change order of include and DYNLIB
include ../../Makefile.lib

DYNLIB=	nswfiles.so$(VERS)
LIBLINKS= nswfiles.so

LINTFLAGS=
LDLIBS = -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
