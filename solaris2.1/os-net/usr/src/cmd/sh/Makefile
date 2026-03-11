#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

# build two versions, dynamic and static
PROG= sh
STATPROG= sh

OBJS=	main.o args.o blok.o cmd.o defs.o error.o fault.o hash.o hashserv.o \
	io.o msg.o name.o print.o service.o stak.o string.o word.o xec.o \
	ctype.o echo.o expand.o func.o macro.o pwd.o setbrk.o test.o \
	bltin.o jobs.o ulimit.o
SRCS=	$(OBJS:%.o=%.c)

# install rule for static version
# deliberately ahead of a similar rule in ../Makefile.cmd
#
ROOT= /proto
$(ROOT)/sbin/%: %.static
	$(INS.rename)

include ../Makefile.cmd

CPPFLAGS += -DACCT
LDLIBS += -lgen -lw -lintl
GROUP = root
CLOBBERFILES= $(STATIC)

.KEEP_STATE:

all: $(PROG) $(STATIC) $(PROG).mk

$(PROG) $(STATIC): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTSBINPROG) $(ROOTPROG)
	$(RM) $(ROOTSBIN)/jsh
	$(LN) -f $(ROOTSBIN)/sh $(ROOTSBIN)/jsh
	$(RM) $(ROOTLIB)/rsh
	$(LN) -f $(ROOTBIN)/sh $(ROOTLIB)/rsh
	$(RM) $(ROOTBIN)/jsh
	$(LN) -f $(ROOTBIN)/sh $(ROOTBIN)/jsh

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include ../Makefile.targ
