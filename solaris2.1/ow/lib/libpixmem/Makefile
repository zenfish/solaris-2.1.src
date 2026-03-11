##
#
# Makefile for the pixmem library
# o pr and mem components of libpixrect
#
# @(#)Makefile 1.5 91/11/13 SMI
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

f.OPT			+= ${reorder.OPT}
LIBRARY			= pixmem
LIBRARY.tool		= # None
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= # None
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None

HEADERS =
# headers used include:
#	pixrect.h 
#	pixrect_hs.h 
#	pr_impl_make.h
#	pr_io.h 
#	pr_util.h
#	memvar.h

SOURCES =	pr_io.c \
		pr_make.c \
		pr_open.c \
		mem_ops.c \
		mem.c 

OBJECTS			= ${SOURCES:%.c=%.o}

# CPSOPTS		= ${CPS_H+C_OPTS}

# DEFINES		= ${XLIBDEFINES}
DEFINES			= -DNEWPIXMEM ${XLIBDEFINES}

INCLUDE			= -I${SOURCEDIR}/include -I.

INSTALL.directory	= # None
INSTALL.lintlib.dir	= # None
INSTALL.tool.directory	=

MAKE.install.target	= #installsource

DERIVEDFILES		= 

include ${RULESET.library}


installsource: Makefile.customer ${SOURCES} 
	-[ -d ${DEST.source.pixmem} ] || mkdir ${DEST.source.pixmem}
	${TINSTALL} Makefile.customer ${DEST.source.pixmem}/Makefile
	${TINSTALL} ${SOURCES} ${DEST.source.pixmem}
