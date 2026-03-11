#
#ident	"@(#)Makefile.com	1.5	92/01/24 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# cmd/crash/Makefile.com
#

PROG=	crash
TXTS=	../$(PROG).mk

OBJS=	main.o base.o buf.o callout.o class.o cpu.o disp.o getsym.o init.o \
	kma.o kobj.o lck.o lock.o lockinfo.o lwp.o major.o map.o mutex.o \
	nfs.o page.o pcfs.o prnode.o proc.o pty.o resource.o \
	rfs.o rt.o search.o size.o sizenet.o snode.o status.o stream.o \
	symtab.o thread.o ts.o tty.o u.o ufs_inode.o util.o var.o vfs.o \
	vfssw.o vm.o vtop.o

# allow additional kernel-architecture dependent objects to be specified.

OBJS +=	$(KARCHOBJS)

SRCS=	$(OBJS:%.o=%.c)

include ../../Makefile.cmd

# override default ARCH value
ARCH=			$(KARCH)

ROOTARCHDIR=		$(ROOT)/$(ARCH)
ROOTARCHUSRDIR=		$(ROOTARCHDIR)/usr
ROOTARCHKVMDIR=		$(ROOTARCHUSRDIR)/kvm
ROOTARCHKVMPROG=	$(ROOTARCHKVMDIR)/$(PROG)

#
#	All directory ownerships are the bin/bin except for the machine
#	base directories. Default directory modes throughout.
#	The crash program itself in root/sys, set gid.
#
$(ROOTARCHDIR) $(ROOTARCHKVMPROG) :=	OWNER = root
$(ROOTARCHDIR) $(ROOTARCHKVMPROG) :=	GROUP = sys
$(ROOTARCHUSRDIR) $(ROOTARCHKVMDIR) :=	OWNER = bin
$(ROOTARCHUSRDIR) $(ROOTARCHKVMDIR) :=	GROUP = bin
FILEMODE = 2755

# These names describe the layout on the target machine

ROOTETCLINK=		$(ROOTETC)/$(PROG)
ROOTSBINLINK=		$(ROOTUSRSBIN)/$(PROG)

REL_ETC_KVM= ../usr/kvm
REL_SBIN_KVM= ../kvm

LDLIBS += -lkvm -lelf

IFLAGS = -I.. -I$(ROOT)/usr/share/src/uts/$(ARCH)

CPPFLAGS = -D_KMEMUSER -D_MACHDEP $(IFLAGS) $(CPPFLAGS.master)

# build rules

%.o: ../%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

.KEEP_STATE:

all: $(PROG) $(TXTS)

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

$(ROOTARCHDIR):
	$(INS.dir)

$(ROOTARCHUSRDIR): $(ROOTARCHDIR)
	$(INS.dir)

$(ROOTARCHKVMDIR): $(ROOTARCHUSRDIR)
	$(INS.dir)

$(ROOTARCHKVMDIR)/%:	% $(ROOTARCHKVMDIR)
	$(INS.file)

$(ROOTETCLINK):
	$(RM) $@; $(SYMLINK) $(REL_ETC_KVM)/$(PROG) $@

$(ROOTSBINLINK):
	$(RM) $@; $(SYMLINK) $(REL_SBIN_KVM)/$(PROG) $@

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

include ../../Makefile.targ
