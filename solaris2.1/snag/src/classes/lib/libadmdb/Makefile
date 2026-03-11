#
#ident	"@(#)Makefile	1.9	92/09/08 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# classes/lib/libadmdb/Makefile
#


LIBRARY   =	libadmdb.a
VERS	  =	.1
MKMSGS	=	../../../cmd/mkmsgs/mkmsgs
MSGMASTER =	msg_master
MSG	=	admdb_msgs
TEXTDOMAIN =	$(MSG)
MSGPO	=	$(TEXTDOMAIN).po

EXPHDRS   =

IMPLHDRS  =	admdb.h admdb_impl.h $(MSG).h

OBJECTS =	$(MSG).o admdb.o admdb_impl.o admdb_tbl.o tbl_defs.o \
		admdb_ufs.o admdb_mthd.o

SRCS      =	$(OBJECTS:.o=.c)

MSGSRCS	=	$(MSG).c

include ../Makefile.lib

DYNLIBLINK =	$(DYNLIB:%$(VERS)=%)

CLEANFILES=	$(MSG).c $(MSG).h dbtst.o group_test.o

CLOBBERFILES=	$(MSGPO) $(DYNLIB) $(DYNLIBLINK) dbtst group_test *%
TXTS =

# Following variables define where to find header files
LOCAL    =	.
RELATED  =	../../database ../libadmutil
GENERAL  =	
CPPFLAGS =	$(LOCAL:%=-I%) $(RELATED:%=-I%) $(GENERAL:%=-I%) \
		$(CPPFLAGS.master)

SOFLAGS =	-h $(DYNLIB)

#Following variables set for install pathnames

#Locations to install libraries and files
ROOTINCEXP=	$(EXPHDRS:%=$(ROOTINCADMIN)/%)

ROOTADMINCLASSLIBDYNLIB=	$(DYNLIB:%=$(ROOTADMINCLASSLIBDIR)/%)

ROOTADMINCLASSLIBDYNLIBLINK= $(ROOTADMINCLASSLIBDYNLIB:%$(VERS)=%)

$(ROOTINCEXP):= FILEMODE = $(INCLMODE)

$(ROOTADMINCLASSLIBS):=	FILEMODE = 644
$(ROOTADMINCLASSLIBS):=	OWNER = root
$(ROOTADMINCLASSLIBS):=	GROUP = sys

$(ROOTADMINCLASSLIBDYNLIB):= FILEMODE = 644
$(ROOTADMINCLASSLIBDYNLIB):= OWNER = root
$(ROOTADMINCLASSLIBDYNLIB):= GROUP = sys

$(ROOTADMINCLASSLIBDIR)	:=	DIRMODE = 0711

.KEEP_STATE:

all: 		static dynamic $(TXTS)

static:		$(LIBS)

dynamic:	$(DYNLIB) $(DYNLIBLINK)

install:	all $(ROOTADMINCLASSLIBDIR) $(ROOTADMINCLASSLIBS) \
		$(ROOTADMINCLASSLIBDYNLIB) $(ROOTADMINCLASSLIBDYNLIBLINK)

dbtst_perf:= CPPFLAGS += -DPERF_DEBUG
dbtst_perf:	dbtst

dbtst:= LDFLAGS =
dbtst:		static dbtst.o
		$(LINK.c) -o $@ dbtst.o -L. -L../libadmutil -ladmdb -ladmutil -ladmapm -ladmagt -ladmsec -ladmcom -lnsl -lintl

group_test:= LDFLAGS =
group_test:	static group_test.o
		$(LINK.c) -o $@ group_test.o -L. -L../libadmutil -ladmdb -ladmutil -ladmapm -ladmagt -ladmsec -ladmcom -lnsl -lintl

# build xxx_message.c and xxx_message.h files
$(MSGSRCS):	$(MKMSGS) $(MSGMASTER)
#	also build the xxx_message.po file that will be used as input to the
#	localization process -- not sure where to put it or how to distribute it
		$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)
# build the tool that processes msg files if it isn't built already
$(MKMSGS):	$(MKMSGS).c
		?$(CC) -o $(MKMSGS) $(MKMSGS).c

$(DYNLIBLINK) $(ROOTADMINCLASSLIBDYNLIBLINK):
	$(RM) $@; $(SYMLINK) ./$(DYNLIB) $@

install_h:	$(ROOTINCEXP)

lint:		$(LINTLIB)

$(ROOTADMINCLASSLIBDIR)/%: %
	$(INS.file)

$(ROOTINC)/%: %
	$(INS.file)

include ../Makefile.targ

