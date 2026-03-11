#
#ident	"@(#)Makefile	1.51	92/07/07 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# sysidtool Makefile

NETINIT=	sysidnet
NISINIT=	sysidnis
SYSINIT=	sysidsys
ROOTINIT=	sysidroot
COPYBACK=	copyback
SYSID_UI=	sysid_ui

PROGS =		$(NETINIT) $(NISINIT) $(SYSINIT) $(ROOTINIT)
SCRIPTS=	$(COPYBACK)

MKMSGS=		mkmsgs
MSGMASTER=	msg_master
MSG=		sysid_msgs
TEXTDOMAIN=	$(MSG)
MSGOBJ=		$(MSG).o
MSGPO=		$(TEXTDOMAIN).po

OPTFLAG = -g
MCSSTRING=@\(\#\)SunOS\ 5.0\ FCS\ June\ 1992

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
		confirm.o \
		locale.o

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

TESTNIS =	$(MSGOBJ) \
		test_nisinit.o	\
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

ROOTINIT_OBJS = $(MSGOBJ) \
	sysIDtool_rootpw.o  \
	sys_method_wrappers.o   \
	db_method_wrappers.o    \
	host.o  \
	message.o   \
	netmask.o   \
	terminal.o  \
	date.o  \
	timezone.o  \
	name_service.o  \
	menu.o      \
	utils.o \
	menu.o  \
	form.o  \
	password.o  \
	change_key.o    \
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
		confirm.o \
		locale.o


NETINIT_SRCS=		$(NETINIT_OBJS:.o=.c)
NISINIT_SRCS=		$(NISINIT_OBJS:.o=.c)
SYSINIT_SRCS=		$(SYSINIT_OBJS:.o=.c)

lint := SRCS = $(NETINIT_SRCS) $(NISINIT_SRCS) $(SYSINIT_SRCS)

CLEANFILES=	$(MSG).c $(MSGOBJ) $(MSG).h *.o mkmsgs sysidnet sysidnis sysidsys *.mo *.po

SRCMSGS=	$(MSG).c $(MSG).h $(MSGPO)

TXTS=		$(MSGMASTER)
CPPFLAGS=	$(OPTFLAG) -I.
LINTFLAGS=	-ux
NATIVECC=	$(CC)

# `Cause it blows up with $(TARGET_ARCH)
LINT.c=		$(LINT) $(LINTFLAGS) $(CPPFLAGS)

LIBS=		-lmenu -lform -lpanel -lcurses -ladmapm \
		-ladmagt -ladmsec -ladmcom -lrpcsvc -lsocket -lnsl -lkvm \
		-lelf $(LDLIBS.cmd)

LDLIBS =	$(LIBS) -lintl

$(NETINIT) :=	OBJS = $(NETINIT_OBJS)
$(NISINIT) :=	OBJS = $(NISINIT_OBJS)
$(SYSINIT) :=	OBJS = $(SYSINIT_OBJS)
$(ROOTINIT) :=	OBJS = $(ROOTINIT_OBJS)
$(SYSID_UI) :=	OBJS = $(SYSID_UI_OBJS)
$(NETINIT) :=	LDLIBS = $(LIBS) -lintl
$(NISINIT) :=	LDLIBS = $(LIBS) -lintl
$(SYSID_UI) :=	LDLIBS = -lmenu -lform -lpanel -lcurses -lnsl -lsocket -lintl

.KEEP_STATE:

all:		$(PROGS) $(TXTS)

strip::
	for i in ${PROGS}; do \
		strip $$i; \
		mcs -d $$i; \
		mcs -a ${MCSSTRING} $$i; \
	done

$(MSGOBJ):	$(SRCMSGS)
	$(COMPILE.c) $(MSG).c

$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
#	Generates $(MSG).c, $(MSG).h, & $(MSGPO)
#	Not sure if/where the .po file should be installed for the translators????
	$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)
	@# XXX kludge around this stupid msg scheme
	# add translation comment to .po file
	@sed '1d' $(TEXTDOMAIN).po > /tmp/$(TEXTDOMAIN).po
	@echo "domain sysid_msgs" > /tmp/sysid
	@echo "#" >> /tmp/sysid
	@echo "# Translate these two messages as follows:" >> /tmp/sysid
	@echo "# Translate the first message so it prompts for the language you" >> /tmp/sysid
	@echo "# are translating to. E.g. if you are translating to French" >> /tmp/sysid
	@echo "# treat the message as if it read:" >> /tmp/sysid
	@echo "#   Enter this number for French" >> /tmp/sysid
	@echo "#" >> /tmp/sysid
	@echo "# Don't translate the second message.  Instead, in place of" >> /tmp/sysid
	@echo "# the word English, use the english name of the language you are" >> /tmp/sysid
	@echo "# translating to. E.g. if you are translating to French," >> /tmp/sysid
	@echo "# the msgstr field should contain the english word 'French'." >> /tmp/sysid
	@echo "#" >> /tmp/sysid
	@-cat /tmp/sysid /tmp/$(TEXTDOMAIN).po > $(TEXTDOMAIN).po

$(MKMSGS):	$(MKMSGS).c
	$(NATIVECC) $(OPTFLAG) -o $(MKMSGS) $(MKMSGS).c

$(SYSID_UI):	$$(OBJS)
	$(LINK.c) $(OPTFLAG) -o $@ $(OBJS) $(LDLIBS)

test_nisinit:	$$(TESTNIS)
	$(LINK.c) $(OPTFLAG) -o $@ $(TESTNIS) $(LDLIBS)

$(PROGS):	$$(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
	$(POST_PROCESS)

lint:		lint_SRCS

clean:
	$(RM) $(CLEANFILES)
