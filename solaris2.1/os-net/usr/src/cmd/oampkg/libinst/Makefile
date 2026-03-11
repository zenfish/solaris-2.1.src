#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/libinst/Makefile
#
LIBRARY=	libinst.a

OBJECTS=	copyf.o     dockdeps.o   echo.o      eptstat.o   finalck.o \
		lockinst.o  ocfile.o     pathdup.o   pkgdbmerg.o procmap.o \
		psvr4ck.o   ptext.o      putparam.o  qreason.o   qstrdup.o \
		setadmin.o  setlist.o    srcpath.o   stub.o

# include library definitions
include ../../../lib/Makefile.lib
TEXT_DOMAIN= SYS_ADMIN

GENERAL=	../hdrs
CPPFLAGS=	-I$(GENERAL) $(CPPFLAGS.master)
LINTOUT=	lint.out
CLEANFILES=	$(LINTOUT) $(LINTLIB)

.KEEP_STATE:

all: 		$(LIBS) $(TXTS)

install:	all

lint:		$(LINTLIB)

# include library targets
include ../../../lib/Makefile.targ
