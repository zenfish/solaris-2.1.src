#
#	Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.5	92/04/12 SMI"
#

LIBRARY=	liblddbg.a
VERS=		.1

include		../../../../lib/Makefile.lib

OBJECTS=	args.o		convert.o	debug.o		dynamic.o \
		ecrit.o		elf.o 		libs.o		map.o \
		note.o		objects.o	phdr.o		relocate.o \
		sections.o	segments.o	shdr.o		syms.o \
		util.o

CPPFLAGS=	-DPIC -I. -I../common -I../sparc -I../../include \
		$(CPPFLAGS.master)
CFLAGS +=	-K pic

CLEANFILES +=	$(LINTOUT)
CLOBBERFILES +=	$(LINTLIB)
LINTFLAGS=	-xu

.KEEP_STATE:

# Symlink for building against this library is only created locally for now.

all:		$(DYNLIB) $(LIBLINKS)

install:	all

lint:		$(LINTLIB)

# for NSE, toggle between hard link and symlink when creating the .so link
# similar to INS.liblinks in the lib/Makefile.targ
#
BUILD.liblink= -$(RM) $@; $(LN) $(LIBLINKS)$(VERS) $@
$(CH)BUILD.liblink= -$(RM) $@; $(SYMLINK) $(LIBLINKS)$(VERS) $@

$(LIBLINKS):	$(LIBLINKS)$(VERS)
		$(BUILD.liblink)

include		../../../../lib/Makefile.targ
