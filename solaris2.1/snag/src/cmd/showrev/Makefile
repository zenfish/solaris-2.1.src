#
#ident	"@(#)Makefile	1.12	91/12/11 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

SHOWREV=	showrev

PROGS =		$(SHOWREV)
	
SHOWREV_OBJS =	$(SHOWREV).o

SHOWREV_SRCS=	$(SHOWREV_OBJS:.o=.c)

CLOBBERFILES=	$(PROGS)

SRCMSGS=	

include ../Makefile.cmd

OBJECTS=	$(SHOWREV_OBJS)

TXTS=

LOCINC=		.
RELINC=		../../classes/system ../../classes/database
GENINC=

CPPFLAGS +=	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%)

LINTFLAGS=	-ux
NATIVECC=	$(CC)

# `Cause it blows up with $(TARGET_ARCH)
LINT.c=		$(LINT) $(LINTFLAGS) $(CPPFLAGS)

LIBS=		-ladmapm -ladmagt -ladmsec -ladmcom -lrpcsvc -lelf

LDLIBS +=	$(LIBS) -lintl

ROOTBINPROGS= $(PROGS:%=$(ROOTBIN)/%)

$(SHOWREV) :=	OBJS = $(SHOWREV_OBJS)

OWNER=		root
GROUP=		sys
FILEMODE=	755

.KEEP_STATE:

all:		$(PROGS) $(TXTS)

$(PROGS):	$$(OBJS)
	$(LINK.c) -o $@ $(OBJS) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTBINPROGS)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ


