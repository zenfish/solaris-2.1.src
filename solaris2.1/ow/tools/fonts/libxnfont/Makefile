# @(#)Makefile	1.13 92/08/12
#
# Makefile for common font utility modules

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= xnfont
LIBRARY.tool		= ${LIBRARY}
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= tool
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= # None
LIBMAJORVER		= # None
LIBMINORVER		= # None
SOURCES			= findmap.c fontnames.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			= fontmaps.h fontmaps.ps

DEFINES			=
DERIVEDFILES		= fontmaps.h fontmaps.ps \
			  ${SOURCEDIR}/include/fontutil/fontmaps.h

INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= 
INSTALL.tool.directory	=

MAKE.install.target	= psmap
MAKE.installtool.target = tool symlink

MAPS 			= Dingbats.map 		\
			  ISOLatin1.map 	\
			  Latin.map		\
			  SunOLCursor.map	\
			  SunNeWSCursor.map	\
			  SunOLGlyph.map	\
		 	  Symbol.map 

symlink:
	@if [ ! -h ${SOURCEDIR}/include/fontutil/fontmaps.h ]; then \
	    cd ${SOURCEDIR}/include/fontutil; \
	    ln -s ../../tools/fonts/libxnfont/fontmaps.h fontmaps.h; \
	    echo "include/fontutil/fontmaps.h linked to fontmaps.h"; \
	fi

psmap:	fontmaps.ps aliases.ps
	${RM} ${DEST.font.map}/fontmaps.ps
	cat fontmaps.ps aliases.ps > ${DEST.font.map}/fontmaps.ps

fontmaps.h + fontmaps.ps: ${TOOL.bin}/map2ps ${MAPS}
	${TOOL.bin}/map2ps -h ${MAPS}

${TOOL.bin}/map2ps:
	cd ../map2ps; make installtool

include ${RULESET.library}
