#
#ident	"@(#)Makefile	1.12	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libkvm/Makefile
#
# builds occur in kernel-architecture subdirectories using Makefile.com
# in this directory.
#

SUBDIRS=	sun4c sun4m sun4 sun4d sun4e

# conditional assignments
install :=	TARGET= install
clean :=	TARGET= clean
clobber :=	TARGET= clobber
lint :=		TARGET= lint
test :=		TARGET= test

include ../../Makefile.master

# definitions for install_h target
HDRS=		kvm.h
ROOTHDRDIR=	$(ROOT)/usr/include
ROOTHDRS=	$(HDRS:%=$(ROOTHDRDIR)/%)

# install rule for install_h target
$(ROOTHDRDIR)/%: %
	$(INS.file)

.KEEP_STATE:

all install clean clobber lint test: $(SUBDIRS)

install_h: $(ROOTHDRS)

$(SUBDIRS): FRC
	@cd $@; pwd; $(MAKE) $(TARGET)

FRC:

