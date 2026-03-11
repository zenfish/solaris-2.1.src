#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)tty.mk	1.6	92/07/14 SMI"	/* SVr4.0 1.4	*/
#	tty make file

ROOT =
INSDIR = $(ROOT)/usr/bin
INS = 
CFLAGS = -O $(FFLAG)
LDFLAGS = -s $(IFLAG)
SOURCE = tty.c
MAKE = make

all:	$(SOURCE)
	$(CC) $(CFLAGS) $(LDFLAGS) -o tty tty.c  $(SHLIBS)

install: all
	$(INS) -f $(INSDIR) -m 0555 -u bin -g bin tty

clean:
	rm -f tty.o

clobber:	clean
	  rm -f tty
