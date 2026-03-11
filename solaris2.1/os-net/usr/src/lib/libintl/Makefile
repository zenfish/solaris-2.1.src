#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# lib/libintl/Makefile
#
LIBRARY= libintl.a
VERS = .1

OBJECTS= gettext.o wdresolve.o mail_conv.o

# include library definitions
include ../Makefile.lib

# library dependency
LDLIBS= -lw	# wdresolve.c needs it.

LINTFLAGS=

LIBS += $(DYNLIB)

# definitions for install_h target
HDRS=		libintl.h
ROOTHDRDIR=	$(ROOT)/usr/include
ROOTHDRS=	$(HDRS:%=$(ROOTHDRDIR)/%)

# set mode on installed header at same precedence as the
# conditionally assigned mode for the installed dynamic library.
# this avoids rebuilds caused by reinstallation of the header
# with alternating file modes.
$(ROOTHDRS) :=	FILEMODE= 644

# install rule for install_h target
$(ROOTHDRDIR)/%: %
	$(INS.file)


.KEEP_STATE:

all: $(LIBS) 

install: all $(ROOTLIBS) $(ROOTLINKS)

install_h: $(ROOTHDRS)

# include library targets
include ../Makefile.targ

