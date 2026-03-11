##
#
# Makefile for the MIT X11 showrgb program
#
# @(#)Makefile	23.8 91/04/08
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= showrgb
DELIVERABLE		= deliverable
TOOL			= # none
SOURCES			= showrgb.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= # none
DEFINES			= -DNDBM -DOPENWIN
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		= # none
SYSLIBS			= ${LIBDBM}
INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= # none

include ${RULESET.command}

