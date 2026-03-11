#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= fumount

OBJS= fumount.o sndmes.o
SRCS= $(OBJS:%.o=%.c)

include ../Makefile.cmd

SYMSBIN= ../sbin
SYMBINPROG= $(PROG:%=sym_%)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTUSRSBINPROG) $(SYMBINPROG)

sym_% : %
	$(RM) $(ROOTPROG)
	-$(SYMLINK) $(SYMSBIN)/$< $(ROOTBIN)/$<

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include ../Makefile.targ
