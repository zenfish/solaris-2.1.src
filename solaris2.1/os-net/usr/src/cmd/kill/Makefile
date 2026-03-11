#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= kill

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

kill:
	echo /bin/sh -c \"kill $$\*\" > kill

install: all $(ROOTPROG)

clean:

lint:

include ../Makefile.targ
