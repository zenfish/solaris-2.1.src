#
# @(#)Makefile 1.1 91/12/12 SMI
#

CC	= cc
CFLAGS	= -O
CPU	= i386
DESTDIR	=
HFILES	= 
INSTALL = install
LINT	= lint
LINTFLAGS=
MACHINC	= ../../inc/common/sys
STRIP	= strip
SOURCES	=
OBJECTS	=
PRODUCTS=

LIBELF	= -lelf
PLBBASE	= ../../libprof
PROFLIBD= $(PLBBASE)
LIBPROF	= $(PLBBASE)/$(CPU)/libprof.a

ENVPARMS	= \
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

