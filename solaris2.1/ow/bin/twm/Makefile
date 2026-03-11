
#
# Makefile for the OpenWindows twm program
#
# @(#)Makefile 1.4 91/04/22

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

COMMAND			= twm
DELIVERABLE		= deliverable
TOOL			= # None

SOURCES			= add_window.c	\
			  cursor.c	\
			  deftwmrc.c	\
			  events.c	\
			  gc.c		\
			  gram.c	\
			  iconmgr.c	\
			  icons.c	\
			  lex.c		\
			  list.c	\
			  menus.c	\
			  parse.c	\
			  resize.c	\
			  twm.c		\
			  util.c	\
			  version.c

OBJECTS                 = ${SOURCES:.c=.o}

HEADERS 		= add_window.h	\
			  events.h	\
			  gc.h		\
			  gram.h	\
			  iconmgr.h	\
			  icons.h	\
			  list.h	\
			  menus.h	\
			  parse.h	\
			  resize.h	\
			  screen.h	\
			  twm.h		\
			  util.h	\
			  version.h	\
			  siconify.bm

DEFINES			= ${XCLIENTDEFINES} \
			  -DSHAPE -DMITSHM -DMULTIBUFFER -DMITMISC
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               =  -lXmu -lXext ${XCLIENTLIBS}
SYSLIBS                 =  
DERIVEDFILES            =

MAKE.clean.target	= clean_generateds
MAKE.clobber.target	= clean_generateds

INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  =

include ${RULESET.command}

YFLAGS			= -d
gram.h gram.c:	gram.y
	yacc $(YFLAGS) gram.y
	$(MV) y.tab.c gram.c
	$(MV) y.tab.h gram.h

deftwmrc.c:  system.twmrc
	$(RM) $@
	echo '/* ' >>$@
	echo ' * This file is generated automatically from the default' >>$@
	echo ' * twm bindings file system.twmrc by the twm Imakefile.' >>$@
	echo ' */' >>$@
	echo '' >>$@
	echo 'char *defTwmrc[] = {' >>$@
	sed -e '/^#/d' -e 's/"/\\"/g' -e 's/^/    "/' -e 's/$$/",/' \
		system.twmrc >>$@
	echo '    (char *) 0 };' >>$@

clean_generateds:
	$(RM) gram.c gram.h lex.c deftwmrc.c
