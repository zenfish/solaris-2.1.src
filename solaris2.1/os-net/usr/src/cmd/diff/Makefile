#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= diff diffh
SRCS=	$(PROG:%=%.c)
DIFF= diff
DIFFH= diffh

include ../Makefile.cmd

LDLIBS += -lintl

ROOTBINDIFF = $(DIFF:%=$(ROOTBIN)/%)
ROOTLIBDIFFH = $(DIFFH:%=$(ROOTLIB)/%)

.KEEP_STATE:

all: $(PROG) $(DIFF).mk

install: all $(ROOTBINDIFF) $(ROOTLIBDIFFH)

clean:

lint: lint_SRCS

include ../Makefile.targ
