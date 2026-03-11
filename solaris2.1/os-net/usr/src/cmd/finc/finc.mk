#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)finc.mk	1.5	92/07/14 SMI"	/* SVr4.0 1.3	*/
DIR = $(ROOT)/usr/sbin
INC = $(ROOT)/usr/include
LDFLAGS = -s
CFLAGS = -O -I$(INC)
INS = install

all: finc

finc: finc.o
	$(CC) $(LDFLAGS) $(CFLAGS) -o finc finc.o $(ROOTLIBS)

install: all
	$(INS) -f $(DIR) -m 0555 -g bin -u bin  finc

clean:
	rm -f *.o

clobber: clean
	rm -f finc
