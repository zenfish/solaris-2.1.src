#
#ident	"@(#)Makefile	1.6	92/03/19 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/bpgetfile/Makefile
#

PROG =		bpgetfile

OBJS =		bpgetfile.o

SRCS =		$(OBJS:.o=.c)

TXTS =

NATIVECC =	$(CC)

include ../Makefile.cmd

CLOBBERFILES =

# Following variable definitions borrowed from /usr/src/cmd/cmd-inet/usr.sbin/Makefile
# rules for /sbin/hostconfig.

LDLIBS = $(NEEDU) -Bdynamic -ldl -Bstatic -lsocket -lnsl -lintl -lrpcsvc  -lstraddr -lc
LDFLAGS += -dy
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
		-u strtok \
		-u t_alloc \
		-u memset \
		-u t_free \
		-u t_unbind
		
#Following variable defines protections under which commands should be installed.
FILEMODE =	0755

.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$$(OBJS)
		LD_OPTIONS="-I/etc/lib/ld.so.1" $(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTSBINPROG)

lint:		lint_SRCS

clean:
	$(RM) $(OBJS)

include ../Makefile.targ
