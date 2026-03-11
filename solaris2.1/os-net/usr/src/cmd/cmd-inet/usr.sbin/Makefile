#
#ident	"@(#)Makefile	1.22	92/08/18 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/cmd-inet/usr.sbin/Makefile

PROG=		arp gettable hostconfig in.comsat in.fingerd in.rarpd \
		in.rexecd in.rlogind in.rshd in.rwhod in.telnetd in.tftpd \
		in.tnamed inetd ping route inetplumb ndd in.rdisc

SYNCPROG=	syncinit syncstat syncloop
ELFPROG=	in.rwhod
SUIDPROG=	arp ping
RPCSVCPROG=	hostconfig
KVMPROG=	in.rwhod
PROGSRCS=	$(PROG:%=%.c)
SYNCSRCS=	$(SYNCPROG:%=%.c) dlcommon.c
SYNCOBJS=	$(SYNCSRCS:%.c=%.o)
TFTPDOBJS=	in.tftpd.o tftpsubs.o
OTHERSRC=	../usr.bin/tftp/tftpsubs.c
SRCS=		$(PROGSRCS) $(OTHERSRC) $(SYNCSRCS)
TXTS=		usr.sbin.mk

SUBDIRS=	htable ifconfig in.ftpd in.named in.routed in.talkd \
		snoop

# duplicate ROOTSBIN value needed for installation rule
ROOTSBIN = $(ROOT)/sbin
$(ROOTSBIN)/%: %.ps
	$(INS.rename)


include ../../Makefile.cmd

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

PS = hostconfig.ps
$(PS) := LDLIBS = $(NEEDU) -Bdynamic -ldl -Bstatic -lsocket -lnsl -lintl -lrpcsvc -lc
$(PS) := LDFLAGS = -dy $(LDFLAGS.cmd)
ROOTPSPROG =	$(PS:%.ps=$(ROOTSBIN)/%)
CLOBBERFILES =	$(PS)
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

$(ROOTUSRSBIN)/arp	:=	FILEMODE= 02555
$(ROOTUSRSBIN)/arp	:=	OWNER= root
$(ROOTUSRSBIN)/ping	:=	FILEMODE= 04555
$(ROOTUSRSBIN)/ping	:=	OWNER= root

CPPFLAGS +=	-DSYSV -DSTRNET -DBSD_COMP
LDLIBS +=	-lsocket -lnsl -lintl

$(ELFPROG)		:=	LDLIBS += -lelf
$(KVMPROG)		:=	LDLIBS += -lkvm
$(RPCSVCPROG)		:=	LDLIBS += -lrpcsvc

.KEEP_STATE:

all: $(PROG) $(SYNCPROG) $(PS) $(TXTS) $(SUBDIRS)

syncinit:	syncinit.o dlcommon.o
	$(LINK.c) $@.o dlcommon.o -o $@

syncloop:	syncloop.o dlcommon.o
	$(LINK.c) $@.o dlcommon.o -o $@

syncstat:	syncstat.o dlcommon.o
	$(LINK.c) $@.o dlcommon.o -o $@

in.tftpd: $(TFTPDOBJS)
	$(LINK.c) $(TFTPDOBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

tftpsubs.o: $(OTHERSRC)
	$(COMPILE.c) $(OTHERSRC) -c $@

hostconfig.ps: hostconfig.o
	LD_OPTIONS="-I/etc/lib/ld.so.1" $(LINK.c) hostconfig.o -o hostconfig.ps $(LDLIBS)
	$(POST_PROCESS)

install: $(PROG) $(SYNCPROG) $(PS) $(DIRS) $(ROOTUSRSBINPROG) $(ROOTPSPROG) $(SUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

clean:	$(SUBDIRS)
	$(RM) $(TFTPDOBJS)

clobber: $(SUBDIRS)
	$(RM) $(TFTPDOBJS) $(PROG) $(SYNCPROG) $(SYNCOBJS)

lint: $(SUBDIRS)
	$(LINT.c) $(SRCS)
