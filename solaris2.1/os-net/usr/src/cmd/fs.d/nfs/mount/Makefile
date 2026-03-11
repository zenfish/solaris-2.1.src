#
#ident	"@(#)Makefile	1.14	92/07/14 SMI"	/* 	*/
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

FSTYPE=		nfs
LIBPROG=	mount
ATTMK=		$(PROG)

# duplicate ROOTETCFSTYPE value needed for installation rule
ROOTETCFSTYPE = $(ROOT)/etc/fs/nfs
$(ROOTETCFSTYPE)/%: %.ps
	$(INS.rename)

include		../../Makefile.fstype

OBJS=	mount.o mountxdr.o bindresvport.o xdr_nlm.o
SRCS=	$(OBJS:%.o=%.c)
LDLIBS += -lnsl -lintl

# `PS[ps]' is meant to imply "partially static" because
# the version of mount_nfs(1) that goes in $(ROOT)/etc/fs/nfs
# is dynamic wrt ld.so, but static wrt all others.
PS =		$(LIBPROG:%=%.ps)
$(PS) := LDLIBS = $(NEEDU) -Bdynamic -ldl -Bstatic -lnsl -lintl -lc

ROOTPSPROG	= $(LIBPROG:%=$(ROOTETCFSTYPE)/%)
CLOBBERFILES	= $(LIBPROG) $(PS)

# We need to make these become externally available so
# that tcpip.so (ps) can find them at run time.
NEEDU=		-u t_optmgmt \
                -u sscanf \
                -u inet_netof \
                -u strpbrk \
		-u yp_get_default_domain \
		-u yp_first \
		-u strtok

.KEEP_STATE:

all:	$(LIBPROG) $(PS)

$(LIBPROG):	$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

$(PS):		$(OBJS)
		LD_OPTIONS=-I/etc/lib/ld.so.1 $(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	$(LIBPROG) $(PS) $(ROOTETCFSTYPE) $(ROOTPSPROG)

lint:	lint_SRCS

clean:     
	$(RM) $(OBJS)
