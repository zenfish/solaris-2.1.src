#
# Makefile for the OpenWindows psindent/pstags program
#
# @(#)Makefile	23.4 91/09/26

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = psindent
DELIVERABLE             = deliverable
TOOL                    = # None
SOURCES                 = psindent.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 =
DEFINES                 = 
INCLUDE                 = -I. -I${SOURCEDIR}/include
LIBRARIES               = -lcps -ll
SYSLIBS			=
DERIVEDFILES		=
FILES			= psindent.l

INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  =

MAKE.install.target     = ${DEST.bin}/pstags

${DEST.bin}/pstags: ${DEST.bin}/psindent
	cd ${DEST.bin}; ${RM} pstags; ${LN} ./psindent pstags

include ${RULESET.command}

