#ident  @(#)Makefile	24.11 91/07/06

#
# Makefile for the X11 server library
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
LIBRARY			= X11server
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= X11.c \
			  Xcache.c \
			  Xcanvas.c \
			  xcsInit.c \
			  Xcompat.c \
			  Xconvert.c \
			  Xevents.c \
			  Xgrabint.c \
			  Xgrabs.c \
			  Xinput.c \
			  Xinterp.c \
			  Xio.c \
			  Xkeybd.c \
			  Xpackage.c \
			  Xresource.c \
			  Xwrite.c \
			  x_init.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= maskbits.h mifpoly.h
DEFINES			=

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

