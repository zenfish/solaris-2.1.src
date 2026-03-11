#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)sys.mk	1.2	92/07/14 SMI"
#
#
# makefile for ucblib/libc/m32/sys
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

OBJECTS= syscall.o _times.o

SOURCES= syscall.s _times.s

.s.o:
	$(NONPROF)$(CPP) $(DEFLIST) $(INCLIST) $(ASFLAGS) $*.s | $(SED) $(SEDSCRIPT) | $(AS) -o $*.o -

ALL:	$(OBJECTS)

clean:
	rm -rf *.o

clobber:
	rm -rf *.o
