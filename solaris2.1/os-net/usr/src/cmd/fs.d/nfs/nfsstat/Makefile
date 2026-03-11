#
#ident	"@(#)Makefile	1.3	92/08/26 SMI"	/* SVr4.0 1.12	*/
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

# include global command definitions; SRC should be defined in the shell.
# SRC is needed until RFE 1026993 is implemented.
include		$(SRC)/cmd/Makefile.cmd

FSTYPE=		nfs
PROG=		nfsstat

OBJS=		$(PROG).o
SRCS=		$(OBJS:%.o=%.c)
LDLIBS +=	-lkstat -lkvm -lelf

.KEEP_STATE:

all:		$(PROG)

ROOTSGIDPROG=   $(PROG:%=$(ROOTBIN)/%)
$(ROOTSGIDPROG) :=      FILEMODE=       02555
$(ROOTSGIDPROG) :=      GROUP=          sys

$(PROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTSGIDPROG)

lint:	lint_SRCS

clean:     
	-$(RM) $(OBJS)

include $(SRC)/cmd/Makefile.targ
