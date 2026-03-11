#
# ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/filter/postscript/postio/Makefile
#

include         ../../../Makefile.lp

COMMONDIR=      ../common

PROG=           postio

SRCS=		postio.c ifdef.c slowsend.c

OBJS =		$(SRCS:%.c=%.o)

TXTS=		README postio.mk

LDLIBS +=	-lipc

ENCODING=	2
CPPFLAGS =	-DDFLTENCODING=$(ENCODING)	\
		-DSYSV				\
		-I. -I$(COMMONDIR)		\
		$(CPPFLAGS.master)

.KEEP_STATE:

all:		$(TXTS) $(PROG)

install:	all $(ROOTLIBLPPOSTPROG)

$(PROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS)
		$(POST_PROCESS)

clean :
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_SRCS

include		../../../../Makefile.targ
