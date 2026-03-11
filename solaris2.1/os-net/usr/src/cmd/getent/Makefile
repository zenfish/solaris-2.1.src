#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=	getent

include ../Makefile.cmd

OBJECTS=	getent.o dogetpw.o dogetgr.o
SRCS=	$(OBJECTS:.o=.c)

LDLIBS	+= -lintl

.KEEP_STATE:

all: $(PROG)

$(PROG): $(OBJECTS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG)

clean:
	$(RM) $(OBJECTS)

lint:	lint_SRCS

include ../Makefile.targ
