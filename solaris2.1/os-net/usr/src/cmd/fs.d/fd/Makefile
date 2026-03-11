#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		fd
ATTMK=		$(FSTYPE)
NULLPROG=	fsck
LIBPROG=	mount $(NULLPROG)

include		../Makefile.fstype

LDLIBS += -lintl

ROOTLIBNULLPROG= $(NULLPROG:%=$(ROOTLIBFSTYPE)/%)

lint:		lint_PROG

$(NULLPROG):
	$(CP) /dev/null $(NULLPROG)

