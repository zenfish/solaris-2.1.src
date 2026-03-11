#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)lib.mk	6.2"
#ident	"@(#)sccs:lib/lib.mk	6.8"
#
#

ROOT	= 
CCSBIN	= $(ROOT)/usr/ccs/bin
CCSLIB	= $(ROOT)/usr/ccs/lib

OWN	= bin
GRP	= bin
CC	= cc

CFLAGS-g = -g
CFLAGS = -O
CFLAGS	= $CFLAGS${DBX}}

LDLIBS	= 
LINK_MODE=
LINT	= lint
LINTFLAGS=
MAKE	= make
AR	= ar
LORDER	= lorder
TSORT	= tsort

LIBS=	lcassi.a \
	lcom.a \
	lmpw.a

LLIBS=	llib-lcassi.ln \
	llib-lcom.ln \
	llib-lmpw.ln

INC=
INCSYS=

ENVPARAMS = ROOT="$(ROOT)" OWN="$(OWN)" GRP="$(GRP)" CC="$(CC)" \
	CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" LINK_MODE="$(LINK_MODE)" \
	LINT="$(LINT)" LINTFLAGS="$(LINTFLAGS)" INC="$(INC)" \
	INCSYS="$(INCSYS)" INS="$(INS)" INSDIR="$(INSDIR)" \
	STRIP="$(STRIP)" MAKE="$(MAKE)" AR="$(AR)" LORDER="$(LORDER)" \
	TSORT="$(TSORT)"

PRODUCTS = $(LIBS)

all:	$(PRODUCTS)
	@echo "SCCS libraries are up to date."

lintit:	$(LLIBS)
	@echo "SCCS lint libraries are up to date."

lcassi.a:
	cd cassi; ${MAKE} $(ENVPARAMS)

lcom.a:
	cd comobj; $(MAKE) $(ENVPARAMS)

lmpw.a:
	cd mpwlib; $(MAKE) $(ENVPARAMS)

llib-lcassi.ln::
	cd cassi; $(MAKE) $(ENVPARAMS) lintit

llib-lcom.ln::
	cd comobj; $(MAKE) $(ENVPARAMS) lintit

llib-lmpw.ln::
	cd mpwlib; $(MAKE) $(ENVPARAMS) lintit

install:
	cd cassi; $(MAKE) $(ENVPARAMS) install
	cd comobj; $(MAKE) $(ENVPARAMS) install
	cd mpwlib; $(MAKE) $(ENVPARAMS) install

clean:
	cd cassi; $(MAKE) $(ENVPARAMS) clean
	cd comobj; $(MAKE) $(ENVPARAMS) clean
	cd mpwlib; $(MAKE) $(ENVPARAMS) clean

clobber:
	cd cassi; $(MAKE) $(ENVPARAMS) clobber
	cd comobj; $(MAKE) $(ENVPARAMS) clobber
	cd mpwlib; $(MAKE) $(ENVPARAMS) clobber

.PRECIOUS:	$(PRODUCTS)
