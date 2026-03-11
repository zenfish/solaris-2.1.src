#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=	ed

include ../Makefile.cmd

LDLIBS += -lmapmalloc -lcrypt_i -lgen -lw -lintl

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTPROG)
	$(RM) $(ROOTBIN)/red
	$(LN) $(ROOTBIN)/ed $(ROOTBIN)/red

clean:

lint:	lint_PROG

include ../Makefile.targ
