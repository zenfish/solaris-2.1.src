#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= sort

include ../Makefile.cmd

.KEEP_STATE:

LDLIBS += -lmapmalloc -lw -lintl

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
