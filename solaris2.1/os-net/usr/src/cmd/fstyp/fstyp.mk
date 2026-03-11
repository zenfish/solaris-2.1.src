#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)fstyp.mk	1.2	92/07/14 SMI"	/* SVr4.0 1.10	*/
ROOT =
TESTDIR = .
INSDIR = $(ROOT)/sbin
INC = $(ROOT)/usr/include
INS = install
SYMLINK = :
CFLAGS = -O
LDFLAGS = -s 
FRC =

all: fstyp

install: all
	-rm -f $(ROOT)/etc/fstyp
	-rm -f $(ROOT)/usr/sbin/fstyp
	$(INS) -f $(INSDIR) -m 0555 -u root -g sys $(TESTDIR)/fstyp
	$(INS) -f  $(ROOT)/usr/sbin -m 0555 -u root -g sys $(TESTDIR)/fstyp
	-$(SYMLINK) ../../sbin/fstyp $(ROOT)/etc/fstyp

clean:
	rm -f *.o

clobber: clean
	rm -f $(TESTDIR)/fstyp
FRC:
