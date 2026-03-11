#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)crontab.mk	1.3	90/05/02 SMI"	/* SVr4.0 1.7	*/

#
# Makefile for lp/crontab
#


LINT	=	$(PFX)lint

CRONDIR	=	$(ROOT)/var/spool/cron/crontabs

OWNER	=	root
GROUP	=	root
MODE	=	444

CRONTAB	=	lp

all:

install:
	$(INS) -m $(MODE) -u $(OWNER) -g $(GROUP) -f $(CRONDIR) $(CRONTAB)

clobber:

clean:

strip:
