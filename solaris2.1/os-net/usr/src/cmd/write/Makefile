#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= write

include ../Makefile.cmd

FILEMODE = 02555
OWNER = bin
GROUP = tty

.KEEP_STATE:

LDLIBS += -lw -lintl

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
