#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)lpc.mk	1.3	90/05/03 SMI"	/* SVr4.0 1.10	*/


TOP	=	../../..

include ../../../common.mk


TAGS	=	ctags

USRUCB	=	$(ROOT)/usr/ucb


DEBUG	=	-DDEBUG

CFLAGS	=	$(DEBUG) -O -I$(LPINC) -I$(INC)

LDFLAGS	=	$(SHLIBS)


SRCS	= \
		cmds.c \
		cmdtab.c \
		lpc.c \
		process.c \
		topq.c

OBJS	=	$(SRCS:.c=.o)


CMD	=	lpc


all:		$(CMD)

install:	all
	$(INS) -m $(EMODES) -u $(OWNER) -g $(GROUP) -f $(USRUCB) $(CMD)

clean:
	$(RM) $(OBJS)

clobber:	clean
	$(RM) $(CMD)

strip:
	$(STRIP) $(CMD)

lpc:		$(OBJS) \
			$(LIBBSD) \
			$(LIBREQ) \
			$(LIBMSG) \
			$(LIBOAM) \
			$(LIBPRT) \
			$(LIBSEC) \
			$(LIBLP)
	$(CC) -o lpc $(OBJS) $(LDFLAGS) \
			$(LIBBSD) \
			$(LIBREQ) \
			$(LIBMSG) \
			$(LIBOAM) \
			$(LIBPRT) \
			$(LIBSEC) \
			$(LIBLP) \
				-lgen -lcurses

stamp:

lint:
	$(LINT) $(CFLAGS) $(SRCS) \
			$(LINTREQ) \
			$(LINTMSG) \
			$(LINTOAM) \
			$(LINTPRT) \
			$(LINTSEC) \
			$(LINTLP)

ctags:
	$(TAGS) $(SRCS) lpc.h
