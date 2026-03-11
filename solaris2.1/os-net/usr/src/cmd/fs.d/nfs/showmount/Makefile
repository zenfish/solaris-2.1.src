#
#ident	"@(#)Makefile	1.10	92/07/14 SMI"	/* */
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		nfs
LIBPROG=	showmount
ATTMK=		$(LIBPROG)

OTHERINSTALL=	$(ROOTUSRSBIN)/$(LIBPROG)
LINKVALUE=	../lib/fs/$(FSTYPE)/$(LIBPROG)

include		../../Makefile.fstype

OBJS= 		$(LIBPROG).o mountxdr.o
SRCS=		$(OBJS:%.o=%.c)

LDLIBS +=	-lnsl -lintl

$(LIBPROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:	lint_SRCS

$(ROOTUSRSBIN)/$(LIBPROG):	FRC
		$(RM) $@; $(SYMLINK) $(LINKVALUE) $@

FRC:

clean:     
	$(RM) $(OBJS)

