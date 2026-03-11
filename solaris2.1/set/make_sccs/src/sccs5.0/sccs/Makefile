#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)Makefile	1.2"
#ident	"@(#)sccs:sccs.mk	6.7.1.5"
OWN	= bin
GRP	= bin
CC	= cc

CFLAGS--g = -g
CFLAGS-   = -O
CFLAGS 	  = ${CFLAGS-${DBX}}

LDLIBS	=
LINT = lint
LINTFLAGS=

CMDBASE	= ../..
CCSBIN=$(ROOT)/usr/ccs/bin
CCSLIB=$(ROOT)/usr/ccs/lib
HELPLIB=$(CCSLIB)/help
INS	= $(CMDBASE)/install/install.sh
INSDIR	= $(CCSBIN)
LINK_MODE=

STRIP--g =
STRIP-   = -s
STRIP	 = ${STRIP-${DBX}}

MAKE	= make
AR	= ar
LORDER	= lorder
TSORT	= tsort
ARGS=

ENVPARAMS = ROOT="$(ROOT)" OWN="$(OWN)" GRP="$(GRP)" CC="$(CC)" \
	CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" LINT="$(LINT)" \
	LINTFLAGS="$(LINTFLAGS)" INS="$(INS)" INSDIR="$(INSDIR)" \
	STRIP="$(STRIP)" CCSBIN="$(CCSBIN)" CCSLIB="$(CCSLIB)" \
	HELPLIB="$(HELPLIB)" LINK_MODE="$(LINK_MODE)" \
	MAKE="$(MAKE)" AR="$(AR)" LORDER="$(LORDER)" TSORT="$(TSORT)"

all: libs cmds helplib 
	@echo "SCCS is built"

lintit: 
	cd lib; $(MAKE) $(ENVPARAMS) lintit
	cd cmd; $(MAKE) $(ENVPARAMS) lintit
	@echo "SCCS is linted"

libs:
	cd lib; $(MAKE) $(ENVPARAMS)

cmds:
	@-chmod +x ./chk_fsync
	@-./chk_fsync
	CPPFLAGS=`cat cppargs` ; export CPPFLAGS; cd cmd; $(MAKE)  $(ENVPARAMS)
	@rm -f cppargs

helplib:
	cd help.d; $(MAKE) $(ENVPARAMS)

install:
	cd lib; $(MAKE) $(ENVPARAMS) install
	cd cmd; $(MAKE) $(ENVPARAMS) $(ARGS) install
	cd help.d; $(MAKE) $(ENVPARAMS) install

install_codemgr: libs
	cd cmd; $(MAKE) $(ENVPARAMS) install_codemgr

get_only: libs
	cd cmd; $(MAKE) $(ENVPARAMS) get_only

clean:
	cd lib; $(MAKE) $(ENVPARAMS) clean
	cd cmd; $(MAKE) $(ENVPARAMS) clean
	cd help.d; $(MAKE) $(ENVPARAMS) clean

clobber:
	cd lib; $(MAKE) $(ENVPARAMS) clobber
	cd cmd; $(MAKE) $(ENVPARAMS) clobber
	cd help.d; $(MAKE) $(ENVPARAMS) clobber 
