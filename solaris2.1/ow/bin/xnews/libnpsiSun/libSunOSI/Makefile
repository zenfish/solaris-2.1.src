#ident "@(#)Makefile	1.16 92/01/20 SMI"

#
# Makefile for the libSunOSI library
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
LIBRARY			= SunOSI
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= abspath.c \
			  access.c \
			  audio.c \
			  dlutil.c \
			  miscOS.c \
			  setenv.c \
			  osi_cursor.c \
			  osi_fonts.c \
			  osi_getcwd.c \
			  osi_input.c \
			  osi_muxio.c \
			  osi_screen.c \
			  osi_utility.c \
			  xnewscopy.c

HEADERS			= shlib.h synonyms.h

OBJECTS			= ${SOURCES:%.c=%.o}

DEFINES			= $(AUDIOHOME:%=-DAUDIOHOME=%)
INCLUDE			= -I${SOURCEDIR}/include $(AUDIOHOME:%=-I%)

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

