#
#ident	"@(#)Makefile	1.2	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/adv/Makefile

PROG= adv

include ../Makefile.cmd

LDLIBS += -lns

ROOTSYMLINK= $(ROOTPROG)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	-$(RM) $@; $(SYMLINK) ../sbin/$(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
