#
#ident	"@(#)Makefile	1.2	92/08/04 SMI"
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#
# classes/lib/libadmusr/Makefile
#


LIBRARY   =	libadmusr.a
VERS	  =	.1
MKMSGS	=	../../../cmd/mkmsgs/mkmsgs
MSGMASTER =	cl_user_errs.msgs
MSG	=	cl_user_errs
TEXTDOMAIN =	$(MSG)
MSGPO	=	$(TEXTDOMAIN).po

EXPHDRS   =

IMPLHDRS  =	admusr.h admusr_impl.h $(MSG).h

OBJECTS =	$(MSG).o admusr.o admusr_impl.o admusr_random.o

SRCS      =	$(OBJECTS:.o=.c)

MSGSRCS	=	$(MSG).c

# Dependencies on other libraries.
DEPLIBS =
DEPLIBLOCS =	$(ROOTADMINCLASSLIBDIR)

include ../Makefile.lib

CLOBBERFILES=	$(DYNLIB) *%
TXTS =

# Following variables define where to find header files
LOCAL    =	. ../../user
RELATED  =	../../directory ../libadmdb
GENERAL  =	../libadmutil
CPPFLAGS =	$(LOCAL:%=-I%) $(RELATED:%=-I%) $(GENERAL:%=-I%) \
		$(CPPFLAGS.master)

SOFLAGS =	-h $(DYNLIB) $(DEPLIBLOCS:%=-L%) $(DEPLIBS:%=-l%)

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

dynamic:	$(DYNLIB)

install:	all $(ROOTADMINCLASSLIBDIR) $(ROOTADMINCLASSLIBS) \
		$(ROOTADMINCLASSLIBDYNLIB) $(ROOTADMINCLASSLIBDYNLIBLINK)

# build message files

$(MSGSRCS):	$(MKMSGS) $(MSGMASTER)
		$(MKMSGS) -d $(TEXTDOMAIN) < $(MSGMASTER)

$(MKMSGS):	$(MKMSGS).c
		?$(CC) -o $(MKMSGS) $(MKMSGS).c

$(ROOTADMINCLASSLIBDYNLIBLINK):
	$(RM) $@; $(SYMLINK) ./$(DYNLIB) $@

install_h:	$(ROOTINCEXP)

lint:		$(LINTLIB)

$(ROOTADMINCLASSLIBDIR)/%: %
	$(INS.file)

$(ROOTINC)/%: %
	$(INS.file)

include ../Makefile.targ

