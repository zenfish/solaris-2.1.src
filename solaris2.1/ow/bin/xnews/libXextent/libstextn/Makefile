#ident @(#)Makefile	24.15 91/07/06

#
# Makefile for the server extensions library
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
LIBRARY			= stextn 
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= initext.c \
			  multibuf.c \
			  wx.c      \
			  xi_dummy.c \
                          xi_lightpen.c \
                          xi_sunDials.c \
                          xi_xchgfctl.c \
                          xi_xclosedev.c \
                          xi_xexevents.c \
                          xi_xextinit.c \
                          xi_xgetfocus.c \
                          xi_xgetvers.c \
                          xi_xgrabdev.c \
                          xi_xinputinfo.c \
                          xi_xlistdev.c \
                          xi_xopendev.c \
                          xi_xpsutils.c \
                          xi_xselectev.c \
                          xi_xgetselev.c \
                          xi_xgetvers.c \
                          xi_xsendexev.c \
                          xi_xsetfocus.c \
                          xi_xsundev.c \
			  shapeext.c \
			  allplanes.c

OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= wx.h

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

# LINTLIBS = ${SRVRDOT}/X11/dix/llib-ldix.ln ${SRVRDOT}/X11/os/4.2bsd/llib-los.ln

