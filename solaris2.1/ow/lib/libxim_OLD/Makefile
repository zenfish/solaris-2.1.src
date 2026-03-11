##
#
# Makefile for the xim library
#
# @(#)Makefile	50.16 91/07/01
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
SOURCES			= immgr.c	\
			  immgr_ic.c	\
			  iml.c	\
			  iml_le_sw.c	\
			  iml_jle103.c	\
			  iml_mman.c	\
			  iml_subr.c
SOURCES.sa		=
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		=
HEADERS.private		= iml.h iml_proto.h iml_private.h immgr_kana.h immgr_impl.h
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

