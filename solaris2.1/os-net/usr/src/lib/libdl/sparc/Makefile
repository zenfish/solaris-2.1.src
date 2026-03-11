#
#ident	"@(#)Makefile	1.12	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libdl/sparc/Makefile
#
LIBRARY=	libdl.a
VERS=		.1
4VERS=		.0

OBJECTS=	dl.o

# include library definitions
include ../../Makefile.lib

# A version of this library needs to be placed in /etc/lib to allow
# dlopen() functionality while in single-user mode.
ETCLIBDIR=	$(ROOT)/etc/lib
ETCLIBS=	$(LIBS:%=$(ETCLIBDIR)/%)

# -F option normally consumed by the cc driver, so use the -W option of
# the cc driver to make sure this makes it to ld.
DYNFLAGS +=	-W l,-F/usr/lib/ld.so.1
LIBS=		$(DYNLIB)
4LIBS=		$(DYNLIB)$(4VERS)
ROOT4LIBDIR=	$(ROOT)/usr/4lib
ROOT4LINKS=	$(ROOT4LIBDIR)/$(4LIBS)
$(ROOT4LINKS):=	LIBLINKPATH = ../lib/

TARGET_MACH=

# conditional assignments
pics/%.o:=	ASFLAGS += -K pic
$(ETCLIBS) :=	FILEMODE= 755

# build rules
objs/%.o profs/%.o pics/%.o: %.s
		$(COMPILE.s) -o $@ $<
		$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: %.c
		$(COMPILE.c) -o $@ $<
		$(POST_PROCESS_O)

.KEEP_STATE:

all:		$(LIBS)

install:	all $(ROOTLIBS) $(ETCLIBS) $(ROOTLINKS) $(ROOT4LINKS)

#include library targets
include ../../Makefile.targ

$(ETCLIBDIR)/%:	%
		$(INS.file)

$(ROOT4LINKS):	$(ROOTLIBS)
		$(INS.liblink)
