#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/truss/Makefile
#

PROG=	truss

COBJS=	main.o listopts.o ipc.o actions.o expound.o codes.o print.o \
	pcontrol.o ramdata.o systable.o procset.o xstat.o

AOBJS=	lock.o

OBJS=	$(COBJS) $(AOBJS)

SRCS=	$(COBJS:%.o=%.c) $(AOBJS:%.o=%.s)

AS=	as -P

include	../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG)

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include	../Makefile.targ
