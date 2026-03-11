#
#ident	"@(#)Makefile	1.8	92/06/17 SMI"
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

OPTFLAG = -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

CPPFLAGS += $(OPTFLAG)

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
		
.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$$(OBJS)
		LD_OPTIONS="-I/etc/lib/ld.so.1" $(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

strip::
	strip $(PROG)
	mcs -d $(PROG)
	mcs -a ${MCSSTRING} $(PROG)

lint:		lint_SRCS

clean:
	$(RM) $(OBJS) $(PROG)
