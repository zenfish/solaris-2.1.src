#
# @(#)Makefile	23.4	1/2/91
#
# Copyright {c} 1988 by Sun Microsystems, Inc.
#
# Makefile for cg5 depth 8 raster & glyph code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic. 
# -DBIT_PLANE	Activate per pixel plane enable logic.

SOURCEDIR	= ../../../../..

MAKETARG=all
all_g:=MAKETARG=debug
all_p:=MAKETARG=gprof
install:=MAKETARG=install
checkinstall:=MAKETARG=checkinstall
checkbuild:=MAKETARG=checkbuild
install_g:=MAKETARG=install_g
install_p:=MAKETARG=install_p
install_all:=MAKETARG=install_all
clean:=MAKETARG=clean

#
# define master tree base location (relative or absolute)
#
DOT	= ../../

#
# get predefined shapes macros from config file
#
include	$(DOT)/Makefile.cfg

#
# subdirectories for different object files
#
SUBDIRS = objs objs_debug objs_gprof

#
# GPX macros and library file defines
#
GPX_INC	= gpx

#
# gpx device macros and function definitions
#
GPX= \
	dev_cg5.o \
	dev_cg5_cursor.o \
	dev_cg5_clip.o \
	dev_cg5_marker.o \
	dev_cg5_shmem.o 

#
# add include list to various compile flags
#
CFLAGS		+= -I${GPX_INC} -I${GPX_INC}/install
ACEFLAGS	+= -I${GPX_INC} -I${GPX_INC}/install
LINTFLAGS	+= -I${GPX_INC} -I${GPX_INC}/install

#
# list local include files
#
INCLUDE_FILES = pathMac.h gpx_misc.h

#
# list local source files
#
SRC = \
cg5PthRas.c cg5Vec.c cg5Init.c cg5Ras.c cg5PiHol.c \
cg5PiVec.c cg5CpS.c cg5FlS.c cg5Cmap.c cg5FlGlS.c \
cg5Cursor.c cg5Ctx.c cg5StGlS.c cg5TxGlS.c

#
# generate objects from source list and templated objects from master tree
#
OBJS	= $(SRC:.c=.o)

#
# add object directory to library
# this must be done to avoid bug in ranlib command - 
# (object references must be in same directory as library)
#
LIBRARY		= $(CG5LIB:%=objs/%)
DEBUG		= $(CG5LIB_G:%=objs_debug/%)
GPROF		= $(CG5LIB_P:%=objs_gprof/%)

#
# create temporary variable and prefix correct object directory to object files
#
# note - currently 'gprof' request uses regular GPX objects
#
$(LIBRARY)	:= OBJ_VARIANTS.o = $(OBJS:%=objs/%)
$(LIBRARY)	:= GPX_OBJS = $(GPX:%=gpx/objs/%)
$(DEBUG)	:= OBJ_VARIANTS.o = $(OBJS:%=objs_debug/%)
$(DEBUG)	:= GPX_OBJS = $(GPX:%=gpx/objs_debug/%)
$(GPROF)	:= OBJ_VARIANTS.o = $(OBJS:%=objs_gprof/%)
$(GPROF)	:= GPX_OBJS = $(GPX:%=gpx/objs/%)

#
# rules for creating different libraries
#
$(LIBRARY) $(DEBUG) $(GPROF) : $$(OBJ_VARIANTS.o) $$(GPX_OBJS)
	ar ruv $@ $?
	ranlib $@

#
# specify which object directory to use for different libraries
#
$(LIBRARY)(objs/%.o): objs/%.o
$(DEBUG)(objs_debug/%.o): objs_debug/%.o
$(GPROF)(objs_gprof/%.o): objs_gprof/%.o

gpx_objs:
	cd gpx;	$(MAKE) $(MAKEDEST) $(MAKETARG)

#
# external make options/commands
#
all:	subdirs gpx_objs $(LIBRARY)

debug: install_g
gprof: install_p

all_g:	subdirs gpx_objs $(DEBUG)

all_p:	subdirs gpx_objs $(GPROF)

checkinstall: subdirs gpx_objs $(LIBRARY) ${INSTALL_LIB}/${CG5LIB}

installtool: 
install: all
	@ echo "Installing dd/cg5 into ${INSTALL_LIB}/${CG5LIB}"
	@ $(INSTALL) $(INSTALLOPT) $(LIBRARY) ${INSTALL_LIB}/${CG5LIB} 
	@ $(RANLIB) $(RANLIBOPT) ${INSTALL_LIB}/${CG5LIB}

install_g: all_g
	@ echo "Installing dd/cg5_g into ${INSTALL_LIB}/${CG5LIB_g}"
	@ $(INSTALL) $(INSTALLOPT) $(DEBUG) ${INSTALL_LIB}/${CG5LIB_G} 
	@ $(RANLIB) $(RANLIBOPT) ${INSTALL_LIB}/${CG5LIB_G}

install_p: all_p
	@ echo "Installing dd/cg5_p into ${INSTALL_LIB}/${CG5LIB_P}"
	@ $(INSTALL) $(INSTALLOPT) $(GPROF) ${INSTALL_LIB}/${CG5LIB_P} 
	@ $(RANLIB) $(RANLIBOPT) ${INSTALL_LIB}/${CG5LIB_P}

install_all: install install_g install_p

clean:
	@ echo "Cleaning dd/cg5/*/*.o...*.a"
	@ $(RM) */*.o */*.a *PthRas.c
	@ $(SCCSCLEAN)

lint:	checkinstall

local.includes: $(INCLUDE_FILES)

#
# rules for specific library (local/install_lib) requests must be
# translated. (result of local directory structure)
#
# note - special rules (ie. debug, gprof, etc.) invoked through this
# means are not passed to other directory levels (ie. gpx macros).
#
${CG5LIB}: $(LIBRARY)
	cp $? $@

${CG5LIB_G}: $(DEBUG)
	cp $? $@

${CG5LIB_P}: $(GPROF)
	cp $? $@

${INSTALL_CG5LIBS}: ${@F}
	@case ${@F} in				\
	  libShCG5_g.a ) ${MAKE} ${MAKEDEST} install_g;;	\
	  libShCG5_p.a ) ${MAKE} ${MAKEDEST} install_p;;	\
	  libShCG5.a   ) ${MAKE} ${MAKEDEST} install;;		\
	esac

#
# rules for template generated source files
#
# Make dependency on ../pathRas.o in order to piggy back off its dependencies
cg5PthRas.c: pathMac.h \
	$(DOT)/dd/pathRas.c \
	$(DOT)/dd/pathRas.o
	@ $(RM) $@ ; $(LN) $(LNOPT) $(DOT)/dd/pathRas.c $@

#
# object file rules
#
# NOTE - each object list may have 2 entries, one will contains all
# dependencies while a second (conditional macro) creates modifications 
# (CPPFLAGS - definitions usually) to the implicit rules defined here
# for each seperate object directory. 
#
objs/%.o	: %.c
	$(COMPILE.c) -o $@ $<

objs_debug/%.o	: %.c
	$(COMPILE.c) -o $@ $<

objs_gprof/%.o	: %.c
	$(COMPILE.c) -o $@ $<

#
# object file dependencies
#
objs/cg5Cmap.o objs_debug/cg5Cmap.o objs_gprof/cg5Cmap.o	: cg5Cmap.c \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/di/cmap.h \
	$(INCLUDE)/sh_scr_dev.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_CURSOR.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/fb_ctx.h

objs/cg5CpS.o objs_debug/cg5CpS.o objs_gprof/cg5CpS.o	: cg5CpS.c \
	gpx_misc.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_CURSOR.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/sh_SHAPE.h

objs/cg5CpS.o objs_debug/cg5CpS.o objs_gprof/cg5CpS.o	:= \
CPPFLAGS= -DCOPY_SHAPE=sh_cg5_CPRSsx8pg

objs/cg5Ctx.o objs_debug/cg5Ctx.o objs_gprof/cg5Ctx.o	: cg5Ctx.c \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_draw.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_PATH.h \
	$(INCLUDE)/sh_TRANS.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/sh_LIGHTS.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/di/path.h \
	$(INCLUDE)/di/pt_type.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/trans.h \
	gpx_misc.h

objs/cg5Cursor.o objs_debug/cg5Cursor.o objs_gprof/cg5Cursor.o	: cg5Cursor.c \
	gpx_misc.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_CURSOR.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/sh_scr_dev.h \
	$(INCLUDE)/sh_win_grab.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/sh_SHAPE.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_RAS.h

objs/cg5FlGlS.o objs_debug/cg5FlGlS.o objs_gprof/cg5FlGlS.o	: cg5FlGlS.c \
	gpx_misc.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_glyph.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_SHAPE.h \
	$(INCLUDE)/di/fb_render.h 

objs/cg5FlGlS.o objs_debug/cg5FlGlS.o objs_gprof/cg5FlGlS.o	:= \
CPPFLAGS= -DFILL_GLYPH_SHAPE=sh_cg5_FLGLs___

objs/cg5FlS.o objs_debug/cg5FlS.o objs_gprof/cg5FlS.o	: cg5FlS.c \
	gpx_misc.h \
	$(INCLUDE)/shapes.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/di/fb_render.h

objs/cg5Init.o objs_debug/cg5Init.o objs_gprof/cg5Init.o	: cg5Init.c \
	gpx_misc.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/sh_RAS.h

objs/cg5PiHol.o objs_debug/cg5PiHol.o objs_gprof/cg5PiHol.o	: cg5PiHol.c \
	gpx_misc.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_TRANS.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/sh_PATH.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/di/fb_trans.h \
	$(INCLUDE)/di/pt_uns.h \
	$(INCLUDE)/di/cmap.h \
	$(INCLUDE)/sh_scr_dev.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/sh_CURSOR.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_RAS.h

objs/cg5PiVec.o objs_debug/cg5PiVec.o objs_gprof/cg5PiVec.o	: cg5PiVec.c \
	gpx_misc.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_PATH.h \
	$(INCLUDE)/sh_TRANS.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/path.h \
	$(INCLUDE)/di/fb_trans.h \
	$(INCLUDE)/di/pt_uns.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_RAS.h

objs/cg5PthRas.o objs_debug/cg5PthRas.o objs_gprof/cg5PthRas.o	: cg5PthRas.c

objs/cg5PthRas.o objs_debug/cg5PthRas.o objs_gprof/cg5PthRas.o	:=	\
CPPFLAGS= -DPathRaster=sh_cg5_path_ras

objs/cg5Ras.o objs_debug/cg5Ras.o objs_gprof/cg5Ras.o	: cg5Ras.c \
	gpx_misc.h \
	$(INCLUDE)/sh_win_grab.h \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_PATH.h \
	$(INCLUDE)/sh_CURSOR.h \
	$(INCLUDE)/sh_glyph.h \
	$(INCLUDE)/di/cmap.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/sh_scr_dev.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/fb_ctx.h

objs/cg5Ras.o objs_debug/cg5Ras.o objs_gprof/cg5Ras.o	:= \
CPPFLAGS= -DSTIPPLE_GLYPH_SHAPE=sh_cg5_STGLs___ \
	-DTEXTURE_GLYPH_SHAPE=sh_cg5_TXGLs___	\
	-DFILL_GLYPH_SHAPE=sh_cg5_FLGLs___	\
	-DCOPY_SHAPE=sh_cg5_CPRSsx8pg		\
	-DPathRaster=sh_cg5_path_ras

objs/cg5StGlS.o objs_debug/cg5StGlS.o objs_gprof/cg5StGlS.o:	cg5StGlS.c \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_glyph.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/sh_SHAPE.h \
	$(INCLUDE)/mem/gly_typ.h \
	$(INCLUDE)/mem/gly_mac.h

objs/cg5StGlS.o objs_debug/cg5StGlS.o objs_gprof/cg5StGlS.o:= \
CPPFLAGS= -DSTIPPLE_GLYPH_SHAPE=sh_cg5_STGLs___

objs/cg5TxGlS.o objs_debug/cg5TxGlS.o objs_gprof/cg5TxGlS.o:	cg5TxGlS.c \
	$(INCLUDE)/sh_RAS.h \
	$(INCLUDE)/sh_glyph.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/di/sh_SCR.h \
	$(INCLUDE)/sh_CTX.h \
	$(INCLUDE)/sh_CMAP.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/sh_SHAPE.h \
	$(INCLUDE)/mem/gly_typ.h \
	$(INCLUDE)/mem/gly_mac.h

objs/cg5TxGlS.o objs_debug/cg5TxGlS.o objs_gprof/cg5TxGlS.o:= \
CPPFLAGS= -DTEXTURE_GLYPH_SHAPE=sh_cg5_TXGLs___

objs/cg5Vec.o objs_debug/cg5Vec.o objs_gprof/cg5Vec.o	: cg5Vec.c \
	gpx_misc.h \
	$(INCLUDE)/shapes.h \
	$(INCLUDE)/di/shapes.h \
	$(INCLUDE)/di/fb_ctx.h \
	$(INCLUDE)/di/fb_render.h \
	$(INCLUDE)/mem/vec_typ.h

#
# rules for local include files
#
pathMac.h	: gpx_misc.h $(INCLUDE)/sh_CURSOR.h
	sccs get $@

gpx_misc.h	: $(GPX_INC)/install/gpx.h $(GPX_INC)/install/dev_cg5.h
	sccs get $@

#
# rules for creating object directories
#
subdirs:	FRC
	@ for d in $(SUBDIRS); do	\
		if [ ! -d $$d ]; then	\
			mkdir $$d;	\
			chmod 777 $$d;	\
		fi			\
	done;

FRC:
