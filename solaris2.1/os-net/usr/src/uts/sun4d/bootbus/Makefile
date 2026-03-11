#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

#ident	"@(#)Makefile	1.6	92/09/03 SMI"

#
#	This makefile drives the production of the bootbus driver kernel module.
#
#	sun4d implementation architecture dependent
#

#
#	Path to the base of the uts directory tree (usually /usr/src/uts).
#
UTSBASE	= ../..

#
#	Define the module and object file sets.
#
#	XXX When PROM upgrade is done, change "obio" below to "bootbus",
#	and add bootbus to name_to_major (1099756)
#
MODULE		= obio
OBJECTS		= $(BOOTBUS_OBJS:%=$(OBJS_DIR)/%)
LINTS		= $(BOOTBUS_OBJS:%.o=$(LINTS_DIR)/%.ln)
ROOTMODULE	= $(ROOT_DRV_DIR)/$(MODULE)

#
#	Include common rules.
#
include $(UTSBASE)/sun4d/Makefile.sun4d

CLOBBERFILES	+= $(MODULE)

#
#	Default build targets.
#
.KEEP_STATE:

all:		$(MODULE)

lint:		$(MODULE).lint

install:  	$(MODULE) $(ROOTMODULE) $(ROOTLINK1)

#
#	Include common targets.
#
include $(UTSBASE)/sun4d/Makefile.targ
