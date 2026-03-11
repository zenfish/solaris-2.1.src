#ident @(#)Makefile	23.44 92/05/06

#
# Makefile for NDE NeWS source
#

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

SUBDIRS			= tnt packages

PSFILE			= systoklst.ps \
			  authorize.ps \
			  autoload.ps \
			  basics.ps \
			  ccompact.ps \
			  class.ps \
			  collect.ps \
			  colors.ps \
			  defaults.ps \
			  eventlog.ps \
			  eventmgr.ps \
			  focus.ps \
			  fullscreen.ps \
			  init.ps \
			  interest.ps \
			  journal.ps \
			  journalui.ps \
			  keyboard.ps \
			  keysint.ps \
			  listener.ps \
			  loadmaps.ps \
			  matchbits.ps \
			  misc.ps \
			  obsolete.ps \
			  pack.ps \
			  paintroot.ps \
			  imagepaint.ps \
			  logopaint.ps \
			  Solaris.im8.Z \
			  Solaris.im1.Z \
			  redbook.ps \
			  repeat.ps \
			  selection.ps \
			  sharecurs.ps \
			  statdict.ps \
			  track.ps \
			  util.ps \
			  Xcompat.ps \
			  Xcanvas.ps \
			  Xinterest.ps \
			  Xlistener.ps \
			  Xselection.ps \
			  Xstruct.ps \
			  dials.ps \
			  lightpen.ps \
			  sunwatch.ps 

DERIVEDFILES			= systoklst.ps

MAKE.install.target	= install_psfile
INSTALL.psfile.dir	= ${DEST.ps}

include ${RULESET.step}

systoklst.ps: ${SOURCEDIR}/include/NeWS/systoklst.h Copyright.ps
	${RM} systoklst.ps
	(cat Copyright.ps; \
		echo currentautobind false setautobind; \
		echo {; \
		${AWK} -F\" '{ print $$2 }' ${SOURCEDIR}/include/NeWS/systoklst.h; \
		echo }; \
		echo 0 exch { 1 index setsysinputtoken 1 add } forall pop ; \
		echo setautobind; \
		)>systoklst.ps

${SOURCEDIR}/include/NeWS/systoklst.h: ${SOURCEDIR}/include/NeWS/systokenlist
	(cd ${@D}; make ${@F})


#Save-for-a-bit#
#Save-for-a-bit#PSSUMFILES=$${PSFILES:.ps=.sum}
#Save-for-a-bit#PSDOCFILES=$${PSFILES:.ps=.doc}
#Save-for-a-bit#
#Save-for-a-bit#ins_${SERVER}: $${PSFILES} ${PSRELDIR}
#Save-for-a-bit#	(cd ${PSRELDIR}; ${RM} ${PSFILES});
#Save-for-a-bit#	${TINSTALL} ${PSFILES} ${PSRELDIR}
#Save-for-a-bit#
#Save-for-a-bit#summary: ps ${PSSUMFILES}
#Save-for-a-bit#
#Save-for-a-bit#documentation: ps ${PSDOCFILES}
#Save-for-a-bit#
#Save-for-a-bit#.SUFFIXES: .ps .ps~ .sum .doc
#Save-for-a-bit#.ps~.ps: 
#Save-for-a-bit#	${GET} -G$*.ps ${GFLAGS} $< 
#Save-for-a-bit#.ps.sum:
#Save-for-a-bit#	${PSDOC} -s ${PSDOCFLAGS} $< > $*.sum
#Save-for-a-bit#.ps.doc:
#Save-for-a-bit#	${PSDOC} ${PSDOCFLAGS} $< > $*.doc

