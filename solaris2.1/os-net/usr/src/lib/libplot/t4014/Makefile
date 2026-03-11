#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libplot/t4014/Makefile
#
LIBRARY= lib4014.a

OBJECTS=  \
arc.o     box.o     circle.o  close.o   dot.o     erase.o   label.o   line.o  \
linemod.o move.o    open.o    point.o   scale.o   space.o   subr.o

# include library definitions
include ../../Makefile.lib

# TXTS allows the AT&T makefile to be bootstrapped into the NSE.
TXTS=	t4014.mk

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: $(ROOTLIBS)

# include library targets
include ../../Makefile.targ
