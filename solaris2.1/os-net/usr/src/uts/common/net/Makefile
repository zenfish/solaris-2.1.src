#
#ident	"@(#)Makefile	1.9	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/common/net/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	af.h	  if.h	    if_arp.h	  route.h

ROOTDIRS= $(ROOT)/usr/include/net

ROOTHDRS= $(HDRS:%=$(ROOT)/usr/include/net/%)

$(ROOTDIRS)/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)
