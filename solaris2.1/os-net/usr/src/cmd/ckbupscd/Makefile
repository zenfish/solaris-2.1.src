#
#ident	"@(#)Makefile	1.1	90/11/02 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/ckbupscd/Makefile

PROG= ckbupscd

include ../Makefile.cmd

ROOTSYMLINK= $(ROOTETCPROG)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../usr/sbin/$(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
