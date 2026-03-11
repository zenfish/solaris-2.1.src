#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/idload/Makefile

PROG= idload

include ../Makefile.cmd

#LDFLAGS = -L$(ROOT)/usr/ccs/lib -s
LDLIBS += -lkvm -lns -lelf 

ROOTSYMLINK= $(ROOTPROG)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../sbin/$(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
