#
#ident	"@(#)Makefile	1.5	92/01/13 SMI"	/* SVr4.0 1.6.6.2 */
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/prtvtoc/Makefile
#

PROG= prtvtoc 
TXTS= $(PROG).mk

include ../Makefile.cmd

RELUSRSBIN=     ../usr/sbin
ROOTSYMLINK=    $(ROOTETC)/$(PROG)
OWNER=		root
GROUP=		sys
LDLIBS +=	-ladm

.KEEP_STATE:

all: $(PROG) $(TXTS)

install: all $(ROOTUSRSBINPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	-$(RM) $@; $(SYMLINK) $(RELUSRSBIN)/$(PROG) $@

clean:

lint:   lint_PROG

include ../Makefile.targ

