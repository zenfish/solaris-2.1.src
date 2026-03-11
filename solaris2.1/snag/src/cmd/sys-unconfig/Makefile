#
# @(#)Makefile 1.5 92/06/10 SMI
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/sys-unconfig/Makefile
#

PROG =		sys-unconfig

OBJS =		sys-unconfig.o

SRCS =		$(OBJS:.o=.c)

TXTS =

NATIVECC =	$(CC)

include ../Makefile.cmd

CLOBBERFILES =	$(OBJS) $(SRCMSGS)

# Following variables define where to find header files
LOCAL    =	.
RELATED  =	../../classes/system
GENERAL  =

CPPFLAGS +=	$(LOCAL:%=-I%) $(RELATED:%=-I%) $(GENERAL:%=-I%)

LIBADMAPM =	-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc

LDLIBS +=	$(LIBADMAPM) -lintl

#Following variable defines protections under which commands should be installed.
FILEMODE =	0755

#Target definitions
ROOTBIN     =	$(ROOT)/usr/bin
ROOTSBIN    =	$(ROOT)/usr/sbin
ROOTETC     =	$(ROOT)/usr/etc
ROOTBINPROG   =	$(PROG:%=$(ROOTBIN)/%)
ROOTSBINPROG  = $(PROG:%=$(ROOTSBIN)/%)


.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$$(OBJS)
		$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTSBINPROG)

$(ROOTBIN)/%: %
	$(INS.file)

$(ROOTSBIN)/%: %
	$(INS.file)

$(ROOTETC)/%: %
	$(INS.file)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS) $(OBJS)

include ../Makefile.targ
