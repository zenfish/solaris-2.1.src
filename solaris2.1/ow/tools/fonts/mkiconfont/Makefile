##
#
# Makefile for mkiconfont
#
# @(#)Makefile	1.2 90/09/13
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= mkiconfont
DELIVERABLE		= deliverable
TOOL			= tool
SOURCES			= mkiconfont.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			=
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		=
SYSLIBS			= -lm

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

include ${RULESET.command}

