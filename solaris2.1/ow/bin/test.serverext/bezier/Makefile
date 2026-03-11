#
#
# Makefile for the OpenWindows bezier test program
#
# @(#)Makefile	23.2 90/09/04
#

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = beziertest
COMMAND.deliverable     = ${COMMAND}
COMMAND.tool            = 
SOURCES                 = beziertest.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = datafile
DEFINES                 =
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = -lXext -lX11 -lXau

INSTALL.directory       = # none
INSTALL.tool.directory  =

include ${RULESET.command}

