#ident  @(#)Makefile	24.22 92/10/12

#
# Makefile for the nucleus server library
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
LIBRARY			= nucleus
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= PostScript.c \
			  block.c \
			  canvasdict.c \
			  compile.c \
			  copy.c \
			  debug.c \
			  debugdict.c \
			  decode.c \
			  definefont.c \
			  dictionary.c \
			  dicttrace.c \
			  envdict.c \
			  ev_hook.c \
			  focus.c \
			  fontdict.c \
			  image.c \
			  input.c \
			  inputdist.c \
			  interest.c \
			  main.c \
			  misc.c \
			  name.c \
			  nuke_init.c \
			  objects.c \
			  processes.c \
        		  reffinder.c \
			  keyboard.c \
			  repeat.c \
			  sched.c \
			  svrstr.c \
			  time.c \
			  typedprint.c

OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			=
DEFINES			= -DDEFAULTOPENWINHOME='"${DEST.default}"' \
			  $(AUDIOHOME:%=-DAUDIOHOME=%)

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

