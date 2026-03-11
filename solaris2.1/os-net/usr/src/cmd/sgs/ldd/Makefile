#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=		ldd
SRCS=		ldd.c

include		../../Makefile.cmd

CPPFLAGS +=	-I../include 
LDLIBS +=	-lelf 
LINTFLAGS +=	$(LDLIBS)

CLEANFILES +=	$(LINTOUT)

.KEEP_STATE:

all:		$(PROG)

install:	all $(ROOTPROG)

clean:
		$(RM) $(CLEANFILES)

lint:		$(LINTOUT)

$(LINTOUT):	$(SRCS)
		$(LINT.c) $(SRCS) > $(LINTOUT) 2>&1

include		../../Makefile.targ
