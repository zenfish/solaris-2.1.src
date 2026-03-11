##
#
# Makefile for the xvps library
#
# @(#)Makefile	1.11 90/12/16
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= xvps
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 0
LIBMINORVER		= 2
SOURCES			= ${SOURCES.so} ${SOURCES.sa} pscan_ps.cps version
SOURCES.so		= pscan_destroy.c \
			  pscan_get.c \
			  pscan_set.c \
			  pscanvas.c \
			  pscan_ps.c \
			  pscan_input.c
SOURCES.sa		= pscan_data.c
OBJECTS			= ${SOURCES.sa:%.c=%.o} ${SOURCES.so:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}

CPSOPTS			= ${CPS_H+C_OPTS}

HEADERS.public		= pscan_ps.h pscanvas.h
HEADERS.private		= pscan_impl.h
PSFILE			= xvps.ps
DERIVEDFILES		= pscan_ps.h pscan_ps.c

INCLUDE			= -I${SOURCEDIR}/include

MAKE.install.target	= install_h install_psfile

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.psfile.dir	= ${DEST.share}
INSTALL.tool.directory	=
INSTALL.headers.dir	= ${DEST.include.xvps}

include ${RULESET.library}
