#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

# build two versions, dynamic and static
PROG= init 
STATPROG= init 

# install rule for static version
# deliberately ahead of a similar rule in ../Makefile.cmd
#
ROOT= /proto
$(ROOT)/sbin/%: %.static
	$(INS.rename)

include ../Makefile.cmd

OWNER = root
GROUP = sys
LDLIBS += -lc2
CLOBBERFILES= $(STATIC)

.KEEP_STATE:

all: $(PROG) $(STATIC) $(PROG).mk

install: all $(ROOTSBINPROG) $(ROOTUSRSBINPROG)
	$(RM) $(ROOTETCPROG)
	$(RM) $(ROOTETC)/telinit
	$(SYMLINK) ../sbin/$(PROG) $(ROOTETCPROG)
	$(SYMLINK) ../sbin/$(PROG) $(ROOTETC)/telinit

test:
	rtest $(PROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
