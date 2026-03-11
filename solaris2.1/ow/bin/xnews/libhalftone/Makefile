#ident @(#)Makefile	1.4 91/07/07

#
# Makefile for the NeWS halftone library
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
LIBRARY			= halftone
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 1
LIBMINORVER		= 0
SOURCES			= halftone.c

OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			=
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib.server}
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

MAKE.install.target	= rm_dot_a

rm_dot_a:
	@echo "Removing lib${LIBRARY}.a archive from deliverables."
	${RM} ${DEST.lib.server}/lib${LIBRARY}.a

include ${RULESET.library}
