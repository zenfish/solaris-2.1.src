#
# uts/sparc/sd/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.11	92/07/14 SMI"
#
#	This makefile drives the production of the sd driver kernel module.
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
MODULE		= sd
OBJECTS		= $(SD_OBJS:%=$(OBJS_DIR)/%)
LINTS		= $(SD_OBJS:%.o=$(LINTS_DIR)/%.ln)
ROOTMODULE	= $(ROOT_DRV_DIR)/$(MODULE)

#
#	Special `hack' for sun4 .conf file. At least this hides on_cpu cruft
#	which is considered the lesser of two evils....
#
CONF_SRCDIR	= $(UTSBASE)/sun/io/scsi/targets
CONF4_SRCDIR	= $(UTSBASE)/sun4/io/scsi/targets
SRC4_CONFFILE	= $(CONF4_SRCDIR)/$(CONFFILE)

#
#	Hoopla to install the .conf file for 4c, 4d and 4m, but not sun4.
#
ROOT_SUN4	= $(ROOT)/sun4
ROOT_KERN_SUN4	= $(ROOT_SUN4)/kernel
ROOT_DRV_SUN4	= $(ROOT_KERN_SUN4)/drv
CONF_SUN4	= $(ROOT_DRV_SUN4)/$(MODULE).conf
ROOT_SUN4M	= $(ROOT)/sun4m
ROOT_KERN_SUN4M	= $(ROOT_SUN4M)/kernel
ROOT_DRV_SUN4M	= $(ROOT_KERN_SUN4M)/drv
CONF_SUN4M	= $(ROOT_DRV_SUN4M)/$(MODULE).conf
ROOT_SUN4C	= $(ROOT)/sun4c
ROOT_KERN_SUN4C	= $(ROOT_SUN4C)/kernel
ROOT_DRV_SUN4C	= $(ROOT_KERN_SUN4C)/drv
CONF_SUN4C	= $(ROOT_DRV_SUN4C)/$(MODULE).conf
ROOT_SUN4D	= $(ROOT)/sun4d
ROOT_KERN_SUN4D	= $(ROOT_SUN4D)/kernel
ROOT_DRV_SUN4D	= $(ROOT_KERN_SUN4D)/drv
CONF_SUN4D	= $(ROOT_DRV_SUN4D)/$(MODULE).conf
ROOT_SUN4E	= $(ROOT)/sun4e
ROOT_KERN_SUN4E	= $(ROOT_SUN4E)/kernel
ROOT_DRV_SUN4E	= $(ROOT_KERN_SUN4E)/drv
CONF_SUN4E	= $(ROOT_DRV_SUN4E)/$(MODULE).conf

#
#	Include common rules.
#
include $(UTSBASE)/sparc/Makefile.sparc

CLOBBERFILES	+= $(MODULE)

INS4.conffile= \
        $(RM) $@; $(INS) -s -m $(CFILEMODE) -f $(@D) $(SRC4_CONFFILE)

$(CH)INS4.conffile= \
    $(INS) -s -m $(CFILEMODE) -u $(OWNER) -g $(GROUP) -f $(@D) $(SRC4_CONFFILE)
 
#
#	Default build targets.
#
.KEEP_STATE:

all:		$(MODULE) $(SRC_CONFILE) $(SRC4_CONFFILE)

lint:		$(MODULE).lint

install:	$(MODULE) $(ROOTMODULE) \
		$(CONF_SUN4C) $(CONF_SUN4M) $(CONF_SUN4D) $(CONF_SUN4)	\
		$(CONF_SUN4E)

#
#	Hoopla to install the .conf file for sun4 only.
#	Need to make sure all these directories exist!
#
$(ROOT_KERN_SUN4):	$(ROOT_SUN4)
$(ROOT_DRV_SUN4):	$(ROOT_KERN_SUN4)
$(ROOT_KERN_SUN4M):	$(ROOT_SUN4M)
$(ROOT_DRV_SUN4M):	$(ROOT_KERN_SUN4M)
$(ROOT_KERN_SUN4C):	$(ROOT_SUN4C)
$(ROOT_DRV_SUN4C):	$(ROOT_KERN_SUN4C)
$(ROOT_KERN_SUN4D):	$(ROOT_SUN4D)
$(ROOT_DRV_SUN4D):	$(ROOT_KERN_SUN4D)
$(ROOT_KERN_SUN4E):	$(ROOT_SUN4E)
$(ROOT_DRV_SUN4E):	$(ROOT_KERN_SUN4E)

$(ROOT_SUN4)  $(ROOT_KERN_SUN4)  $(ROOT_DRV_SUN4) \
$(ROOT_SUN4C)  $(ROOT_KERN_SUN4C)  $(ROOT_DRV_SUN4C) \
$(ROOT_SUN4E)  $(ROOT_KERN_SUN4E)  $(ROOT_DRV_SUN4E) \
$(ROOT_SUN4M)  $(ROOT_KERN_SUN4M)  $(ROOT_DRV_SUN4M) \
$(ROOT_SUN4D)  $(ROOT_KERN_SUN4D)  $(ROOT_DRV_SUN4D):
	-$(INS.dir)

$(CONF_SUN4):	$(SRC4_CONFFILE) $(ROOT_DRV_SUN4)
	$(INS4.conffile)

$(CONF_SUN4M):	$(SRC_CONFFILE) $(ROOT_DRV_SUN4M)
	$(INS.conffile)

$(CONF_SUN4C):	$(SRC_CONFFILE) $(ROOT_DRV_SUN4C)
	$(INS.conffile)

$(CONF_SUN4E):	$(SRC_CONFFILE) $(ROOT_DRV_SUN4E)
	$(INS.conffile)

$(CONF_SUN4D):	$(SRC_CONFFILE) $(ROOT_DRV_SUN4D)
	$(INS.conffile)

#
#	Include common targets.
#
include $(UTSBASE)/sparc/Makefile.targ
