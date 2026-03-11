#ident @(#)Makefile 23.15 91/12/05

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

SOURCEDIR	= ../../../..
DOT	= ../

include ../Makefile.cfg

GETS =

SRC = areaShape.c class.c \
cmap.c colorTable.c conic.c context.c cubic.c cubicflt.c cursor.c pathApply.c \
edgeTab.c ellipse.c error.c frTransc.c ${FRACT} glyph.c \
mpg.c ct.c wid.c mpg_wid.c packRas.c halftn.c \
path.c pathDash.c pathFlat.c pathTrans.c pathUtil.c pathWiden.c \
pattern.c pipeArea.c pipeCurve.c \
pipeHol.c pipeVec.c raster.c rtm.c screen.c shape.c shapeUtil.c \
testband.c transform.c vecShape.c global.c \
flareaShape.c flconic.c flcubic.c flellipse.c flpathWiden.c

OBJS = areaShape.o class.o \
cmap.o colorTable.o conic.o context.o cubic.o cubicflt.o cursor.o pathApply.o \
edgeTab.o ellipse.o error.o frTransc.o fract.o glyph.o \
mpg.o ct.o wid.o mpg_wid.o packRas.o halftn.o \
path.o pathDash.o pathFlat.o pathTrans.o pathUtil.o pathWiden.o \
pattern.o pipeArea.o pipeCurve.o \
pipeHol.o pipeVec.o raster.o rtm.o screen.o shape.o shapeUtil.o \
testband.o transform.o vecShape.o global.o \
flareaShape.o flconic.o flcubic.o flellipse.o flpathWiden.o

all:	local.includes ${DILIB}

debug:	local.includes ${DILIB_G}

gprof:	local.includes ${DILIB_P}

checkinstall: local.includes ${DILIB}

installtool: local.includes

install: local.includes ${DILIB}
	@ echo "Installing di/${DILIB} into ${INSTALL_LIB}/${DILIB}"
	@ ${INSTALL} ${INSTALLOPT} ${DILIB} ${INSTALL_LIB}/${DILIB}"
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${DILIB}

collapseinstall: local.includes ${DILIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

populate: p_populate
depopulate: dep_populate

clean:
	@ echo "Cleaning di/*.o...*.a"
	@ ${RM} *.o *.a

lint:	checkinstall

local.includes: ${GETS}

${INSTALL_DILIBS}: $${@F}
	@ echo "Installing di/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${DILIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

fract.o: ${FRACT}
	${COMPILE.c} ${FRACT} -o fract.o

.KEEP_STATE:
