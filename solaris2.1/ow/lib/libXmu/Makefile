##
#
# Makefile for the Xmu client library
#
# # @(#)Makefile	1.9 91/07/01
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xmu
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= 
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 4
LIBMINORVER		= 0
OBJECTS			= ${SOOBJS}
OBJECTS.sa		= ${SAOBJS} 
SOURCES			= ${OBJECTS:%.o=%.c}
DEFINES			= -DUNIXCONN -DTCPCONN -DNETCONN \
			  -DSUNSHLIB \
			  ${XLIBDEFINES}
Obj-sun4/libXmu.so.$(LIBMAJORVER).$(LIBMINORVER) := DEFINES += -DSHAREDCODE

HEADERS			=
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/include/Xmu
DERIVEDFILES		=

MAKE.install.target	= install_MIT

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

install_MIT:
	@${ECHO} "Shared library support, MIT aliases, and libX.a aliases"
	@${ECHO} "are not yet in place"

SAOBJS =\
	sharedlib.o
SOOBJS =\
	AllCmap.o \
	Atoms.o \
	ClientWin.o \
	CloseHook.o \
	CmapAlloc.o \
	CrCmap.o \
	CrPixFBit.o \
	CursorName.o \
	CvtCache.o \
	CvtStdSel.o \
	DefErrMsg.o \
	DelCmap.o \
	DisplayQue.o \
	DrawLogo.o \
	DrRndRect.o \
	FToCback.o \
	GetHost.o \
	GrayPixmap.o \
	Initer.o \
	LocBitmap.o \
	Lookup.o \
	LookupCmap.o \
	Lower.o \
	RdBitF.o \
	ScrOfWin.o \
	ShapeWidg.o \
	StdCmap.o \
	StrToBS.o \
	StrToBmap.o \
	StrToCurs.o \
	StrToJust.o \
	StrToLong.o \
	StrToOrnt.o \
	StrToShap.o \
	StrToWidg.o \
	UpdMapHint.o \
	VisCmap.o \
	WidgetNode.o \
	Xct.o
