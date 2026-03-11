#
#ident	"@(#)Makefile	1.4	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

include	../../Makefile.master

#
#	List of all links present on all architectures and machines. The
#	default value is false, unless overridden specifically on a per
#	architecture basis (i.e.: per /usr/kvm directory).
#
LINK =	i286 i386 i486 i860 iAPX286 \
	m68k mc68000 mc68010 mc68020 mc68030 mc68040 \
	sparc sun sun2 sun3 sun3x sun4 sun4c sun4m sun4d sun4e \
	u370 u3b u3b15 u3b2 u3b5 vax

BOOL=	false

#
#	Directory definitions and translation rules for links from
#	/usr/bin/fubar to ../kvm/fubar.
#
ROOTBIN=	$(ROOT)/usr/bin
ROOTBINLINK=	$(LINK:%=$(ROOTBIN)/%)

#
#	Directory definitions and translation rules for links from sun4
#	/usr/kvm/fubar to /usr/bin/{true,false}. 
#
ROOTSUN4=	$(ROOT)/sun4
ROOTSUN4USR=	$(ROOTSUN4)/usr
ROOTSUN4KVM=	$(ROOTSUN4USR)/kvm
ROOTSUN4LINK=	$(LINK:%=$(ROOTSUN4KVM)/%)
$(ROOTSUN4KVM)/sun	:= BOOL = true
$(ROOTSUN4KVM)/sparc	:= BOOL = true
$(ROOTSUN4KVM)/sun4	:= BOOL = true

#
#	Directory definitions and translation rules for links from sun4c
#	/usr/kvm/fubar to /usr/bin/{true,false}. 
#
ROOTSUN4C=	$(ROOT)/sun4c
ROOTSUN4CUSR=	$(ROOTSUN4C)/usr
ROOTSUN4CKVM=	$(ROOTSUN4CUSR)/kvm
ROOTSUN4CLINK=	$(LINK:%=$(ROOTSUN4CKVM)/%)
$(ROOTSUN4CKVM)/sun	:= BOOL = true
$(ROOTSUN4CKVM)/sparc	:= BOOL = true
$(ROOTSUN4CKVM)/sun4c	:= BOOL = true

#
#	Directory definitions and translation rules for links from sun4m
#	/usr/kvm/fubar to /usr/bin/{true,false}. 
#
ROOTSUN4M=	$(ROOT)/sun4m
ROOTSUN4MUSR=	$(ROOTSUN4M)/usr
ROOTSUN4MKVM=	$(ROOTSUN4MUSR)/kvm
ROOTSUN4MLINK=	$(LINK:%=$(ROOTSUN4MKVM)/%)
$(ROOTSUN4MKVM)/sun	:= BOOL = true
$(ROOTSUN4MKVM)/sparc	:= BOOL = true
$(ROOTSUN4MKVM)/sun4m	:= BOOL = true

#
#	Directory definitions and translation rules for links from sun4d
#	/usr/kvm/fubar to /usr/bin/{true,false}. 
#
ROOTSUN4D=	$(ROOT)/sun4d
ROOTSUN4DUSR=	$(ROOTSUN4D)/usr
ROOTSUN4DKVM=	$(ROOTSUN4DUSR)/kvm
ROOTSUN4DLINK=	$(LINK:%=$(ROOTSUN4DKVM)/%)
$(ROOTSUN4DKVM)/sun	:= BOOL = true
$(ROOTSUN4DKVM)/sparc	:= BOOL = true
$(ROOTSUN4DKVM)/sun4d	:= BOOL = true

#
#	Directory definitions and translation rules for links from sun4e
#	/usr/kvm/fubar to /usr/bin/{true,false}. 
#
ROOTSUN4E=	$(ROOT)/sun4e
ROOTSUN4EUSR=	$(ROOTSUN4E)/usr
ROOTSUN4EKVM=	$(ROOTSUN4EUSR)/kvm
ROOTSUN4ELINK=	$(LINK:%=$(ROOTSUN4EKVM)/%)
$(ROOTSUN4EKVM)/sun	:= BOOL = true
$(ROOTSUN4EKVM)/sparc	:= BOOL = true
$(ROOTSUN4EKVM)/sun4e	:= BOOL = true

#
#	All ownerships are the default bin/bin except for the machine
#	base directories. Default directory modes throughout.
#
$(ROOTSUN4) $(ROOTSUN4C) $(ROOTSUN4M) $(ROOTSUN4D) $(ROOTSUN4E)	:= OWNER = root
$(ROOTSUN4) $(ROOTSUN4C) $(ROOTSUN4M) $(ROOTSUN4D) $(ROOTSUN4E)	:= GROUP = sys

#
#	Set ownership on links.
#
CHOWNLINK=
$(CH)CHOWNLINK=	; $(CHOWN) $(OWNER) $@
CHGRPLINK=
$(CH)CHGRPLINK=	; $(CHGRP) $(GROUP) $@

#
#	Installation rules for the links. These are not general. The path
#	from the base source to the kvm destination is assumed to be ../kvm
#	and the name is assumed to be the same. The path from the kvm source
#	to the base destination is assumed to be ../bin and the dectination
#	name is either true or false.
#
INS.slink=	$(RM) $@; $(SYMLINK) ../kvm/$< $@ $(CHOWNLINK) $(CHGRPLINK)
INS.bool=	$(RM) $@; $(SYMLINK) ../bin/$(BOOL) $@ $(CHOWNLINK) $(CHGRPLINK)

#
#	Link installation rules.
#
$(ROOTBIN)/%: %
	$(INS.slink)

$(ROOTSUN4KVM)/% $(ROOTSUN4CKVM)/% $(ROOTSUN4MKVM)/% $(ROOTSUN4DKVM)/% \
$(ROOTSUN4EKVM)/%: %
	$(INS.bool)

.KEEP_STATE:

all clean clobber lint:

install: install_base install_sun4 install_sun4c install_sun4m install_sun4d \
	install_sun4e

install_base:	$(ROOTBINLINK)

install_sun4:	$(ROOTSUN4KVM) $(ROOTSUN4LINK)

install_sun4c:	$(ROOTSUN4CKVM) $(ROOTSUN4CLINK)

install_sun4m:	$(ROOTSUN4MKVM) $(ROOTSUN4MLINK)

install_sun4d:	$(ROOTSUN4DKVM) $(ROOTSUN4DLINK)

install_sun4e:	$(ROOTSUN4EKVM) $(ROOTSUN4ELINK)

#
#	Directory installation rules. We can assume the $(ROOT)/usr/bin
#	exists, but that's all.
#
$(ROOTSUN4) $(ROOTSUN4C) $(ROOTSUN4M) $(ROOTSUN4D) $(ROOTSUN4E):
	$(INS.dir)

$(ROOTSUN4USR):		$(ROOTSUN4)
	$(INS.dir)

$(ROOTSUN4KVM):		$(ROOTSUN4USR)
	$(INS.dir)

$(ROOTSUN4CUSR):	$(ROOTSUN4C)
	$(INS.dir)

$(ROOTSUN4CKVM):	$(ROOTSUN4CUSR)
	$(INS.dir)

$(ROOTSUN4MUSR):	$(ROOTSUN4M)
	$(INS.dir)

$(ROOTSUN4MKVM):	$(ROOTSUN4MUSR)
	$(INS.dir)

$(ROOTSUN4DUSR):	$(ROOTSUN4D)
	$(INS.dir)

$(ROOTSUN4DKVM):	$(ROOTSUN4DUSR)
	$(INS.dir)

$(ROOTSUN4EUSR):	$(ROOTSUN4E)
	$(INS.dir)

$(ROOTSUN4EKVM):	$(ROOTSUN4EUSR)
	$(INS.dir)

$(LINK): FRC

FRC:
