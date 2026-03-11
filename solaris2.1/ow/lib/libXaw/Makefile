##
#
# Makefile for the Xaw client library
#
# # @(#)Makefile	1.6 91/07/01
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xaw
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 4
LIBMINORVER		= 0
OBJECTS			= ${SAOBJS} ${SOOBJS}
SOURCES			= ${OBJECTS:%.o=%.c}
DEFINES			= -DXAW_BC -DSHAPE -DSHAREDCODE -DSUNSHLIB \
			  ${XLIBDEFINES}

HEADERS			=
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/include/Xaw
DERIVEDFILES		=

MAKE.install.target	= install_MIT

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

install_MIT:
	@${ECHO} "Shared library support, MIT aliases, and libX.a aliases"
	@${ECHO} "are not yet in place"

SAOBJS =		  
SOOBJS 			= AsciiSink.o	\
			  AsciiSrc.o	\
			  AsciiText.o	\
			  Box.o		\
			  Clock.o	\
			  Command.o	\
			  Dialog.o	\
			  Form.o	\
			  Grip.o	\
			  Label.o	\
			  List.o	\
			  Logo.o	\
			  Mailbox.o	\
			  MenuButton.o	\
			  Paned.o	\
			  Scrollbar.o	\
			  Simple.o	\
			  SimpleMenu.o	\
			  Sme.o		\
			  SmeBSB.o	\
			  SmeLine.o	\
			  StripChart.o	\
			  Text.o	\
			  TextAction.o	\
			  TextPop.o	\
			  TextSink.o	\
			  TextSrc.o	\
			  TextTr.o	\
			  Toggle.o	\
			  Vendor.o	\
			  Viewport.o	\
			  XawInit.o
