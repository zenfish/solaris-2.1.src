#
#pragma ident	"@(#)port.mk	1.2	92/07/17 SMI" 
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#
# makefile for ucblibc/port
#
#

CC=cc
CFLAGS=-O
PROF=
NONPROF=
DEFLIST=
SDEFLIST=

all:
	cd gen; make -e $(IGN)
	cd stdio; make -e $(IGN)
	cd sys; make -e $(IGN)

clean:

clobber: clean
	-rm -f */*.o
