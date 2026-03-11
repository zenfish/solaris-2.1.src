#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/fmt/Makefile

PROG= fmt

OBJS= fmt.o
HEAD= ../mailx/head.o
SRCS= $(OBJS:%.o=%.c)

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): $(OBJS) $(HEAD)
	$(LINK.c) $(OBJS) $(HEAD) -o $@ $(LDLIBS)
	$(POST_PROCESS)

$(HEAD): FRC
	cd $(@D); pwd; $(MAKE) $(@F)
	@pwd

install: all $(ROOTPROG)

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include ../Makefile.targ

FRC:
