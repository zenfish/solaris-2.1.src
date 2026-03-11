#
# Makefile for the OpenWindows radio receiver tool
#
# @(#)Makefile	1.5	91/09/09 SMI
#
# This file is a product of Sun Microsystems, Inc. and is provided
# for unrestricted use provided that this legend is included on all
# media and as a part of the software program in whole or part.
# Users may copy or modify this without charge, but are not
# authorized to license or distribute it to anyone else except as
# part of a product or program developed by the user.
# 
# THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND
# INCLUDING THE WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS
# FOR A PARTICULAR PURPOSE, OR ARISING FROM A COURSE OF DEALING,
# USAGE OR TRADE PRACTICE.
# 
# This file is provided with no support and without any obligation
# on the part of Sun Microsystems, Inc. to assist in its use,
# correction, modification or enhancement.
# 
# SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO
# THE INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY
# THIS FILE OR ANY PART THEREOF.
# 
# In no event will Sun Microsystems, Inc. be liable for any lost
# revenue or profits or other special, indirect and consequential
# damages, even if Sun has been advised of the possibility of such
# damages.
#
# Sun Microsystems, Inc.
# 2550 Garcia Avenue
# Mountain View, California 94043
#

SOURCEDIR		= ../../../..

include ${SOURCEDIR}/config/Master.cfg

AUDIOPROTO		= ../../proto${TARGET_ARCH}
#
# We use the tool version of libaudio 'cause it's guaranteed to be installed
#
LIBAUDIOTOOL		= ${AUDIOPROTO}/libaudio_t.a

ICONS			= radio_on.icon radio_off.icon \
			  radio_on.mask.icon radio_off.mask.icon

GUIDELIB		= ${GUIDEHOME}/lib

COMMAND			= radio
DELIVERABLE		= deliverable
TOOL			= 
SOURCES			= radio.c radio_ui.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS 		= radio_ui.h ${ICONS} radio.info

DEFINES			= -DG721 ${XCLIENTDEFINES}
INCLUDE                 = -I../libradio -I../../include -I${SOURCEDIR}/include -I${GUIDEHOME}/include
LIBRARIES               = ../libradio/Obj${TARGET_ARCH}/libradio.a ${LIBAUDIOTOOL} ${GUIDELIB}/libguidexv.a ${GUIDELIB}/libguide.a -lxview -lolgx ${XCLIENTLIBS}
SYSLIBS                 = -lm
DERIVEDFILES            = 

INSTALL.directory       = ${AUDIOPROTO}
INSTALL.tool.directory  = # None

include ${RULESET.command}
