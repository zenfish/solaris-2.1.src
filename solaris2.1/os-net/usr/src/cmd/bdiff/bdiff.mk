#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)bdiff.mk	1.6	92/07/14 SMI"	/* SVr4.0 1.12	*/
#
#

ROOT= 

BIN=$(ROOT)/usr/bin
INC=$(ROOT)/usr/include
INS=install

CFLAGS=-c -O -I$(INC)

LDFLAGS= -s $(LDLIBS)

all:	bdiff

bdiff:	bdiff.o
	$(CC) $(LDFLAGS) -o bdiff bdiff.o $(SHLIBS)

bdiff.o:	bdiff.c			\
			$(INC)/fatal.h	\
			$(INC)/signal.h	\
			$(INC)/sys/types.h	\
			$(INC)/unistd.h	\
			$(INC)/stdio.h	\
			$(INC)/ctype.h
	$(CC) $(CFLAGS) bdiff.c

install:	all
	$(INS) -f $(BIN) -m 755 -g bin -u bin bdiff

clean:
	-rm -f bdiff.o

clobber:	clean
	-rm -f bdiff
