#
# uts/sun4/bd/Makefile
# Copyright (c) 1991 by Sun Microsystems, Inc.
#
#ident	"@(#)Makefile	1.4	91/02/14 SMI"
#
# This makefile drives the production of bd (buttons 'n dials)
# kernel streams module.
#

#
# Path to the base of the uts directory tree (usually /usr/src/uts).
#
SRC     = ../../../../..
UTSBASE	= ../../../..

#
# Define the module and object file sets.
#
BD_OBJS		= bd.o

MODULE		= bd
OBJECTS		= $(BD_OBJS:%=$(OBJS_DIR)/%)
LINTS		= $(BD_OBJS:%.o=$(LINTS_DIR)/%.ln)
ROOTMODULE	= $(ROOT_STRMOD_DIR)/$(MODULE)

#
#	Include common rules.
#
include $(UTSBASE)/sun4/Makefile.sun4

#
# The bd streams module needs the xview/win_event.h file.
# If OPENWINHOME is not set in the environment, set it here.
#
INC_PATH	+= -I$(OPENWINHOME)/include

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
include $(UTSBASE)/sun4/Makefile.targ

