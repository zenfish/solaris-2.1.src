#
#ident	"@(#)Makefile	1.10	92/07/12 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/admintool/Makefile
#
PROG=		admintool

SHFILES =

TXTS =

OBJECTS=	admintool.o disp_env.o

SRCS=		$(OBJECTS:.o=.c)

include ../Makefile.cmd

# where to find the header files
CPPFLAGS=	$(CPPFLAGS.master)

# where to find the libraries
LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc

LDLIBS +=	$(LIBADMAPM) -lintl 

# what gets installed, and where

.KEEP_STATE:

all:		$(PROG)

$(PROG):	$(OBJECTS)
		$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTPROG)

install_h:

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ
