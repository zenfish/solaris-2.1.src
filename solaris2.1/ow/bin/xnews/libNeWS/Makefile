#ident @(#)Makefile	24.12 91/07/06

#
# Makefile for the news server library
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
LIBRARY			= NeWS
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= arrayexec.c \
			  fileexec.c \
			  objectexec.c \
			  packedexec.c \
			  parse.c \
			  ps_array.c \
			  ps_canvas.c \
			  ps_canvasd.c \
			  ps_cmap.c \
			  ps_cmapd.c \
			  ps_control.c \
			  ps_cursor.c \
			  ps_cursord.c \
			  ps_debug.c \
			  ps_defs.c \
			  ps_device.c \
			  ps_dict.c \
			  ps_dno.c \
			  ps_env.c \
			  ps_envd.c \
			  ps_errors.c \
			  ps_event.c \
			  ps_eventd.c\
			  ps_file.c \
			  ps_font.c \
			  ps_fontd.c \
			  ps_grcache.c \
			  ps_grcolor.c \
			  ps_grimage.c \
			  ps_grmat.c \
			  ps_grpaint.c \
			  ps_grpath.c \
			  ps_grstate.c \
			  ps_grstrng.c \
			  ps_halftn.c \
			  ps_math.c \
			  ps_misc.c \
			  ps_monitor.c \
			  ps_object.c \
			  ps_osi.c \
			  ps_package.c \
			  ps_perf.c \
			  ps_poly.c \
			  ps_proc.c \
			  ps_procd.c \
			  ps_rel.c \
			  ps_send.c \
			  ps_stack.c \
			  ps_string.c \
			  ps_sysdict.c \
			  ps_time.c \
			  ps_visuald.c \
			  ps_vm.c \
			  stringexec.c

OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= objectexec.h \
			  ps_math.h \
			  tables.h
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include

${DIR.debug}/ps_osi.o	:= DEFINES += $(AUDIOHOME:%=-DAUDIOHOME=%)
${DIR.gprof}/ps_osi.o	:= DEFINES += $(AUDIOHOME:%=-DAUDIOHOME=%)
${DIR.optimzed}/ps_osi.o:= DEFINES += $(AUDIOHOME:%=-DAUDIOHOME=%)

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

