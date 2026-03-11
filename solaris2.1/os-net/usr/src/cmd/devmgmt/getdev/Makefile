#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devmgmt/getdev/Makefile
#

PROG= getdev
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
