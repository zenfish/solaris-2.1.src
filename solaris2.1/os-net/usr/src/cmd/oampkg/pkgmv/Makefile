#
#ident	"%Z%%M%	%I%	%E% SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/pkgmv/Makefile
#
PROG=		pkgmv
TXTS=		$(PROG).mk

OBJECTS=	pkgmv.o
SRCS=		$(OBJECTS:.o=.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

LOCAL=		.
GENERAL=	../hdrs
CPPFLAGS=	-I$(LOCAL) -I$(GENERAL) $(CPPFLAGS.master)
LIBINST=	../libinst/libinst.a
LIBPKG=		-lpkg
LIBADM=		-ladm
LDLIBS=		$(LDLIBS.cmd) $(LIBINST) $(LIBPKG) $(LIBADM) -lintl

FILEMODE=	0500
OWNER=		root
GROUP=		sys

.KEEP_STATE:

all: 		$(PROG) $(TXTS)

$(PROG):	$(OBJECTS)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

install:	all $(ROOTUSRSBINPROG)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../../Makefile.targ
