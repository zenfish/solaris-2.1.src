#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#       Portions Copyright(c) 1988, Sun Microsystems, Inc.
#       All Rights Reserved

#ident	"@(#)hostname.mk	1.1	90/04/28 SMI"	/* SVr4.0 1.2	*/


#	hostname make file

ROOT =

DIR = $(ROOT)/usr/ucb

INS = install

MAKEFILE = hostname.mk

MAINS = hostname

OBJECTS =  hostname

SOURCES =  hostname.sh

ALL:		$(MAINS)

hostname:	 
	cp hostname.sh hostname

clean:
	rm -f $(OBJECTS)

clobber:
	rm -f $(OBJECTS)


all : ALL

install: ALL
	$(INS) -f $(DIR)  -m 0555 -u bin -g bin $(MAINS)

