#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

# build two versions, dynamic and static
PROG= autopush 
STATPROG= autopush 

# install rule for static version
# deliberately ahead of a similar rule in ../Makefile.cmd
#
ROOT= /proto
$(ROOT)/sbin/%: %.static
	$(INS.rename)

include ../Makefile.cmd

LDLIBS += -lintl
CLOBBERFILES= $(STATIC)

.KEEP_STATE:

all: $(PROG) $(STATIC) $(PROG).mk

install: all $(ROOTSBINPROG) $(ROOTUSRSBINPROG)
	$(RM) $(ROOTETCPROG)
	-$(SYMLINK) ../sbin/$(PROG) $(ROOTETCPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
