#
#ident	"@(#)Makefile	1.44	92/02/26 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/sysIDtool/Makefile

NETINIT=	sysidnet
NISINIT=	sysidnis
SYSINIT=	sysidsys
COPYBACK=	copyback
SYSID_UI=	sysid_ui

PROGS =		$(NETINIT) $(NISINIT) $(SYSINIT)
SCRIPTS=	$(COPYBACK)

ROOTETCINITD=	$(ROOTETC)/init.d
ROOTETCRC2D=	$(ROOTETC)/rc2.d
ROOTETCDIRS=	$(ROOTETCINITD) $(ROOTETCRC2D)

SYSID_NET=	sysid.net
SYSID_SYS=	sysid.sys
INITSCRIPTS=	$(SYSID_NET) $(SYSID_SYS)

ROOTINITNETLINK= $(ROOTETCRC2D)/S30sysid.net
ROOTINITSYSLINK= $(ROOTETCRC2D)/S71sysid.sys
ROOTRC2DLINKS=	$(ROOTINITNETLINK) $(ROOTINITSYSLINK)

MKMSGS=		../mkmsgs/mkmsgs
MSGMASTER=	msg_master
MSG=		sysid_msgs
TEXTDOMAIN=	$(MSG)
MSGOBJ=		$(MSG).o
MSGPO=		$(TEXTDOMAIN).po

NETINIT_OBJS =	$(MSGOBJ) \
		sysIDtool_netinit.o	\
		sys_method_wrappers.o	\
		db_method_wrappers.o	\
		host.o	\
		message.o	\
		netmask.o	\
		terminal.o	\
		date.o	\
		timezone.o	\
		name_service.o	\
		menu.o		\
		utils.o	\
		form.o	\
		state.o	\
		ws_is_cons.o \
		confirm.o

NISINIT_OBJS =	$(MSGOBJ) \
		sysIDtool_nisinit.o	\
		sys_method_wrappers.o	\
		db_method_wrappers.o	\
		host.o	\
		message.o	\
		netmask.o	\
		menu.o	\
		utils.o	\
		name_service.o \
		form.o	\
		state.o \
		confirm.o

SYSINIT_OBJS =	$(MSGOBJ) \
		sysIDtool_sysinit.o	\
		sys_method_wrappers.o	\
		db_method_wrappers.o	\
		host.o	\
		message.o	\
		netmask.o	\
		terminal.o	\
		date.o	\
		timezone.o	\
		name_service.o	\
		menu.o		\
		utils.o	\
		menu.o	\
		form.o	\
		password.o	\
		change_key.o	\
		state.o \
		confirm.o

SYSID_UI_OBJS =	$(MSGOBJ) \
		sysid_ui.o \
		host.o	\
		message.o	\
		netmask.o	\
		terminal.o	\
		date.o	\
		timezone.o	\
		name_service.o	\
		menu.o		\
		utils.o	\
		form.o	\
		password.o \
		confirm.o


NETINIT_SRCS=		$(NETINIT_OBJS:.o=.c)
NISINIT_SRCS=		$(NISINIT_OBJS:.o=.c)
SYSINIT_SRCS=		$(SYSINIT_OBJS:.o=.c)

lint := SRCS = $(NETINIT_SRCS) $(NISINIT_SRCS) $(SYSINIT_SRCS)

CLEANFILES=	$(MSG).c $(MSGOBJ) $(MSG).h \
		$(NETINIT_OBJS) $(NISINIT_OBJS) $(SYSINIT_OBJS)

CLOBBERFILES=	$(MSGPO) $(PROGS) $(SYSID_UI)

SRCMSGS=	$(MSG).c $(MSG).h $(MSGPO)

include ../Makefile.cmd

TXTS=		$(MSGMASTER)
LOCALDEFS=
CPPFLAGS=	$(LOCALDEFS) -I. -I../../classes/system			\
		-I../../classes/database -I../../classes/lib/libadmutil	\
		$(CPPFLAGS.master)
LINTFLAGS=	-ux
NATIVECC=	$(CC)

# `Cause it blows up with $(TARGET_ARCH)
LINT.c=		$(LINT) $(LINTFLAGS) $(CPPFLAGS)

LIBS=		-lmenu -lform -lpanel -lcurses -ladmapm \
		-ladmagt -ladmsec -ladmcom -lrpcsvc -lsocket -lnsl -lkvm \
		-lelf $(LDLIBS.cmd)

LDLIBS =	$(LIBS) -lintl

ROOTUSRSBINPROGS= $(PROGS:%=$(ROOTUSRSBIN)/%)
ROOTUSRSBINSCRIPTS= $(SCRIPTS:%=$(ROOTUSRSBIN)/%)
ROOTETCINITSCRIPTS=	$(INITSCRIPTS:%=$(ROOTETCINITD)/%)

$(NETINIT) :=	OBJS = $(NETINIT_OBJS)
$(NISINIT) :=	OBJS = $(NISINIT_OBJS)
$(SYSINIT) :=	OBJS = $(SYSINIT_OBJS)
$(SYSID_UI) :=	OBJS = $(SYSID_UI_OBJS)
$(NETINIT) :=	LDLIBS = $(LIBS) -lintl
$(NISINIT) :=	LDLIBS = $(LIBS) -lintl
$(SYSID_UI) :=	LDLIBS = -lmenu -lform -lpanel -lcurses -lnsl -lsocket -lintl

OWNER=		root
GROUP=		sys
FILEMODE=	0744

$(ROOTINITNETLINK) :=	LNTARG = ../`basename $(ROOTETCINITD)`/$(SYSID_NET)
$(ROOTINITSYSLINK) :=	LNTARG = ../`basename $(ROOTETCINITD)`/$(SYSID_SYS)

$(ROOTETCINITSCRIPTS) :=	FILEMODE = 0744

$(ROOTETCINITD) :=	DIRMODE = 0775
$(ROOTETCRC2D) :=	DIRMODE = 0775
$(ROOTETC) :=	DIRMODE = 0775

.KEEP_STATE:

$(MSGOBJ):	$(SRCMSGS)
	$(COMPILE.c) $(MSG).c

$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
#	Generates $(MSG).c, $(MSG).h, & $(MSGPO)
#	Not sure if/where the .po file should be installed for the translators????
	$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)

$(MKMSGS):	$(MKMSGS).c
	$(NATIVECC) -o $(MKMSGS) $(MKMSGS).c

all:		$(PROGS) $(TXTS)

$(SYSID_UI):	$$(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)

$(PROGS):	$$(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTUSRSBINPROGS) $(ROOTUSRSBINSCRIPTS) $(ROOTETCDIRS) \
		$(ROOTETCINITSCRIPTS) $(ROOTRC2DLINKS)

$(ROOTETCINITD)/%: %
	$(INS.file)

$(ROOTRC2DLINKS):
	$(RM) $@; $(SYMLINK) $(LNTARG) $@

lint:		lint_SRCS

clean:
	$(RM) $(CLEANFILES)

include ../Makefile.targ
