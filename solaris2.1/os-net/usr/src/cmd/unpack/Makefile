#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= unpack

include ../Makefile.cmd
LDLIBS += -lintl

.KEEP_STATE:

all: $(PROG) $(PROG).mk

pcat: $(PROG)

install: all $(ROOTPROG)
	-$(RM) $(ROOTBIN)/pcat
	$(SYMLINK) ./$(PROG) $(ROOTBIN)/pcat

clean:

lint:	lint_PROG

include ../Makefile.targ
