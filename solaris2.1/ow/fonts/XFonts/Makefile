#
# @(#)Makefile 23.13 92/08/13
#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR=../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS.public		= cursorfont.h
FONTS.afb		= Circles.afb 
FONTS.bdf		= \
			  charB08.bdf charB10.bdf charB12.bdf \
				  charB14.bdf charB18.bdf charB24.bdf \
			  charBI08.bdf charBI10.bdf charBI12.bdf \
				  charBI14.bdf charBI18.bdf charBI24.bdf \
			  charI08.bdf charI10.bdf charI12.bdf \
				  charI14.bdf charI18.bdf charI24.bdf \
			  charR08.bdf charR10.bdf charR12.bdf \
				  charR14.bdf charR18.bdf charR24.bdf \
			  cursor.bdf \
			  nil2.bdf \
			  tech14.bdf techB14.bdf \
			  term14.bdf termB14.bdf \
			  6x13.bdf

SOURCES			= ${FONTS.afb} ${FONTS.bdf}

MAKE.install.target	= install_h install.FONTS.afb install.FONTS.bdf
INSTALL.headers.dir	= ${DEST.include.X11}
INSTALL.fonts.dir	= ${DEST.font}

include ${RULESET.font}

