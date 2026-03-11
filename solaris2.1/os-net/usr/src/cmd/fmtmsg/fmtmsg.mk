#	Copyright (c) 1984, 1986, 1987, 1988, 1989 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)fmtmsg.mk	1.5	92/07/14 SMI"	/* SVr4.0 1.12	*/

INC=$(ROOT)/usr/include
INCSYS=$(ROOT)/usr/include/sys
LIB=$(ROOT)/lib
USRLIB=$(ROOT)/usr/lib
LIBS=
INS=install
BIN=$(ROOT)/usr/bin
HDRS=$(INC)/fmtmsg.h $(INC)/stdio.h $(INC)/string.h $(INC)/errno.h
LCLHDRS=
FPFLAG=-Kfpe
FILE=fmtmsg
INSTALLS=fmtmsg
SRC=main.c
OBJ=main.o
CFLAGS= -O
LDFLAGS=-s $(LDLIBS) 

all		: $(FILE) 

install		: all
		$(INS) -f $(BIN) $(INSTALLS)

clobber		: clean
		rm -f $(FILE)

clean		:
		rm -f $(OBJ)

strip		:
		$(CC) -O -s $(FILE).o -o $(FILE) $(LDLIBPATH) $(CFLAGS)

lintit		: $(SRC)
		lint $(CFLAGS) $(SRC)

$(FILE)		: $(OBJ) $(LIBS)
		$(CC) $(CFLAGS)  $(OBJ) -o $(FILE) $(LDLIBPATH) 

$(OBJ)		: $(HDRS)
