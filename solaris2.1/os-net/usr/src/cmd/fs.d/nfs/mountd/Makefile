#
#ident	"@(#)Makefile	1.12	92/07/14 SMI"	/* SVr4.0 1.17 */
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		nfs
TYPEPROG=	mountd
ATTMK=		$(TYPEPROG)

include		../../Makefile.fstype

OBJS= 		rpc.mountd.o issubdir.o mountxdr.o exportent.o \
		sharetab.o
SRCS=		$(OBJS:%.o=%.c)
LDLIBS +=		-lnsl -lintl

$(TYPEPROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:	lint_SRCS

clean:     
	$(RM) $(OBJS)

