#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)prof.mk	6.6 of 16 Nov 1989"
#ident	"@(#)prof:prof.mk	1.8.3.16"

PROF_SAVE	=

ROOT		=
SGS		= sparc
OWN		= bin
GRP		= bin
CC		= cc
CFLAGS		= -O
LDLIBS		= 
LINT		= lint
LINTFLAGS 	=
LINK_MODE	=

MAKE		= make

USRBIN		= $(ROOT)/usr/bin
USRLIB		= $(ROOT)/usr/lib
CCSBIN		= $(ROOT)/usr/ccs/bin
CCSLIB		= $(ROOT)/usr/ccs/lib
CCSLIBP		= $(ROOT)/usr/ccs/lib/libp
AR		= $(CCSBIN)/ar

CMDBASE		= ..
SGSBASE		= ../../sgs
LPBASE		= $(SGSBASE)/lprof
PLBBASE		= $(LPBASE)/libprof
COMDIR		= ../common

MACH            = sparc
MACHINC		= $(SGSBASE)/inc/common/sys
PLBINC		= $(PLBBASE)/common
INS		= $(CMDBASE)/install/install.sh
INSDIR		= $(CCSBIN)
STRIP		= strip
HFILES		= \
		$(SGSBASE)/inc/common/sys/sgs.h \
		$(PLBINC)/symint.h \
		$(PLBINC)/symintHdr.h \
		$(PLBINC)/debug.h
INCDIRS		= \
		-I$(SGSBASE)/inc/common \
		-I$(SGSBASE)/inc/common/sys \
		-I$(LPBASE)/hdr \
		-I$(PLBINC)
SOURCES		= $(COMDIR)/prof.c
OBJECTS		= prof.o
PRODUCTS	= prof

LIBELF		= -lelf
PROFLIBD	= $(PLBBASE)/$(MACH)
LIBSYMINT	= -L$(PROFLIBD) -lsymint
LDFLAGS		= 
LIBS		= $(LIBSYMINT) $(LIBELF)

ENVPARMS	= \
	ROOT="$(ROOT)" SGS="$(SGS)" OWN="$(OWN)" GRP="$(GRP)" \
	CC="$(CC)" CFLAGS="$(CFLAGS)" AR="$(AR)" LDLIBS="$(LDLIBS)" \
	LINT="$(LINT)"  \
	LINTFLAGS="$(LINTFLAGS)" INS="$(INS)" \
	INSDIR="$(INSDIR)" STRIP="$(STRIP)" LIBELF="$(LIBELF)" \
	MACH="$(MACH)" MACHINC="$(MACHINC)" MAKE="$(MAKE)" \
	CCSBIN="$(CCSBIN)" CCSLIB="$(CCSLIB)" \
	LINK_MODE="$(LINK_MODE)" \
	PROF_SAVE="$(PROF_SAVE)" LIBS="$(LIBS)" 


all: libsymint $(PRODUCTS)

$(PRODUCTS): $(OBJECTS)
	$(CC) $(CFLAGS) $(OBJECTS) $(LDFLAGS) \
	$(LDLIBS) $(LIBS) -o prof $(LINK_MODE)

prof.o:	$(HFILES) $(COMDIR)/prof.c
	$(CC) $(CFLAGS) $(INCDIRS) -c $(COMDIR)/prof.c

libsymint:
	cd $(PROFLIBD); $(MAKE) $(ENVPARMS) -f libprof.mk

install: all
	cp $(PRODUCTS) prof.bak
	$(STRIP) $(PRODUCTS)
	/bin/sh ../$(INS) -f $(INSDIR) $(PRODUCTS)
	mv prof.bak $(PRODUCTS)

lintit:	$(SOURCES)
	$(LINT) $(LINTFLAGS) $(SOURCES)

clean:
	rm -f $(OBJECTS) 

clobber: clean
	rm -f $(PRODUCTS)
	cd $(PROFLIBD); $(MAKE) $(ENVPARMS) -f libprof.mk clobber

