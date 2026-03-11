#
#ident	"@(#)Makefile	1.18	92/07/14 SMI"
#
# Copyright (c) 1990, 1991 by Sun Microsystems, Inc.
#
# lib/rtld/sparc/Makefile

INCLIST=	-I. -I../common -I../../include

COMOBJS=	analyze.o	a.out.o		cache.o		debug.o \
		dlfcns.o	elf.o		globals.o	mutex.o \
		paths.o		profile.o	rtfcns.o	setup.o

MACHOBJS=	sparc_a.out.o	sparc_elf.o	rtsetup.o

ASOBJS=		boot_a.out.o	boot_elf.o	caller.o	note.o \
		rtboot.o	rtmutex.o	zero.o

OBJECTS=	$(ASOBJS) $(COMOBJS) $(MACHOBJS)

# rtld build rules, all pic for now
pics/%.o:	%.s
		$(BUILD.s)
		$(POST_PROCESS_O)

pics/%.o:	 %.c
		$(COMPILE.c) -o $@ $<
		$(POST_PROCESS_O)

pics/%.o:	 ../common/%.c
		$(COMPILE.c) -o $@ $<
		$(POST_PROCESS_O)

#include library definitions
include		../../../../lib/Makefile.lib

LIBS=		ld.so.1

# A version of this library needs to be placed in /etc/lib to allow
# dlopen() functionality while in single-user mode.
ETCLIBDIR=	$(ROOT)/etc/lib
ETCLIBS=	$(LIBS:%=$(ETCLIBDIR)/%)

CPPFLAGS=	$(INCLIST) -DA_OUT $(CPPFLAGS.master)
ASFLAGS=	-K pic -P -D_ASM $(CPPFLAGS)
SONAME=		/usr/lib/$(LIBS)
DYNFLAGS +=	-e _rt_boot -Bsymbolic -zdefs
LDLIBS=		-L$(ROOT)/usr/lib/pics -lc_pic
BUILD.s=	$(AS) $(ASFLAGS) $< -o $@

$(ROOTLIBS):=	FILEMODE = 755
$(ETCLIBS):=	FILEMODE = 755

# list of sources for lint
SRCS=		$(COMOBJS:%.o=../common/%.c)  $(MACHOBJS:.o=.c) \
		$(ASOBJS:.o=.s)
LINTFLAGS=	-ax -Dsun -DA_OUT
CLEANFILES +=	$(LINTOUT)


.KEEP_STATE:

all:		$(LIBS)

install:	all $(ROOTLIBS) $(ETCLIBS)

$(LIBS):	pics $(PICS)
		$(LD) -o $@ -dy -G $(DYNFLAGS) $(PICS) $(LDLIBS)
		$(POST_PROCESS_SO)

lint:		$(LINTOUT)

$(LINTOUT):	$(SRCS)
		$(LINT.c) $(SRCS) > $(LINTOUT) 2>&1

include		../../../../lib/Makefile.targ

$(ETCLIBDIR)/%:	%
		$(INS.file)
