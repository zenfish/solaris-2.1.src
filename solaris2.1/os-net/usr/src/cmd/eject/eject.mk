#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)eject.mk	1.2	92/07/14 SMI"

ROOT =
DIR = $(ROOT)/usr/bin
INC = $(ROOT)/usr/include
CFLAGS = -O -I$(INC)
LDFLAGS = -s
INS = install
FRC =

all:	eject

install: all
	$(INS) -f $(DIR) -m 0555 -u bin -g bin eject

eject:
	$(CC) $(CFLAGS) eject.c -o eject $(LDFLAGS)

clean:
	rm -f eject.o 

clobber: clean
	rm -f eject

#
# Header dependencies
#

eject.o:	$(INC)/stdio.h \
		$(INC)/errno.h \
		$(INC)/string.h \
		$(INC)/sys/types.h \
		$(INC)/sys/param.h \
		$(INC)/sys/mntent.h \
		$(INC)/sys/ioccom.h \
		$(INC)/sys/file.h \
		$(INC)/sys/stat.h \
		$(INC)/sys/dklabel.h \
		$(INC)/sys/dkio.h
