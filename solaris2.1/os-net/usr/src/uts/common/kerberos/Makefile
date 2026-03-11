#
#ident	"@(#)Makefile	1.1	91/06/24 SMI"
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
# uts/common/kerberos/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	des.h		krb.h		mit-copyright.h

ROOTDIRS= $(ROOT)/usr/include/kerberos

ROOTHDRS= $(HDRS:%=$(ROOTDIRS)/%)

$(ROOTDIRS)/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)
