#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= pr

include ../Makefile.cmd

LDLIBS		+=	-lintl
CPPFLAGS	+=	-DEUC

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
