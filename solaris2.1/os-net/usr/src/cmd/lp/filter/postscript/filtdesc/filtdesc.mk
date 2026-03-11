#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)filtdesc.mk	1.3	90/03/05 SMI"	/* SVr4.0 1.4	*/
#
# Makefile for lp/filter/postscript/filtdesc
#


TOP	=	../../..

include ../../../common.mk


FDTMP	=	$(ETCLP)/fd


SRCS	= \
		download.fd \
		dpost.fd \
		postdaisy.fd \
		postdmd.fd \
		postio.fd \
		postior.fd \
		postmd.fd \
		postplot.fd \
		postprint.fd \
		postreverse.fd \
		posttek.fd


all:

install:	ckdir
	cp $(SRCS) $(FDTMP)

clean:

clobber:	clean

strip:

ckdir:
	@if [ ! -d $(FDTMP) ]; \
	then \
		mkdir $(FDTMP); \
		$(CH)chown lp $(FDTMP); \
		$(CH)chgrp lp $(FDTMP); \
		chmod $(DMODES) $(FDTMP); \
	fi
