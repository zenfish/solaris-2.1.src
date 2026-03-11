#
#ident	"@(#)Makefile	1.15	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/sun4/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	buserr.h	clock.h	 	diag.h 		eccreg.h \
	eeprom.h	enable.h	immu.h 		intreg.h \
	iocache.h	machcpuvar.h	machparam.h	machthread.h \
 	memerr.h	mmu.h		pte.h 		scb.h \
	vm_machparam.h

MONHDRS=	idprom.h	keyboard.h	password.h 

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts $(ROOTDIR)/uts/sun4 \
                $(ROOTDIR)/uts/sun4/sys $(ROOTDIR)/uts/sun4/sys/mon

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4/sys/%)
ROOTMONHDRS=	$(MONHDRS:%=$(ROOTDIR)/uts/sun4/sys/mon/%)

# install rules
$(ROOTDIR)/uts/sun4/sys/%: %
	$(INS.file)

$(ROOTDIR)/uts/sun4/sys/mon/%: mon/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTMONHDRS)

$(ROOTDIRS):
	$(INS.dir)
