# Makefile for shared header files
#
# @(#)Makefile	1.34 92/07/16

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR	= ..

include ${SOURCEDIR}/config/Master.cfg

SUBDIRS		= Core		\
		  NeWS		\
		  X11		\
		  X11server	\
		  Xau		\
		  Xaw		\
		  Xext		\
		  Xinput	\
		  Xmu		\
		  Xol		\
		  Xolbitmaps	\
		  Xolgeometry 	\
		  bitmaps 	\
		  config	\
		  cscript	\
		  dga		\
		  folio		\
		  folio.private \
		  fontutil	\
		  graphics	\
		  help		\
		  images 	\
		  jot		\
		  npsiSun	\
		  nucleus	\
		  olgx		\
		  palloc	\
		  pixrect	\
		  portable	\
		  server	\
		  sys		\
		  xnfont	\
		  xview		\
		  xview_private	\
		  wire		\
		  ${INCLUDE.sundae}
		  # xvps

graphics:
	${RM} graphics
	${LN} ../bin/xnews/libshapes/include graphics


include ${RULESET.step}
