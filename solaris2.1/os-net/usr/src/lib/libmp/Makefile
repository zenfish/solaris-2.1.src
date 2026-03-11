#
#ident	"@(#)Makefile	1.1	91/03/28 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# lib/libmp/Makefile

LIBRARY= libmp.a

OBJECTS= gcd.o madd.o mdiv.o mout.o msqrt.o mult.o pow.o util.o

# include library definitions
include ../Makefile.lib

.KEEP_STATE:

all: $(LIBS)

install: $(ROOTLIBS)

# include library targets
include ../Makefile.targ

