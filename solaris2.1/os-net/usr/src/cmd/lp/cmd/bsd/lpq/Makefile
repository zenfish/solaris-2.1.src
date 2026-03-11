#
# ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/bsd/lpq/Makefile
#

include 	../../../Makefile.lp

PROG=		lpq

SRCS= 		lpq.c

OBJS=		$(SRCS:.c=.o)

TXTS=		$(PROG).mk

CPPFLAGS =	-I$(LPINC) $(CPPFLAGS.master)
LDLIBS +=	$(LIBBSD) $(LIBREQ) $(LIBMSG) $(LIBOAM) \
		$(LIBPRT) $(LIBSYS) $(LIBLP) -lgen -lcurses -lintl

.KEEP_STATE:

all:		$(TXTS) $(PROG)

install:	all $(ROOTUSRUCBPROG)

clean:
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_PROG

include		../../../../Makefile.targ
