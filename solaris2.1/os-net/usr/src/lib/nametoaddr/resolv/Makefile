#
#ident	"@(#)Makefile	1.6	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
#
LIBRARY= 	resolv.a
VERS= .1

RESOLVOBJS=	gthostnamadr.o res_comp.o \
		res_debug.o res_init.o \
		res_mkquery.o res_query.o \
		res_send.o sethostent.o \
		strcasecmp.o

INETOBJS=	bindresvport.o byteorder.o \
		ether_addr.o getnetbyaddr.o \
		getnetbyname.o getnetent.o \
		getproto.o getprotoent.o \
		getprotoname.o getservent.o \
		gtservbyname.o gtservbyport.o \
		inet_addr.o inet_lnaof.o \
		inet_mkaddr.o inet_netof.o \
		inet_network.o rcmd.o \
		rexec.o ruserpass.o

SOCKOBJS=	accept.o bind.o \
		connect.o socket.o \
		socketpair.o \
		shutdown.o getsockopt.o \
		setsockopt.o listen.o \
		receive.o select.o \
		send.o _conn_util.o \
		_utility.o \
		getsocknm.o getpeernm.o \
		setsocknm.o setpeernm.o \
		s_ioctl.o

OBJECTS=	resolv.o $(RESOLVOBJS) $(INETOBJS) $(SOCKOBJS)

#
# build rules for source in subdirectories
#

objs/%.o profs/%.o pics/%.o: libsocket/inet/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: libsocket/socket/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: libresolv/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)



# include library definitions
include ../../Makefile.lib

DYNLIB= 	resolv.so$(VERS)
LIBLINKS=	resolv.so

TXTS +=		libresolv/libresolv.mk libsocket/libsocket.mk

CPPFLAGS +=	-DSYSV

LINTFLAGS=

LDLIBS += 	-lc

LIBS =	$(LIBRARY) $(DYNLIB)

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../Makefile.targ

