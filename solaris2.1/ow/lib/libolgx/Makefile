##
#
# Makefile for the olgx library
#
# @(#)Makefile	1.20 91/07/01
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= olgx
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 3
LIBMINORVER		= 1
SOURCES			= ol_button.c	\
			  ol_color.c	\
			  ol_draw.c	\
			  ol_init.c	\
			  ol_misc.c	\
			  ol_sb.c	\
			  ol_slider.c
SOURCES.sa		=
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		=
HEADERS.private		= busy.h grey.h olgx_impl.h olgx.h
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

