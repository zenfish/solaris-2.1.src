# Makefile for convertfont/dumpfont
#
# @(#)Makefile	1.9 92/06/29

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= convertfont
DELIVERABLE		= deliverable
TOOL			= tool
SOURCES			= convertfont.c \
			  rdfont.c      \
			  rdobfont.c    \
			  rdcmufont.c   \
			  writeafont.c  \
			  writebfont.c  \
			  writevfont.c  \
			  rdadobefnt.c  \
			  prntfamily.c  \
			  wrbdffont.c

OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= oldfont.h	\
			  cmufont.h	\
			  writebfont.h	\
			  vfont.h
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		= -lxnfont -lparsemap
SYSLIBS			= -lm

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

MAKE.install.target	= ${DEST.bin}/dumpfont
MAKE.installtool.target	= ${TOOL.bin}/dumpfont

${DEST.bin}/dumpfont: ${DEST.bin}/convertfont
	cd ${DEST.bin}; ${RM} dumpfont; ${LN} ./convertfont dumpfont

${TOOL.bin}/dumpfont: ${TOOL.bin}/convertfont
	cd ${TOOL.bin}; ${RM} dumpfont; ${LN} ./convertfont dumpfont

include ${RULESET.command}

saber_src saber_obj	:= CFLAGS       = -g
saber_src		:= SABER_TARGET = ${SOURCES}
saber_obj		:= SABER_TARGET = ${OBJECTS}
SABER_SUPPRESS		= saber.suppress

saber_src saber_obj:	${SABER_SUPPRESS}
	#source ${SABER_SUPPRESS}
	#use . ${DIR.debug} ../libxnfont ../libparsemap
	#setopt load_flags ${INCLUDE}
	#setopt program_name convertfont
	#load ${CFLAGS} ${CPPFLAGS} ${SABER_TARGET}
	#load ${LIBS.link.debug:sh} -lc

tags:	${SOURCES} ${HEADERS}
	ctags -tw ${SOURCES} ${HEADERS}

