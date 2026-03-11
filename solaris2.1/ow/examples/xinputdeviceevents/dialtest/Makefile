##
#
# Makefile for x_dialtest example 
# Illustrates the use of the XinputDeviceEvents 
# extension and XView to get events from a SunDials device 
#
# @(#)Makefile 1.1 92/01/26 SMI
#
##

#
# Copyright (c) 1990, 1991 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

PUBLICSOURCE  =	 \
		 ram_dump.dat \
		 dial_icon.h \
		 dial_mask_icon.h \
		 dialtest.h \
		 x_diag.c \
		 x_dialtest.c \
		 x_dump.c \
		 x_pw_circle.c \
		 Makefile.customer

MAKE.install.target		= install_publicsource
INSTALL.publicsource.dir	= ${DEST.source.xinputdeviceevents.dialtest}

include ${RULESET.include}


