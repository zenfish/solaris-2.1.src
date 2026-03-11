#ident  @(#)Makefile	23.14 91/11/30

#  ----------------------------------------------------------------- 
#         Copyright (C) 1986,1991  Sun Microsystems, Inc
#                     All rights reserved. 
#           Notice of copyright on this source code 
#           product does not indicate publication. 
#  
#                   RESTRICTED RIGHTS LEGEND: 
#  Use, duplication, or disclosure by the Government is subject 
#  to restrictions as set forth in subparagraph (c)(1)(ii) of 
#  the Rights in Technical Data and Computer Software clause at 
#  DFARS 52.227-7013 and in similar clauses in the FAR and NASA 
#  FAR Supplement. 
#  ----------------------------------------------------------------- 

#
# Makefile for multiple/cross depth rendering code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic.
# -DBIT_PLANE	Activate per pixel plane enable logic.
#

SOURCEDIR	= ../../../../..
DOT	= ../../

include	../../Makefile.cfg

GETS =

# memVcS2.c is tuned and tested for SPARC; for now keep using old
# code on other architectures
MEMVECSRC = $(MEMVECSRC$(TARGET))
MEMVECSRC-sun2 = memVcS.ace
MEMVECSRC-sun3 = memVcS.ace
MEMVECSRC-sun4 = memVcS2.c
MEMVECSRC-sun386 = memVcS.ace
MEMVECOBJ1 = $(MEMVECSRC:.ace=.o)
MEMVECOBJ = $(MEMVECOBJ1:.c=.o)

SRC = memHT.c memFlGlS.c memFlS.ace memImS.ace memDspTab.c \
memPtS.ace memStGlS.c memTxGlS.c \
$(MEMVECSRC) memDVcS.ace memCmpS.c

OBJS = memHT.o memFlGlS.o memFlS.o memImS.o memDspTab.o \
memPtS.o memStGlS.o memTxGlS.o \
$(MEMVECOBJ) memDVcS.o memCmpS.o

all:	local.includes ${MEMLIB}

debug:	local.includes ${MEMLIB_G}

gprof:	local.includes ${MEMLIB_P}

checkinstall: local.includes ${MEMLIB} ${INSTALL_LIB}/${MEMLIB}

installtool:

install: local.includes ${MEMLIB}
	@ echo "Installing dd/mem/${MEMLIB} into ${INSTALL_LIB}/${MEMLIB}"
	@ ${INSTALL} ${INSTALLOPT} ${MEMLIB} ${INSTALL_LIB}/${MEMLIB} 
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${MEMLIB}

clean:
	@ echo "Cleaning dd/mem/*.o...*.a"
	@ ${RM} *.o *.a

lint:	checkinstall

collapseinstall: local.includes ${MEMLIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

local.includes: ${GETS}

${INSTALL_MEMLIBS}: $${@F}
	@ echo "Installing dd/mem/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${MEMLIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

memImS.c: memImS.ace

memPtS.o:= COPTS = -O4
memPtS.c: memPtS.ace 

memVcS.c: memVcS.ace 

memDVcS.c: memDVcS.ace 

memFlS.c: memFlS.ace 

memFlGlS.o: memFlGlS.c
	${COMPILE.c} -DFILL_GLYPH_SHAPE=sh_mem_FLGLs___    memFlGlS.c

memTxGlS.o: memTxGlS.c
	${COMPILE.c} -DTEXTURE_GLYPH_SHAPE=sh_mem_TXGLs___ memTxGlS.c

memStGlS.o: memStGlS.c
	${COMPILE.c} -DSTIPPLE_GLYPH_SHAPE=sh_mem_STGLs___ memStGlS.c

memHT.o: memHT.c graytbl.inc

graytbl.inc: ${MKGRAY}
	rm -f graytbl.inc; ${MKGRAY} > graytbl.inc

.KEEP_STATE:
