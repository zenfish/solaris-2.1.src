##
#
# Makefile for the Xdvi library used by xditview
#
# @(#)Makefile	1.3 91/04/30
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xdvi
LIBRARY.tool		= #${LIBRARY}
LIBRARY.deliverable	= #${LIBRARY}
TOOL			= # tool
STATIC			= static
DELIVERABLE		= deliverable
SOURCES			= ${OBJECTS:%.o=%.c}
OBJECTS			= ${OBJS} 
HEADERS			= Dvi.h DviChar.h DviP.h Menu.h XFontName.h
DEFINES			= ${XCLIENTDEFINES}
INCLUDE			= -I${SOURCEDIR}/include 

INSTALL.tool.directory	= ${TOOL.lib}

include ${RULESET.library}

OBJS 			= Dvi.o		\
			  DviChar.o	\
			  XFontName.o	\
			  draw.o	\
			  font.o	\
			  lex.o		\
			  page.o	\
			  parse.o
