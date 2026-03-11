#
#ident	"@(#)Makefile	1.10	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

PROG=		ld

include 	../../../Makefile.cmd

# objects are grouped by source directory
#
SPARCOBJS= 	machrel.o

COMOBJS=	args.o		convert.o	debug.o		ecrit.o \
		files.o		globals.o	libs.o		main.o \
		map.o		outfile.o	place.o		relocate.o \
		resolve.o	sections.o	stab.o		syms.o \
		update.o	util.o

OBJS =		$(SPARCOBJS) $(COMOBJS)

CPPFLAGS=	-I. -I../common -I../debug -I../../include $(CPPFLAGS.master)

SRCS=		$(SPARCOBJS:%.o=%.c)  $(COMOBJS:%.o=../common/%.c)

ROOTCCSBIN=	$(ROOT)/usr/ccs/bin
ROOTCCSBINPROG=	$(PROG:%=$(ROOTCCSBIN)/%)

FILEMODE=	0755

LDLIBS +=	-lelf -ldl
LINTFLAGS +=	$(LDLIBS)

CLEANFILES +=	$(LINTOUT)

.KEEP_STATE:

%.o:		../common/%.c
		$(COMPILE.c) $<
		$(POST_PROCESS_O)

$(ROOTCCSBIN)/%: %
		$(INS.file)

all:		$(PROG)

$(PROG):	$(OBJS)
		$(LINK.c) $(OBJS) -o $@ $(LDLIBS)
		$(POST_PROCESS)

install:	all $(ROOTCCSBINPROG)

clean:
		$(RM) $(OBJS) $(CLEANFILES)

lint:		$(LINTOUT)

$(LINTOUT):	$(SRCS)
		$(LINT.c) $(SRCS) > $(LINTOUT) 2>&1

include		../../../Makefile.targ
