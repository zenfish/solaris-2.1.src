#
# @(#)Makefile 1.5 91/12/11 SMI
#

DEFLIST = -DSPARC -DELF
include ../src/Makefile.common

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) size
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin size


