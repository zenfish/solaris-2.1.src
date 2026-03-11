#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= file
MAGIC= magic

include ../Makefile.cmd

LDLIBS += -lcmd -lelf -lw -lintl

ROOTETCMAGIC= $(MAGIC:%=$(ROOTETC)/%)

$(ROOTETCMAGIC) :=	FILEMODE =	$(LIBFILEMODE)

.KEEP_STATE:

all: $(PROG) $(MAGIC) $(PROG).mk

install: all $(ROOTPROG) $(ROOTETCMAGIC)

clean:

lint: lint_PROG

include ../Makefile.targ
