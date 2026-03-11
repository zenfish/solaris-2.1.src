#
#ident	"@(#)Makefile	1.10	92/07/28 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

NATIVE=native
PROG= zic
NPROG= $(NATIVE)/$(PROG)
TZFILES= africa asia australasia europe etcetera northamerica pacificnew\
	 southamerica solar87 solar88 solar89

OBJS= zic.o scheck.o ialloc.o
SRCS= $(OBJS:%.o=%.c)
NOBJS= $(OBJS:%=$(NATIVE)/%)

CLOBBERFILES= $(NOBJS) $(NPROG) $(NATIVE)/zic.c $(NATIVE)/tzfile.h

include ../Makefile.cmd

NATIVECC= cc -I$(NATIVE) $(CPPFLAGS)
ROOTTZD=	$(ROOTSHLIB)/zoneinfo
DIRS=  $(ROOTTZD)

ROOTLIBTZFILES=	$(TZFILES:%=$(ROOTTZD)/%)

$(ROOTLIBTZFILES):=	FILEMODE=	0644

.KEEP_STATE:

all: $(PROG) $(NPROG)

$(PROG): $(OBJS)
	$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
	$(POST_PROCESS)

install: all $(DIRS) $(ROOTUSRSBINPROG) $(ROOTLIBTZFILES)
	$(NPROG) -d $(ROOTTZD) $(TZFILES)

$(NPROG): $(NATIVE) $(NOBJS)
	$(NATIVECC) -o $@ $(NOBJS)

$(ROOTTZD)/%: %
	$(INS.file)

$(DIRS):
	$(INS.dir)

$(NATIVE):
	-@mkdir $@

clean:
	$(RM) $(OBJS)

lint: lint_SRCS

$(NOBJS): $$(@F:.o=.c)
	$(NATIVECC) -c -o $@ $(@F:.o=.c)

$(NATIVE)/zic.o: $(NATIVE)/tzfile.h

#$(NATIVE)/scheck.o: scheck.c
#	$(NATIVECC) -c -o $@ scheck.c

#$(NATIVE)/ialloc.o: ialloc.c
#	$(NATIVECC) -c -o $@ ialloc.c

$(NATIVE)/tzfile.h: $(ROOT)/usr/include/tzfile.h
	$(RM) $@; cp $(ROOT)/usr/include/tzfile.h $@

include ../Makefile.targ
