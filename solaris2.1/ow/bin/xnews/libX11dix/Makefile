#ident @(#)Makefile	24.10 91/07/06

#
# Makefile for the X11dix server library
#

#  ----------------------------------------------------------------- 
#         Copyright (C) 1986,1991  Sun Microsystems, Inc
#                     All rights reserved. 
#           Notice of copyright on this source code 
#           product does not indicate publication. 
#  
#                   RESTRICTED RIGHTS LEGEND: 
#  Use, duplication, or disclosure by the Government is subject 
#  to restrictions as set forth in subparagraph (c)(1)(ii) of 
#  the Rights in Technical Data and Computer Software clause at 
#  DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
#  FAR Supplement. 
#  ----------------------------------------------------------------- 

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

f.OPT                   += ${reorder.OPT}
LIBRARY			= X11dix
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= atom.c	\
			  colormap.c	\
			  dispatch.c	\
			  dixutils.c	\
			  events.c	\
			  extension.c	\
			  fonts.c	\
			  gc.c		\
			  globals.c	\
			  property.c	\
			  swaprep.c	\
			  swapreq.c	\
			  tables.c	\
			  window.c	\
			  initatoms.c	\
			  xcsProcs.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= 
DEFINES			=

INCLUDE			= -I${SOURCEDIR}/include

DERIVEDFILES		= initatoms.c
INSTALL.directory	= # None
INSTALL.tool.directory	= # None

include ${RULESET.library}

initatoms.c:	${SOURCEDIR}/include/X11/Xatom.h buildatoms
	cp ${SOURCEDIR}/include/X11/Xatom.h Xatom.input
	awk '/^#define XA_/ && ! /XA_LAST_PREDEFINED/ {print $$2 " @"}' \
	Xatom.input | sed 's/^XA_//' | sh buildatoms
	rm -f Xatom.input


