##
#
# Makefile for the cps program
#
# @(#)Makefile	1.8 92/05/06
#
##

#
# Copyright 1990 Sun Microsystems
#


SOURCEDIR	= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= cps
DELIVERABLE		= deliverable
TOOL			= tool
OBJECTS			= ${COMMAND}.o
SOURCES			= ${COMMAND}.c
HEADERS			=
LIBRARIES		=
INCLUDE			= -I${SOURCEDIR}/include
INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

MAKE.install.target	= installsource

include ${RULESET.command}

installsource: ${SOURCES} ${HEADERS} 
	-[ -d ${DEST.source.cps} ] || mkdir ${DEST.source.cps}
	${TINSTALL} ${SOURCES} ${HEADERS} ${DEST.source.cps}
