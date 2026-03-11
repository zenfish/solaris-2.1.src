#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= more
DATA= more.help

include ../Makefile.cmd

LDLIBS += -lcmd -lcurses -lgen -lintl

ROOTLIBDATA= $(DATA:%=$(ROOTLIB)/%)

$(ROOTLIBDATA) :=	FILEMODE =	0644

.KEEP_STATE:

all: $(PROG) $(DATA) $(PROG).mk

install: all $(ROOTPROG) $(ROOTLIBDATA)
	$(RM) $(ROOTBIN)/page
	$(LN) $(ROOTPROG) $(ROOTBIN)/page

clean:

lint:	lint_PROG

include ../Makefile.targ
