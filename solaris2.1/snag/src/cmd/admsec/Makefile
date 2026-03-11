#ident	"@(#)Makefile	1.14	92/08/04 SMI"	/* SunOS 5.0 */
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/admsec/Makefile
#

PROG=		admsec
MSGMASTER=	admsec.msgs
MSG=		admsec_msgs
ADMSEC_TEXT_DOMAIN=	SYS_admsec
SYMFLAGS=	-DSYS_TEXT_DOMAIN=\"$(ADMSEC_TEXT_DOMAIN)\"
SVR4FLAG=	-D_SVR4_

EXPHDRS=	

PROGOBJ=	admsec.o

MKMSGS=		../../cmd/mkmsgs/mkmsgs
MSGPO=		$(ADMSEC_TEXT_DOMAIN).po
MSGOBJ=		$(MSG).o
SRCMSGS=	$(MSG).c $(MSG).h $(MSGPO)

OBJECTS=	$(MSGOBJ) $(PROGOBJ)

NATIVECC=	$(CC)

include ../Makefile.cmd

CLOBBERFILES=	$(OBJECTS) $(SRCMSGS)

# Following variables define where to find header files
LOCINC=		.
RELINC=		../../lib/libadmsec ../../lib/libadmapm
GENINC=		
CPPFLAGS=	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		$(SVR4FLAG) $(SYMFLAGS) $(CPPFLAGS.master)

LIBADMSEC=	-ladmsec
LIBADMAPM=	-ladmapm
LIBADMCOM=	-ladmcom
LIBADMAGT=	-ladmagt
LIBRPCSVC=	-lrpcsvc

LDLIBS=		$(LIBADMSEC) $(LIBADMAPM) $(LIBADMAGT) $(LIBADMCOM) \
		$(LIBRPCSVC) $(LDLIBS.cmd) -lintl

#Target definitions
ROOTUSRINCL=	$(ROOT)/usr/include
ROOTUSRINCLEXP=	$(EXPHDRS:%=$(ROOTUSRINCL)/%)

$(ROOTUSRSBINPROG) :=	OWNER =	root
$(ROOTUSRSBINPROG) :=	GROUP =	sys
$(ROOTUSRSBINPROG) :=	FILEMODE = 0700
$(ROOTUSRINCLEXP) :=	FILEMODE = 0444

.KEEP_STATE:

$(MSGOBJ):	$(SRCMSGS)
		$(COMPILE.c) $(MSG).c

$(SRCMSGS):	$(MKMSGS) $(MSGMASTER)
		$(MKMSGS) -d $(ADMSEC_TEXT_DOMAIN) < $(MSGMASTER)

$(MKMSGS):	$(MKMSGS).c
		?$(NATIVECC) -o $(MKMSGS) $(MKMSGS).c

all: 		$(PROG)

$(PROG):	$(OBJECTS)
		$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTUSRSBINPROG) $(ROOTUSRINCLEXP)

$(ROOTUSRINCL)/%: %
	$(INS.file)

lint:		lint_PROG

clean:
	$(RM) $(OBJECTS)

include ../Makefile.targ
