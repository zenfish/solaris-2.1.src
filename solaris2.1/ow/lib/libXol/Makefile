#	@(#)Makefile	3.24	92/03/25 lib/libXol SMI	/* OLIT	*/
#
# Makefile for the OLIT (libXol) client library
#

#
#        Copyright (C) 1986,1991  Sun Microsystems, Inc
#                    All rights reserved.
#          Notice of copyright on this source code 
#          product does not indicate publication. 
# 
# RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
# the U.S. Government is subject to restrictions as set forth 
# in subparagraph (c)(1)(ii) of the Rights in Technical Data
# and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
# and FAR 52.227-19 (c) (June 1987).
#
#    Sun Microsystems, Inc., 2550 Garcia Avenue,
#    Mountain View, California 94043.
#


SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= Xol
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 3
LIBMINORVER		= 1
OBJECTS			= ${SOOBJS}
OBJECTS.sa		= ${SAOBJS}
SOURCES			= ${OBJECTS:%.o=%.c}
FILES.lib		= 
#LDOPTS			= -lXt -lX11 -lsocket -lnsl -ldl -lc

OPTARCH-sun4-svr4       = ${TARGET_ARCH:-%=%}
OPTARCH                 = ${OPTARCH${TARGET_ARCH}}

DEFINES.any		= -D_OL_BUILD
DEFINES-sun4-svr4	= -DSYSV -Dsun
DEFINES-		= 
DEFINES			= ${DEFINES.any} ${DEFINES-${OPTARCH}}

CFLAGS			+= 

PIC			= ${BIGPIC}
HEADERS			= ${FILES.lib}

INCLUDE			= -I${SOURCEDIR}/include \
			  -I${SOURCEDIR}/include/X11 \
			  -I${SOURCEDIR}/include/Xol \
			  -I${SOURCEDIR}/include/Xol/bitmaps

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}


SAOBJS			= 

Obj-sun4/libXol.sa.$(LIBMAJORVER).$(LIBMINORVER) := SAOBJS += sharedlib.o

SOOBJS 			= AbbrevMenu.o \
			  Accelerate.o \
			  Action.o \
			  Applic.o \
			  Arrow.o \
			  BaseWindow.o \
			  BulletinBo.o \
			  Button.o \
			  Caption.o \
			  Category.o \
			  ChangeBar.o \
			  CheckBox.o \
			  ColorChip.o \
			  ControlAre.o \
			  Converters.o \
			  Copy.o \
			  CvtColor.o \
			  DragNDrop.o \
			  DrawArea.o \
			  DropTarget.o \
			  DynResProc.o \
			  Dynamic.o \
			  Error.o \
			  EventObj.o \
			  Exclusives.o \
			  Extension.o \
			  FButton.o \
			  FCheckBox.o \
			  FColors.o \
			  FExclusive.o \
			  FNonexclus.o \
			  Flat.o \
			  FlatCvt.o \
			  FlatExpand.o \
			  FlatPublic.o \
			  FlatState.o \
			  FooterPane.o \
			  Form.o \
			  Help.o \
			  List.o \
			  ListPane.o \
			  Mag.o \
			  Manager.o \
			  Margin.o \
			  MaskArgs.o \
			  Menu.o \
			  MenuButton.o \
			  Nonexclusi.o \
			  Notice.o \
			  OblongButt.o \
			  OlCommon.o \
			  OlCursors.o \
			  OlDnDVCX.o \
			  OlGetFont.o \
			  OlGetRes.o \
			  OlStrings.o \
			  OlgAbbrev.o \
			  OlgAttr.o \
			  OlgCheck.o \
			  OlgDropTarget.o \
			  OlgInit.o \
			  OlgLabel.o \
			  OlgLines.o \
			  OlgOblong.o \
			  OlgPushpin.o \
			  OlgRBox.o \
			  OlgRect.o \
			  OlgScrollb.o \
			  OlgSlider.o \
			  OpenLook.o \
			  Packed.o \
			  Pixmap.o \
			  PopupWindo.o \
			  Primitive.o \
			  Pushpin.o \
			  RectButton.o \
			  RootShell.o \
			  RubberTile.o \
			  Scrollbar.o \
			  ScrolledWi.o \
			  Slider.o \
			  StaticText.o \
			  Stub.o \
			  TextDisp.o \
			  TextEPos.o \
			  TextEdit.o \
			  TextField.o \
			  TextUtil.o \
			  TextWrap.o \
			  Traversal.o \
			  Vendor.o \
			  array.o \
			  buffutil.o \
			  linkedList.o \
			  memutil.o \
			  ol_color.o \
			  regexp.o \
			  strutil.o \
			  textbuff.o

Obj-sun4/libXol.so.$(LIBMAJORVER).$(LIBMINORVER) := SOOBJS += sharedlib.o


