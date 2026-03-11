#
#ident	"@(#)Makefile	1.1	90/04/17 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= unadv

include ../Makefile.cmd

SYMSBIN= ../sbin
SYMSBINPROG= $(PROG:%=sym_%)

LDLIBS += -lns

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG) $(SYMSBINPROG)

sym_% : %
	-$(RM) $(ROOTPROG)
	-$(SYMLINK) $(SYMSBIN)/$< $(ROOTBIN)/$<

clean:

lint:	lint_PROG

include ../Makefile.targ
