#
#ident	"@(#)Makefile	1.4	92/12/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= makekey

include ../Makefile.cmd

LDLIBS += -lcrypt_i

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTLIBPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ

