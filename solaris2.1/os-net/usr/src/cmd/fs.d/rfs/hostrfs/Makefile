#
# ident	"@(#)Makefile	1.3	92/01/13 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/fs.d/rfs/hostrfs/Makefile

PROG=	hostrfs
TXTS=	$(PROG).mk

include	../../../Makefile.cmd

LDLIBS += -lnsl

.KEEP_STATE:

all:	$(PROG) $(TXTS)

install: all $(ROOTUSRSBINPROG)

lint:	lint_PROG

clean:

include ../../../Makefile.targ

