#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/pkgscripts/Makefile
#
PROG=		cmdexec
SHELLS=		r.build i.build i.sed i.awk r.sed r.awk
ADMINFILE=	default
TXTS=		pkgscripts.mk
PRODUCT=	$(PROG) $(SHELLS)

SRCS=		$(PROG:%=%.c)

include ../../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

LIBPKG=		-lpkg
LDLIBS=		$(LDLIBS.cmd) $(LIBPKG) -lintl

FILEMODE=	0500
OWNER=		root
GROUP=		sys
ROOTPKGADM=	$(ROOT)/var/sadm/install/admin
ROOTPKGSCR=	$(ROOT)/usr/sadm/install/scripts
ROOTPKGSCRPROG=	$(PROG:%=$(ROOTPKGSCR)/%)
ROOTPKGSCRSHELL=$(SHELLS:%=$(ROOTPKGSCR)/%)
ROOTPKGADMFILE= $(ADMINFILE:%=$(ROOTPKGADM)/%)

$(ROOTPKGADMFILE) := FILEMODE = 0444

.KEEP_STATE:

all: 		$(PRODUCT) $(ADMINFILE) $(TXTS)

install:	all $(ROOTPKGSCRPROG) $(ROOTPKGSCRSHELL) $(ROOTPKGADMFILE)

$(ROOTPKGSCR)/%: %
	$(INS.file)

$(ROOTPKGADM)/%: %
	$(INS.file)

lint:		lint_SRCS

clean:

include ../../Makefile.targ
