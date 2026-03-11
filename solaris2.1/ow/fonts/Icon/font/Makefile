#
# @(#)Makefile 23.6 91/06/30
#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR=../../..

include ${SOURCEDIR}/config/Master.cfg

FONTS.afb = Icon12.afb

POSTSCRIPT = icon.ps

POSTSCRIPT.gen = mkiconps.sh

FONTLIST= iconfont.lst

SOURCES = ${POSTSCRIPT.gen} Copyright.ps ${FONTLIST}

MAKE.install.target = install.FONTS.afb install.POSTSCRIPT
MAKE.clean.target = clean.local

INSTALL.fonts.dir = ${DEST.font}

include ${RULESET.font}

${POSTSCRIPT}: ${FONTS.afb} ${POSTSCRIPT.gen} Copyright.ps
	${RM} ${@}
	sh ./${POSTSCRIPT.gen}

${FONTS.afb}: ${FONTLIST} ${MKICONFONT}
	${RM} ${@}
	${MKICONFONT} ${FONTLIST} Icon > ${@}

clean.local:
	${RM} ${POSTSCRIPT} ${FONTS.afb}

.SUFFIXES: .lst

