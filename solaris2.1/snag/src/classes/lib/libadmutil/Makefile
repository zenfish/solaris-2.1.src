#
#ident	"@(#)Makefile	1.7	92/09/01 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# classes/lib/libadmutil/Makefile
#


LIBRARY   =	libadmutil.a
VERS	  =	.1

EXPHDRS   =

IMPLHDRS  =	db_entry.h valid.h string_op.h

OBJECTS =	db_entry.o valid.o string_op.o

SRCS      =	$(OBJECTS:.o=.c)

include ../Makefile.lib

DYNLIBLINK =	$(DYNLIB:%$(VERS)=%)

CLEANFILES=	valid_test.o

CLOBBERFILES=	$(DYNLIB) $(DYNLIBLINK) valid_test *%

TXTS =

# Following variables define where to find header files
LOCAL    =	.
RELATED  =	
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

valid_test:= LDFLAGS =
valid_test:	static valid_test.o
		$(LINK.c) -o $@ valid_test.o -L. -ladmutil
		
$(DYNLIBLINK) $(ROOTADMINCLASSLIBDYNLIBLINK):
	$(RM) $@; $(SYMLINK) ./$(DYNLIB) $@

install_h:	$(ROOTINCEXP)

lint:		$(LINTLIB)

$(ROOTADMINCLASSLIBDIR)/%: %
	$(INS.file)

$(ROOTINC)/%: %
	$(INS.file)

include ../Makefile.targ

