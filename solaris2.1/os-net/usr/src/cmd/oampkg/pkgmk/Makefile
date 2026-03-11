#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/pkgmk/Makefile
#
PROG=		pkgmk
TXTS=		$(PROG).mk

OBJECTS=	splpkgmap.o main.o quit.o mkpkgmap.o
SRCS=		$(OBJECTS:.o=.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

GENERAL=	../hdrs
CPPFLAGS=	-I$(GENERAL) $(CPPFLAGS.master)
LIBINST=	../libinst/libinst.a
LIBPKG=		-lpkg
LIBADM=		-ladm
LDLIBS=		$(LDLIBS.cmd) $(LIBINST) $(LIBPKG) $(LIBADM) -lintl

.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$(OBJECTS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTPROG)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../../Makefile.targ
