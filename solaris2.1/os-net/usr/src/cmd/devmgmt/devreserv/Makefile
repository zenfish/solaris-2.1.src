#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devmgmt/devreserv/Makefile
#

PROG= devreserv
TXTS= $(PROG).mk

include ../../Makefile.cmd

LDLIBS += -ladm

.KEEP_STATE:

all: $(PROG) $(TXTS)

$(PROG): main.c
	$(LINK.c) -o $@ main.c $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG)

clean:

lint:   lint_PROG

include ../../Makefile.targ
