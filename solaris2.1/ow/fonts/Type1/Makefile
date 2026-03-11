#
# @(#)Makefile 1.1 92/03/04
#
# Copyright (c) 1992 by Sun Microsystems, Inc.
#

SOURCEDIR=../..

include ${SOURCEDIR}/config/Master.cfg

MAKE.install.target	= install.FONTS.afm install.FONTS.pfa

FONTS.afm 	=  \
	UtopiaBold.afm  UtopiaItalic.afm  UtopiaBoldItalic.afm  UtopiaRegular.afm 
FONTS.pfa	=  \
	UtopiaBold.pfa  UtopiaItalic.pfa  UtopiaBoldItalic.pfa  UtopiaRegular.pfa 

SOURCES 		= ${FONTS.afm}  ${FONTS.pfa}

INSTALL.fonts.dir = ${DEST.font}

install.FONTS.pfa:	${FONTS.pfa}
	@${TINSTALL} ${FONTS.pfa} ${INSTALL.fonts.dir}

include ${RULESET.font}
