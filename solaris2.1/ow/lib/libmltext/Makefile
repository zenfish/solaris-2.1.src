##
#
# Makefile for the mltext library
#
# @(#)Makefile	1.9 91/07/01
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= mltext
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 0
LIBMINORVER		= 0
SOURCES			= XFontSet.c		\
			  XwcDrawString.c	\
			  XwcTextWidth.c	\
			  XFontSetInfo.c	\
			  XwcDrawText.c		\
			  XFontSetUtil.c	\
			  XwcTextExtent.c	\
			  XmbTextExtent.c	\
			  XmbTextWidth.c	\
			  XmbDrawString.c	\
			  XmbDrawText.c
SOURCES.sa		=
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		=
HEADERS.private		= XFontSetImpl.h
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

