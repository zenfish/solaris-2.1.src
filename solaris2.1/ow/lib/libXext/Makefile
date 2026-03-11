##
#
# Makefile for the X Extensions Library
#
# @(#)Makefile	1.14 92/08/01
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xext
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC                  = static 
SHARED			= shared
LIBMAJORVER		= 0
LIBMINORVER		= 0
SOURCES			= XShape.c \
			  XShm.c \
			  XMultibuf.c \
			  AllPlanes.c \
			  extutil.c \
			  globals.c
#SOURCES		= XShape.c \
			  DXShm.c \
			  DXMultibuf.c \
			  DAllPlanes.c \
			  extutil.c \
			  globals.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			=

DEFINES			= ${XLIBDEFINES}
#DEFINES		= ${XLIBDEFINES} -DDIRECT_XLIB
INCLUDE			= -I${SOURCEDIR}/include \
			  -I${SOURCEDIR}/bin/xnews/libshapes/include
DERIVEDFILES		=


INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

