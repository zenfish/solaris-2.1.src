#
#ident "@(#)Makefile	1.18 92/01/10 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# Makefile from UCB modified for SunOS/SVr4 ... optimizing, shared
# library, etc.
#
# lib/libtcl/Makefile
#

LIBRARY= 	libtcl.a
TCLTEST=	tclTest
SVR4_FLAG=	-DSVR4

# Tcl script library.
# WARNING!!  THIS MAY BE CHANGED TO BE RESOLVED AT RUN-TIME!!!
TCL_LIBRARY=	/usr/local/lib/tcl

# include library definitions
include ../Makefile.lib

TXTS =		$(TCLTEST).c

OBJECTS= 	regexp.o tclAssem.o tclBasic.o tclCkalloc.o tclCmdAH.o \
		tclCmdIL.o tclCmdMZ.o tclExpr.o tclGet.o tclHash.o \
		tclHistory.o tclParse.o tclProc.o tclUtil.o tclVar.o \
 		panic.o tclEnv.o tclGlob.o tclUnixAZ.o tclUnixStr.o \
		tclUnixUtil.o strerror.o strtoul.o

# ANSI-C procedure prototypes are turned on by default if supported
# by the compiler.  To turn them off, set ANSI_PROTO to -DNO_PROTOTYPE
ANSI_PROTO=

CPPFLAGS=	$(SVR4_FLAG) $(ANSI_PROTO) -I. $(CPPFLAGS.master) \
		-DTCL_LIBRARY=\"$(TCL_LIBRARY)\"

LINTFLAGS=	-hz
ARFLAGS=	cr
AROBJS=		`$(LORDER) $(OBJS) | $(TSORT)`
CLEANFILES +=	$(TCLTEST) $(LINTLIB) $(LINTOUT)

# conditional assignments
$(TCLTEST):=	LDLIBS=$(LIBRARY)

.KEEP_STATE:

all:		$(LIBS) $(TXTS)

# We don't officially support TCL as a general purpose language,
# so we don't install the library into $ROOT/usr/lib
install:	all

install_h:

lint:		$(LINTLIB)

# tclTest can be built from default rules, using its LDLIBS above

# include library targets
include ../Makefile.targ
