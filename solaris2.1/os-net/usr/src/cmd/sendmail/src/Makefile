#
#ident	"@(#)Makefile	1.35	92/04/13 SMI"	/* SVr4.0 %I	*/
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/sendmail/src/Makefile



NOMXPROG=	sendmail

MXPROG=		sendmail.mx

PROG=		$(NOMXPROG) $(MXPROG)

include 	../../Makefile.cmd

BASEOBJS=	conf.o main.o collect.o parseaddr.o alias.o savemail.o err.o \
		readcf.o stab.o headers.o recipient.o remote.o stats.o \
		usersmtp.o srvrsmtp.o queue.o macro.o util.o clock.o trace.o \
		envelope.o sysexits.o arpadate.o convtime.o getdname.o \
		ypdomain.o version.o signal.o stricmp.o flock.o zns.o

NOMXOBJS=	daemon.o deliver.o

MXOBJS=		daemon-mx.o domain-mx.o deliver-mx.o

OBJS=		$(BASEOBJS) $(MXOBJS) $(NOMXOBJS)

# We define LDLIBS.prefix so that we can prepend libresolv
# to the LDLIBS macro when building the MX version of sendmail.
# But we make sure to put libnsl and lsocket FIRST so that we
# get the version of gethostbyname from the switch.

LDLIBS.prefix=

LDLIBS += 	-lsocket -lnsl $(LDLIBS.prefix) -L$(ROOT)/usr/ccs/lib -lelf

CPPFLAGS = 	-I../include -DBSD=43 -DSYSV $(CPPFLAGS.master) -DINTER

FILEMODE= 	4551
OWNER=		root

ROOTSYMLINKS=	$(ROOTBIN)/newaliases $(ROOTBIN)/mailq 

# conditional assignments
$(MXPROG):=	LDLIBS.prefix += -lresolv
$(MXOBJS):=	CPPFLAGS += -DMXDOMAIN

# build rule
#
# For the MXOBJS, compile foo.c into foo-mx.o.  The "CPPFLAGS +=" assignment 
# above will take care of defining MXDOMAIN in each of these compiles.
#
%-mx.o:	%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

.KEEP_STATE:
all:		$(PROG)

$(NOMXPROG):	$(BASEOBJS) $(NOMXOBJS)
	$(LINK.c) -o $@ $(BASEOBJS) $(NOMXOBJS) $(LDLIBS)

$(MXPROG):	$(BASEOBJS) $(MXOBJS)
	$(LINK.c) -o $@ $(BASEOBJS) $(MXOBJS) $(LDLIBS)
	$(POST_PROCESS)

install:	$(ROOTLIBPROG) $(ROOTSYMLINKS)

$(ROOTSYMLINKS):
	$(RM) $@; $(SYMLINK) ../lib/sendmail $@

clean:
	$(RM) $(OBJS)

lint:		lint_PROG

include		../../Makefile.targ
