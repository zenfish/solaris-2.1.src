#ident  @(#)Makefile	1.7 91/07/07 LIBSUNWIN SMI

#
# Makefile for the libSunWIN library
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
LIBRARY			= SunWIN
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 1
LIBMINORVER		= 0
SOURCES			= win_cursor.c \
			  win_init.c \
			  win_input.c \
			  win_screen.c \
                sv_win_cursor.c \
                sv_win_environ.c \
                sv_win_geometry.c \
                sv_win_ttyenv.c \
                sv_win_getscr.c \
                sv_win_screenadj.c \
                sv_win_input.c \
                sv_win_enum_ind.c \
                sv_win_screen.c \
                sv_win_treeop.c \
                sv_win_cms.c \
                sv_win_axe_ind.c \
                sv_win_misc.c \
                sv_win_is_ind.c \
                sv_win_set_ind.c \
                sv_win_keymap.c \
                sv_pw_shared.c \
                sv_win_misc_data.c \
                sv_bitmask.c \
                sv_rectlist.c \
                sv_rect.c \
                sv_rect_data.c
OBJECTS			= ${SOURCES:%.c=%.o}

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include \
			-I${SOURCEDIR}/include/graphics/di

INSTALL.directory	= ${DEST.lib.server}
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

