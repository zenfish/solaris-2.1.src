##
#
# Makefile for the X Input  Extension Library
#
# @(#)Makefile 1.5 92/08/01
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xinput
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC                  = static 
SHARED			= shared
LIBMAJORVER		= 0
LIBMINORVER		= 0
SOURCES			= XAllowDv.c \
		XChgFCtl.c \
		XChgKMap.c \
		XChgKbd.c \
		XChgPnt.c \
		XChgProp.c \
		XCloseDev.c \
		XExtInt.c \
		XExtToWire.c \
		XFreeLst.c \
		XGMotion.c \
		XGetBMap.c \
		XGetFCtl.c \
		XGetKMap.c \
		XGetMMap.c \
		XGetProp.c \
		XGetVers.c \
		XGrDvBut.c \
		XGrDvKey.c \
		XGrabDev.c \
		XGtFocus.c \
		XGtSelect.c \
		XListDev.c \
		XOpenDev.c \
		XQueryDv.c \
		XSelect.c \
		XSetBMap.c \
		XSetMMap.c \
		XSetMode.c \
		XSndExEv.c \
		XStFocus.c \
		XUngrDev.c \
		XUngrDvB.c \
		XUngrDvK.c
OBJECTS			= ${SOURCES:%.c=%.o}
HEADERS			=

DEFINES			= ${XCLIENTDEFINES}
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		=

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

