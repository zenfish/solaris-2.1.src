#
#ident	"@(#)Makefile	1.1.1.13	92/05/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# uts/sun4e/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	auxio.h		clock.h		buserr.h 	eeprom.h \
	enable.h 	immu.h		intreg.h	machcpuvar.h \
	machparam.h	machthread.h 	memerr.h	mmu.h \
	pte.h		scb.h		vm_machparam.h	eccreg.h \
	vme.h

MONHDRS= eeprom.h	idprom.h	keyboard.h	password.h

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts $(ROOTDIR)/uts/sun4e \
		$(ROOTDIR)/uts/sun4e/sys $(ROOTDIR)/uts/sun4e/sys/mon

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4e/sys/%)
ROOTMONHDRS=	$(MONHDRS:%=$(ROOTDIR)/uts/sun4e/sys/mon/%)

# install rules
$(ROOTDIR)/uts/sun4e/sys/%: %
	$(INS.file)

$(ROOTDIR)/uts/sun4e/sys/mon/%: mon/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTMONHDRS)

$(ROOTDIRS):
	$(INS.dir)
