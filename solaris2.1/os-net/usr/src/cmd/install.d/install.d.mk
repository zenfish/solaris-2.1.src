#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)install.d.mk	1.6	92/07/21 SMI"
#		/* SVr4.0 1.2.1.1	*/

ROOT =
DIR = $(ROOT)/usr/sbin
SYMLINK = :
INS = install

all:	install

install:
	rm -f install
	cp install.sh  install
	rm -f $(ROOT)/etc/install
	$(INS) -o -f $(DIR) -m 0555 -u bin -g bin install
	$(SYMLINK) ../usr/sbin/install $(ROOT)/etc/install

clean:

clobber:	clean
	-rm -rf install
	-rm -rf $(ROOT)/usr/sbin/OLDinstall
