#
# Makefile for the System Vr4 msgfmt program
#
# @(#)Makefile	1.2 90/11/15
#
#	THIS SOURCE CAN NOT BE DISTRIBUTED

#
# Copyright (c) 1990 by AT&T
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = msgfmt
DELIVERABLE             = deliverable
TOOL                    = tool
SOURCES                 = msgfmt.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = msgfmt.h
DEFINES                 =
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               =
SYSLIBS			=
DERIVEDFILES		=

INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  = ${TOOL.bin}

include ${RULESET.command}

