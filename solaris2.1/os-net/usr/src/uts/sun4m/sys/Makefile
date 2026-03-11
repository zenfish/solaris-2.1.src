#
#ident	"@(#)Makefile	1.8	92/02/26 SMI"
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# uts/sun4m/sys/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	\
	async.h		auxio.h		buserr.h	clock.h \
	devaddr.h \
	eeprom.h	enable.h	immu.h \
	intreg.h	iocache.h	iommu.h		machcpuvar.h \
	machparam.h	machthread.h	memerr.h	module.h \
	physaddr.h	scb.h \
	vm_machparam.h	x_call.h	xc_levels.h

MONHDRS=	eeprom.h    idprom.h    keyboard.h  password.h

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts $(ROOTDIR)/uts/sun4m \
		$(ROOTDIR)/uts/sun4m/sys $(ROOTDIR)/uts/sun4m/sys/mon

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4m/sys/%)
ROOTMONHDRS=	$(MONHDRS:%=$(ROOTDIR)/uts/sun4m/sys/mon/%)

# install rules
$(ROOTDIR)/uts/sun4m/sys/%: %
	$(INS.file)

$(ROOTDIR)/uts/sun4m/sys/mon/%: mon/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTMONHDRS)

$(ROOTDIRS):
	$(INS.dir)
