##
#
# Makefile for the cmap_alloc command
#
# @(#)Makefile	1.1 91/03/18
#
##

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= cmap_alloc
DELIVERABLE		= deliverable
TOOL			= #None
SOURCES			= cmap_alloc.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= #None
HELP			= #None

INCLUDE			= -I${SOURCEDIR}/include
DEFINES			= -DSTANDALONE ${XCLIENTDEFINES}
LIBRARIES		= -lX11 ${XCLIENTLIBS}
SYSLIBS			= #None
DERIVEDFILES		=

INSTALL.directory	= ${DEST.bin}

include ${RULESET.command}
