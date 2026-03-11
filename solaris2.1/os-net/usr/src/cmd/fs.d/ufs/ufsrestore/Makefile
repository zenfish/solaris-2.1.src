#
# Copyright (c) 1983 Regents of the University of California.
# All rights reserved.  The Berkeley software License Agreement
# specifies the terms and conditions for redistribution.
#
#	@(#)Makefile 1.30 92/03/06 SMI; from UCB 5.3 9/7/85
#

FSTYPE=		ufs
LIBPROG=	ufsrestore
ROOTLINK=	$(ROOTUSRSBIN)/$(LIBPROG)
OTHERINSTALL=	$(ROOTLINK)
LINKVALUE=	../lib/fs/$(FSTYPE)/$(LIBPROG)

include		../../Makefile.fstype

OBJS=	dirs.o interactive.o main.o restore.o symtab.o tape.o utilities.o
DUMPOBJS= dumprmt.o
DUMPSRCS= ../ufsdump/dumprmt.c
SRCS= $(OBJS:.o=.c) $(DUMPSRCS)

# A list of static libraries that use libdl_stubs which fakes the real
# dynamic linker by returning static symbols from the pre-linked libraries.
#
STATICLIBS = -ldl_stubs -lswitch -lnswfiles -lnswnis -lnswnisplus -lnswcompat -lsocket -ltcpip -lstraddr -lnsl
LDLIBS += -lsocket -lnsl $(STATICLIBS) -lintl
CPPFLAGS +=	-DUSG

$(ROOTLIBFSPROG):=	FILEMODE=	04555
$(ROOTLIBFSPROG):=	OWNER=		root

$(DUMPOBJS): $(DUMPSRCS)
	$(COMPILE.c) -o $@ $(DUMPSRCS)

$(LIBPROG):	$(OBJS) $(DUMPOBJS)
		$(LINK.c) -dn -o $@ $(OBJS) $(DUMPOBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:		lint_SRCS

clean:     
	-$(RM) $(OBJS) $(DUMPOBJS)

$(ROOTLINK):	FRC
		-$(RM) $@; $(SYMLINK) $(LINKVALUE) $(ROOTLINK)

FRC:

