#
#ident	"@(#)Makefile	1.1	90/01/26 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= graph

include ../Makefile.cmd

LDLIBS += -lm -lplot

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
