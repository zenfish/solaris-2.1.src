#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= link 

include ../Makefile.cmd

OWNER= root
FILEMODE= 0500

.KEEP_STATE:

all: $(PROG) $(PROG).mk

install: all $(ROOTUSRSBINPROG)
	-$(RM) $(ROOTETCPROG)
	-$(SYMLINK) ../usr/sbin/$(PROG) $(ROOTETCPROG)

clean:

lint:	lint_PROG

include ../Makefile.targ
