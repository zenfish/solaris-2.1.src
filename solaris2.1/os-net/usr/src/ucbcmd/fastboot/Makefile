#ident	"@(#)Makefile	1.1	90/04/28 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

SHFILES= fastboot
CLOBBERFILES= $(SHFILES)

SHSRCS= $(SHFILES:%=%.sh)

include ../Makefile.ucbcmd

.KEEP_STATE:

all: $(SHFILES) $(SHFILES).mk

%: %.sh
	$(CP) $< $@

install: all $(ROOTBIN) $(ROOTSHFILES)

clean:

lint:

include ../Makefile.ucbtarg

