#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= egrep

include ../Makefile.cmd

LDLIBS += -lw -lintl

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)

clean:
	$(RM) $(PROG).o

lint:

include ../Makefile.targ
