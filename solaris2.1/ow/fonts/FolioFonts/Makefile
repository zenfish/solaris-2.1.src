#
# @(#)Makefile 23.11 92/09/02 
#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR=../..

include ${SOURCEDIR}/config/Master.cfg

FONTS.f3b=${F3FONTS}

# DON'T edit the following list of font names.  Use the updnames rule to
# do that.

F3FONTS = \
	AvantGarde-Book.f3b			\
	AvantGarde-BookOblique.f3b		\
	AvantGarde-Demi.f3b			\
	AvantGarde-DemiOblique.f3b		\
	Bembo-Bold.f3b				\
	Bembo-BoldItalic.f3b			\
	Bembo-Italic.f3b			\
	Bembo.f3b				\
	Bookman-Demi.f3b			\
	Bookman-DemiItalic.f3b			\
	Bookman-Light.f3b			\
	Bookman-LightItalic.f3b			\
	Courier-Bold.f3b			\
	Courier-BoldOblique.f3b			\
	Courier-Oblique.f3b			\
	Courier.f3b				\
	GillSans-Bold.f3b			\
	GillSans-BoldItalic.f3b			\
	GillSans-Italic.f3b			\
	GillSans.f3b				\
	Helvetica-Bold.f3b			\
	Helvetica-BoldOblique.f3b		\
	Helvetica-Narrow-Bold.f3b		\
	Helvetica-Narrow-BoldOblique.f3b	\
	Helvetica-Narrow-Oblique.f3b		\
	Helvetica-Narrow.f3b			\
	Helvetica-Oblique.f3b			\
	Helvetica.f3b				\
	Lucida-Bright.f3b			\
	Lucida-BrightDemiBold.f3b		\
	Lucida-BrightDemiBoldItalic.f3b		\
	Lucida-BrightItalic.f3b			\
	LucidaSans-Bold.f3b			\
	LucidaSans-BoldItalic.f3b		\
	LucidaSans-Italic.f3b			\
	LucidaSans.f3b				\
	LucidaSansTypewriter-Bold.f3b		\
	LucidaSansTypewriter.f3b		\
	NewCenturySchlbk-Bold.f3b		\
	NewCenturySchlbk-BoldItalic.f3b		\
	NewCenturySchlbk-Italic.f3b		\
	NewCenturySchlbk-Roman.f3b		\
	NewOLGlyph.f3b				\
	Palatino-Bold.f3b			\
	Palatino-BoldItalic.f3b			\
	Palatino-Italic.f3b			\
	Palatino-Roman.f3b			\
	Rockwell-Bold.f3b			\
	Rockwell-BoldItalic.f3b			\
	Rockwell-Italic.f3b			\
	Rockwell.f3b				\
	Symbol.f3b				\
	Times-Bold.f3b				\
	Times-BoldItalic.f3b			\
	Times-Italic.f3b			\
	Times-Roman.f3b				\
	ZapfChancery-MediumItalic.f3b		\
	ZapfDingbats.f3b

# the preceeding line that contains just a tab is important for the
# create rule: it terminates the list without giving make a headache

SOURCES=${FONTS.f3b}

MAKE.install.target = install.FONTS.f3b
MAKE.clean.target = clean.old

INSTALL.fonts.dir = ${DEST.font}

clean.old:
	${RM} *.old

include ${RULESET.font}

###################################################################
# Invoke this rule if you have a bunch of new .f3b files that you'd
# like to put into the SCCS hierarchy
create: sccscreate updnames

sccscreate:
	sccs create -b *.f3b

# this rule is used to update the font names list in this Makefile
updnames:
	sccs edit Makefile
	(cd SCCS;ls s.*.f3b)|sed -e "s/s\./	/" -e "s/$$/ \\\\/">y
	sed <Makefile>x -e "/^F3FONTS =/r y" -e "/\.f3b \\\\$$/d"
	mv -f Makefile Makefile.old; mv x Makefile; rm -f y
	echo "Update font names list"|sccs delget Makefile
