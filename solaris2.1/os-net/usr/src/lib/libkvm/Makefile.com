#
#ident	"@(#)Makefile.com	1.41	92/07/14 SMI"
#
# Copyright (c) 1989,1990 by Sun Microsystems, Inc.
#
# lib/libkvm/Makefile.com
#
# to be included by kernel-architecture makefiles in local subdirectories.
# The builds in those subdirectories permit the NSE to track separate
# kernel-architecture dependencies
#

LIBRARY= libkvm.a

OBJECTS= kvmgetcmd.o kvmgetu.o kvmnextproc.o kvmnlist.o kvmopen.o kvmrdwr.o

# include library definitions
include ../../../lib/Makefile.lib

# override default ARCH value
ARCH=	$(KARCH)

ROOTARCHDIR=		$(ROOT)/$(ARCH)
ROOTARCHUSRDIR=		$(ROOTARCHDIR)/usr
ROOTARCHKVMDIR=		$(ROOTARCHUSRDIR)/kvm
ROOTKVMDIR=		$(ROOT)/usr/kvm

IFLAGS =	-I.. -I$(ROOT)/usr/share/src/uts/$(ARCH)

CPPFLAGS = -D_KMEMUSER -D_MACHDEP -D$(ARCH) $(IFLAGS) $(CPPFLAGS.master)
#CPPFLAGS += -D_KVM_DEBUG

LIBS += $(DYNLIB)
VERS = .1

CLOBBERFILES += test
CLEANFILES += test

# build rules
objs/%.o pics/%.o : ../%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

$(ROOTARCHKVMDIR)/$(DYNLIB) := FILEMODE= 755

.KEEP_STATE:

all: $(LIBS)

test: ../test.c
	$(CC) $(CPPFLAGS) ../test.c -o test -lkvm -lelf

# XXX - see `funky kludge' below...
$(ROOTLIBDIR)/%: %
	$(BUILD.links)

$(ROOTARCHDIR) $(ROOTARCHUSRDIR) $(ROOTARCHKVMDIR):
	$(INS.dir)

$(ROOTKVMDIR)/% $(ROOTARCHKVMDIR)/%: %
	$(INS.file)

# default dynamic library symlink
INS.kvmlink=            -$(RM) $@; $(LN) $(ROOTARCHKVMDIR)/$(LIBLINKS)$(VERS) $@
$(CH)INS.kvmlink=       -$(RM) $@; $(SYMLINK) $(LIBLINKS)$(VERS) $@

$(ROOTARCHKVMDIR)/$(LIBLINKS):  $(ROOTARCHKVMDIR)/$(LIBLINKS)$(VERS)
	$(INS.kvmlink)

# include library targets
include ../../../lib/Makefile.targ

# additional libkvm specific targets

# XXX - funky kludge here... Nse can't deal with a symbolic link in
#	the target area which is referenced as part of the build. Hence,
#	unless we are installing as root (which had also better not
#	happen in the /proto target area) install two unique instances
#	of the file. For a `real' installation, the files are in the
#	directory $(ROOT)/usr/kvm, while symlinks point to there from
#	$(ROOT)/usr/lib.
BUILD.links =		$(INS.file)
$(CH)BUILD.links =	$(RM) $@; $(SYMLINK) ../kvm/$(@F) $@

ROOTKVMLINKS =	$(ROOTARCHKVMDIR)/$(LIBLINKS)
ROOTKVMLIBS =	$(LIBS:%=$(ROOTARCHKVMDIR)/%)

