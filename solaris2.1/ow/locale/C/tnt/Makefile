#ident @(#)Makefile	1.7 92/05/06

#
#	Makefile for tnt subdirectory of C locale
#

#
#   +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#
#                       PROPRIETARY NOTICE
#
#           This source code is unpublished proprietary
#           information constituting, or derived under
#           license from AT&T's UNIX(r) System V.
#
#                      Copyright Notice
#
#           Notice of copyright on this source code
#           product does not indicate publication.
#
#           Copyright (C) 1986,1990,1991  Sun Microsystems, Inc
#
#                     All rights reserved.
#
#   +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++ 
#
#                   RESTRICTED RIGHTS LEGEND:
#   Use, duplication, or disclosure by the Government is subject
#   to restrictions as set forth in subparagraph (c)(1)(ii) of
#   the Rights in Technical Data and Computer Software clause at
#   DFARS 52.227-7013 and in similar clauses in the FAR and NASA
#   FAR Supplement.
#
#   +++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

install:: install_C_Locale_package

# Broken up into two targets so C_Locale.ps.1.0 can be built without
# installing.

C_Locale: ${PSFILE} prolog.ps epilog.ps
	-@cat prolog.ps | sed -e '/^[ \t]*%.*$$/d' > C_Locale.ps.1.0
	-@(for f in ${PSFILE};do \
		base=`basename $$f .ps`; \
		echo "	/$$base dictbegin" ;\
		cat $$f | sed -e '/^[ \t]*%.*$$/d' -e '/^$$/d' \
			-e 's/^/		/';\
		echo "	dictend def" ;\
		echo "	$$base {def} forall" ;\
		echo "	/$$base LocaleName $$base";\
		echo "	/RegisterCategoryEntry LocaleService send" ;\
		echo "	currentdict /$$base undef";\
		echo "";\
		echo "";\
	done ) >> C_Locale.ps.1.0
	-@cat epilog.ps | sed -e '/^[ \t]*%.*$$/d' >> C_Locale.ps.1.0


install_C_Locale_package: C_Locale
	-@rm -f ${DEST.packages}/C_Locale.ps.1.0
	@echo "C_Locale.ps.1.0	=> ${DEST.packages}/C_Locale.ps.1.0"
	-@${TINSTALL} C_Locale.ps.1.0 ${DEST.packages}
	-@rm -f C_Locale.ps.1.0


PSFILE				= LC_COLLATE.ps		\
				  LC_CTYPE.ps		\
				  LC_MESSAGES.ps	\
				  LC_MONETARY.ps	\
				  LC_NUMERIC.ps		\
				  LC_TIME.ps		


MAKE.install.target 	= install_psfile
INSTALL.psfile.dir	= ${DEST.locale.C.tnt}

include ${RULESET.include}

 

