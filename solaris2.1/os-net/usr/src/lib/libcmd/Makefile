#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libcmd/Makefile
#
LIBRARY= libcmd.a

OBJECTS= deflt.o getterm.o magic.o sum.o
LDLIBS= -lintl

# include library definitions
include ../Makefile.lib

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: $(ROOTLIBS)

# include library targets
include ../Makefile.targ
