#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)rtld.mk	1.3	92/07/14 SMI"
#
# makefile for rtld
#
#
ROOT=
SGS=
OWN=bin
GRP=bin
CC=cc
CFLAGS=-O
LDLIBS=
LINT=lint
LINTFLAGS=
SGSBASE=../../../cmd/sgs
INS=$(SGSBASE)/sgs.install
INSDIR=
STRIP=strip
HFILES=
SOURCES=
OBJECTS=
PRODUCTS=
LIB=$(ROOT)/lib
USRLIB=$(ROOT)/usr/lib
DEFLIST=
MAKE=make
ENVPARMS=ROOT="$(ROOT)" SGS="$(SGS)" OWN="$(OWN)" GRP="$(GRP)" CC="$(CC)" CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" LINT="$(LINT)" LINTFLAGS="$(LINTFLAGS)" INS="$(INS)"  STRIP="$(STRIP)" MAKE="$(MAKE)" LIB="$(LIB)" USRLIB="$(USRLIB)" SGSBASE="$(SGSBASE)"

#
all:	
	if u3b15 || u3b5 || u3b2 ;\
		then cd m32; $(MAKE) all $(ENVPARMS); \
		cd ..;\
	else if i386; \
		then cd i386; $(MAKE) all $(ENVPARMS); \
		cd ..;\
	else \
		cd $(MACH); $(MAKE) all $(ENVPARMS); \
		cd ..;\
		fi; \
	fi;

install:	all
	echo nothing to do

clean:
	#
	# remove intermediate files except object modules and temp library
	if u3b15 || u3b5 || u3b2 ;\
		then cd m32; $(MAKE) clean ; \
	else if i386; \
		then cd i386; $(MAKE) clean; \
	else  \
		cd $(MACH); $(MAKE) clean; \
		fi; \
		fi;
		#
clobber:
	#
	# remove intermediate files
	if u3b15 || u3b5 || u3b2 ;\
		then cd m32; $(MAKE) clobber ; \
	else if i386; \
		then cd i386; $(MAKE) clobber; \
	else  \
		cd $(MACH); $(MAKE) clobber; \
		fi; \
		fi;
		#

lintit:
	#
	if u3b2 || u3b5 || u3b15; \
		then cd m32 ; $(MAKE) lintit LINT=$(LINT) LINTFLAGS=$(LINTFLAGS) ROOT=$(ROOT) ;\
	else if i386; \
		then cd i386 ; $(MAKE) lintit LINT=$(LINT) LINTFLAGS=$(LINTFLAGS) ROOT=$(ROOT) ; \
	else  \
		cd $(MACH) ; $(MAKE) lintit LINT=$(LINT) LINTFLAGS=$(LINTFLAGS) ROOT=$(ROOT) ; \
	fi; \
	fi;

backup:	backup.sh
	/bin/sh backup.sh
