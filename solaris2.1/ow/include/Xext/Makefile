##
#
# Makefile for Xext includes
#
# @(#)Makefile	1.12 91/06/30
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS			= extutil.h \
			  Xr4compat.h \
			  Xext.h \
			  shapestr.h \
			  shape.h \
			  wx.h \
			  XShm.h \
			  shmstr.h \
			  multibuf.h \
			  multibufst.h \
			  allplanes.h \
			  allplanesstr.h

MAKE.install.target	= install_h
HEADERS.public		= Xext.h \
			  shapestr.h \
			  shape.h \
			  XShm.h \
			  shmstr.h \
			  multibuf.h \
			  multibufst.h \
			  allplanes.h \
			  allplanesstr.h

INSTALL.headers.dir	= ${DEST.include.X11.extens}

include ${RULESET.include}

