#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		ufs
LIBPROG=	quotacheck
ATTMK=		$(LIBPROG)

OTHERINSTALL=	$(ROOTUSRSBIN)/$(LIBPROG)
LINKVALUE=	../lib/fs/$(FSTYPE)/$(LIBPROG)

include		../../Makefile.fstype
LDLIBS	+=	-ladm -ldl
OBJS=		quotacheck.o
FSOBJS=		preenlib.o
FSSRCS=		../../preenlib.c
SRCS=		$(OBJS:.o=.c)

lint:		lint_PROG

$(FSOBJS): $(FSSRCS)
	$(COMPILE.c) -o $@ $(FSSRCS)

$(LIBPROG):	$(OBJS) $(FSOBJS)
		$(LINK.c) -o $@ $(OBJS) $(FSOBJS) $(LDLIBS)
		$(POST_PROCESS)

clean:
	-$(RM) $(OBJS) $(FSOBJS)

$(ROOTUSRSBIN)/$(LIBPROG):	FRC
		-$(RM) $@; $(SYMLINK) $(LINKVALUE) $@

FRC:

