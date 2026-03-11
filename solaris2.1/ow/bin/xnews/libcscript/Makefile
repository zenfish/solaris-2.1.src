#ident @(#)Makefile	24.16 92/10/12 LIBCSCRIPT SMI

#
# Makefile for the cscript server library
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
LIBRARY			= cscript
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= arc.c		\
			  bitmapfam.c	\
			  buildfont.c	\
			  canvas.c	\
			  clip.c	\
			  cmpt_fprop.c	\
			  cs_color.c	\
			  cs_cmap.c	\
			  cs_colcube.c	\
			  cs_context.c	\
			  compfam.c     \
			  copyarea.c	\
			  cs_cursor.c	\
			  cs_debug.c	\
			  cs_init.c	\
			  cs_oscr.c     \
			  cs_overlay.c  \
			  curve.c	\
			  cvutils.c	\
			  dashes.c	\
			  events.c	\
			  foliofam.c	\
			  font.c	\
			  fontcache.c   \
			  fontinfo.c	\
			  flarcs.c	\
			  frarcs.c	\
			  glyphfam.c	\
			  gsave.c	\
			  hsvrgb.c	\
			  cs_image.c	\
			  line.c	\
			  misc.c	\
			  mkcube.c	\
		 	  mpg_copy.c	\
			  mpg_damage.c  \
	  		  mpg_prep.c	\
	  		  mpg_saveback.c \
	  		  mpg_clip.c    \
			  orphan.c	\
			  rasterfile.c	\
			  rdbfont.c	\
			  rdfamily.c	\
			  scene.c	\
			  sceneutils.c	\
			  screene.c	\
			  sharefile.c 	\
			  stroke.c	\
			  text.c	\
			  textmisc.c	\
			  textrend.c	\
			  text_1_7.c    \
			  text_8.c      \
			  text_16.c      \
			  text_8_8.c    \
			  text_9_7.c    \
			  text_esc.c    \
			  text_subsv.c  \
			  text_euc.c    \
			  text_mat.c    \
			  text_X.c      \
			  texture.c	\
			  transform.c	\
			  utilities.c	\
			  windowgrab.c  \
			  dbuffergrab.c

OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= cv_common.h defcursor.h rasterfile.h sh_access.h \
			  textrend.h colortbl.inc

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		= colortbl.inc

INSTALL.directory	= # None
INSTALL.tool.directory	= # None

include ${RULESET.library}

colortbl.inc:	${TOOL.bin}/mkcolor
	${RM} colortbl.inc
	${TOOL.bin}/mkcolor > colortbl.inc


