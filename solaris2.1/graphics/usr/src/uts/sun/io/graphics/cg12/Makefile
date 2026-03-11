#
# uts/sun4c/cgtwelve/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.4	91/02/14 SMI"
#
#	This makefile drives the production of cgtwelve (GS) display driver
#	kernel module.
#
#	sun4c implementation architecture dependent
#

#
#	Path to the base of the uts directory tree (usually /usr/src/uts).
#
SRC	= ../../../../..
UTSBASE	= ../../../..

#
#	Define the module and object file sets.
#
CGTWELVE_OBJS	= cgtwelve.o cg12_colormap.o cg12_ioctl.o \
		  gp1_shmem.o gp1_util.o pr_clip.o pr_dblbuf.o
MODULE		= cgtwelve
OBJECTS		= $(CGTWELVE_OBJS:%=$(OBJS_DIR)/%)
LINTS		= $(CGTWELVE_OBJS:%.o=$(LINTS_DIR)/%.ln)
ROOTMODULE	= $(ROOT_DRV_DIR)/$(MODULE)

#
#	Include common rules.
#
include $(UTSBASE)/sun4c/Makefile.sun4c

CLOBBERFILES	+= $(MODULE)

#
#	Default build targets.
#
.KEEP_STATE:

all:		$(MODULE)

lint:		$(MODULE).lint


install:  	$(MODULE) $(ROOTMODULE)

#
#	Include common targets.
#
include $(UTSBASE)/sun4c/Makefile.targ
