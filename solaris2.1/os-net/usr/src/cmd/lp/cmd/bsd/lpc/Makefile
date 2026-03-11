#
# ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/bsd/lpc/Makefile
#

include 	../../../Makefile.lp

PROG=		lpc

SRCS= 		cmds.c cmdtab.c lpc.c process.c topq.c

OBJS=		$(SRCS:.c=.o)

TXTS=		$(PROG).mk

CPPFLAGS =	-I. -I$(LPINC) $(CPPFLAGS.master)
LDLIBS +=	$(LIBBSD) $(LIBREQ) $(LIBMSG) $(LIBOAM) \
		$(LIBPRT) $(LIBSEC) $(LIBLP) -lgen -lcurses -lintl

.KEEP_STATE:

all:		$(TXTS) $(PROG)

$(PROG):	$(OBJS)
		$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTUSRUCBPROG)

clean:
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_SRCS

include		../../../../Makefile.targ
