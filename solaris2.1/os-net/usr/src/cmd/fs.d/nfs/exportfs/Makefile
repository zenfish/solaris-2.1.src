#
#ident	"@(#)Makefile	1.11	92/08/12 SMI"	/* SVr4 1.11 */
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=		exportfs
SRCS=		exportfs.sh

include		../../../Makefile.cmd

all:	$(PROG)

install: all $(ROOTUSRSBINPROG)

clean clobber:
	$(RM) $(PROG)
