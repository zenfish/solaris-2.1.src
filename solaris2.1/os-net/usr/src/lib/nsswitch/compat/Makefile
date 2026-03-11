#
#	Copyright (c) 1988-1992 Sun Microsystems Inc
#	All Rights Reserved.
#
#	@(#)Makefile	1.4	92/04/21 SMI
#
# lib/nsswitch/compat
#
LIBRARY= libnswcompat.a
VERS= .1

OBJECTS= getpwent.o getgrent.o getspent.o compat_common.o

# include library definitions, do not change the order of include and DYNLIB
include ../../Makefile.lib

DYNLIB= nswcompat.so$(VERS)
LIBLINKS= nswcompat.so

LINTFLAGS=
LDLIBS = -lnsl -lsocket -ldl -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
