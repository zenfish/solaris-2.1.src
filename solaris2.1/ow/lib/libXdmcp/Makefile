##
#
# Makefile for the Xdmcp client library
#
# # @(#)Makefile	1.6 92/05/12
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xdmcp
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= #None
LIBMAJORVER		= 
LIBMINORVER		= 
CFLAGS			+= -Xc
OBJECTS			= ${OBJS} 
SOURCES			= ${OBJECTS:%.o=%.c}
DEFINES			= -DSHAREDCODE -DSUNSHLIB ${XLIBDEFINES}

HEADERS			=
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/include/X11
DERIVEDFILES		=

MAKE.install.target	= install_MIT

INSTALL.directory	= # None
INSTALL.tool.directory	=

include ${RULESET.library}

install_MIT:
	@${ECHO} "Shared library support, MIT aliases, and libX.a aliases"
	@${ECHO} "are not yet in place"

OBJS 			= A8Eq.o	\
			  AA16.o	\
			  AA32.o	\
			  AA8.o		\
			  Alloc.o	\
			  AofA8.o	\
			  CA8.o		\
			  CmpKey.o	\
			  DA16.o	\
			  DA32.o	\
			  DA8.o		\
			  DAofA8.o	\
			  DecKey.o	\
			  Decrypt.o	\
			  Encrypt.o	\
			  Fill.o	\
			  Flush.o	\
			  GenKey.o	\
			  IncKey.o	\
			  RA16.o	\
			  RA32.o	\
			  RA8.o		\
			  RAofA8.o	\
			  RC16.o	\
			  RC32.o	\
			  RC8.o		\
			  RHead.o	\
			  RR.o		\
			  RaA16.o	\
			  RaA32.o	\
			  RaA8.o	\
			  RaAoA8.o	\
			  WA16.o	\
			  WA32.o	\
			  WA8.o		\
			  WAofA8.o	\
			  WC16.o	\
			  WC32.o	\
			  WC8.o		\
			  Whead.o	
