#
# @(#)Makefile 1.2 92/08/13
#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR=../..

include ${SOURCEDIR}/config/Master.cfg

FONTS.bdf = \
		10x20.bdf 12x24.bdf 12x24rk.bdf 5x8.bdf 6x10.bdf 6x12.bdf      \
			6x13B.bdf 6x9.bdf 7x13.bdf 7x13B.bdf 7x14.bdf 	       \
			7x14rk.bdf 8x13.bdf 8x13B.bdf 8x13bold.bdf 8x16.bdf    \
			8x16rk.bdf 9x15.bdf 9x15B.bdf		               \
		clB6x10.bdf clB6x12.bdf clB8x10.bdf clB8x12.bdf clB8x13.bdf    \
			clB8x14.bdf clB8x16.bdf clB8x8.bdf clB9x15.bdf	       \
		clI6x12.bdf clI8x8.bdf 	                                       \
		clR4x6.bdf clR5x10.bdf clR5x6.bdf clR5x8.bdf clR6x10.bdf       \
			clR6x12.bdf clR6x13.bdf clR6x6.bdf clR6x8.bdf	       \
			clR7x10.bdf clR7x12.bdf clR7x14.bdf clR7x8.bdf	       \
			clR8x10.bdf clR8x12.bdf clR8x13.bdf clR8x14.bdf	       \
			clR8x16.bdf clR8x8.bdf clR9x15.bdf	               \
		deccurs.bdf decsess.bdf

SOURCES = ${FONTS.bdf}

MAKE.install.target = install.FONTS.bdf install_file

INSTALL.fonts.dir = ${DEST.font.misc}
include ${RULESET.font}

FILE = Compat.list
INSTALL.file.dir = ${DEST.font.misc}
