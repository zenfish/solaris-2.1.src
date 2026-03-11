#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		ufs
LIBPROG=	labelit
ATTMK=		$(LIBPROG)

include		../../Makefile.fstype

LDLIBS += -lm

lint clobber :=	PROG = $(LIBPROG)

lint:		lint_PROG
