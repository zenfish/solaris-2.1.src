#
# ident	"@(#)Makefile	1.3	90/09/14 SMI"	/* SVr4.0 1.13	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/lp/lib/msgs/Makefile
#

LIBRARY	=	liblpmsg.a

OBJECTS =	_getmessage.o	\
		_putmessage.o	\
		getmessage.o	\
		hslconv.o	\
		putmessage.o	\
		msgfmts.o	\
		mclose.o	\
		mconnect.o	\
		mdisconnect.o	\
		mgetputm.o	\
		mlisten.o	\
		mcreate.o	\
		mdestroy.o	\
		mneeds.o	\
		mopen.o		\
		mread.o		\
		mrecv.o		\
		msend.o		\
		mwrite.o	\
		streamio.o	\
		fifo_buffs.o	\
		read_fifo.o	\
		write_fifo.o

TXTFILES=	msgs.mk

include		../../../../lib/Makefile.lib

CPPFLAGS =	-I../../include $(CPPFLAGS.master)

.KEEP_STATE:

all install :	$(TXTFILES) $(LIBS)

strip lint :

include		../../../../lib/Makefile.targ
