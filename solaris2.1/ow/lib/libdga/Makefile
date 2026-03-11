##
#
# Makefile for the Sun Direct Graphics Library
#
# @(#)Makefile 1.5 91/07/07
#
##

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= dga
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC                  =
SHARED			= shared
LIBMAJORVER		= 1
LIBMINORVER		= 0
SOURCES			= dga_Xrequests.c \
			  win_grab.c \
			  cmap_grab.c \
			  rtn_grab.c \
			  dga_db.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= dga_Xrequests.h win_grab.h cmap_grab.h rtn_grab.h

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
INCLUDE                 = -I${SOURCEDIR}/include -I${SOURCEDIR}/include/dga
DERIVEDFILES		=


INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

