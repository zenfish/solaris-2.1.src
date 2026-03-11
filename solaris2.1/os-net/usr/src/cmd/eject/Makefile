#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/eject/Makefile
#

PROG= 		eject 

include ../Makefile.cmd

LDLIBS += -lintl -ladm

.KEEP_STATE:

all: 		$(PROG) $(PROG).mk

install: 	all $(ROOTPROG)

clean:

lint:   lint_PROG

include ../Makefile.targ
