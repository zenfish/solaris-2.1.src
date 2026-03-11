#
# ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/dfs.cmds/dfshares/Makefile
#

PROG=	dfshares

OBJS=	dfshares.o

ROOTLINK= $(ROOTUSRSBIN)/dfmounts

CFLAGS += -s

include ../../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): dfshares.o
	$(LINK.c) -o $@ $(OBJS) $(LDFLAGS)
	$(POST_PROCESS)

install: all $(ROOTUSRSBINPROG) $(ROOTLINK)

$(ROOTLINK): $(ROOTUSRSBINPROG)
	$(RM) $@; $(LN) $(ROOTUSRSBINPROG) $@

clean:
	$(RM) $(OBJS)

lint: lint_PROG

include ../../Makefile.targ
