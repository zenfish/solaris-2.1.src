#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/libasynch/Makefile
#
LIBRARY= libaio.a
VERS = .1
INCLIST= -Iinc

# include common library definitions
include ../Makefile.lib

CPPFLAGS= $(INCLIST) $(CPPFLAGS.master)
LIBS = $(DYNLIB)

HDRS = asynch.h
ROOTHDRDIR = $(ROOT)/usr/include/sys
ROOTHDRS = $(HDRS:%=$(ROOTHDRDIR)/%)

$(ROOTHDRS) :=	FILEMODE = 644

.KEEP_STATE:

all: $(MACHLIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

$(ROOTHDRDIR)/% : %
	$(INS.file)

install_h: $(ROOTHDRS)

clean clobber: FRC
	@cd $(MACH); pwd; $(MAKE) $@

links:
	-$(RM) $(MACH)
	$(SYMLINK) `mach` $(MACH)
include ../Makefile.mach

FRC:
