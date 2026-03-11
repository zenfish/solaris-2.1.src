#
# Makefile for the XView benchmark program xvbench
#
# @(#)Makefile	1.7 91/01/29

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = xvbench
DELIVERABLE             = deliverable
TOOL                    = #None
SOURCES                 = xvbench.c	\
			  textsw.c	\
			  panel.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = server.h	\
			  xvbench.h

CPSOPTS			= ${CPS_H_ONLY_OPTS}
INCLUDE			= -I${SOURCEDIR}/include
DEFINES                 = -DSTANDALONE
LIBRARIES               = -lxview -lolgx -lX11 -lXau -lcps
SYSLIBS                 = -lkvm

HELP                    =

MAKE.install.target     =
INSTALL.help.dir        =
INSTALL.directory       = ${DEST.xview}

FILE			= server.cps	\
			  xvbench.icon	\
			  xvbench.cursor 
 
include ${RULESET.command}

