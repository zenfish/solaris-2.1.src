#
# @(#)Makefile 1.4 91/12/11 SMI
#

CC	= cc
CFLAGS	= -O
CPPFLAGS= -I../../inc/common/sys -DELF
LINT	= lint
LINTFLAGS=
OBJDIR	= .

include ../src/Makefile.common


install install_unbundled: all
	$(INSTALL) -d $(DESTDIR)/tools
	$(STRIP) whatdir
	$(INSTALL) -f $(DESTDIR)/tools whatdir
