#
# Makefile for the OpenWindows Chalk Talk demo
#
# 92/05/06 @(#)Makefile	1.6 SMI
#

#
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

#
# This file is a product of Sun Microsystems, Inc. and is provided for
# unrestricted use provided that this legend is included on all tape
# media and as a part of the software program in whole or part.  Users
# may copy or modify this file without charge, but are not authorized to
# license or distribute it to anyone else except as part of a product
# or program developed by the user.
# 
# THIS FILE IS PROVIDED AS IS WITH NO WARRANTIES OF ANY KIND INCLUDING THE
# WARRANTIES OF DESIGN, MERCHANTIBILITY AND FITNESS FOR A PARTICULAR
# PURPOSE, OR ARISING FROM A COURSE OF DEALING, USAGE OR TRADE PRACTICE.
# 
# This file is provided with no support and without any obligation on the
# part of Sun Microsystems, Inc. to assist in its use, correction,
# modification or enhancement.
# 
# SUN MICROSYSTEMS, INC. SHALL HAVE NO LIABILITY WITH RESPECT TO THE
# INFRINGEMENT OF COPYRIGHTS, TRADE SECRETS OR ANY PATENTS BY THIS FILE
# OR ANY PART THEREOF.
# 
# In no event will Sun Microsystems, Inc. be liable for any lost revenue
# or profits or other special, indirect and consequential damages, even
# if Sun has been advised of the possibility of such damages.
# 
# Sun Microsystems, Inc.
# 2550 Garcia Avenue
# Mountain View, California  94043
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= chalktalk
DELIVERABLE		= deliverable
TOOL			= # None
SOURCES.cc		= chalk.cc \
			  chalk_class.cc \
			  chalk_cps_hack.cc

SOURCES.h 		= chalk_cps.h \
			  chalk.h \
			  chalk.ps

SOURCES.cps		= chalk_cps.cps
SOURCES.cps.hack	= chalk_cps_hack.cps

SOURCES			= ${SOURCES.cc} ${SOURCES.h} ${SOURCES.cps}
HEADERS			= ${SOURCES.h}

OBJECTS                 = ${SOURCES.cc:.cc=.o}

MANPAGE			= chalktalk.6
CPSOPTS			= -o c++
DEFINES			= ${XCLIENTDEFINES}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = -lwire ${CPSCLIENTLIBS} ${I18NLIBS} ${INTLLIB} -Bstatic -lC -Bdynamic
SYSLIBS                 = 
DERIVEDFILES            = ${SOURCES.cps:%.cps=%.cc} \
			  ${SOURCES.cps:%.cps=%.h} \
			  ${SOURCES.cps.hack:%.cps=%.cc} \
			  ${SOURCES.cps.hack:%.cps=%.h}

PUBLICSOURCE		= ${SOURCES} Makefile.customer

INSTALL.directory       = ${DEST.demo}
INSTALL.tool.directory  =
INSTALL.manpage.dir	= ${DEST.man6}
MAKE.install.target   	= install_publicsource install_man
INSTALL.publicsource.dir = ${DEST.source.tnt.chalk}

include ${RULESET.command}

chalk_cps.cc + chalk_cps.h: chalk_cps.cps chalk.ps

chalk_cps_hack.cc: chalk_cps.cc
	${RM} $@
	${LN} chalk_cps.cc $@

chalk_cps_hack.h: chalk_cps.h
	${RM} $@
	${LN} chalk_cps.h $@
