
#
# Makefile for the OpenWindows xterm program
#
# @(#)Makefile	1.4 91/06/27

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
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

COMMAND			= xterm
DELIVERABLE		= deliverable
TOOL			= # None

SOURCES			= TekPrsTbl.c	\
			  Tekproc.c	\
			  VTPrsTbl.c	\
			  button.c	\
			  charproc.c	\
			  cursor.c	\
			  data.c	\
			  input.c	\
			  main.c	\
			  menu.c	\
			  misc.c	\
			  screen.c	\
			  scrollbar.c	\
			  tabs.c	\
			  StrToGrav.c \
			  util.c

OBJECTS                 = ${SOURCES:.c=.o}

HEADERS 		= Tekparse.h	\
			  VTparse.h	\
			  Xfuncs.h \
			  Xosdefs.h \
			  data.h	\
			  error.h	\
			  main.h	\
			  menu.h	\
			  Converters.h \
			  ptyx.h

SunOSSVR4_DEF		=
SunOS41_DEF		= -DALLOWLOGFILEEXEC
OS_DEP_DEFINE		= ${${CONFIG.OS}_DEF}
#
# Xaw on SVR4 has calls to Shape extension. 
#
SunOSSVR4_LIB		= -lXext
SunOS41_LIB		= 
OS_DEP_LIB		= ${${CONFIG.OS}_LIB}

DEFINES			= ${XCLIENTDEFINES} -DUTMP ${OS_DEP_DEFINE}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               =  -lXaw -lXmu -lXt ${XCLIENTLIBS} ${OS_DEP_LIB}
SYSLIBS                 =  -ltermcap -lm
DERIVEDFILES            =
INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  =

include ${RULESET.command}

