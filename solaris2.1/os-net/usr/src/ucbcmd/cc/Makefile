#ident	"@(#)Makefile	1.3	92/08/12 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

SHFILES= cc
CLOBBERFILES= $(SHFILES)

SHSRCS= $(SHFILES:%=%.sh)

include ../Makefile.ucbcmd

.KEEP_STATE:

all: $(SHFILES) $(SHFILES).mk

install: all $(ROOTBIN) $(ROOTSHFILES)

clean:

lint:

include ../Makefile.ucbtarg

