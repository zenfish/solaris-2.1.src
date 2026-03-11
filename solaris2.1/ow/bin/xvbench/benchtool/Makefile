#
# Makefile for the XView benchmark program benchtool
#
# @(#)Makefile	1.1 90/12/15

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = benchtool
DELIVERABLE             = deliverable
TOOL                    = #None
SOURCES                 = benchtool.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = benchtool.icon benchtool_mask.icon

INCLUDE			= -I${SOURCEDIR}/include
DEFINES                 =
LIBRARIES               = -lxview -lolgx -lX11 -lXau
SYSLIBS                 = #None

INSTALL.directory       = ${DEST.xview}
 
include ${RULESET.command}

