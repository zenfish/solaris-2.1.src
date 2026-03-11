# @(#)Makefile	1.6 91/04/26 locale SMI
#
#         Copyright (C) 1991  Sun Microsystems, Inc
#                   All rights reserved.
#           Notice of copyright on this source code
#           product does not indicate publication.
# 
# RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
# the U.S. Government is subject to restrictions as set forth 
# in subparagraph (c)(1)(ii) of the Rights in Technical Data
# and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
# and FAR 52.227-19 (c) (June 1987).
#
# Sun Microsystems, Inc.
# 2550 Garcia Avenue
# Mountain View, California 94043
#


SOURCEDIR=../../../..

include ${SOURCEDIR}/config/Master.cfg

FONTS.bdf = ${JFONTS} ${GFONTS}

SOURCES = ${FONTS.bdf}

MAKE.install.target = install_fonts

include ${RULESET.font}

JFONTS= \
	gotbrk12.bdf \
	gotbrk14.bdf \
	gotbrk16.bdf \
	gotbrk20.bdf \
	gotbrk24.bdf \
	gotmrk12.bdf \
	gotmrk14.bdf \
	gotmrk16.bdf \
	gotmrk20.bdf \
	gotmrk24.bdf \
	minbrk16.bdf \
	minbrk20.bdf \
	minbrk24.bdf \
	minmrk16.bdf \
	minmrk20.bdf \
	minmrk24.bdf

GFONTS=	\
	olglyph10.bdf \
	olglyph12.bdf \
	olglyph14.bdf \
	olglyph16.bdf \
	olglyph19.bdf \
	olglyph20.bdf \
	olglyph24.bdf

install_fonts:
	for f in ${JFONTS}; do \
	    ${CONVERTFONT} ${CONVERTFONT.options} -d${DEST.font} -s `echo $$f | sed 's/[^0-9]//g'` $$f; \
	done; \
	for f in ${GFONTS}; do \
	    ${CONVERTFONT} ${CONVERTFONT.options} -d${DEST.font} $$f; \
	done
