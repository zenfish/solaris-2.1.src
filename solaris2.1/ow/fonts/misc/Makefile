#ident @(#)Makefile 1.13 92/07/22

#
# Install bitmap versions of the Folio Fonts
#

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR=../..

include ${SOURCEDIR}/config/Master.cfg

FILE			= Compat.list font_info
INSTALL.file.dir	= ${DEST.font}

MAKE.install.target	= install_file do_font_install

include ${RULESET.include}

BINS			= ${TOOL.bin}/makeafb \
			  ${TOOL.bin}/bldfamily \
			  ${TOOL.bin}/convertfont

#
# These fonts need `makeafb -pv12`; the rest just need `makeafb -pva`.
#
FONTS12			= AvGBk.f3b \
			  AvGBkO.f3b \
			  AvGDm.f3b \
			  AvGDmO.f3b \
			  BkmD.f3b \
			  BkmDI.f3b \
			  BkmL.f3b \
			  BkmLI.f3b \
			  Bmb.f3b \
			  BmbB.f3b \
			  BmbBI.f3b \
			  BmbI.f3b \
			  GilS.f3b \
			  GilSB.f3b \
			  GilSBI.f3b \
			  GilSI.f3b \
			  HlvNr.f3b \
			  HlvNrB.f3b \
			  HlvNrBO.f3b \
			  HlvNrO.f3b \
			  LcdBr.f3b \
			  LcdBr-Dm.f3b \
			  LcdBrDmI.f3b \
			  LcdBr-I.f3b \
			  PltB.f3b \
			  PltBI.f3b \
			  PltI.f3b \
			  PltR.f3b \
			  Rkw.f3b \
			  RkwB.f3b \
			  RkwBI.f3b \
			  RkwI.f3b

#
# This target is used to
#	+ create bitmapped versions of Folio fonts (a performance hack)
#	+ eliminate duplicate entries in the Synonyms.list file
#	+ create/update the Families.list file
#
do_font_install: ${BINS} 
	-@if [ -x ${TOOL.bin}/makeafb ]; then \
		(abs_tool_dir=`(cd ${TOOL.bin};pwd)`; \
		cd ${DEST.font}; \
		$$abs_tool_dir/makeafb -pva [A-L]*.f3b; \
		$$abs_tool_dir/makeafb -pva [M-Z]*.f3b; \
	      # $$abs_tool_dir/makeafb -pv12 ${FONTS12}; \
		$$abs_tool_dir/convertfont -d. *.af?; \
		rm -f *.af?) ; \
	else \
		${ECHO} "Error: Could not find makeafb." ; \
		${ECHO} "       Folio fonts will not be installed correctly" ; \
	fi
	@sort -u -o ${DEST.font}/Synonyms.list ${DEST.font}/Synonyms.list 
	@${TOOL.bin}/bldfamily -d${DEST.font}
	@sort -u -o ${DEST.font.100dpi}/Synonyms.list \
		    ${DEST.font.100dpi}/Synonyms.list 
	@${TOOL.bin}/bldfamily -d${DEST.font.100dpi}
	@sort -u -o ${DEST.font.misc}/Synonyms.list \
		    ${DEST.font.misc}/Synonyms.list 
	@${TOOL.bin}/bldfamily -d${DEST.font.misc}
