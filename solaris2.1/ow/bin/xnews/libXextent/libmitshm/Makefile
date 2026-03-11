#ident @(#)Makefile	1.4 91/07/06 

#
# Makefile for the server extensions library (MIT-SHM)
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

f.OPT			+= ${reorder.OPT}
LIBRARY			= mitshm 
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared 
LIBMAJORVER		= 1 
LIBMINORVER		= 0 
SOURCES			= shm.c 

OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= #None

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib.server} 
INSTALL.tool.directory	= # None 
DERIVEDFILES		= # None

include ${RULESET.library}

# LINTLIBS = ${SRVRDOT}/X11/dix/llib-ldix.ln ${SRVRDOT}/X11/os/4.2bsd/llib-los.ln

