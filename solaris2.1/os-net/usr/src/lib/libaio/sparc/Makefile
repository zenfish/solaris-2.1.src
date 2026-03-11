#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# libaio/sparc/Makefile

# placeholder
LIBRARY = libaio.a
VERS = .1


COMDIR=		../common
INCLIST=	-I. -I$(COMDIR) -Iinc -I../../libc/inc

#local objects
#
COMOBJS= asynchlwp.o close.o fork.o exit.o execve.o mutex.o \
    subr.o ma.o

STD_MACHOBJS = lwpcreate.o  lwp_get_id.o lock.o lwp_continue.o \
	lwp_kill.o lwp_state.o lwp_exit.o lwp_cv_broadcast.o lwp_wait.o

NONSTD_MACHOBJS = lwp_mutex_enter.o lwp_mutex_exit.o  \
	lwp_cv_signal.o lwp_cv_wait.o\
	pread.o pwrite.o aio_kill.o

OBJECTS= $(COMOBJS) $(STD_MACHOBJS) $(NONSTD_MACHOBJS)

#include library definitions
include		../../Makefile.lib

# rtld build rules, all pic for now
pics/%.o:	./%.s
		$(BUILD.s)
		$(POST_PROCESS_O)

pics/%.o:	 ../common/%.c
		$(COMPILE.c) -o $@ $<
		$(POST_PROCESS_O)

LIBS = $(DYNLIB)
CPPFLAGS=	$(INCLIST) $(CPPFLAGS.master)
ASFLAGS=	-K pic -P -D_SYS_SYS_S -D_LOCORE -D_ASM -DPIC -DLOCORE $(CPPFLAGS)
DYNFLAGS=	 -h $(DYNLIB) -ztext
BUILD.s=	$(AS) $(ASFLAGS) $< -o $@

$(ROOTLIBDIR)/$(DYNLIB):=	FILEMODE = 755

# list of sources for lint
SRCS=		$(COMOBJS:%.o=../common/%.c)  $(MACHOBJS:.o=.c)
LINTFLAGS +=	-Dsun -DDEBUG
CLEANFILES +=	$(LINTOUT)

.KEEP_STATE:

all:		$(DYNLIB)

install:	$(ROOTLINKS) $(DYNLIB)

include ../../Makefile.targ

lint:		$(LINTOUT)

$(LINTOUT):	$(SRCS)
		$(LINT.c) $(SRCS) > $(LINTOUT) 2>&1

