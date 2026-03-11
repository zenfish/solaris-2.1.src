#
# Makefile for "ifconfig" 
#
# "@(#)Makefile 1.8     92/03/06 SMI"
#

PROG =		ifconfig
OBJS=		nisplus_common.o switch_err.o getmaskbyaddr.o ifconfig.o revarp.o
SRCS=		$(OBJS:%.o=%.c)

# duplicate ROOTSBIN value needed for installation rule
ROOTSBIN = $(ROOT)/sbin
$(ROOTSBIN)/%: %.ps
	$(INS.rename)

include ../../../Makefile.cmd

CPPFLAGS +=     -DSYSV -DSTRNET -DBSD_COMP
LDLIBS +=       -lsocket -lnsl

# `PS[ps]' is meant to imply "partially static" because
# the version of ifconfig(1) that goes in $(ROOT)/sbin
# is dynamic wrt ld.so, but static wrt all others.
PS = $(PROG:%=%.ps)
$(PS) := LDLIBS = $(NEEDU) -Bdynamic -ldl -Bstatic -lsocket -lnsl -lintl -lc
$(PS) := LDFLAGS = -dy $(LDFLAGS.cmd)
ROOTPSPROG = $(PROG:%=$(ROOTSBIN)/%)
CLOBBERFILES = $(PS)
#
# We need to make these become externally available so
# that tcpip.so (ps) can find them at run time.
NEEDU=		-u t_optmgmt \
		-u sscanf \
		-u inet_netof \
		-u strpbrk \
		-u yp_get_default_domain \
		-u yp_first \
		-u strrchr \
		-u strncmp \
		-u strtok

.KEEP_STATE:

all:	$(PROG) $(PS)

$(PROG):$(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

$(PS):	$(OBJS)
	LD_OPTIONS=-I/etc/lib/ld.so.1 $(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTUSRSBINPROG)  $(ROOTPSPROG)

clean:
	$(RM) $(OBJS)

lint:	lint_SRCS

include ../../../Makefile.targ
