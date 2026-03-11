#
# ident	"@(#)Makefile	1.2	90/09/25 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/filter/postscript/postcomm/Makefile
#

include		../../../Makefile.lp

PROG=		postcomm

SRCS=		postcomm.c

OBJS=		$(SRCS:.c=.o)

TXTS=		postcomm.mk

COMMONDIR =	../common
CPPFLAGS =	-I. -I$(COMMONDIR) $(CPPFLAGS.master)

.KEEP_STATE:

all:		$(TXTS) $(PROG)

install:	all $(ROOTLIBLPPOSTPROG)

clean:
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_PROG

include		../../../../Makefile.targ
