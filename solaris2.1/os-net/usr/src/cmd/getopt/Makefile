#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= getopt
SHFILES= getoptcvt
CLOBBERFILES = $(SHFILES)

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(SHFILES) $(PROG).mk

install: all $(ROOTPROG) $(ROOTLIBSHFILES)

clean:

lint:	lint_PROG

include ../Makefile.targ
