##
#
# Makefile for cps includes
#
# @(#)Makefile	24.13 92/05/06
#
##

#
# Copyright 1990 Sun Microsystems
#

SOURCEDIR       = ../..

include ${SOURCEDIR}/config/Master.cfg

# Make sure headers appear in order that they are buildable in.
# psio.h & encoding.h are SCCS gotten
# systoklst.h is built from systokenlist
# pstoctable.h is built by mkpstoctbl which includes encoding.h
# psmacros.h (which includes pstoctable.h) is built in the ../lib directory
#
# PostScript.h, environ.h, input.h, processes.h, & svrstr.h are used
# internally (only) by the server

HEADERS			= psio.h \
			  encoding.h \
			  systoklst.h \
			  pstoctable.h \
			  psmacros.h \
			  debug.h \
			  PostScript.h \
			  parse.h \
			  environ.h \
			  input.h \
			  processes.h \
			  svrstr.h \
			  visual.h

HEADERS.public		= psio.h \
			  encoding.h \
			  systoklst.h \
			  pstoctable.h \
			  psmacros.h

MKPSTOCTBL.cmd		= ${TOOL.bin}/mkpstoctbl
MKPSTOCTBL.srcdir	= ${SOURCEDIR}/tools/mkpstoctbl
#MKPSTOCTBL.srcdir	= ${SOURCEDIR}/bin/mkpstoctbl

MAKE.tool.target	= encoding.h psmacros.h
MAKE.clobber.target	= clobber.derived
MAKE.install.target	= verify_psmacros install_h
INSTALL.headers.dir	= ${DEST.include.NeWS}


psmacros.h:
	${RM} psmacros.h
	${LN} ${SOURCEDIR}/lib/libcps/psmacros.h psmacros.h

verify_psmacros:
	cd ${SOURCEDIR}/lib/libcps; ${MAKE} psmacros.h

clobber.derived:
	@${RM} systoklst.h pstoctable.h

systoklst.h: systokenlist
	sed <systokenlist >systoklst.h 's/^.\(.*\)/"\1",/'

pstoctable.h: ${MKPSTOCTBL.cmd}
	${MKPSTOCTBL.cmd} > pstoctable.h

${MKPSTOCTBL.cmd}: encoding.h
	cd ${MKPSTOCTBL.srcdir}; ${MAKE} installtool

include ${RULESET.include}

