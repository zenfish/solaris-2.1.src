#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= touch

include ../Makefile.cmd

LDLIBS += -lcmd -lgen -lintl

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)
	-$(RM) $(ROOTBIN)/settime
	$(LN) -f $(ROOTPROG) $(ROOTBIN)/settime

clean:

lint:	lint_PROG

include ../Makefile.targ
