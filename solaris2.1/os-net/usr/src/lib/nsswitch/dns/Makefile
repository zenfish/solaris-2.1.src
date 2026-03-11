#
#	Copyright (c) 1988-1992 Sun Microsystems Inc
#	All Rights Reserved.
#
#	@(#)Makefile	1.3	92/04/21 SMI
#
# lib/nsswitch/dns
#
LIBRARY= libnswdns.a
VERS= .1

OBJECTS= gethostent.o

# include library definitions, do not change order of include and DYNLIB
include ../../Makefile.lib

DYNLIB=	nswdns.so$(VERS)
LIBLINKS= nswdns.so

LINTFLAGS=
LDLIBS = -lresolv -lc
CFLAGS += -DSYSV

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
