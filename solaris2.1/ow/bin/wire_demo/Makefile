#
# Makefile for the OpenWindows wire service demo
#
# @(#)Makefile	1.16 92/05/06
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

COMMAND			= wire_demo
DELIVERABLE		= deliverable
TOOL			= # None
SOURCES			= wire_demo.c
SOURCES.cps		= wire_demo_cps.cps
OBJECTS                 = ${SOURCES.cps:%.cps=%.o} ${SOURCES:%.c=%.o}
HEADERS 		= ${SOURCES.cps:%.cps=%.h}

FILE			= 

CPSOPTS			= ${CPS_FUNCTION_OPTS} -lon
DEFINES			= ${XCLIENTDEFINES}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = -lwire ${CPSCLIENTLIBS} ${I18NLIBS} ${INTLLIB}
SYSLIBS                 = 
DERIVEDFILES            = ${SOURCES.cps:%.cps=%.h} ${SOURCES.cps:%.cps=%.c}

MANPAGE			= wire_demo.6

INSTALL.directory       = ${DEST.demo}
INSTALL.tool.directory  =
INSTALL.manpage.dir	= ${DEST.man6}

MAKE.clobber.target	= clobber_derived
MAKE.clean.target	= clean_derived
MAKE.install.target	= install_source install_man

clobber_derived:
	${RM} *.BAK 

clean_derived:
	${RM} ${DERIVEDFILES}


include ${RULESET.command}

wire_demo_cps.c + wire_demo_cps.h:	wire_demo_cps.cps
wire_demo.o:		wire_demo.c wire_demo_cps.h

install_source:	Makefile.customer ${SOURCES} ${HEADERS}
	-[ -d ${DEST.source.tnt.wire_demo} ] || ${DINSTALL} ${DEST.source.tnt.wire_demo}
	${TINSTALL} ${SOURCES} ${SOURCES.cps} ${HEADERS} ${DEST.source.tnt.wire_demo}
	${TINSTALL} Makefile.customer ${DEST.source.tnt.wire_demo}/Makefile
