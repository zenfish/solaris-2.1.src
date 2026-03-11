#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/devmgmt/getvol/Makefile
#

PROG= getvol
TXTS= $(PROG).mk

include ../../Makefile.cmd

LDLIBS +=	-ladm -lpkg -lintl

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTPROG)

clean:

lint:   lint_PROG

include ../../Makefile.targ
