#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.


#ident	"@(#)dircmp.mk	1.5	92/07/14 SMI"	/* SVr4.0 1.2	*/
#	Makefile for dircmp

ROOT =

DIR = $(ROOT)/usr/bin

INS = install

MAKEFILE = dircmp.mk

MAINS = dircmp

STRIP = strip

OBJECTS =  dircmp

SOURCES =  dircmp.sh

ALL:		$(MAINS)

dircmp:	 
	rm -f dircmp
	cp dircmp.sh dircmp

clean:
	rm -f $(OBJECTS)

clobber:
	rm -f $(OBJECTS) $(MAINS)


all : ALL

install: ALL
	$(INS) -f $(DIR)  -m 0555 -u bin -g bin $(MAINS)

