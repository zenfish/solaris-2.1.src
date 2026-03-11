#
# ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/lpdata/Makefile
#

include 	../../Makefile.lp

PROG=		lpdata

SRCS= 		lpdata.c

OBJS=		$(SRCS:.c=.o)

TXTS=		$(PROG).mk

CPPFLAGS =	-I$(LPINC) $(CPPFLAGS.master)

LPLIBS=		$(LIBMSG) $(LIBFRM) $(LIBREQ) $(LIBPRT) \
		$(LIBCLS) $(LIBACC) $(LIBFLT) $(LIBUSR) \
		$(LIBOAM) $(LIBLP)

SYSLIBS=	-lgen -lintl

LDLIBS +=	$(LPLIBS) $(SYSLIBS)

.KEEP_STATE:

all:		$(TXTS) $(PROG)

install:	all $(ROOTLIBLPPROG)

clean:
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_PROG

include		../../../Makefile.targ
