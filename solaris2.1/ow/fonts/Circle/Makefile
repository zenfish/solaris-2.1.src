#ident @(#)Makefile	1.1 91/12/11

#
# Makefile for the Circle font
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS.public		= Circles.fb
INSTALL.headers.dir	= ${DEST.font}
MAKE.install.target	= install_h

DERIVEDFILES		= Circles.fb Circles.afb

include ${TOOLNAMES}

Circles.fb: ${MKCIRCFONT} ${CONVERTFONT}
	${MKCIRCFONT} 0-32 100 > Circles.afb
	${CONVERTFONT} -d. Circles.afb

