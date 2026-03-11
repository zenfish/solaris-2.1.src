#
# Makefile for the System Vr4 xgettext program
#
# @(#)Makefile	1.5 92/02/21
#
#	THIS SOURCE CAN NOT BE DISTRIBUTED

#
# Copyright (c) 1990 by AT&T
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = xgettext
DELIVERABLE             = deliverable
TOOL                    = tool
SOURCES                 = xgettext.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = xgettext.h
DEFINES                 = ${XCLIENTDEFINES}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               =
SYSLIBS			=
DERIVEDFILES		=

#INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  = ${TOOL.bin}

include ${RULESET.command}

