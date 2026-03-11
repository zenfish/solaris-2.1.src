#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)ckbupscd.mk	1.2	89/05/22 SMI"	
#	From:	SVr4.0	ckbupscd:ckbupscd.mk	1.2.1.3	

#
#		Copyright 1984 AT&T
#

ROOT =
INCRT = $(ROOT)/usr/include
CFLAGS = -O -I$(INCRT)
LDFLAGS = -s
SYMLINK = :
INS = install
FRC =

all:	 ckbupscd

install: all
	-rm -f $(ROOT)/etc/ckbupscd
	$(INS) -f $(ROOT)/usr/sbin ckbupscd
	$(SYMLINK) $(ROOT)/usr/sbin/ckbupscd $(ROOT)/etc/ckbupscd

ckbupscd:
	$(CC) $(CFLAGS) $(LDFLAGS) -o ckbupscd ckbupscd.c $(LDLIBS)

clean:
	-rm -f ckbupscd.o

clobber: clean
	-rm -f ckbupscd

FRC:

#
# Header dependencies
#

ckbupscd: ckbupscd.c \
	$(INCRT)/time.h \
	$(INCRT)/stdio.h \
	$(INCRT)/sys/types.h \
	$(FRC)
