##
#
# Makefile for imake configuration files
#
# @(#)Makefile	1.1 90/12/22
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS			= ${FILES.config} 

MAKE.install.target	= inst_everything

FILES.config		= Imake.rules	\
			  Imake.tmpl	\
			  Library.tmpl	\
			  Project.tmpl	\
			  Server.tmpl	\
			  generic.cf	\
			  site.def	\
			  sun.cf

include ${RULESET.include}

inst_everything: inst_config
inst_config:	${FILES.config}
	@for file in ${FILES.config} ; do \
	  if cmp -s $$file ${DEST.lib.config}/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib.config}" ; \
		${TINSTALL} $$file ${DEST.lib.config} ; \
	  fi \
	done

