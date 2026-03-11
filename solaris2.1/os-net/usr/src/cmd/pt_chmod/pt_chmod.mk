#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)pt_chmod.mk	1.4	92/07/14 SMI"

ROOT=
USRLIB=$(ROOT)/usr/lib
INC=$(ROOT)/usr/include
CFLAGS= -I$(INC)

OBJS= pt_chmod.o

#
# Header dependencies
#

INCLUDE= $(INC)/grp.h

all:
	$(CC) $(CFLAGS) pt_chmod.c -o pt_chmod

$(OBJS):	$(INCLUDES)

install:  all
	$(INS) -f $(USRLIB) -m 04111 -u root -g bin pt_chmod

clean:
	-rm -f *.o

clobber:	clean
	-rm -f pt_chmod

