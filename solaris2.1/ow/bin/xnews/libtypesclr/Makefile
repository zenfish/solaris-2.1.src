#ident @(#)Makefile	1.2 92/07/16

#
# Makefile for the Folio (Outline Fonts) library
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
LIBRARY			= typesclr
LIBRARY.tool		= ${LIBRARY}
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= tool
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= arc.c			\
			  arc_bezier.c		\
			  alloc.c		\
			  error.c		\
			  execute.c		\
			  f3path.c		\
			  io.c			\
			  oparith.c		\
			  opcntrl.c		\
			  opgraph.c		\
			  opother.c		\
			  globals.c		\
			  conics.c		\
			  rmbuffer.c		\
			  bbox.c		\
			  cmath.c		\
			  errors.c		\
			  line.c		\
			  trans.c		\
			  tile.c		\
			  typesclr.c		\
			  sls.c			\
			  sls_chkln.c		\
			  sls_encdec.c		\
			  sls_gthid.c		\
			  sls_gtusrn.c		\
			  sls_icscm.c		\
			  sls_msg.c		\
			  sls_prgok.c		\
			  checksum.c		\
			  file.c		\
			  fnt_licdec.c		\
			  get_pv_info.c		\
			  message.c		\
			  pv_encdec.c		\
			  type_fp.c



OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= alloc.h	\
			  arclocal.h	\
			  error.h	\
			  execute.h	\
			  glbvars.h	\
			  oparith.h	\
			  opcntrl.h	\
			  opgraph.h	\
			  opother.h	\
			  tilelcl.h

DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/include/folio -I${SOURCEDIR}/include/folio.private

INSTALL.directory	= # None
INSTALL.tool.directory	= # None
DERIVEDFILES		= # None

include ${RULESET.library}

# LINTLIBS = ${SRVRDOT}/X11/dix/llib-ldix.ln ${SRVRDOT}/X11/os/4.2bsd/llib-los.ln


