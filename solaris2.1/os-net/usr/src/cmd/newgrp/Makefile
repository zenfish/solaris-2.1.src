#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= newgrp

include ../Makefile.cmd

LDLIBS += -lcrypt_i -lc2 -lintl
FILEMODE = 04755
OWNER = root
GROUP = sys

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
