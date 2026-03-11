#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= pt_chmod

include ../Makefile.cmd

FILEMODE= 04111
OWNER= root

.KEEP_STATE:

all: $(PROG) $(PROG).mk

LDLIBS += -lc2

install: all $(ROOTLIBPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
