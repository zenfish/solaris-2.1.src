#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/fuser/Makefile

PROG= fuser

include ../Makefile.cmd

#LDFLAGS = -L$(ROOT)/usr/ccs/lib -s
LDLIBS += -lkvm -lelf

ROOTSYMLINK= $(ROOTETCPROG)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../usr/sbin/$(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
