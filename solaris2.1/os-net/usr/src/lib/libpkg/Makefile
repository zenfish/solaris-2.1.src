#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libpkg/Makefile
#
LIBRARY= libpkg.a

OBJECTS= \
dstream.o     logerr.o      pkgxpand.o    srchcfile.o \
gpkglist.o    mappath.o     ppkgmap.o     tputcfent.o \
canonize.o    gpkgmap.o     pkgexecl.o    progerr.o   \
verify.o      ckvolseq.o    isdir.o       pkgexecv.o  \
putcfile.o    cvtpath.o     pkgmount.o    rrmdir.o    \
devtype.o     pkgtrans.o    runcmd.o      pkglocale.o \
ckparam.o

# include library definitions
include ../Makefile.lib

CPPFLAGS=	-I. $(CPPFLAGS.master)
LINTFLAGS=	-u
LINTOUT=	lint.out
CLEANFILES=	$(LINTOUT) $(LINTLIB)
TEXT_DOMAIN= SYS_ADMIN

.KEEP_STATE:

all: $(LIBS) $(TXTS)

install: all $(ROOTLIBS)

lint:	$(LINTLIB)

# include library targets
include ../Makefile.targ
