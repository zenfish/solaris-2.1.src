#
# ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/lp/cmd/lpsched/lpsched/Makefile
#

PROG=		lpsched

include		../../../Makefile.lp

# See comments in lpsched.mk about these flags

#CHECK_CHILDREN	= -DCHECK_CHILDREN
LOST_LOCK	= -DLOST_LOCK
#MALLOC_3X	= -DMALLOC_3X -DDEF_MXFAST=32 -DDEF_NLBLKS=32 -DDEF_GRAIN=4
#LDMALLOC	= -lmalloc
#TRACE_MALLOC	= -DTRACE_MALLOC
#LDDEBUG	= malloc/mymalloc.c
POLL_BSDSYSTEMS = -DPOLL_BSDSYSTEMS

# Doing -DDEBUG allows some nice log files to be generated
# with the -d option, so don't let the top level makefile
# override this feature.

MYDEBUG=	-DDEBUG $(TRACE_MALLOC) $(MALLOC_INC) $(POLL_BSDSYSTEMS)

CPPFLAGS =	-I. -I$(LPINC) $(MYDEBUG)	\
		$(CHECK_CHILDREN)		\
		$(LOST_LOCK)			\
		$(MALLOC_3X)			\
		$(CPPFLAGS.master)

HDRS=				\
		nodes.h		\
		dispatch.h	\
		validate.h	\
		lpsched.h

SRCS=				\
		alerts.c	\
		cancel.c	\
		checkchild.c	\
		daisyforms.c	\
		disena.c	\
		disp1.c		\
		disp2.c		\
		disp3.c		\
		disp4.c		\
		disp5.c		\
		disptab.c	\
		dowait.c	\
		exec.c		\
		faults.c	\
		files.c		\
		flt.c		\
		fncs.c		\
		getkey.c	\
		getpwent.c	\
		getstatus.c	\
		init.c		\
		log.c		\
		lpfsck.c	\
		lpsched.c	\
		msgs.c		\
		notify.c	\
		pickfilter.c	\
		ports.c		\
		putjob.c	\
		rexec.c		\
		requeue.c	\
		rstatus.c	\
		schedule.c	\
		status.c	\
		terminate.c	\
		validate.c

OBJS=		$(SRCS:.c=.o)

TXTS=		$(PROG).mk

LPLIBS =			\
		$(LIBMSG)	\
		$(LIBFRM)	\
		$(LIBREQ)	\
		$(LIBPRT)	\
		$(LIBCLS)	\
		$(LIBACC)	\
		$(LIBFLT)	\
		$(LIBUSR)	\
		$(LIBOAM)	\
		$(LIBLP)	\
		$(LIBSEC)	\
		$(LIBSYS)

SYSLIBS=	-lcurses -lgen -lcurses -lnsl

LDLIBS +=	$(LPLIBS) $(SYSLIBS) -lintl

ROOTSYMLNKPROG =	$(ROOTLIBPROG)
SYMLNKDEST =		lp/$(PROG)

.KEEP_STATE:

all:		$(TXTS) $(PROG)

$(PROG):	$(OBJS)
		$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTLIBLPPROG) $(ROOTSYMLNKPROG)

$(ROOTSYMLNKPROG) :
		$(RM) $@; $(SYMLINK) $(SYMLNKDEST) $@

clean:
		$(RM) $(OBJS)

strip:
		$(STRIP) $(PROG)

lint:		lint_SRCS

include		../../../../Makefile.targ
