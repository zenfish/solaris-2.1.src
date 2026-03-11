#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)gen.mk	1.2	92/07/14 SMI"


#		PROPRIETARY NOTICE (Combined)
#
#This source code is unpublished proprietary information
#constituting, or derived under license from AT&T's UNIX(r) System V.
#In addition, portions of such source code were derived from Berkeley
#4.3 BSD under license from the Regents of the University of
#California.
#
#
#
#		Copyright Notice 
#
#Notice of copyright on this source code product does not indicate 
#publication.
#
#	(c) 1986,1987,1988,1989  Sun Microsystems, Inc
#	(c) 1983,1984,1985,1986,1987,1988,1989  AT&T.
#	          All rights reserved.

#
# makefile for ucblib/libc/sparc/gen
#

MAC=
M4=/bin/m4
CC=cc
CPP=/usr/lib/cpp
SED=sed
SEDSCRIPT=-e "s/^\#ident/.ident/" -e 's/"data"/".data"/g' -e 's/"text"/".text"/g' -e 's/"bss"/".bss"/g'
CFLAGS=-O
ASFLAGS=-D_SYS_SYS_S -D__STDC__
PROF=
NONPROF=
INC=$(ROOT)/usr/include
INCLIBC=../inc
INCSPARC=./inc
DEFLIST=-Dsun -Dsparc -D_ASM
SDEFLIST=
INCLIST=-I$(INCSPARC) -I$(INCLIBC) -I$(INC)

OBJECTS= alloca.o

SOURCES= alloca.s

.s.o:
	$(NONPROF)$(CPP) $(DEFLIST) $(INCLIST) $(ASFLAGS) $*.s | $(SED) $(SEDSCRIPT) | $(AS) -o $*.o -


ALL:	$(OBJECTS)

clean:
	rm -rf *.o

clobber:
	rm -rf *.o
