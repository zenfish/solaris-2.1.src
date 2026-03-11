#
#	Copyright (c) 1988-1992 Sun Microsystems Inc
#	All Rights Reserved.
#
#	@(#)Makefile	1.6	92/04/21 SMI
#
# lib/nsswitch/nisplus
#
LIBRARY= libnswnisplus.a
VERS= .1

OBJECTS= bootparams_getbyname.o ether_addr.o getgrent.o gethostent.o getnetent.o getprotoent.o \
			getnetgrent.o innetgr.o \
			getpwnam.o getrpcent.o getservent.o getspent.o  \
			nisplus_common.o boundary.o

# include library definitions, do not change order of include and DYNLIB
include ../../Makefile.lib

DYNLIB=	nswnisplus.so$(VERS)
LIBLINKS= nswnisplus.so

LINTFLAGS=
LDLIBS = -lnsl -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
