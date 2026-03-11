#	Copyright (c) 1988 AT&T
#	  All Rights Reserved

#	THIS IS UNPUBLISHED PROPRIETARY SOURCE CODE OF AT&T
#	The copyright notice above does not evidence any
#	actual or intended publication of such source code.

#ident	"@(#)libdl.mk	1.3	90/01/10 SMI"	/* SVr4.0 6.2	*/
#
# makefile for libdl
#
#
MACH=sparc
ROOT=
SGS=
OWN=bin
GRP=bin
CC=cc
CFLAGS=
LDLIBS=
LINT=lint
LINTFLAGS=
INSDIR=
STRIP=strip
HFILES=
SOURCES=
CCSLIB=$(ROOT)/usr/ccs/lib
OBJECTS= $(MACH)/dlclose.o $(MACH)/dlerror.o $(MACH)/dlopen.o $(MACH)/dlsym.o
PRODUCTS=
DEFLIST=
MAKE=make
MODE=-K pic
ENVPARMS=ROOT="$(ROOT)" SGS="$(SGS)" OWN="$(OWN)" GRP="$(GRP)" CC="$(CC)" CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" LINT="$(LINT)" LINTFLAGS="$(LINTFLAGS)" INS="$(INS)"  STRIP="$(STRIP)" MAKE="$(MAKE)" LIB="$(LIB)" USRLIB="$(USRLIB)" SGSBASE="$(SGSBASE)"

#
all:
	if u3b2 || u3b5 || u3b15; \
	then \
	$(MAKE) -f libdl.mk libdl.so MACH=m32; \
	elif i386; \
	then \
	$(MAKE) -f libdl.mk libdl.so MACH=i386; \
	else \
	$(MAKE) -ef libdl.mk libdl.so ; \
	fi;

libdl.so:	$(OBJECTS)
	$(AR) -r libdl.so $(OBJECTS)

$(MACH)/dlclose.o:	$(MACH)/dlclose.s
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACH)/dlclose.s

$(MACH)/dlerror.o:	$(MACH)/dlerror.s
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACH)/dlerror.s

$(MACH)/dlopen.o:	$(MACH)/dlopen.s
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACH)/dlopen.s

$(MACH)/dlsym.o:	$(MACH)/dlsym.s
	$(AS) $(ASFLAGS) $(MODE) $(DEFLIST) $(INCLIST) $(MACH)/dlsym.s

install:	all
	$(INS) -m 755 -u $(OWN) -g $(GRP) -f $(CCSLIB) libdl.so

clean:
	rm -f */*.o

clobber:	clean
	rm -f libdl.so
