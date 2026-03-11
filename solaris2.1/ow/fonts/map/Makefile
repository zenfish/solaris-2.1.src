##
#
# Makefile for font map files
#
# @(#)Makefile	1.1 91/06/30
#
##

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

FILE			= ${MAPS.generated}

MAKE.install.target	= install_file
MAKE.clean.target	= clean_maps

INSTALL.file.dir	= ${DEST.font.map}

MAPS.generated		= .kanji

include ${RULESET.include}

.kanji:	kanji
	${RM} $@
	cp kanji $@

clean_maps:
	${RM} ${MAPS.generated}
