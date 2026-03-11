#
#ident	"@(#)Makefile	1.5	92/08/20 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= w 

include ../Makefile.cmd

LDLIBS += -lkstat -lintl

ROOTLINK= $(ROOTBIN)/uptime

FILEMODE=	4555
OWNER=		root		# w needs to read /proc entries
GROUP=		bin

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTBIN) $(ROOTPROG) $(ROOTLINK)

$(ROOTLINK):
	$(RM) $@
	$(LN) $(ROOTPROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
