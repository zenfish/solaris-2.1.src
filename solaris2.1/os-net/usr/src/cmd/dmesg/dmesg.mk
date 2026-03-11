#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)dmesg.mk	1.2	92/07/14 SMI"	/* SVr4.0 1.3.9.1	*/

ROOT=
INC = $(ROOT)/usr/include
INSDIR = $(ROOT)/usr/sbin
SYMLINK = :
CFLAGS = -O -c -I$(INC) 
LDFLAGS = -L$(ROOT)/usr/ccs/lib -s
INS=install

all:	dmesg

dmesg: dmesg.o 
	echo $(SHLIBS)
	$(CC) -o dmesg $(LDFLAGS) dmesg.o -lkvm -lelf $(SHLIBS)

dmesg.o: dmesg.c $(INC)/stdio.h $(INC)/nlist.h $(INC)/kvm.h \
		$(INC)/sys/fcntl.h $(INC)/sys/msgbuf.h

install: dmesg
	-rm -f $(ROOT)/usr/bin/dmesg
	$(INS) -f $(INSDIR) -m 2555 -u bin -g sys dmesg
	-$(SYMLINK) /usr/sbin/dmesg $(ROOT)/usr/bin/dmesg

clean:
	-rm -f dmesg.o

clobber: clean
	rm -f dmesg
