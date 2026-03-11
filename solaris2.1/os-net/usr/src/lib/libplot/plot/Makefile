#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libplot/plot/Makefile
#
LIBRARY=	libplot.a

OBJECTS=  \
arc.o     box.o     circle.o  close.o   cont.o    dot.o     erase.o   label.o  \
line.o    linmod.o  move.o    open.o    point.o   putsi.o   space.o

# include library definitions
include ../../Makefile.lib

# TXTS allows the AT&T makefile to be bootstrapped into the NSE.
TXTS=	plot.mk

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: $(ROOTLIBS)

# include library targets
include ../../Makefile.targ
