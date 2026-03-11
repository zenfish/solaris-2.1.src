#
# ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/lpstat/Makefile
#

include 	../../Makefile.lp

PROG=		lpstat

SRCS =		accept.c	\
		add_mounted.c	\
		charset.c	\
		class.c		\
		device.c	\
		done.c		\
		form.c		\
		lpstat.c	\
		output.c	\
		parse.c		\
		printer.c	\
		request.c	\
		send_message.c

OBJS=		$(SRCS:.c=.o)

TXTS=		$(PROG).mk

CPPFLAGS =	-I$(LPINC) $(CPPFLAGS.master)

LPLIBS =	$(LIBACC)	\
		$(LIBCLS)	\
		$(LIBMSG)	\
		$(LIBPRT)	\
		$(LIBFRM)	\
		$(LIBOAM)	\
		$(LIBLP)

SYSLIBS=	-lcurses

LDLIBS +=	$(LPLIBS) $(SYSLIBS) -lintl

.KEEP_STATE:

all:		$(TXTS) $(PROG)

$(PROG):	$(OBJS)
		$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTPROG)

clean:
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_SRCS

include		../../../Makefile.targ
