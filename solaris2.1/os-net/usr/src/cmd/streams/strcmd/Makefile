#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= strchg strconf
SRCS= $(PROG:%=%.c)

include ../../Makefile.cmd

OWNER= root
GROUP= root

.KEEP_STATE:

all: $(PROG) strcmd.mk

install: all $(ROOTPROG)

clean:

lint: lint_SRCS

include ../../Makefile.targ
