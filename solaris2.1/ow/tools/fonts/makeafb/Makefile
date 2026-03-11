#ident @(#)Makefile	1.10 91/12/02

#
# Makefile for makeafb
#

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= makeafb
DELIVERABLE		= deliverable
TOOL			= tool
SOURCES			= makeafb.c fract.c frTransc.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= sh_fract.h
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		= -ltypesclr -lxnfont -lparsemap
SYSLIBS			= -lm

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

include ${RULESET.command}

${SOURCEDIR}/bin/xnews/libtypesclr/${DIR.targetarch}/libtypesclr_t.a: FOURCE
	cd ${SOURCEDIR}/bin/xnews/libtypesclr; make tool

${SOURCEDIR}/bin/xnews/libtypesclr/${DIR.targetarch}/libtypesclr.a: FOURCE
	cd ${SOURCEDIR}/bin/xnews/libtypesclr; make opt

FOURCE::


saber_src saber_obj     := CFLAGS       = -g
saber_src               := SABER_TARGET = ${SOURCES}
saber_obj               := SABER_TARGET = ${OBJECTS}
SABER_SUPPRESS          = saber.suppress

saber_src saber_obj:	${SABER_SUPPRESS}
	#source ${SABER_SUPPRESS}
	#use . ${DIR.debug} ../libxnfont ../libparsemap ../../../bin/xnews/libtypesclr
	#setopt load_flags ${INCLUDE}
	#setopt program_name makeafb
	#load ${CFLAGS} ${CPPFLAGS} ${SABER_TARGET}
	#load ${LIBS.link.debug:sh} -lc

tags:	${SOURCES} ${HEADERS}
	ctags -tw ${SOURCES} ${HEADERS}

##
##makeafb: makeafb.o \
##		fontnames.o \
##		parsemap.o \
##		findmap.o \
##		fract.o
##	${CC} ${TARGET_ARCH} ${CFLAGS} makeafb.o \
##		fontnames.o \
##		parsemap.o \
##		findmap.o \
##		fract.o \
##		${SRVRDOT}/folio/libfolio.a \
##		${SRCDOT}/usr/lib/libShapes${LIBSUFFIX}.a \
##		-lm -o makeafb

