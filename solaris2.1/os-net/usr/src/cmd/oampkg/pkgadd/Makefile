#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/pkgadd/Makefile
#
PKGADD=		pkgadd
PKGASK=		pkgask
TXTS=		$(PKGADD).mk

PROG=		$(PKGADD)
LINK=		$(PKGASK)
PRODUCT=	$(PROG) $(LINK)

OBJECTS=	main.o quit.o presvr4.o
SRCS=		$(OBJECTS:.o=.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

LOCAL=		.
GENERAL=	../hdrs
CPPFLAGS=	-I$(LOCAL) -I$(GENERAL) $(CPPFLAGS.master)
LIBINST=	../libinst/libinst.a
LIBPKG=		-lpkg
LIBADM=		-ladm
LDLIBS= 	$(LDLIBS.cmd) $(LIBINST) $(LIBPKG) $(LIBADM) -lintl

FILEMODE=	0500
OWNER=		root
GROUP=		sys
CLOBBERFILES=	$(LINK)
ROOTUSRSBINLINK=$(LINK:%=$(ROOTUSRSBIN)/%)

$(PKGASK) :=	LINKTO = $(PKGADD)

.KEEP_STATE:

all: 		$(PRODUCT) $(TXTS)

$(PROG):	$(OBJECTS) $(LIBINST)
	$(LINK.c) -o $@ $(OBJECTS) $(LDLIBS)
	$(POST_PROCESS)

$(LINK):	$$(LINKTO)
	$(RM) $@
	$(LN) $(LINKTO) $@

install:	all $(ROOTUSRSBINPROG) $(ROOTUSRSBINLINK)

lint:		lint_SRCS

clean:
	$(RM) $(OBJECTS)

include ../../Makefile.targ
