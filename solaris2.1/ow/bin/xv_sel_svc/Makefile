# Makefile for the XView selection service
#
# @(#)Makefile	1.5 92/06/06

# Copyright (c) 1990 by Sun Microsystems, Inc.

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= xv_get_sel
DELIVERABLE		= deliverable
TOOL			= #None
SOURCES			= xv_get_sel.c		\
			  sel_writable_data.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= seln_svc.h
HELP			=
DERIVEDFILES		= sel_writable_data.c	\
			  seln_svc.h

DEFINES			= -DSTANDALONE ${XCLIENTDEFINES}
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/lib/libxview/sel
LIBRARIES		= -lxview -lolgx -lXau ${XCLIENTLIBS}

INSTALL.directory	= ${DEST.xview}

include ${RULESET.command}

sel_writable_data.c: ../sv_xv_sel_svc/sel_writable_data.c
	@if [ -h sel_writable_data.c ] ; then ${RM} sel_writable_data.c ; fi
	${LN} ../sv_xv_sel_svc/sel_writable_data.c sel_writable_data.c

seln_svc.h: ../sv_xv_sel_svc/seln_svc.h
	@if [ -h seln_svc.h ] ; then ${RM} seln_svc.h ; fi
	${LN} ../sv_xv_sel_svc/seln_svc.h seln_svc.h

