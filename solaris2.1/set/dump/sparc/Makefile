#
# @(#)Makefile 1.6 91/12/12 SMI
#

DEFLIST	= -D$(ARFORMAT) -DELF_TARGET_ALL -DELF -DSPARC

include ../src/Makefile.common

install_bundled : all
	install -d $(DESTDIR)/usr/ccs/bin
	$(STRIP) dump
	$(INSTALL) -f $(DESTDIR)/usr/ccs/bin dump


