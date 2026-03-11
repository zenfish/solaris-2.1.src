#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= kmacntl kmapr kmamkdb

include ../../Makefile.cmd

FILEMODE= 0100
OWNER= root
GROUP= sys

.KEEP_STATE:

all: $(PROG) kmacct.mk

install: all $(ROOTUSRSBINPROG)

clean:

clobber: clean
	$(RM) kmacntl kmapr

lint:
	$(LINT.c) kmacntl.c
	$(LINT.c) kmapr.c
