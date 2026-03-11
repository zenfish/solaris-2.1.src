#ident @(#)Makefile	23.13 92/05/29 

#
# Open Look Cursor and Open Look Glyph font sources
#

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR=../..

include ${SOURCEDIR}/config/Master.cfg

FONTS.bdf		= olglyph10.bdf	\
			  olglyph12.bdf	\
			  olglyph14.bdf	\
			  olglyph16.bdf	\
			  olglyph19.bdf	\
			  olglyph20.bdf	\
			  olglyph24.bdf	\
			  olcursor.bdf 

POSTSCRIPT		= cursor.ps
POSTSCRIPT.gen		= mkcursps.sh

SOURCES			= ${FONTS.bdf}	\
			  ${POSTSCRIPT.gen}	\
			  ${CURSORHEADER.gen}	\
			  Copyright.ps

DERIVEDFILES		= ${POSTSCRIPT} ${CURSORHEADER}

CURSORHEADER.gen	= mkolcursorh.sh
CURSORHEADER		= olcursor.h
HEADERS.public		= ${CURSORHEADER}

FILE			= olcursor.bdf	\
			  olglyph10.bdf	\
			  olglyph12.bdf	\
			  olglyph14.bdf	\
			  olglyph16.bdf	\
			  olglyph19.bdf	\
			  olglyph20.bdf	\
			  olglyph24.bdf	

MAKE.install.target	= install.FONTS.bdf	\
			  install.POSTSCRIPT 	\
			  install_file 		\
			  install_h

INSTALL.fonts.dir	= ${DEST.font}
INSTALL.file.dir	= ${DEST.source.fonts.misc}
INSTALL.headers.dir	= ${DEST.include.X11}

include ${RULESET.font}

${CURSORHEADER}: olcursor.bdf ${CURSORHEADER.gen}
	${RM} ${@}
	sh ./${CURSORHEADER.gen}

${POSTSCRIPT}: olcursor.bdf ${POSTSCRIPT.gen} Copyright.ps
	${RM} ${@}
	sh ./${POSTSCRIPT.gen}

