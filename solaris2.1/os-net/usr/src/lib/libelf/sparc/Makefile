#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# cmd/sgs/libelf/sparc/Makefile
#

LIBRARY=	libelf.a
VERS=		.1
M4=		m4

# objects are grouped by source directory
#
SPARCOBJS=	foreign.o

COMOBJS=	ar.o		begin.o		cntl.o		cook.o \
		data.o		end.o		fill.o		flag.o \
		getarhdr.o	getarsym.o	getbase.o	getdata.o \
		getehdr.o	getident.o	getphdr.o	getscn.o \
		getshdr.o	hash.o		input.o		kind.o \
		ndxscn.o	newdata.o	newehdr.o	newphdr.o \
		newscn.o	next.o		nextscn.o	output.o \
		rand.o		rawdata.o	rawfile.o	rawput.o \
		strptr.o	svr4.o		update.o

BLTSRCOBJS=	error.o		xlate.o

MISCOBJS=	String.o	args.o		demangle.o	nlist.o \
		nplist.o

OBJECTS=	$(SPARCOBJS)  $(COMOBJS)  $(BLTSRCOBJS)  $(MISCOBJS)

# libelf build rules
#
objs/%.o profs/%.o pics/%.o:	%.c
		$(COMPILE.c) -DMMAP_IS_AVAIL -o $@ $<
		$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o:	../misc/%.c
		$(COMPILE.c) -DELF -o $@ $<
		$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o:	../common/%.c
		$(COMPILE.c) -DMMAP_IS_AVAIL -o $@ $<
		$(POST_PROCESS_O)


# include common library definitions
#
include		../../Makefile.lib

CPPFLAGS=	-I../common $(CPPFLAGS.master)
DYNFLAGS=	-h $(DYNLIB) -ztext

# libelf method of building an archive
#
BUILD.AR=	$(RM) $@ ; \
		$(AR) q $@ `$(LORDER) $(OBJECTS:%=$(DIR)/%)| $(TSORT)`
		$(POST_PROCESS_A)

# lint source list
#
BLTSRCS=	../common/error.c ../common/error.h ../common/xlate.c
SRCS=		$(COMOBJS:%.o=../common/%.c)  $(MISCOBJS:%.o=../misc/%.c) \
		$(SPARCOBJS:.o=.c)  $(BLTSRCS)

# extra files for the clean and clobber targets
#
CLEANFILES +=	$(LINTOUT)  $(BLTSRCS)
CLOBBERFILES +=	$(LINTLIB)

# targets (libelf.a, libelf.so, and llib-lelf.ln)
#
LIBS +=		$(DYNLIB) $(LINTLIB)

.KEEP_STATE:

all:		$(LIBS)

install:	all $(ROOTLIBS) $(ROOTLINKS)

lint:		$(LINTLIB)

# include common library targets
#
include		../../Makefile.targ

# derived C source and related dependencies
#
../common/error.c: ../common/error.list ../common/error.c.awk
		cd ../common; pwd; $(AWK) -f error.c.awk error.list > error.c

../common/error.h: ../common/error.list ../common/error.h.awk
		cd ../common; pwd; $(AWK) -f error.h.awk error.list > error.h

../common/xlate.c: ../common/xlate.m4
		cd ../common; pwd; $(M4) < xlate.m4 > xlate.c

objs/xlate.o \
pics/xlate.o \
profs/xlate.o:	../common/xlate.c

objs/error.o \
pics/error.o \
profs/error.o:	../common/error.c ../common/error.h

objs/ar.o \
pics/ar.o \
profs/ar.o:	../common/error.h
