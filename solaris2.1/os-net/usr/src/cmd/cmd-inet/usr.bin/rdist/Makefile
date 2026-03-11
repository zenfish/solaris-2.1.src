#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/cmd-inet/usr.bin/rdist/Makefile

PROG=	rdist
OBJS=	docmd.o expand.o gram.o lookup.o main.o server.o
SRCS=	$(OBJS:.o=.c)

include ../../../Makefile.cmd

CPPFLAGS +=	-DSYSV -DSTRNET -DBSD_COMP
LDLIBS +=	-lsocket -lnsl -lgen

ROOTSYMLINK=	$(ROOT)/usr/ucb/$(PROG)

# conditional assignments
$(ROOTPROG) :=      FILEMODE=       04555
$(ROOTPROG) :=      OWNER=          root

.KEEP_STATE:

all: $(PROG) $(PROG).mk

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(ROOTPROG) $(ROOTSYMLINK)

$(ROOTSYMLINK):
	$(RM) $@; $(SYMLINK) ../bin/$(PROG) $@

clean:
	$(RM) $(OBJS)

lint:	lint_SRCS

include ../../../Makefile.targ

# explicit dependencies for NSE bootstrapping
gram.o: $(ROOT)/usr/include/malloc.h \
	$(ROOT)/usr/include/values.h
