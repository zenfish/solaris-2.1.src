##
#
# Makefile for Jot
#
# @(#)Makefile	1.4 92/05/06
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS			= bytestring.h \
			  color.h \
			  cps.h \
			  font.h \
			  jot.h \
			  search.h \
			  selection.h \
			  span.h \
			  text.h \
			  undo.h \
			  view.h \
			  view_private.h

MAKE.install.target	= install_h
HEADERS.public		= ${HEADERS}
INSTALL.headers.dir	= ${DEST.include.jot}

include ${RULESET.include}


