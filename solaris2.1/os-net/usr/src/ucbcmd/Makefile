#
#ident	"@(#)Makefile	1.19	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# ucbcmd/Makefile
#

# include global definitions; SRC should be defined in the shell.
# SRC is needed until RFE 1026993 is implemented.
include $(SRC)/Makefile.master
include $(SRC)/ucbcmd/Makefile.ucbcmd

SUBDIRS= \
arch       basename   biff       cc         chown \
df         du         echo       expr \
fastboot   fasthalt   file       from       groups     hostid \
hostname   install.d  ld         lint.d     ln \
logger     ls         mach       mkstr      pagesize   plot \
printenv   ps         renice     rusage     sed        shutdown \
stty       sum        test       touch      tr         tset \
ucblinks   users      vipw       whereis    whoami

BWOSDIRS=

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

# Since pre-5.0 system users were told to put /usr/5bin in their path to
# get the 5.0 system behavior, we need this link so that the PATH of
# /usr/5bin:/usr/ucb:/usr/bin does the right thing. (let's see, without
# this link, 5.0 behaves like UCB and 4.1 behaves like SysV... I'm so
# confused...)
ROOTUSR = $(ROOT)/usr
S5LINK = $(ROOTUSR)/5bin
DICTLINK = $(ROOTUSR)/dict

# Symbolic links for source compatibility.  Many utilities that
# were under /usr/ucb in SunOS 4.1, are now in the base;  the
# symbolic links are provided for compatibility.
LINKDEST=	../bin/$(@F)

$(CH) BINLINKS= arch clear \
		e edit ex vedit vi view finger fmt fold \
		ftp head more page netstat \
		quota rcp rdate rlogin rsh ruptime \
		rwho script tail talk tcopy telnet \
		tftp uptime vacation vmstat \
		w wc whois \
		xstr

ROOTBINLINKS = $(BINLINKS:%=$(ROOTBIN)/%)

$(CH) OTHERLINKS = $(ROOTETC)/termcap \
		$(ROOTSHLIB)/zoneinfo/posixrules

$(S5LINK) :=		LINKDEST= ../bin
$(DICTLINK) :=		LINKDEST= share/lib/dict
$(ROOTBIN)/e :=		LINKDEST= ../bin/ex
$(ROOTBIN)/page :=	LINKDEST= ../bin/more
$(ROOTBIN)/quota :=	LINKDEST= ../lib/fs/ufs/quota
$(ROOTBIN)/arch:=	LINKDEST= ../kvm/arch
$(ROOTETC)/termcap :=	LINKDEST= ../usr/share/lib/termcap
$(ROOTSHLIB)/zoneinfo/posixrules := LINKDEST= US/Eastern

.KEEP_STATE:

all clean clobber: $(SUBDIRS)

install: $(SUBDIRS) $(S5LINK) $(DICTLINK) $(ROOTBINLINKS) $(OTHERLINKS)

bwos: $(BWOSDIRS) $(SUBDIRS)

$(BWOSDIRS) $(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

$(S5LINK) $(DICTLINK) $(ROOTBINLINKS) $(OTHERLINKS):
	$(RM) $@; $(SYMLINK) $(LINKDEST) $@

FRC:

