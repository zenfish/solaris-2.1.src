#ident @(#)Makefile	23.7 91/12/01

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		=../../..

include ${SOURCEDIR}/config/Master.cfg

FONTS.afb		= NeWSCursor12.afb
POSTSCRIPT		= cursor.ps
POSTSCRIPT.gen		= mkcursps.sh
FONTLIST		= cursfont.lst
SOURCES			= ${POSTSCRIPT.gen} Copyright.ps ${FONTLIST}
DERIVEDFILES		= ${POSTSCRIPT} ${FONTS.afb}

MAKE.install.target	= install.FONTS.afb
INSTALL.fonts.dir	= ${DEST.font}

include ${RULESET.font}

${POSTSCRIPT}: ${FONTS.afb} ${POSTSCRIPT.gen} Copyright.ps
	${RM} ${@}
	sh ./${POSTSCRIPT.gen}

${FONTS.afb}: ${FONTLIST} ${MKICONFONT}
	${RM} ${@}
	${MKICONFONT} ${FONTLIST} NeWSCursor > ${@}

.SUFFIXES: .lst

