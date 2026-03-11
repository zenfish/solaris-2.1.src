#
# ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/soelim/Makefile
#

include		../Makefile.cmd

PROG =		soelim

OBJS =		soelim.o

SRCS =		$(OBJS:%.o=%.c)

TXTS =		soelim.mk

all :		$(PROG)

$(PROG) :	soelim.o
		$(LINK.c) -o $@ $(OBJS) $(LDFLAGS)
		$(POST_PROCESS)
	
install :	all $(ROOTPROG)

clean:
		$(RM) $(OBJS)

strip :		$(PROG)
		$(STRIP) $(PROG)

lint :		lint_SRCS

include		../Makefile.targ
