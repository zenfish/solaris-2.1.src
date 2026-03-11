#	@(#)Makefile	1.20	92/03/25 include/Xol SMI	/* OLIT	*/
#
# Makefile for OLIT includes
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


#	|	|	| 1234567890412

HEADERS			= \
			  ${HEADERS.noship} \
			  ${HEADERS.ship.obsolete} \
			  ${HEADERS.ship} \
			  bitmaps \
			  geometry

HEADERS.public		= \
			  ${HEADERS.ship.obsolete} \
			  ${HEADERS.ship} \

# Dead files, listed here for reference
HEADERS.noship.obsolete	= \
			  Accelerate.h \
			  DisplayP.h \
			  DynamicI.h \
			  FMcomm.h \
			  OlBuildEnv.h \
			  OlMinStr.h \
			  OlXlibExt.h \
			  SourceP.h \
			  Text.h \
			  TextP.h \
			  TextPane.h \
			  TextPaneP.h \
			  TextPosP.h \
			  TextShlib.h \
			  VirtualP.h \
			  WSMcomm.h \
			  libXoli.h \
			  #

# The files below support ANSI C only
HEADERS.noship		= \
			  ColorChip.h \
			  Converters.h \
			  Error.h \
			  OlCursorsP.h \
			  OlDnDVCXI.h \
			  OlDnDVCXP.h \
			  OlOSEnv.h \
			  OlStringsTable.h \
			  OpenLookI.h \
			  RootShellP.h \
			  TextDisp.h \
			  TextEPos.h \
			  TextUtil.h \
			  TextWrap.h \
			  Util.h \
			  VendorI.h \
			  linkedList.h \
			  memutil.h \
			  ol_color.h \
			  strutil.h \
			  #

# Headers we continue to ship for source compatibility
HEADERS.ship.obsolete	= \
			  AbbrevStac.h \
			  ButtonStac.h \
			  #

# Headers shipped with the product
HEADERS.ship		= \
			  AbbrevMenP.h \
			  AbbrevMenu.h \
			  AcceleratP.h \
			  Arrow.h \
			  ArrowP.h \
			  BaseWindoP.h \
			  BaseWindow.h \
			  BulletinBP.h \
			  BulletinBo.h \
			  Button.h \
			  ButtonP.h \
			  Caption.h \
			  CaptionP.h \
			  Category.h \
			  CategoryP.h \
			  ChangeBar.h \
			  CheckBox.h \
			  CheckBoxP.h \
			  ControlArP.h \
			  ControlAre.h \
			  DrawArea.h \
			  DrawAreaP.h \
			  DropTarget.h \
			  DropTargetP.h \
			  Dynamic.h \
			  DynamicP.h \
			  EventObj.h \
			  EventObjP.h \
			  ExclusiveP.h \
			  Exclusives.h \
			  FButton.h \
			  FButtonP.h \
			  FCheckBox.h \
			  FCheckBoxP.h \
			  FColors.h \
			  FColorsP.h \
			  FExclusivP.h \
			  FExclusive.h \
			  FNonexcluP.h \
			  FNonexclus.h \
			  Flat.h \
			  FlatP.h \
			  Font.h \
			  FooterPanP.h \
			  FooterPane.h \
			  Form.h \
			  FormP.h \
			  Gauge.h \
			  GaugeP.h \
			  Help.h \
			  HelpP.h \
			  ListPane.h \
			  ListPaneP.h \
			  Mag.h \
			  MagP.h \
			  Manager.h \
			  ManagerP.h \
			  Margin.h \
			  Menu.h \
			  MenuButtoP.h \
			  MenuButton.h \
			  MenuP.h \
			  NonexclusP.h \
			  Nonexclusi.h \
			  Notice.h \
			  NoticeP.h \
			  OblongButP.h \
			  OblongButt.h \
			  OlCEnv.h \
			  OlClients.h \
			  OlClientsP.h \
			  OlCursors.h \
			  OlDnDVCX.h \
			  OlReasons.h \
			  OlStrings.h \
			  Olg.h \
			  OpenLook.h \
			  OpenLookP.h \
			  Pixmap.h \
			  PixmapP.h \
			  PopupWindP.h \
			  PopupWindo.h \
			  Primitive.h \
			  PrimitiveP.h \
			  Pushpin.h \
			  PushpinP.h \
			  RectButtoP.h \
			  RectButton.h \
			  RootShell.h \
			  RubberTilP.h \
			  RubberTile.h \
			  Scrollbar.h \
			  ScrollbarP.h \
			  ScrolledWP.h \
			  ScrolledWi.h \
			  ScrollingL.h \
			  ScrollingP.h \
			  Slider.h \
			  SliderP.h \
			  StaticTexP.h \
			  StaticText.h \
			  Stub.h \
			  StubP.h \
			  TextEdit.h \
			  TextEditP.h \
			  TextField.h \
			  TextFieldP.h \
			  array.h \
			  buffutil.h \
			  regexp.h \
			  textbuff.h \
			  #


MAKE.clean.target	= clean_bitmaps \
			  clean_geometry \
			  clean_derived

MAKE.clobber.target	= clean_bitmaps \
			  clean_geometry \
			  clean_derived

MAKE.install.target	= install_h

INSTALL.headers.dir	= ${DEST.include.Xol}

include ${RULESET.include}

bitmaps:
	${RM} bitmaps
	${LN} ../Xolbitmaps bitmaps

geometry:
	${RM} geometry
	${LN} ../Xolgeometry geometry

clean_bitmaps:
	${RM} bitmaps

clean_geometry:
	${RM} geometry

OlStrings.h OlStringsTable.h ../../lib/libXol/OlStrings.c: strings.awk StringList
	${RM} OlStrings.h OlStringsTable.h ../../lib/libXol/OlStrings.c; \
	${AWK} -f strings.awk StringList

clean_derived:
	${RM} OlStrings.h OlStringsTable.h ../../lib/libXol/OlStrings.c
