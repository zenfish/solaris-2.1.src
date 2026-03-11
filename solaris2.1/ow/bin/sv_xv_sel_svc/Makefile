##
#
# Makefile for the XView selection service
#
# @(#)Makefile	1.21 91/06/19
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= sv_xv_sel_svc
DELIVERABLE		= deliverable
TOOL			= #None
SOURCES			= sv_xv_sel_svc.c 	\
			  sel_writable_data.c	\
			  sel_svc.c		\
			  sel_xdr.c 		\
			  sel_debug.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= seln_svc.h
HELP			=

DEFINES			= -DSTANDALONE ${XCLIENTDEFINES}
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		= -lxview -lolgx ${XCLIENTLIBS} ${INTLLIB}
INSTALL.directory	= ${DEST.xview}

include ${RULESET.command}

