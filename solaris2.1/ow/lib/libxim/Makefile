##
#
# Makefile for the xim library
#
# @(#)Makefile	50.15 91/04/03
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= xim
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 0
LIBMINORVER		= 0
SOURCES			= XSunIM.c    \
			  XSunIMCm.c  \
			  XSunIMConf.c \
			  XSunIMMMan.c \
        		  XSunIMSubr.c \
        		  XSunIMIF.c

SOURCES.sa		=
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		= 
HEADERS.private		= XSunIMImpl.h \
			  XSunIMCm.h  \
			  XSunIMMMan.h \
			  XSunIMPriv.h \
			  XSunIMProt.h \
			  XSunIMPub.h  \
			  XSunIMCore.h 
			  
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib}
INSTALL.tool.directory	=

include ${RULESET.library}

