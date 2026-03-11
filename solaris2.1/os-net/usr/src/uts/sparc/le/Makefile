#
# uts/sparc/le/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.12	92/07/14 SMI"
#
#	This makefile drives the production of the le driver kernel module.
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
MODULE		= le
OBJECTS		= $(LE_OBJS:%=$(OBJS_DIR)/%)
LINTS		= $(LE_OBJS:%.o=$(LINTS_DIR)/%.ln)
ROOTMODULE	= $(ROOT_DRV_DIR)/$(MODULE)
CONF_SRCDIR	= $(UTSBASE)/sun/io

#
#	Hoopla to install the .conf file for sun4, but not sun4c and 4m.
#
ROOT_SUN4	= $(ROOT)/sun4
ROOT_KERN_SUN4	= $(ROOT_SUN4)/kernel
ROOT_DRV_SUN4	= $(ROOT_KERN_SUN4)/drv
CONF_SUN4	= $(ROOT_DRV_SUN4)/$(MODULE).conf

#
#	Include common rules.
#
include $(UTSBASE)/sparc/Makefile.sparc

CLOBBERFILES    += $(MODULE)

#
#	Default build targets.
#
.KEEP_STATE:

all:		$(MODULE) $(SRC_CONFFILE)

lint:		$(MODULE).lint

install:	$(MODULE) $(ROOTMODULE) $(CONF_SUN4)

#
#	Hoopla to install the .conf file for sun4, but not sun4c and sun4m.
#	Need to make sure all these directories exist!
#
$(ROOT_KERN_SUN4):	$(ROOT_SUN4)
$(ROOT_DRV_SUN4):	$(ROOT_KERN_SUN4)

$(ROOT_SUN4)  $(ROOT_KERN_SUN4)  $(ROOT_DRV_SUN4):
	-$(INS.dir)

$(CONF_SUN4):	$(SRC_CONFFILE) $(ROOT_DRV_SUN4)
	$(INS.conffile)

#	Include common targets.
#
include $(UTSBASE)/sparc/Makefile.targ
