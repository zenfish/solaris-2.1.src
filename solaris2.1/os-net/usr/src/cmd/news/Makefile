#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= news 

include ../Makefile.cmd

VARNEWSD= $(ROOT)/var/news
DIRS= $(VARNEWSD)
DIRS := OWNER = root
DIRS := GROUP = sys

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(DIRS) $(ROOTPROG)

$(DIRS):
	$(INS.dir)

clean:

lint:	lint_PROG

include ../Makefile.targ
