#
#ident	"@(#)Makefile	1.17	92/09/30 SMI"	/* SunOS 5.0 */
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# cmd/admind/Makefile
#

PROG=		admind

EXPHDRS=

OBJECTS=	admind.o

CLEANFILES=	$(OBJECTS)

include ../Makefile.cmd

# Following variables define where to find header files
LOCINC=		.
RELINC=		../../lib/libadmagt ../../lib/libadmsec ../../lib/libadmapm
GENINC=		../../lib/libadmcom
CPPFLAGS=	$(LOCINC:%=-I%) $(RELINC:%=-I%) $(GENINC:%=-I%) \
		-D_SVR4_ -DADM_DEBUG $(CPPFLAGS.master)

LIBADMAGT=	-ladmagt
LIBADMAPM=	-ladmapm
LIBADMSEC=	-ladmsec
LIBADMCOM=	-ladmcom
LIBRPCSVC=	-lrpcsvc

LDLIBS=		$(LIBADMAGT) $(LIBADMSEC) $(LIBADMAPM) $(LIBADMCOM) \
		$(LIBRPCSVC) $(LDLIBS.cmd) -lintl

#Target definitions
ROOTUSRINCL=	$(ROOT)/usr/include
ROOTUSRINCLEXP=	$(EXPHDRS:%=$(ROOTUSRINCL)/%)

$(ROOTUSRSBINPROG) := FILEMODE=	0711
$(ROOTUSRSBINPROG) := OWNER=		root
$(ROOTUSRSBINPROG) := GROUP=		sys
$(ROOTUSRINCLEXP) := FILEMODE=	0444

.KEEP_STATE:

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
