#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)lnttys.mk	1.6	92/07/14 SMI"	/* SVr4.0 1.3	*/

ROOT =
DIR = $(ROOT)/usr/sbin
INS = install

all:	lnttys.sh lnsxts.sh lnxts.sh
	cp lnttys.sh  lnttys
	cp lnsxts.sh  lnsxts
	cp lnxts.sh  lnxts

install:	all
	$(INS) -f $(DIR) -m 0744 -u root -g root lnttys
	$(INS) -f $(DIR) -m 0744 -u root -g root lnsxts
	$(INS) -f $(DIR) -m 0744 -u root -g root lnxts

clean:

clobber:	clean
	-rm -f lnttys lnsxts lnxts
