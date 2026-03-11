#
#ident	"@(#)Makefile	1.4	91/05/04 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG= reboot

include ../Makefile.cmd

FILEMODE=	755

ROOTSYMLINK= $(ROOTETCPROG)

.KEEP_STATE:

all: $(PROG) $(PROG).mk

LDLIBS += -lc2

install: all $(ROOTUSRSBINPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../usr/sbin/$(PROG) $@

clean:

lint:	lint_PROG

include ../Makefile.targ
