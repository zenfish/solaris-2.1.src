#
#ident	"@(#)Makefile	1.18	92/08/04 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/apm/Makefile
#

APM=		apm
PROG =		$(APM)
MSGMASTER =	apm.msgs
MSG =		apm_msgs
APM_TEXT_DOMAIN = SYS_adm_apm
TXTS =
SYMFLAGS =	-DASH_TEXT_DOMAIN=\"$(APM_TEXT_DOMAIN)\"
SVR4FLAG =	-D_SVR4_

EXPHDRS  =
IMPLHDRS =	apm_impl.h

APMOBJ =	$(APM).o

MKMSGS	=	../../cmd/mkmsgs/mkmsgs
MSGPO	=	$(APM_TEXT_DOMAIN).po
MSGOBJ	=	$(MSG).o
SRCMSGS	=	$(MSG).c $(MSG).h $(MSGPO)

OBJECTS =	$(MSGOBJ) $(APMOBJ)

SRCS =		$(APMOBJ:.o=.c)

NATIVECC =	$(CC)

include ../Makefile.cmd

CLOBBERFILES =	$(OBJECTS) $(SRCMSGS)

# Following variables define where to find header files
LOCAL    =	.
RELATED  =	../../lib/libadmapm ../../lib/libadmagt ../../lib/libadmsec
GENERAL  =	../../lib/libadmcom

CPPFLAGS +=	$(LOCAL:%=-I%) $(RELATED:%=-I%) $(GENERAL:%=-I%)	\
		$(SVR4FLAG) $(SYMFLAGS)

LIBADMAPM   =	-ladmapm
LIBADMSEC   =	-ladmsec
LIBADMCOM   =	-ladmcom
LIBADMAGT   =	-ladmagt
LIBRPCSVC   =	-lrpcsvc

LDLIBS += $(LIBADMAPM) $(LIBADMAGT) $(LIBADMSEC) $(LIBADMCOM) $(LIBRPCSVC) -lintl

$(APM) :=	OBJS = $(APMOBJ) $(MSGOBJ)

#Following variable defines protections under which commands should be installed.
FILEMODE =	0755

#Target definitions
ROOTBIN     =	$(ROOT)/usr/bin
ROOTETC     =	$(ROOT)/usr/etc
ROOTBINPROG   =	$(PROG:%=$(ROOTBIN)/%)
ROOTETCTXTS   =	$(TXTS:%=$(ROOTETC)/%)

.KEEP_STATE:

$(MSGOBJ):	$(SRCMSGS)
		$(COMPILE.c) $(MSG).c

$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
		$(MKMSGS) -d $(APM_TEXT_DOMAIN) < $(MSGMASTER)

$(MKMSGS):	$(MKMSGS).c
		?$(NATIVECC) -o $(MKMSGS) $(MKMSGS).c

all: 		$(PROG) $(TXTS)

$(APMOBJ):	$(SRCS) $(SRCMSGS)
		$(COMPILE.c) -o $@ $(SRCS)

$(PROG):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTBINPROG) $(ROOTETCTXTS)

$(ROOTBIN)/%: %
	$(INS.file)

$(ROOTETC)/%: %
	$(INS.file)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ
