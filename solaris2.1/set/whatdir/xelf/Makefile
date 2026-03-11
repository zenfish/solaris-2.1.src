#
# @(#)Makefile 1.1 91/07/24 SMI
#

CC	= acc
CFLAGS	= -O
CPPFLAGS= -I../../inc/common/sys
LINT	= lint
LINTFLAGS=
OBJDIR	= .

include ../src/Makefile.common


install install_unbundled: all
	$(INSTALL) -d $(DESTDIR)/tools
	$(STRIP) whatdir
	$(INSTALL) -f $(DESTDIR)/tools whatdir
