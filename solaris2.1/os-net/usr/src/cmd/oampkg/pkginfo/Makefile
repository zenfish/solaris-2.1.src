#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/pkginfo/Makefile
#
PKGINFO=	pkginfo
PKGPARAM=	pkgparam
PKGNAME=	pkgname
PRODUCT=	$(PKGINFO) $(PKGPARAM) $(PKGNAME)
TXTS=		pkginfo.mk

UBINPROG=	$(PKGINFO) $(PKGPARAM)
PKGBINPROG=	$(PKGNAME)

SRCS=		$(PRODUCT:%=%.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

LIBPKG=		-lpkg
LIBADM=		-ladm
LDLIBS=		$(LDLIBS.cmd) $(LIBPKG) $(LIBADM) -lintl

GROUP=		sys
CLOBBERFILES=	$(PRODUCT)

ROOTPKGBIN=	$(ROOT)/usr/sadm/install/bin
ROOTPKGBINPROG=	$(PKGBINPROG:%=$(ROOTPKGBIN)/%)
ROOTUSRBINPROG=	$(UBINPROG:%=$(ROOTBIN)/%)

$(ROOTPKGBINPROG) := OWNER = root

.KEEP_STATE:

all: 		$(PRODUCT) $(TXTS)

install:	all $(ROOTUSRBINPROG) $(ROOTPKGBINPROG)

$(ROOTPKGBIN)/%: %
	$(INS.file)

lint:		lint_SRCS

clean:

include ../../Makefile.targ
