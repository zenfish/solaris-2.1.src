#
# Copyright (c) 1980 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
#	@(#)Makefile 1.32 92/07/14 SMI; from UCB 5.4 5/28/86
#
#	dump.h			header file
#	dumpitime.c		reads /etc/dumpdates
#	dumpmain.c		driver
#	dumpoptr.c		operator interface
#	dumptape.c		handles the mag tape and opening/closing
#	dumptraverse.c		traverses the file system
#	lftw.c			fixed version of ftw(3)
#	partial.c		partial filesystem dump support
#	unctime.c		undo ctime
#
# CPPFLAGS:
#	DEBUG			use local directory to find ddate and dumpdates
#	PARTIAL			enable partial filesystem dump support
#	TDEBUG			trace out the process forking
#	USG			build on a System V system
#

FSTYPE=		ufs
LIBPROG=	ufsdump

ROOTDUMPDATES=	$(ROOTETC)/dumpdates
ROOTLINK=	$(ROOTUSRSBIN)/$(LIBPROG)
OTHERINSTALL=	dumpdates $(ROOTDUMPDATES) $(ROOTLINK)
LINKVALUE=	../lib/fs/$(FSTYPE)/$(LIBPROG)

include		../../Makefile.fstype

LDLIBS +=	-lsocket -lnsl -ladm # -ldl_stubs -lnis -ltcpip -lstraddr -lnsl

$(ROOTLIBFSPROG):=	FILEMODE=	06555
$(ROOTLIBFSPROG):=	OWNER=		root
$(ROOTLIBFSPROG):=	GROUP=		tty
$(ROOTDUMPDATES):=	FILEMODE=	0664
$(ROOTDUMPDATES):=	OWNER=		sysadm
$(ROOTDUMPDATES):=	GROUP=		sys

OBJS=	dumpitime.o dumpmain.o dumpoptr.o dumptape.o dumptraverse.o unctime.o \
	dumprmt.o partial.o lftw.o
SRCS=	$(OBJS:%.o=%.c)

CPPFLAGS += -DPARTIAL -DUSG

$(LIBPROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

dumpdates:
	cp /dev/null dumpdates

lint:
	$(LINT.c) $(SRCS) | egrep -v 'possible pointer alignment'

clean:     
	$(RM) $(OBJS)

$(ROOTLINK):	FRC
	-$(RM) $@; $(SYMLINK) $(LINKVALUE) $(ROOTLINK)

FRC:

