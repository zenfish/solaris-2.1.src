#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=		acctcms acctcom acctcon acctcon1 acctcon2 \
		acctdisk acctdusg acctmerg accton acctprc acctprc1 \
		acctprc2 acctwtmp closewtmp fwtmp \
		wtmpfix utmp2wtmp
SHFILE1=	acct chargefee ckpacct dodisk lastlogin\
		monacct nulladm prctmp prdaily prtacct \
		remove runacct shutacct startup turnacct
SHFILE2=	holtable awkecms awkelus
SUBDIRS=	lib
ALL=		$(PROG) $(SHFILE1) $(SHFILE2)

SRCS=		$(PROG:%=%.c)
SHFILE1SRCS=	$(SHFILE1:%=%.sh)

TXTS=		acct.mk diskusg.c

BINPROG=	acctcom
LIBPROG=	acctcms acctcon acctcon1 acctcon2 acctdisk \
		acctdusg acctmerg accton acctprc acctprc1 acctprc2 \
		acctwtmp closewtmp fwtmp utmp2wtmp \
		wtmpfix chargefee ckpacct dodisk monacct \
		lastlogin nulladm prctmp prdaily prtacct \
		remove runacct shutacct startup turnacct \
		ptecms.awk ptelus.awk
ETCPROG=	holidays
INITPROG=	acct

include		../Makefile.cmd

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

LDLIBS += -lc2
acctcom := LDLIBS += lib/a.a -lgen
acctcms acctcon acctcon1 acctmerg acctprc1 acctprc := LDLIBS += lib/a.a


LIBACCTD=	$(ROOTLIB)/acct
ETCACCTD=	$(ROOTETC)/acct
ETCINITD=	$(ROOTETC)/init.d
VARADMD=	$(ROOT)/var/adm
ACCTDIR=	$(VARADMD)/acct
ACCTSUBDIRS=	$(ACCTDIR)/nite $(ACCTDIR)/fiscal $(ACCTDIR)/sum
WKDIRS=		$(VARADMD) $(ACCTDIR) $(ACCTSUBDIRS)

# DIRS is directories to create. $(ETCINITD) [aka: /etc/init.d] is created
# in /usr/src/Targetdirs and hence should be assumed to exist.
DIRS=		$(LIBACCTD) $(ETCACCTD) $(WKDIRS)

USRBINPROG=	$(BINPROG:%=$(ROOTBIN)/%)
LIBACCTPROG=	$(LIBPROG:%=$(LIBACCTD)/%)
ETCACCTPROG=	$(ETCPROG:%=$(ETCACCTD)/%)
ETCINITPROG=	$(INITPROG:%=$(ETCINITD)/%)

$(LIBACCTD) :=		DIRMODE=	775
$(ETCACCTD) :=		OWNER=		adm
$(ETCACCTD) :=		GROUP=		adm
$(ETCACCTD) :=		DIRMODE=	775
$(WKDIRS) :=		OWNER=		adm
$(WKDIRS) :=		GROUP=		adm
$(WKDIRS) :=		DIRMODE=	775
$(LIBACCTD)/accton:=	OWNER=		root
$(LIBACCTD)/accton:=	GROUP=		adm
$(LIBACCTD)/accton :=	FILEMODE=	04755
$(ETCINITPROG) :=	OWNER=		root
$(ETCINITPROG) :=	GROUP=		sys
$(ETCINITPROG) :=	FILEMODE=	0744
$(ETCACCTPROG) :=	FILEMODE=	0664

.KEEP_STATE:

all: $(SUBDIRS) $(ALL) $(TXTS)

holtable : holidays

awkecms : ptecms.awk

awkelus : ptelus.awk

install: all $(DIRS) $(USRBINPROG) $(LIBACCTPROG) $(ETCACCTPROG) $(ETCINITPROG)

$(DIRS):
	$(INS.dir)

$(LIBACCTD)/% : %
	$(INS.file)

$(ETCACCTD)/% : %
	$(INS.file)

$(ETCINITD)/% : %
	$(INS.file)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(MFLAGS) $(TARGET)

FRC:

clean: $(SUBDIRS)

clobber: $(SUBDIRS)
	$(RM) $(ALL)

lint:	$(SUBDIRS)
	$(LINT.c) $(SRCS)
