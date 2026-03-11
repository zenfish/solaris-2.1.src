#
#pragma ident	"@(#)Makefile	1.5	92/07/22 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devlinks/libdevfs/Makefile
#
LIBRARY=	libdevfs.a

OBJECTS=	devfswalk.o devfssubr.o

# include library definitions
include ../../../lib/Makefile.lib

GENERAL=	../hdrs
CPPFLAGS +=	-I$(GENERAL) -v

LINTOUT=	lint.out
CLEANFILES=	$(LINTOUT) $(LINTLIB)

.KEEP_STATE:

all: 		$(LIBS)

install:	all

lint:		$(LINTLIB)

# include library targets
include ../../../lib/Makefile.targ
