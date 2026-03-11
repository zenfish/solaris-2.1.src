#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=	strace strerr strclean

include ../../Makefile.cmd

FILEMODE= 0100
OWNER= root
GROUP= sys

.KEEP_STATE:

all: $(PROG) str.mk

install: all $(ROOTUSRSBINPROG)
	-$(RM) $(ROOTBIN)/strace
	-$(RM) $(ROOTBIN)/strerr
	-$(RM) $(ROOTBIN)/strclean
	-$(SYMLINK) ../sbin/strace $(ROOTBIN)/strace
	-$(SYMLINK) ../sbin/strerr $(ROOTBIN)/strerr
	-$(SYMLINK) ../sbin/strclean $(ROOTBIN)/strclean

clean:

lint:	lint_PROG

include ../../Makefile.targ
