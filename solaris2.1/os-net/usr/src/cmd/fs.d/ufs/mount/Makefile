#
#ident	"@(#)Makefile	1.8	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		ufs
PROG=		mount
ATTMK= $(PROG)

include		../../Makefile.fstype

LDLIBS += -lintl
OBJS=		$(PROG).o realpath.o
SRCS=		$(OBJS:%.o=%.c)

$(PROG) $(STATIC):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

lint:	lint_SRCS

clean:     
	-$(RM) $(OBJS)
