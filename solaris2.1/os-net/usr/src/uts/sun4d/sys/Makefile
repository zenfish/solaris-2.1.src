#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

#ident	"@(#)Makefile	1.11	92/09/03 SMI"

#
# include global definitions
include ../../../Makefile.master

HDRS= \
	async.h \
	clock.h \
	devaddr.h \
	eeprom.h \
	immu.h          iocache.h       iommu.h \
	machcpuvar.h    machparam.h     machthread.h    memerr.h \
	physaddr.h \
	scb.h           vm_machparam.h

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts $(ROOTDIR)/uts/sun4d
ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4d/sys/%)

# install rules
$(ROOTDIR)/uts/sun4d/sys/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)
