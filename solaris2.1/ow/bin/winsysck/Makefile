#
# Makefile for the OpenWindows OLWM Window Manager
#
# @(#)Makefile	1.15 92/05/11

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

#	Sun design patents pending in the U.S. and foreign countries.
#	See LEGAL_NOTICE file for terms of the license.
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

COMMAND                 = winsysck
TOOL			=
DELIVERABLE		= deliverable
SOURCES                 = main.c x11-procs.c sv-procs.c
OBJECTS                 = ${SOURCES:.c=.o}
OTHEROBJECTS		=
HEADERS                 = news-procs.h

CPSOPTS			= ${CPS_H_ONLY_OPTS}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = -Bstatic ${XCLIENTLIBS} ${CPSCLIENTLIBS} ${I18NLIBS} \
			  ${LIB.w} 
#SYSLIBS			= -Bstatic -lpixrect -Bdynamic

DERIVEDFILES		= news-procs.h
FILES.junk		= *.BAK

INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  =

include ${RULESET.command}
