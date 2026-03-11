#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)bsd.mk	1.3	90/05/03 SMI"	/* SVr4.0 1.7	*/


TOP	=	../..

include ../../common.mk


DEBUG	=


CMDS	= \
		lpc \
		lpq \
		lpr \
		lprm \
		lptest


all install clean clobber strip:
	for d in $(CMDS); \
	do \
		cd $$d; \
		$(MAKE) DEBUG="$(DEBUG)" $@; \
		cd ..; \
	done
