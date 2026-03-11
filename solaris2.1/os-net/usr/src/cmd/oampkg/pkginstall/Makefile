#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/pkginstall/Makefile
#
PROG=		pkginstall
TXTS=		$(PROG).mk

OBJECTS=	quit.o check.o dockspace.o cppath.o getbase.o getinst.o \
		merginfo.o reqexec.o instvol.o main.o backup.o \
		sortmap.o pkgvolume.o predepend.o pkgenv.o
SRCS=		$(OBJECTS:.o=.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

GENERAL=	../hdrs
CPPFLAGS=	-I$(GENERAL) $(CPPFLAGS.master)
LIBINST=	../libinst/libinst.a
LIBPKG=		-lpkg
LIBADM=		-ladm
LDLIBS=		$(LDLIBS.cmd) $(LIBINST) $(LIBPKG) $(LIBADM) -lintl

ROOTPKGBIN=	$(ROOT)/usr/sadm/install/bin
ROOTPKGBINPROG=	$(PROG:%=$(ROOTPKGBIN)/%)
FILEMODE=	0500
OWNER=		root
GROUP=		sys

.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$(OBJECTS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTPKGBINPROG)

$(ROOTPKGBIN)/%: %
	$(INS.file)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../../Makefile.targ
