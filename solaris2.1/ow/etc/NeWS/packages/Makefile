#ident @(#)Makefile	1.13 92/05/06

# Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
# Use, duplication, or disclosure by the Government is subject to
# restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
# Technical Data and Computer Software clause at DFARS 52.227-7013 and
# in similar clauses in the FAR and NASA FAR Supplement.

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

MAKE.install.target	= install_psfile
INSTALL.psfile.dir	= ${DEST.packages}

# C_Locale.ps.1.0 is now built from the files in locale/C/tnt
# when a make install is performed. The following two targets are for
# development purposes only, and should be removed for RE handoff and FCS.
# They enable a developer to type "make" in etc/NeWS, and have the
# backstop C_Locale.ps.1.0 be created. INSTALL_LOCALE should be defined in
# the file ${OWCONFIG}.cfg

all installtool deliverable :: locale

locale : 
	if [ -n "${INSTALL_LOCALE}" ]; then \
		echo "Installing C locale package"; \
		${RM} C_Locale.ps.1.0 ;\
		(cd ${SOURCEDIR}/locale/C/tnt; ${MAKE} C_Locale); \
		${TINSTALL} ${SOURCEDIR}/locale/C/tnt/C_Locale.ps.1.0 . ;\
		${RM} ${SOURCEDIR}/locale/C/tnt/C_Locale.ps.1.0 ;\
	fi



PSFILE			= TNTCore.ps.3.1 \
        		  TNT.ps.3.1 \
        		  NeWS.ps.3.0 \
        		  X11.ps.3.0 \
			  debug.ps.1.2

include ${RULESET.include}

