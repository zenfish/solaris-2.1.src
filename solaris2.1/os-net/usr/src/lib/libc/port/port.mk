#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)port.mk	1.9	92/07/14 SMI"	/* SVr4.0 1.17.2.7	*/

#
# makefile for libc/port
#
#
# The macro PROF is null by default, causing profiled object to be maintained.
# If profiled object is not desired, the reassignment PROF=@# should appear in
# the make command line.
#

.SUFFIXES: .p .P .A
CC=cc
CFLAGS=-O
DEFLIST=
SDEFLIST=

all:	prof pic abi nonprof

nonprof:
	cd gen;make -ef gen.mk nonprof
	cd print;make -ef print.mk nonprof
	cd stdio;make -ef stdio.mk nonprof
	cd sys;make -ef sys.mk nonprof
prof:
	cd gen;make -ef gen.mk prof
	cd print;make -ef print.mk prof
	cd stdio;make -ef stdio.mk prof
	cd sys;make -ef sys.mk prof
pic:
	cd gen;make -ef gen.mk pic
	cd print;make -ef print.mk pic
	cd stdio;make -ef stdio.mk pic
	cd sys;make -ef sys.mk pic
abi:
	cd gen;make -ef gen.mk abi
	cd print;make -ef print.mk abi
	cd stdio;make -ef stdio.mk abi
	cd sys;make -ef sys.mk abi

clean:
	-find . \( -name '*.o' -o -name '*.p' -o -name '*.P' -o -name '*.A' \) \
		-print | xargs rm -f
	-rm -f gen/new_list.c
	-rm -f gen/errlst.c

clobber: clean
