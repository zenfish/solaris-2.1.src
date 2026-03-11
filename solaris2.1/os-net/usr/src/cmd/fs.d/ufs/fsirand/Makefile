#
#ident	"@(#)Makefile	1.1	92/03/05 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# cmd/fs.d/ufs/fsirand/Makefile

FSTYPE=		ufs
LIBPROG=	fsirand

OTHERINSTALL=	$(ROOTUSRSBIN)/$(LIBPROG)
LINKVALUE=	../lib/fs/$(FSTYPE)/$(LIBPROG)

include		../../Makefile.fstype

lint:		lint_PROG

$(ROOTUSRSBIN)/$(LIBPROG):	FRC
		-$(RM) $@; $(SYMLINK) $(LINKVALUE) $@

FRC:
