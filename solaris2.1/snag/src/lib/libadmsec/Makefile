#
#ident  "@(#)Makefile 1.0 90/11/12 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libadmsec/Makefile
#


LIBRARY   =	libadmsec.a
VERS	  =	.1
ADM_TEXT_DOMAIN = SYS_admfw
SVR4FLAG  =	-D_SVR4_
SYMFLAGS   =	-DADM_TEXT_DOMAIN=\"$(ADM_TEXT_DOMAIN)\"	\
		-DADM_DEBUG
PICFLAG   =	-K PIC

EXPHDRS   =	adm_auth.h

IMPLHDRS  =	adm_auth_impl.h

OBJECTS =	adm_auth_access.o	adm_auth_convert.o	\
		adm_auth_update.o	adm_auth_verify.o	\
		adm_auth_error.o	adm_auth_impl.o

SRCS      =	$(OBJECTS:.o=.c)

include ../Makefile.lib

CLOBBERFILES=	$(DYNLIB)
TXTS =

# Following variables define where to find header files
LOCAL    =	.
RELATED  =	../../lib/libadmapm	../../lib/libadmagt
GENERAL  =	
CPPFLAGS =	$(LOCAL:%=-I%) $(RELATED:%=-I%) $(GENERAL:%=-I%) \
		$(SVR4FLAG) $(SYMFLAGS) $(CPPFLAGS.master)

SOFLAGS =	-h $(DYNLIB)

#Following variables set for install pathnames
ROOTUSRINCL =	$(ROOT)/usr/include/admin

#Locations to install libraries and files
ROOTUSRINCLEXP=	$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTLIBDYNLIB=	$(DYNLIB:%=$(ROOTLIBDIR)/%)

ROOTDYNLIBLINK= $(ROOTLIBDYNLIB:%$(VERS)=%)

$(ROOTUSRINCLEXP):= FILEMODE = 644

$(ROOTLIBS):=	FILEMODE = 644
$(ROOTLIBS):=	OWNER = root
$(ROOTLIBS):=	GROUP = sys

$(ROOTLIBDYNLIB):= FILEMODE = 644
$(ROOTLIBDYNLIB):= OWNER = root
$(ROOTLIBDYNLIB):= GROUP = sys

.KEEP_STATE:

all: 		static dynamic $(TXTS)

static:		$(LIBS)

dynamic:	$(DYNLIB)

install:	all $(ROOTLIBS) $(ROOTLIBDYNLIB) $(ROOTDYNLIBLINK)

$(ROOTDYNLIBLINK):
	-$(RM) $@; $(SYMLINK) ./$(DYNLIB) $@

install_h:	$(ROOTUSRINCLEXP)

lint:		$(LINTLIB)

$(ROOTUSRINCL)/%: %
	$(INS.file)

$(ROOTLIBDIR)/%: %
	$(INS.file)

include ../Makefile.targ

