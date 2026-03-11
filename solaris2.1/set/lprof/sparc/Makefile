#
# @(#)Makefile 1.4 90/10/26 SMI
#

CC	= cc
CFLAGS	= -O
CPU	= sparc
DESTDIR	=
GRP	= bin
HFILES	= 
INSTALL = install
LINT	= lint
LINTFLAGS=
MACHINC	= ../../inc/common/sys
OWN	= bin
STRIP	= strip
SOURCES	=
OBJECTS	=
PRODUCTS=

LIBELF	= -lelf
PLBBASE	= ../../libprof
PROFLIBD= $(PLBBASE)
LIBPROF	= $(PLBBASE)/sparc/libprof.a

ENVPARMS	= \
	OWN="$(OWN)" GRP="$(GRP)" \
	CC="$(CC)" CFLAGS="$(CFLAGS)" LDLIBS="$(LDLIBS)" \
	INSTALL=$(INSTALL) LINT="$(LINT)" LINTFLAGS="$(LINTFLAGS)" STRIP="$(STRIP)" \
	AR="$(AR)" LIBPROF="$(LIBPROF)" DESTDIR=$(DESTDIR)

all:  basicblk cmds

basicblk:
	cd ../bblk/$(CPU); $(MAKE) $(ENVPARMS)

cmds:
	cd ../cmd/$(CPU); $(MAKE) $(ENVPARMS)

install install_unbundled: all
	cd ../bblk/$(CPU); $(MAKE) $@ $(ENVPARMS)
	cd ../cmd/$(CPU); $(MAKE) $@ $(ENVPARMS)
	cd ../libprof/$(CPU); $(MAKE) $@ $(ENVPARMS)

clean clobber lintit:
	cd ../bblk/$(CPU); $(MAKE) $@ $(ENVPARMS)
	cd ../cmd/$(CPU); $(MAKE) $@ $(ENVPARMS)
	cd ../libprof/$(CPU); $(MAKE) $@ $(ENVPARMS)

