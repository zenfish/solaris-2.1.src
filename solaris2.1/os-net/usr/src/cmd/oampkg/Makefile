#
#ident	"@(#)Makefile	1.8	92/07/25 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/oampkg/Makefile
#

include ../Makefile.cmd
TEXT_DOMAIN= SYS_ADMIN

PRODUCTS=	pkgadd    pkginstall   pkgrm    pkgremove   pkginfo  \
		pkgproto  pkgchk       pkgmk   pkgscripts   installf \
		pkgtrans  pkgmv

LIBS=		libinst
TXTS= 		oampkg.mk Install Prototype README

PRODSUBDIRS=	$(PRODUCTS)
LIBSUBDIRS=	$(LIBS)
SUBDIRS=	$(LIBSUBDIRS) $(PRODSUBDIRS)

ROOTPKGLOC=	$(ROOT)/var/sadm/pkg
ROOTPKGADM=	$(ROOT)/var/sadm/install
ROOTPKGADMIN=	$(ROOTPKGADM)/admin
ROOTPKGLOGS=	$(ROOTPKGADM)/logs
ROOTPKGINS=	$(ROOT)/usr/sadm/install
ROOTPKGBIN=	$(ROOTPKGINS)/bin
ROOTPKGSCR=	$(ROOTPKGINS)/scripts

INSDIRS=	$(ROOTPKGLOC)   $(ROOTPKGADM)	$(ROOTPKGADMIN) \
		$(ROOTPKGLOGS)  $(ROOTPKGINS)	$(ROOTPKGBIN)   \
		$(ROOTPKGSCR)

$(CH)$(ROOTPKGLOC)   := DIRMODE = 555
$(ROOTPKGLOC)   := OWNER   = root
$(ROOTPKGLOC)   := GROUP   = sys
$(CH)$(ROOTPKGADM)   := DIRMODE = 555
$(CH)$(ROOTPKGSCR)   := DIRMODE = 555
$(CH)$(ROOTPKGADMIN)	:= DIRMODE = 555
$(CH)$(ROOTPKGLOGS)	:= DIRMODE = 555

all:=		TARGET= all
install:=	TARGET= install
clean:=		TARGET= clean
clobber:=	TARGET= clobber
lint:=		TARGET= lint

.KEEP_STATE:

all: $(SUBDIRS) $(TXTS)

clean clobber lint: $(SUBDIRS)

install: $(INSDIRS) $(SUBDIRS)

$(INSDIRS):
	$(INS.dir)

$(PRODSUBDIRS):	$(LIBSUBDIRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:
