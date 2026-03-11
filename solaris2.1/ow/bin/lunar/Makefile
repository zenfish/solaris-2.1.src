#ident @(#)Makefile	1.13 92/05/06

# Makefile for the OpenWindows lunar demo

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= lunar
DELIVERABLE		= deliverable
TOOL			= # None
SOURCES			= lunar.c
SOURCES.cps		= lunar_cps.cps
FILES			= lunar_cps.cps lunar.ps Makefile.customer
OBJECTS                 = lunar.o lunar_cps.o
HEADERS 		= lunartags.h lunar_cps.h
CPSOPTS			= ${CPS_FUNCTION_OPTS}
DEFINES			=
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = ${CPSCLIENTLIBS}
SYSLIBS                 = -lm
DERIVEDFILES            = lunar_cps.h lunar_cps.c \
			  lunar_cps.h.BAK lunar_cps.c.BAK

INSTALL.directory       = ${DEST.demo}

MANPAGE			= lunar.6
INSTALL.manpage.dir	= ${DEST.man6}

PUBLICSOURCE		= Makefile.customer \
			  ${SOURCES} ${SOURCES.cps} ${HEADERS} \
			  ${MANPAGE}
INSTALL.publicsource.dir= ${DEST.source.news.lunar}

MAKE.install.target	= install_publicsource install_man

include ${RULESET.command}

