#
#ident	"@(#)Makefile	1.1	90/04/17 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= rfstart

include ../Makefile.cmd

LDLIBS += -lns
SYMSBIN= ../sbin
SYMBINPROG= $(PROG:%=sym_%)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG) $(SYMBINPROG)

sym_% : %
	-$(RM) $(ROOTPROG)
	-$(SYMLINK) $(SYMSBIN)/$< $(ROOTBIN)/$<

clean:

lint:	lint_PROG

include ../Makefile.targ
