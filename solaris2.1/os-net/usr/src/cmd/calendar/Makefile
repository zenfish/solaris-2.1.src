#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= calprog
SHFILES= calendar
CLOBBERFILES = $(SHFILE)

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(SHFILES) $(SHFILES).mk

$(SHFILES): $(SHFILES).sh
	-$(RM) $(SHFILES)
	$(CP) $(SHFILES).sh $(SHFILES)

install: all $(ROOTSHFILES) $(ROOTLIBPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
