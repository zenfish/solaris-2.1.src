#
#ident	"@(#)Makefile	1.10	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# lib/libkvm/sun4e/Makefile
#
# The common makefile does all the work; this makefile is here to give the NSE
# a private place to record dependencies.
#

# this deliberately avoids macro names ARCH and KERNARCH for local control
KARCH= sun4e

include ../Makefile.com

ROOTARCHLINKS =
$(CH)ROOTARCHLINKS =	$(ROOTKVMDIR)/$(LIBRARY) $(ROOTKVMDIR)/$(DYNLIB) \
			$(ROOTKVMDIR)/$(LIBLINKS)

install: all $(ROOTARCHDIR) $(ROOTARCHUSRDIR) $(ROOTARCHKVMDIR) \
	$(ROOTKVMLIBS) $(ROOTKVMLINKS) $(ROOTLIBS) $(ROOTLINKS) \
	$(ROOTARCHLINKS)

$(ROOTKVMDIR)/$(LIBRARY):
	-$(RM) $@; $(SYMLINK) ../../$(ARCH)/usr/kvm/$(LIBRARY) $@

$(ROOTKVMDIR)/$(DYNLIB):
	-$(RM) $@; $(SYMLINK) ../../$(ARCH)/usr/kvm/$(DYNLIB) $@

$(ROOTKVMDIR)/$(LIBLINKS):
	-$(RM) $@; $(SYMLINK) ../../$(ARCH)/usr/kvm/$(LIBLINKS) $@
