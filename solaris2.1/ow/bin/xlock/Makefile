# @(#)Makefile	23.18 92/05/13
# Makefile - xlock

# Copyright (c) 1989 by Sun Microsystems Inc. - All Rights Reserved

#
# Permission to use, copy, modify, and distribute this software and its
# documentation for any purpose and without fee is hereby granted,
# provided that the above copyright notice appear in all copies and that
# both that copyright notice and this permission notice appear in
# supporting documentation.
#
# This file is provided AS IS with no warranties of any kind.  The author
# shall have no liability with respect to the infringement of copyrights,
# trade secrets or any patents by this file or any part thereof.  In no
# event will the author be liable for any lost revenue or profits or
# other special, indirect and consequential damages.
#

SOURCEDIR               = ../..

include ${SOURCEDIR}/config/Master.cfg

OPTARCH-sun4-svr4	=sun4-svr4
OPTARCH			=${OPTARCH${TARGET_ARCH}}

COMMAND			= xlock
DELIVERABLE		= deliverable
TOOL			=
SOURCES                 = xlock.c hsbramp.c resource.c usleep.c \
			  hopalong.c qix.c image.c life.c blank.c swarm.c \
			  rotor.c pyro.c flame.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = xlock.h lifeicon.bit sunlogo.bit
DEFINES                 = ${XCLIENTDEFINES}
INCLUDE                 = -I${SOURCEDIR}/include

LIBRARIES-sun4-svr4	= -Bstatic -lX11 -Bdynamic -lsocket -lnsl -lm -ldl \
		   	  ${LIB.w}
LIBRARIES-              = ${XCLIENTLIBS} -lm
LIBRARIES		= ${LIBRARIES-${OPTARCH}}

BINSTALL-sun4-svr4	= ${local.INSTALL} -m 4755 -o root
BINSTALL-		= ${local.INSTALL} -m 755
BINSTALL		= ${BINSTALL-${OPTARCH}}
 
INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  =

# XLock.ad needs to install into the file lib/app-defaults/XLock
# xlock.man into man/man1/xlock.1
# -john
 
include ${RULESET.command}

tar: Makefile ${SOURCES} ${HEADERS}
	tar cvf xlock.tar Makefile ${SOURCES} ${HEADERS}
	compress xlock.tar

life.o: lifeicon.bit
image.o: sunlogo.bit

