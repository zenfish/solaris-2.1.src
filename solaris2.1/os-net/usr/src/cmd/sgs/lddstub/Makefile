#
#ident	"@(#)Makefile	1.6	92/09/25 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=		lddstub
SRCS=		lddstub.s
OBJS=		$(SRCS:%.s=%.o)

include		../../Makefile.cmd

ASFLAGS=	-P -D_ASM
LDFLAGS=	-dy -e stub $(LDFLAGS.cmd)

.KEEP_STATE:

all:		$(PROG)

$(PROG):	$(OBJS)
		$(LD) -o $@ $(LDFLAGS) $(OBJS)

install:	all $(ROOTLIBPROG)

clean:
		$(RM) $(OBJS) $(CLEANFILES)

lint:

include		../../Makefile.targ
