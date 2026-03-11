#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/nametoaddr/straddr
#
LIBRARY= libstraddr.a
VERS= .1

OBJECTS= straddr.o

# include library definitions
include ../../Makefile.lib

# set exclusively to avoid libtcpip.so being built up.
# do not change ordering of includes and DYNLIB
DYNLIB= straddr.so$(VERS)
LIBLINKS= straddr.so

TXTS= straddr.mk
CPPFLAGS+=
LINTFLAGS=
LDLIBS = -lnsl -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ
