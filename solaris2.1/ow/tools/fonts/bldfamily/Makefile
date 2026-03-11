##
#
# Makefile for bldfamily
#
# @(#)Makefile	1.6 92/02/01
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= bldfamily
DELIVERABLE		= deliverable
TOOL			= tool
SOURCES			= bldfamily.c kanji.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= kanji.h
DEFINES			= -DDEFAULTOPENWINHOME='"${DEST.default}"'
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		= -lxnfont

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

HEADERS.public		= ${HEADERS}

${SOURCEDIR}/include/fontutil/fontmap.h:
	cd ../libxnfont; make installtool

MAKE.install.target	= 

include ${RULESET.command}


