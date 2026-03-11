#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= diff3prog
SHFILES= diff3
CLOBBERFILES = $(SHFILES)

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(SHFILES) $(SHFILES).mk

$(SHFILES): $(SHFILES).sh
	$(RM) $(SHFILES)
	$(CP) $(SHFILES).sh $(SHFILES)

install: all $(ROOTSHFILES) $(ROOTLIBPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
