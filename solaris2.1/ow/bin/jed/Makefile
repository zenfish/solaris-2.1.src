#
# Makefile for the OpenWindows jed demo
#
# @(#)Makefile	1.40 92/09/01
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

COMMAND			= jed
DELIVERABLE		= deliverable
TOOL			= # None
SOURCES.c		= jed.c \
			  menu_cmds.c \
			  utils.c \
			  buffer.c \
			  keymap.c \
			  notice.c \
			  popups.c \
			  cmds.c \
			  style_ui.c \
			  preview.c \
			  filters.c

SOURCES.h 		= utils.h \
			  buffer.h \
			  keymap.h \
			  jed.ps \
			  jed.6.rtf

SOURCES.cps		= jed_cps.cps \
			  notice_cps.cps \
			  popups_cps.cps \
			  preview_cps.cps \
			  locale_cps.cps \
			  other_cps.cps

SOURCES			= ${SOURCES.c} ${SOURCES.h} ${SOURCES.cps}
HEADERS			= ${SOURCES.h} ${SOURCES.cps:%.cps=%.h}

OBJECTS                 = ${SOURCES.c:.c=.o} ${SOURCES.cps:%.cps=%.o}

MANPAGE			= jed.6
CPSOPTS			= ${CPS_H+C_OPTS} -lon
DEFINES			= ${XCLIENTDEFINES}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = ${I18NLIBS} ${INTLLIB} -ljot -lwire ${CPSCLIENTLIBS}
SYSLIBS                 = 
DERIVEDFILES            = ${SOURCES.cps:%.cps=%.c} \
			  ${SOURCES.cps:%.cps=%.h} \
			  jed.6.h

INSTALL.directory       = ${DEST.demo}
INSTALL.tool.directory  =
INSTALL.manpage.dir	= ${DEST.man6}
INSTALL.source.dir    	= ${DEST.source.tnt.jed}
MAKE.install.target   	= install_source install_man

install_source: Makefile.customer ${SOURCES}
	-[ -d ${INSTALL.source.dir} ] || ${DINTSALL} ${INSTALL.source.dir}
	${TINSTALL} Makefile.customer ${INSTALL.source.dir}/Makefile
	${TINSTALL} ${SOURCES} ${INSTALL.source.dir}

include ${RULESET.command}

jed.c:	jed.6.h

jed.6.h:	jed.6.rtf
	echo "static char	helptext[] = \"\\" > jed.6.h
	sed -e 's/\\/\\\\/g' -e 's/\"/\\\"/g' -e 's/$$/\\n\\/g' jed.6.rtf >> jed.6.h
	echo "\";" >> jed.6.h

jed.po: ${SOURCES.c} ${SOURCES.cps:%.cps=%.h}
	xgettext -a -m" Yo\!" -P -ojed ${SOURCES.c} ${SOURCES.cps:%.cps=%.h}
