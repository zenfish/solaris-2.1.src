##
#
# Makefile for mkcircfont
#
# @(#)Makefile 1.3 91/03/01
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= mkcircfont
DELIVERABLE		= # not a deliverable
TOOL			= tool
SOURCES			= mkcircfont.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			=
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		=
SYSLIBS			= -lm

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

include ${RULESET.command}

