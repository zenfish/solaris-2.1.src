#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= lnttys lnsxts lnxts

SRCS= $(PROG:%=%.sh)

include ../Makefile.cmd

OWNER= root
GROUP= root
FILEMODE= 0744

.KEEP_STATE:

all: $(PROG) lnttys.mk

install: all $(ROOTPROG)

clean:

lint:

include ../Makefile.targ
