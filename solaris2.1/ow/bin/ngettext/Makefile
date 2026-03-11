# @(#)Makefile	1.20 91/07/21 SMI
#
# Copyright (c) 1991 by Sun Microsystems, Inc.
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

COMMAND			= ngettext
TOOL			= # None
DELIVERABLE		= deliverable

SOURCES.c		= ngettext.c
SOURCES.h		= 
SOURCES.cps		= funcs.cps
SOURCES.ps		= 
MANPAGE			= ngettext.6

SOURCES			= ${SOURCES.c} ${SOURCES.h} ${SOURCES.cps} ${SOURCES.ps}
HEADERS 		= ${SOURCES.h} ${SOURCES.cps:%.cps=%.h}
OBJECTS                 = ${SOURCES.c:%.c=%.o} ${SOURCES.cps:%.cps=%.o}
CPSOPTS			= ${CPS_INLINE_OPTS}
DEFINES			= 
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = -lwire ${CPSCLIENTLIBS}
SYSLIBS                 = 
DERIVEDFILES            = 

INSTALL.directory       = ${DEST.bin}
INSTALL.manpage.dir     = ${DEST.man6}
INSTALL.source.dir	= ${DEST.source.tnt.ngettext}

MAKE.clobber.target	= clobber_derived
MAKE.install.target	= install_source install_man

include ${RULESET.command}

clobber_derived:
	${RM} clock.h *.BAK

install_source: Makefile.customer ${SOURCES}
	-[ -d ${INSTALL.source.dir} ] || mkdir ${INSTALL.source.dir}
	${TINSTALL} Makefile.customer ${INSTALL.source.dir}/Makefile
	${TINSTALL} ${SOURCES} ${INSTALL.source.dir}
