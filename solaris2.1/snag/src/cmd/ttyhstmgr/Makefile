#
#ident "@(#)Makefile 1.7 92/08/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/ttyhstmgr/Makefile

PROG =		ttyhstmgr
ROOTCMDDIR =	/usr/bin

MKMSGS=		../mkmsgs/mkmsgs
MSGMASTER=	msg_master
MSG=		hostid_msgs
TEXTDOMAIN=	$(MSG)
MSGOBJ=		$(MSG).o
MSGPO=		$(TEXTDOMAIN).po

OBJS =	$(MSGOBJ) \
		main.o \
		ui_main.o \
		message.o	\
		menu.o		\
		form.o	\
		utils.o	\
		add.o \
		ui_add.o \
		ui_timezone.o \
		view.o \
		ui_view.o \
		delete.o \
		ui_delete.o

SRCS=		$(OBJS:.o=.c)

CLEANFILES=	$(MSG).c $(MSGOBJ) $(MSG).h $(OBJS) 

CLOBBERFILES=	$(MSGPO) $(PROG)

SRCMSGS=	$(MSG).c $(MSG).h $(MSGPO)

include ../Makefile.cmd

TXTS=		$(MSGMASTER)
LOCALDEFS=
CPPFLAGS=	$(LOCALDEFS) -I. -I.. -I../../classes/database \
				      -I../../classes/system \
		$(CPPFLAGS.master)
LINTFLAGS=	-ux
NATIVECC=	$(CC)

# `Cause it blows up with $(TARGET_ARCH)
LINT.c=		$(LINT) $(LINTFLAGS) $(CPPFLAGS)

LIBS=		-lmenu -lform -lpanel -lcurses -ladmapm \
		-ladmagt -ladmsec -ladmcom -lrpcsvc -lsocket -lnsl -lkvm \
		-lelf $(LDLIBS.cmd)

LDLIBS =	$(LIBS) -lintl

.KEEP_STATE:

$(MSGOBJ):	$(SRCMSGS)
	$(COMPILE.c) $(MSG).c

$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
#	Generates $(MSG).c, $(MSG).h, & $(MSGPO)
#	Not sure if/where the .po file should be installed for the translators????
	$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)

$(MKMSGS):	$(MKMSGS).c
	?$(NATIVECC) -o $(MKMSGS) $(MKMSGS).c

all:		$(PROG) $(TXTS)

$(PROG):	$(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTPROG)

lint:		lint_SRCS

clean:
	$(RM) $(CLEANFILES)

include ../../classes/Makefile.targ
