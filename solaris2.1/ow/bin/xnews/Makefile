##
#
# Makefile for X11/NeWS server and libraries
#
# @(#)Makefile	24.9 91/11/15
#
##

#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#

SOURCEDIR	= ../..

include ${SOURCEDIR}/config/Master.cfg

OPTARCH-sun4-svr4	=sun4-svr4
OPTARCH			=${OPTARCH${TARGET_ARCH}}
OPTDIRS-sun4-svr4	=
OPTDIRS-		=libm Reorder
OPTDIRS			=${OPTDIRS-${OPTARCH}}

SUBDIRS		= libtypesclr	\
		  libCore	\
		  libcscript	\
		  libNeWS 	\
		  libnpsiSun	\
		  libnucleus	\
		  libshapes	\
		  libX11dix	\
		  libX11server	\
		  libXextent	\
		  libhalftone	\
		  libType1	\
		  ${OPTDIRS}	\
		  xnews

include ${RULESET.step}


