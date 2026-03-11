#
#ident  "@(#)Makefile 1.0 91/09/05 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# lib/libadmcom/Makefile
#

LIBRARY     =	libadmcom.a
VERS	    =	.1
NETMGT_TEXT_DOMAIN = SYS_admcom
SVR4FLAG    =	-D_SVR4_
SYMFLAGS    =   -DNETMGT_TEXT_DOMAIN=\"$(NETMGT_TEXT_DOMAIN)\"
PICFLAG	    =   -PIC

EXPHDRS   =

OBJECTS =	action.o \
		activity.o \
		agent.o \
		arglist.o \
		auth.o \
		buffer.o \
		cache.o \
		callback.o \
		client.o \
		config.o \
		debug.o \
		decode.o \
		deferred.o \
		encode.o \
		errlist.o \
		error.o \
		event.o \
		fetch.o \
		generic.o \
		getarg.o \
		globals.o \
		header.o \
		ident.o \
		invoke.o \
		instance.o \
		kill.o \
		lock.o \
		manager.o \
		msg.o \
		msginfo.o \
		oid.o \
		options.o \
		performer.o \
		ping.o \
		putarg.o \
		queue.o \
		reap.o \
		register.o \
		rendez.o \
		report.o \
		request.o \
		resend.o \
		response.o \
		restart.o \
		security.o \
		send.o \
		server.o \
		set.o \
		setarg.o \
		shutdown.o \
		signal.o \
		startup.o \
		status.o \
		thresh.o \
		term.o \
		tli-callback.o \
		tli-server.o \
		trap.o \
		verify.o


SRCS      =	$(OBJECTS:.o=.cc)

include ../Makefile.lib

CLOBBERFILES=	$(DYNLIB)
TXTS =

# Following variables define where to find header files
LOCAL    =	.
RELATED  =
GENERAL  =

CPPFLAGS =	$(CFLAGS) $(LOCAL:%=-I%) $(RELATED:%=-I%) $(GENERAL:%=-I%) \
		$(SVR4FLAG) $(SYMFLAGS) $(CPPFLAGS.master)

SOFLAGS =	-h $(DYNLIB)

#Following variables set for local testing for now
ROOTUSRINCL =	$(ROOT)/usr/include/netmgt
ROOTLIBDIR  =	$(ROOT)/usr/lib

#Locations to install libraries and files
ROOTUSRINCLEXP=	$(EXPHDRS:%=$(ROOTUSRINCL)/%)
ROOTLIBDYNLIB=	$(DYNLIB:%=$(ROOTLIBDIR)/%)

ROOTDYNLIBLINK= $(ROOTLIBDYNLIB:%$(VERS)=%)

$(ROOTUSRINCLEXP) := FILEMODE = 644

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


objs/%.o profs/%.o pics/%.o: %.cc
	$(COMPILE.cc) -o $@ $<
	$(POST_PROCESS_O)

include ../Makefile.targ

