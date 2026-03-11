#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= regcmp 

include ../Makefile.cmd

LDLIBS += -lgen -lintl

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTCCSBINPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
