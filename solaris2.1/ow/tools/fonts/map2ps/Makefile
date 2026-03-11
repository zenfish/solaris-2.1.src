##
#
# Makefile for map2ps
#
# @(#)Makefile	1.4 90/11/16
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= map2ps
DELIVERABLE		= deliverable
TOOL			= tool
SOURCES			= map2ps.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			=
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		= -lparsemap

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

include ${RULESET.command}


