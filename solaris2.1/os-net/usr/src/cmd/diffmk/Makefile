#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"        /* SVr4.0 1.2  */
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= diffmk

include ../Makefile.cmd

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): $(PROG).sh
	$(RM) $@
	sed -e "s/TEXT_DOMAIN/${TEXT_DOMAIN}/g" $(PROG).sh > $@
	chmod +x $@
	

install: all $(ROOTPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
