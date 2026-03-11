##
#
# Makefile for the System Vr4 message database interface layer
#
# @(#)Makefile	1.4 91/07/01
#
#	THIS IS NOT NEEDED UNDER VR4
#
##

#
# Copyright (c) 1990 by Sun Microsystems
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= I18N
LIBRARY.tool		= ${LIBRARY}
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= tool
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= gettext.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= gettext.h

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		=

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

