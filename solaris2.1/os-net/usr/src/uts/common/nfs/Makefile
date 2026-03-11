#
#ident	"@(#)Makefile	1.10	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/common/nfs/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=	export.h	nfs.h		nfssys.h  \
	mount.h		nfs_clnt.h	rnode.h

ROOTDIRS= $(ROOT)/usr/include/nfs

ROOTHDRS= $(HDRS:%=$(ROOTDIRS)/%)

$(ROOTDIRS)/%: %
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS)

$(ROOTDIRS):
	$(INS.dir)
