#
# uts/sparc/consfb/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.5	92/03/04 SMI"
#
#	This makefile drives the production of the consfb driver
#
#	sparc architecture dependent
#

#
#	Path to the base of the uts directory tree (usually /usr/src/uts).
#
UTSBASE	= ../..

#
#	Define the module and object file sets.
#
MODULE		= consfb
OBJECTS		= $(CONSFB_OBJS:%=$(OBJS_DIR)/%)
LINTS		= $(CONSFB_OBJS:%.o=$(LINTS_DIR)/%.ln)
ROOTMODULE	= $(ROOT_DRV_DIR)/$(MODULE)
CONF_SRCDIR	= $(UTSBASE)/sun/io

#
#	Include common rules.
#
include $(UTSBASE)/sparc/Makefile.sparc

#
#	Override defaults to build a unique, local modstubs.o.
#
MODSTUBS_DIR	 = $(OBJS_DIR)
$(MODSTUBS_O)	:= AS_CPPFLAGS += -DCONSMS_MODULE
CLEANFILES	+= $(MODSTUBS_O)
CLOBBERFILES	+= $(MODULE)

#
#	Default build targets.
#
.KEEP_STATE:

all:		$(MODULE) $(SRC_CONFILE)

lint:		$(MODULE).lint

# 
#	No installation for now. This driver is being removed, but we wish to 
#	carry the source around for another build yet. 
#
#install:  	$(MODULE) $(ROOTMODULE) $(ROOT_CONFFILE)
install:	all

#
#	Include common targets.
#
include $(UTSBASE)/sparc/Makefile.targ
