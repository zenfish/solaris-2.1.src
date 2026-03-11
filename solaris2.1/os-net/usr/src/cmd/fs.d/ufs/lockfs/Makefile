#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

FSTYPE=		ufs
LIBPROG=	lockfs
ATTMK=		$(LIBPROG)

OTHERINSTALL=	$(ROOTUSRSBIN)/$(LIBPROG)
LINKVALUE=	../lib/fs/$(FSTYPE)/$(LIBPROG)

include		../../Makefile.fstype

LDLIBS += -lc2

lint:		lint_PROG

$(ROOTUSRSBIN)/$(LIBPROG):	FRC
	$(RM) $@; $(SYMLINK) $(LINKVALUE) $@

FRC:
