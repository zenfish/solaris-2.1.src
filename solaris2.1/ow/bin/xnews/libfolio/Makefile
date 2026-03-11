#ident @(#)Makefile	23.19 91/07/06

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
LIBRARY			= folio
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
			  f3_alloc.c		\
			  f3_error.c		\
			  f3_execute.c		\
			  f3_f3path.c		\
			  f3_io.c		\
			  f3_oparith.c		\
			  f3_opcntrl.c		\
			  f3_opgraph.c		\
			  f3_opother.c		\
			  globals.c		\
			  sg_conics.c		\
			  sg_rmbuffer.c		\
			  sh_bbox.c		\
			  sh_cmath.c		\
			  sh_errors.c		\
			  sh_line.c		\
			  sh_trans.c		\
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


