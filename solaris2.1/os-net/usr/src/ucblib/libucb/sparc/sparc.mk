#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)sparc.mk	1.2	92/07/14 SMI"
#
#  makefile for ucblibc/sparc
#
#
MAC=
M4=m4 m4.def
CC=cc
CFLAGS=-O
PROF=
NONPROF=
DEFLIST=
SDEFLIST=

OBJECTS=

POBJECTS=

ALL:
	cd gen; make -e
	cd sys; make -e

archive:
	#
	# Note that "archive" is invoked with libc/object as current directory.
	#
	$(LORDER) *.o|tsort >objlist
	$(AR) q ../lib.libucb `cat objlist`
clean:
	-rm -f *.o

clobber: clean
	-rm -f */*.o
