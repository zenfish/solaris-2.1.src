#	@(#)Makefile	1.14	92/02/26 lib/libXt SMI	/* OLIT	*/
#
# Makefile for the Intrinsics (libXt) client library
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

LIBRARY			= Xt
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 4
LIBMINORVER		= 1
OBJECTS			= ${SOOBJS}
OBJECTS.sa		= ${SAOBJS}
SOURCES			= ${OBJECTS:%.o=%.c}
FILES.lib		= 
#LDOPTS			= -lX11 -lsocket -lnsl -ldl -lc

OPTARCH-sun4-svr4       = ${TARGET_ARCH:-%=%}
OPTARCH                 = ${OPTARCH${TARGET_ARCH}}

DEFINES.any		= 

DEFINES-sun4-svr4	= -DSYSV \
			  -DNO_ALLOCA \
			  -DUSE_UNAME

DEFINES-		= -DDNETCONN \
			  -DSUNSHLIB \
			  -DINCLUDE_ALLOCA_H

DEFINES			= ${DEFINES.any} ${DEFINES-${OPTARCH}}

CFLAGS		       += 

Obj-sun4-svr4/libXt.so.$(LIBMAJORVER)	:= DEFINES += -DSHAREDCODE
Obj-sun4/libXt.so.$(LIBMAJORVER).$(LIBMINORVER)	:= DEFINES += -DSHAREDCODE
Obj-sun4/libXt.sa.$(LIBMAJORVER).$(LIBMINORVER) := DEFINES += -DSHAREDCODE

HEADERS			= ${FILES.lib}
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/include/X11
DERIVEDFILES		=

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

SAOBJS			= 

Obj-sun4/libXt.sa.$(LIBMAJORVER).$(LIBMINORVER) := SAOBJS += sharedlib.o

SOOBJS 			= ActionHook.o	\
			  Alloc.o	\
			  ArgList.o	\
			  Callback.o	\
			  ClickTime.o	\
			  Composite.o	\
			  Constraint.o	\
			  Convert.o	\
			  Converters.o	\
			  Core.o	\
			  Create.o	\
			  Destroy.o	\
			  Display.o	\
			  Error.o	\
			  Event.o	\
			  EventUtil.o	\
			  Functions.o	\
			  GCManager.o	\
			  Geometry.o	\
			  GetActKey.o	\
			  GetResList.o	\
			  GetValues.o	\
			  Initialize.o	\
			  Intrinsic.o	\
			  Keyboard.o	\
			  Manage.o	\
			  NextEvent.o	\
			  Object.o	\
			  PassivGrab.o	\
			  Pointer.o	\
			  Popup.o	\
			  PopupCB.o	\
			  RectObj.o	\
			  Resources.o	\
			  Selection.o	\
			  SetSens.o	\
			  SetValues.o	\
			  SetWMCW.o	\
			  Shell.o	\
			  TMparse.o	\
			  TMstate.o	\
			  VarCreate.o	\
			  VarGet.o	\
			  Varargs.o	\
			  Vendor.o	\
			  sharedlib.o 

