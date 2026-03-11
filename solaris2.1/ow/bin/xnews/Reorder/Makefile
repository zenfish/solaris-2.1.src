##
#
# Makefile for shared header files
#
# @(#)Makefile	1.2 91/10/18
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR	= ../../..

include ${SOURCEDIR}/config/Master.cfg

SUBDIRS		= Sets bin

include ${RULESET.step}


install_tool:
	@for i in ${SUBDIRS} ; do  \
		${ECHO} "Building in $$i" ; \
		(cd $$i; make install_tool) ; \
	done

