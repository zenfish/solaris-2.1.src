#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= compress

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)
	$(RM) $(ROOTBIN)/uncompress $(ROOTBIN)/zcat
	$(LN) $(ROOTPROG) $(ROOTBIN)/uncompress
	$(LN) $(ROOTPROG) $(ROOTBIN)/zcat

clean:

lint:	lint_PROG

include ../Makefile.targ
