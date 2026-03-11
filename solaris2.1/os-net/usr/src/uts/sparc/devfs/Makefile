#
# uts/sparc/devfs/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.7	92/08/12 SMI"
#
#	This makefile drives the production of the devfs support files
#
#	sparc architecture dependent
#

#
#	Path to the base of the uts directory tree (usually /usr/src/uts).
#
UTSBASE	= ../..

#
#	Include common rules.
#
include $(UTSBASE)/sparc/Makefile.sparc

#
#	Define the module and object file sets.
#
SRCDIR		= $(UTSBASE)/sun/os
DRVFILES	= name_to_major minor_perm driver_aliases name_to_sysnum
CLASSFILE	= classes
FILEMODE	= 644
OWNER		= root
GROUP		= sys
ROOTETC		= $(ROOT)/etc

SRCFILES	= $(DRVFILES:%=$(SRCDIR)/%) $(CLASSFILE:%=$(SRCDIR)/%)
ROOTDRVFILES	= $(DRVFILES:%=$(ROOTETC)/%)
ROOTCLASSFILES	= $(CLASSFILE:%=$(ROOT_DRV_DIR)/%)

#
#	Default build targets.
#
.KEEP_STATE:

all: $(SRCFILES)

install: all $(ROOTDRVFILES) $(ROOTCLASSFILES)

$(ROOTETC)/%: $(ROOTETC) $(SRCDIR)/%
	$(INS.file)

$(ROOT_DRV_DIR)/%: $(ROOT_DRV_DIR) $(SRCDIR)/%
	$(INS.file)

$(ROOTETC):
	$(INS.dir)

clean clobber lint:

# 
#	No lints, so keep the clobber and clean targets reasonable. 
# 
CLEANLINTFILES	= Nothing_to_remove
CLEANFILES	= Nothing_to_remove
CLOBBERFILES	= Nothing_to_remove

#
#	Include common targets.
#
include $(UTSBASE)/sparc/Makefile.targ
