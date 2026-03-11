##
#
# Makefile for the paged memory allocator (palloc)
#
# @(#)Makefile	23.6 91/02/12
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

f.OPT                   += ${reorder.OPT}
LIBRARY			= palloc
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
#SOURCES		= debugpalloc.c		# Alternate - just calls malloc()
SOURCES			= palloc.c paldbg.c memaccount.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			=

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		=

INSTALL.directory	= # None
INSTALL.tool.directory	= # None

include ${RULESET.library}

