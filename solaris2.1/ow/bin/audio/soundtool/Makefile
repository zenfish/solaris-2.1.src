#
# Makefile for the OpenWindows soundtool program
#
# @(#)Makefile	1.2 91/04/30 soundtool SMI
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

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

AUDIOPROTO		= ../proto${TARGET_ARCH}
#
# We use the tool version of libaudio 'cause it's guaranteed to be installed
#
LIBAUDIOTOOL		= ${AUDIOPROTO}/libaudio_t.a

DESKSETDIR		= ${SOURCEDIR}/external/DeskSet/V3_release
LIBAUDIODIR		= ${DESKSETDIR}/audiotool/libaudio/${TARGET_ARCH:-%=%}

COMMAND			= soundtool
DELIVERABLE		= deliverable
TOOL			= # None
SOURCES			= soundtool.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS 		= soundtool.icon

DEFINES			= -DBSD_COMP -DOPENLOOK ${XCLIENTDEFINES}
INCLUDE                 = -I/usr/include -I../include -I${SOURCEDIR}/include
LIBRARIES               = ${LIBAUDIOTOOL} -lxview -lolgx ${XCLIENTLIBS}
SYSLIBS                 = -lm
DERIVEDFILES            = 

INSTALL.directory       = ${AUDIOPROTO}
INSTALL.tool.directory  = # None

include ${RULESET.command}
