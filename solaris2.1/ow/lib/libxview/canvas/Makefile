##
#
# Makefile for the canvas package of xview
#
# @(#)Makefile	20.19 91/05/06
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBPARENT		= xview
LIBPART			= canvas
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
SOURCES			= canvas.c	\
			  cnvs_set.c	\
			  cnvs_get.c	\
			  cnvs_scrol.c	\
			  cnvs_resze.c	\
			  cnvs_input.c	\
			  cnvs_view.c	\
			  ${CFILES.canvas}
SOURCES.sa		= cnvs_data.c
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		= canvas.h
HEADERS.private		= cnvs_impl.h
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

MAKE.install.target	= install_h

INSTALL.headers.dir	= ${DEST.include.xview}

PIC			= ${BIGPIC}

include ${RULESET.libchild}

