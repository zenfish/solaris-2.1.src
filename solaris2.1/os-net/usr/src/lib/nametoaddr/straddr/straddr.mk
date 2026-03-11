#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)straddr.mk	1.3	90/02/27 SMI"	/* SVr4.0 1.	*/

#	Makefile for straddr.so

ROOT =

DIR = $(ROOT)/usr/lib

INC = $(ROOT)/usr/include

#LDFLAGS = -s

CFLAGS = -O -I$(INC)

STRIP = strip

SIZE = size

MAKEFILE = straddr.mk

#MAINS = straddr.so
MAINS = libstraddr.a

OBJECTS =  straddr.o

SOURCES =  straddr.c

ALL:		$(MAINS)

libstraddr.a:	straddr.o
	$(AR) rv $@ straddr.o

straddr.so:	straddr.o
	$(CC) $(CFLAGS) -dy -G -ztext -o straddr.so straddr.o $(LDFLAGS)


straddr.o:   $(INC)/stdio.h $(INC)/tiuser.h $(INC)/netdir.h \
	   $(INC)/netconfig.h $(INC)/ctype.h
#	$(CC) $(CFLAGS) -c straddr.c $(LDFLAGS) -Kpic
	$(CC) $(CFLAGS) -c straddr.c $(LDFLAGS)

clean:
	rm -f $(OBJECTS)

clobber:
	rm -f $(OBJECTS) $(MAINS)

all : ALL

install: ALL
#	install -f $(DIR) straddr.so
	install -f $(DIR) libstraddr.a
	cp libstraddr.a straddr.so
	install -f $(DIR) straddr.so

size: ALL
	$(SIZE) $(MAINS)

strip: ALL
	$(STRIP) $(MAINS)
