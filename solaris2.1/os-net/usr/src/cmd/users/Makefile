#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= listusers
OBJS= users.o
SRCS= $(OBJS:%.o=%.c)

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) users.mk pkginfo

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@
	$(POST_PROCESS)

install: all $(ROOTPROG)

clean:
	$(RM) $(OBJS)

lint:
	$(LINT.c) $(SRCS)

include ../Makefile.targ
