#ident @(#)Makefile	1.1 91/11/15

#
# Makefile for the Type 1 font interpreter library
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
LIBRARY			= Type1
LIBRARY.tool		= # None
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= # None
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= hints.c interp.c t1path.c t1psaccess.c t1fam.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= hints.h interp.h interpst.h t1font.h t1psaccess.h
DEFINES			=

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

