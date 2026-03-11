#
#pragma ident	"@(#)Makefile	1.6	92/07/22 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libsys/sparc/Makefile
#
LIBRARY= libsys.a
VERS=.1

OBJECTS= libsys.o libsyss.o
CLOBBERFILES= libsys.c libsyss.s

# include library definitions
include ../../Makefile.lib

# -F option normally consumed by the cc driver, so use the -W option of 
# the cc driver to make sure this makes it to ld.
DYNFLAGS += -W l,-F/usr/lib/libc.so.1
LIBS=	$(DYNLIB)

# override the DYNLIB default value for SONAME
SONAME= /usr/lib/ld.so.1

TARGET_MACH=

# conditional assignments
pics/%.o:= ASFLAGS += -K pic

# build rules
objs/%.o profs/%.o pics/%.o: %.s
	$(COMPILE.s) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: %.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

.KEEP_STATE:

all: $(LIBS)

libsys.c libsyss.s: libsys.sh libsys.list libsyss.list
	sh ./libsys.sh

install: all $(ROOTLIBS) $(ROOTLINKS)

#include library targets
include ../../Makefile.targ
