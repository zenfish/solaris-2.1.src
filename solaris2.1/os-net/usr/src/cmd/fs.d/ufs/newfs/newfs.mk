#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)newfs.mk	1.2	92/07/14 SMI"

ROOT=
INC = $(ROOT)/usr/include
INSDIR = $(ROOT)/usr/lib/fs/ufs
DIRDIR = $(ROOT)/usr/lib/fs
INSDIR2 = $(ROOT)/usr/sbin
CFLAGS = -O
LDFLAGS = 
INS=install
OBJS=

all:  newfs

newfs: newfs.c $(OBJS)
	$(CC) -I$(INC) $(CFLAGS) $(LDFLAGS) -o newfs newfs.c $(OBJS) $(SHLIBS)

install: newfs
	@if [ ! -d $(DIRDIR) ]; \
	then \
		mkdir $(DIRDIR); \
	fi
	@if [ ! -d $(INSDIR) ]; \
	then \
		mkdir $(INSDIR); \
	fi
	$(INS) -f $(INSDIR) -m 0555 -u bin -g bin newfs
	-rm -f $(INSDIR2)/newfs
	ln $(INSDIR)/newfs $(INSDIR2)/newfs
	
clean:
	-rm -f newfs.o

clobber: clean
	rm -f newfs
