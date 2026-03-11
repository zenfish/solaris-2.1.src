#
#ident	"@(#)Makefile	1.7	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# uts/common/fs/Makefile
#
# include global definitions
include ../../../Makefile.master

HDRS=  fs_subr.h

PROCHDRS=   prdata.h

RFSHDRS= \
du.h         rf_admin.h   rf_auth.h    rf_cache.h   rf_canon.h   rf_serve.h \
rfcl_subr.h

ROOTDIR=	$(ROOT)/usr/include/sys
ROOTDIRS=	$(ROOTDIR) $(ROOTDIR)/proc $(ROOTDIR)/rfs

ROOTHDRS=	$(HDRS:%=$(ROOTDIR)/%)
ROOTPROCHDRS=	$(PROCHDRS:%=$(ROOTDIR)/proc/%)
ROOTRFSHDRS=	$(RFSHDRS:%=$(ROOTDIR)/rfs/%)

# install rules
$(ROOTDIR)/%: %
	$(INS.file)

$(ROOTDIR)/proc/%: proc/%
	$(INS.file)

$(ROOTDIR)/rfs/%: rfs/%
	$(INS.file)

.KEEP_STATE:

install_h: $(ROOTDIRS) $(ROOTHDRS) $(ROOTPROCHDRS) $(ROOTRFSHDRS)

$(ROOTDIRS):
	$(INS.dir)
