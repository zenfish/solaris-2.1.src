#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

#ident	"@(#)Makefile	1.4	92/09/03 SMI"

#
# include global definitions
include ../../../Makefile.master

HDRS=		hat_srmmu.h

ROOTDIR=	$(ROOT)/usr/share/src
ROOTDIRS=	$(ROOTDIR)/uts \
		$(ROOTDIR)/uts/sun4d $(ROOTDIR)/uts/sun4d/vm

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/uts/sun4d/vm/%)

# install rules
$(ROOTDIR)/uts/sun4d/vm/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)
