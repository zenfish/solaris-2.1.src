#ident @(#)Makefile	1.8 91/07/07

#
# Makefile for the libSunEVQ library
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

SOURCEDIR		= ../../../..

include ${SOURCEDIR}/config/Master.cfg

f.OPT                   += ${reorder.OPT}
LIBRARY			= SunEVQ
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 1 
LIBMINORVER		= 0
SOURCES			= evq_init.c \
			  evq_screen.c \
			  evq_cursor.c \
			  evq_input.c 
OBJECTS			= ${SOURCES:%.c=%.o}

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib.server}
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

