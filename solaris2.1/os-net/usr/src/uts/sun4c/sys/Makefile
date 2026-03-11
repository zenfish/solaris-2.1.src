#
#ident	"@(#)Makefile	1.13	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# uts/sun4c/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	auxio.h		clock.h		buserr.h 	eeprom.h \
	enable.h 	immu.h		intreg.h	machcpuvar.h \
	machparam.h	machthread.h 	memerr.h	mmu.h \
	pte.h		scb.h		vm_machparam.h

MONHDRS= eeprom.h	idprom.h	keyboard.h	password.h

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts $(ROOTDIR)/uts/sun4c \
		$(ROOTDIR)/uts/sun4c/sys $(ROOTDIR)/uts/sun4c/sys/mon

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4c/sys/%)
ROOTMONHDRS=	$(MONHDRS:%=$(ROOTDIR)/uts/sun4c/sys/mon/%)

# install rules
$(ROOTDIR)/uts/sun4c/sys/%: %
	$(INS.file)

$(ROOTDIR)/uts/sun4c/sys/mon/%: mon/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTMONHDRS)

$(ROOTDIRS):
	$(INS.dir)
