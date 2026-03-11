#ident @(#)Makefile	23.57 92/05/06

#
# Makefile for TNT
#

# Copyright (c) 1990, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
# Use, duplication, or disclosure by the Government is subject to
# restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
# Technical Data and Computer Software clause at DFARS 52.227-7013 and
# in similar clauses in the FAR and NASA FAR Supplement.

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

MAKE.install.target	= install_psfile
INSTALL.psfile.dir	= ${DEST.tnt}

PSFILE			= UI.ps \
        		  bag.ps \
        		  borderbag.ps \
        		  buttons.ps \
        		  canvas.ps \
        		  capture.ps \
        		  caret.ps \
			  component.ps \
        		  control.ps \
			  cte.ps \
        		  drawable.ps \
			  droptgt.ps \
			  fontmgr.ps \
        		  gauge.ps \
        		  group.ps \
			  help.ps \
			  hslist.ps \
        		  init.ps \
        		  label.ps \
        		  layout.ps \
        		  list.ps \
			  locale.ps \
        		  menu.ps \
        		  numfield.ps \
        		  notice.ps \
        		  panel.ps \
        		  region.ps \
        		  scrollbar.ps \
        		  settings.ps \
        		  slider.ps \
        		  selectUI.ps \
        		  stopkey.ps \
        		  textfield.ps \
        		  timer.ps \
        		  window.ps \
        		  jot.ps \
			  wire.ps

include ${RULESET.include}

#Keep-for-a-bit#NDESUMFILES=${NDEFILES:.ps=.sum}
#Keep-for-a-bit#NDEDOCFILES=${NDEFILES:.ps=.doc}
#Keep-for-a-bit#
#Keep-for-a-bit#summary: nde ${NDESUMFILES}
#Keep-for-a-bit#
#Keep-for-a-bit#documentation: nde ${NDEDOCFILES}
#Keep-for-a-bit#
#Keep-for-a-bit#.SUFFIXES: .ps .ps~ .sum .doc
#Keep-for-a-bit#.ps.sum:
#Keep-for-a-bit#	${PSDOC} -s ${PSDOCFLAGS} $< > $*.sum
#Keep-for-a-bit#.ps.doc:
#Keep-for-a-bit#	${PSDOC} ${PSDOCFLAGS} $< > $*.doc
