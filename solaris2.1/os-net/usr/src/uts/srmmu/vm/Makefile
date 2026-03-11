#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/srmmu/vm/Makefile
#
# Note that this srmmu specific file knows the machines which have this
# style of mmu. It would be better if this were not the case, but this will
# be fixed by the generic kernel project so short term improvements are
# not worth it.
#
# include global definitions
include ../../../Makefile.master

HDRS=		hat_srmmu.h

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts \
		$(ROOTDIR)/uts/sun4m $(ROOTDIR)/uts/sun4m/vm

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4m/vm/%)

# install rules
$(ROOTDIR)/uts/sun4m/vm/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)
