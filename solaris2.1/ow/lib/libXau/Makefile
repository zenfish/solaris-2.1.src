##
#
# Makefile for the X Authorization Library
#
# @(#)Makefile	23.11 92/02/13
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

f.OPT                   += ${reorder.OPT}
LIBRARY			= Xau
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= AuDispose.c \
			  AuFileName.c \
			  AuGetAddr.c \
			  AuLock.c \
			  AuRead.c \
			  AuUnlock.c \
			  AuWrite.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			=

DEFINES			= ${XLIBDEFINES}
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		=

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

# Lint Notes:
# structure alignment errors can safely be ignored.
# complaints about qevent can be ignored too.


