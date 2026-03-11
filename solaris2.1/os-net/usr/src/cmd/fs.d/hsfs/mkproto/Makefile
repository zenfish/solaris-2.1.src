#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		hsfs
LIBPROG=	mkproto
ATTMK= 		$(LIBPROG)

include		../../Makefile.fstype

OBJS=		main.o dlist.o dlist_path.o dlist_proto.o \
		iso.o util.o
HSFSDIR=	$(SRC)/cmd/fs.d/hsfs
SRCS=		$(OBJS:%.o=%.c)

mkproto:	$(OBJS)
		$(LINK.c) -o $@ $(OBJS)
		$(POST_PROCESS)

%.o:	$(HSFSDIR)/%.c
	$(COMPILE.c) $<

lint:	lint_SRCS

clean:     
	-$(RM) $(OBJS)
