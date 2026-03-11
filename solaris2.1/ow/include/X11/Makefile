##
#
# Makefile for Xlib includes
#
# @(#)Makefile	23.26 92/01/29
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS			= ${HEADERS.public} ks_tables.h \
			  CallbackI.h	\
			  CompositeI.h	\
			  ConvertI.h	\
			  EventI.h	\
			  InitialI.h	\
			  IntrinsicI.h	\
			  PassivGraI.h	\
			  ResourceI.h	\
			  SelectionI.h	\
			  TranslateI.h	\
			  VarargsI.h	\
			  Xtos.h	\
			  fd.h		\
			  Xatomtype.h	\
			  Xkeymap.h	\
			  XrmI.h	\
			  poly.h	\
			  region.h	\
			  Xaw		\
			  Xmu		\
			  extensions	\
			  bitmaps	\
			  Xauth.h	\
			  Xdmcp.h	\
			  olcursor.h

HEADERS.public		= X.h		\
			  XWDFile.h	\
			  Xatom.h	\
			  Xlib.h	\
			  Xlibint.h	\
			  Xlibos.h	\
			  Xmd.h		\
			  Xos.h		\
			  Xproto.h	\
			  Xprotostr.h	\
			  Xresource.h	\
			  Xstreams.h	\
			  Xutil.h	\
			  copyright.h	\
			  cursorfont.h	\
			  dni.h		\
			  dni8.h		\
			  nodename.h	\
			  comstats.h	\
			  nmdefs.h	\
			  keysym.h	\
			  keysymdef.h	\
			  Suncompose.h	\
			  Sunkeysym.h	\
			  Composite.h	\
			  CompositeP.h	\
			  ConstrainP.h	\
			  Constraint.h	\
			  Core.h	\
			  CoreP.h	\
			  DECkeysym.h	\
			  Intrinsic.h	\
			  IntrinsicP.h	\
			  Object.h	\
			  ObjectP.h	\
			  Quarks.h	\
			  RectObj.h	\
			  RectObjP.h	\
			  Shell.h	\
			  ShellP.h	\
			  StringDefs.h	\
			  Vendor.h	\
			  VendorP.h	\
			  ${HFILES.X11}

#			  JUSkeysym.h

MAKE.clean.target	= clean_ks_tables_h	\
			  clean_Xaw		\
			  clean_Xmu		\
			  clean_extensions	\
			  clean_bitmaps		\
			  clean_Xauth_h
MAKE.clobber.target	= clean_ks_tables_h	\
			  clean_Xaw		\
			  clean_Xmu		\
			  clean_extensions	\
			  clean_bitmaps		\
			  clean_Xauth_h

MAKE.install.target	= install_h

INSTALL.headers.dir	= ${DEST.include.X11}

include ${RULESET.include}

MAKEKEYS.cmd		= ${TOOL.bin}/makekeys
MAKEKEYS.srcdir		= ${SOURCEDIR}/tools/makekeys

ks_tables.h: keysymdef.h ${MAKEKEYS.cmd}
	 ${MAKEKEYS.cmd} < keysymdef.h > ks_tables.h

${MAKEKEYS.cmd}:
	cd ${MAKEKEYS.srcdir}; ${MAKE} installtool

clean_ks_tables_h:
	${RM} ks_tables.h

Xaw:
	${RM} Xaw
	${LN} ../Xaw Xaw

clean_Xaw:
	${RM} Xaw

Xmu:
	${RM} Xmu
	${LN} ../Xmu Xmu

clean_Xmu:
	${RM} Xmu

extensions:	
	${RM} extensions
	${LN} ../Xext extensions

clean_extensions:
	${RM} extensions

bitmaps:	
	${RM} bitmaps
	${LN} ../bitmaps bitmaps

clean_bitmaps:
	${RM} bitmaps

Xauth.h:	
	${RM} Xauth.h
	${LN} ../Xau/Xauth.h Xauth.h

clean_Xauth_h:
	${RM} Xauth.h

#ifdef HACK
#
# olcursor.h is supposed to be in .../include/X11, however it is
# built in fonts/OLCursor, therefore we have to pretend it lives
# here in order for libXol to compile.

olcursor.h:
	cd ${SOURCEDIR}/fonts/OLCursor; make olcursor.h
	${RM} $@
	${LN} ${SOURCEDIR}/fonts/OLCursor/$@

#endif HACK
