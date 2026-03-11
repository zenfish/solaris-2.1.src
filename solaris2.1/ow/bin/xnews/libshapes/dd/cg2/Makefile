#ident @(#)Makefile	23.8 91/07/07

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
# Makefile for cg2 depth 8 raster & glyph code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic. 
# -DBIT_PLANE	Activate per pixel plane enable logic.
#

SOURCEDIR	= ../../../../..
DOT	= ../../

include	../../Makefile.cfg

GETS = pathMac.h rasRop.h gly_mac.h gly_typ.h ras.h ras_mac.h ras_typ.h

LINK = cg2FlSD.c cg2FlSG.c

SRC = cg2CpS.c cg2FlGlS.ace cg2FlS.c cg2OsR.c cg2PthRas.c \
cg2Ras.c gpRas.c cg2StGlS.c cg2TxGlR.c cg2TxGlS.c cg2TxS.c cg2TxR.c

OBJS = cg2CpS.o cg2FlGlS.o cg2FlSD.o cg2FlSG.o cg2OsR.o cg2PthRas.o \
cg2Ras.o gpRas.o cg2StGlS.o cg2TxGlR.o cg2TxGlS.o cg2TxS.o cg2TxR.o

all:	local.includes ${CG2LIB}

debug:	local.includes ${CG2LIB_G}

gprof:	local.includes ${CG2LIB_P}

installtool: local.includes

checkinstall: local.includes ${CG2LIB} ${INSTALL_LIB}/${CG2LIB}

install: local.includes ${CG2LIB}
	@ echo "Installing dd/cg2 into ${INSTALL_LIB}/${CG2LIB}"
	@ ${INSTALL} ${INSTALLOPT} ${CG2LIB} ${INSTALL_LIB}/${CG2LIB} 
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${CG2LIB}

collapseinstall: local.includes ${CG2LIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/cg2/*.o...*.a"
	@ ${RM} *.o *.a
	@ ${RM} ${LINK}

lint:	checkinstall

local.includes: ${GETS}

${INSTALL_CG2LIBS}: $${@F}
	@ echo "Installing dd/cg2/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${CG2LIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

cg2FlSD.o: cg2FlS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DFILL_SHAPE=sh_cg2_FLRSs8pd \
	cg2FlSD.c

cg2FlSG.o: cg2FlS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE -DFILL_SHAPE=sh_cg2_FLRSs8pg \
	cg2FlSG.c

cg2CpS.o: cg2CpS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE -DCOPY_SHAPE=sh_cg2_CPRS_8pg \
	cg2CpS.c

cg2TxS.o: cg2TxS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE	\
	-DTEXTURE_SHAPE=sh_cg2_TXRSsx8pg	\
	cg2TxS.c

cg2TxR.o: cg2TxR.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE		\
	-DCg2_Tex_Raster_1_8=sh_cg2_TXRS_18pg		\
	-DCg2_Tex_Raster_Opt_1_8=sh_cg2_TXRSo18pg	\
	-DCg2_Tex_Raster_8_8=sh_cg2_TXRS_88pg		\
	cg2TxR.c

cg2OsR.o: cg2OsR.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE	\
	-DCg2_OStpl_Raster_8_8=sh_cg2_OSRS_88pg	\
	cg2OsR.c

cg2FlGlS.c: cg2FlGlS.ace ${ACE}

cg2TxGlS.o: cg2TxGlS.c
	${COMPILE.c} -DTEXTURE_GLYPH_SHAPE=sh_cg2_TXGLs___ cg2TxGlS.c

cg2TxGlR.o: cg2TxGlR.c
	${COMPILE.c} -DBIT_PLANE -DROP_GENERIC	\
	-DCg2_Tex_Glyph_1_8_8=sh_cg2_TXGL_188pg	\
	cg2TxGlR.c

cg2StGlS.o: cg2StGlS.c
	${COMPILE.c} -DSTIPPLE_GLYPH_SHAPE=sh_cg2_STGLs___ cg2StGlS.c

# Make dependency on ../pathRas.o in order to piggy back off its dependencies
cg2PthRas.c: pathMac.h ../pathRas.c ../pathRas.o
	@ ${RM} temp.c ; ${LN} ${LNOPT} ../pathRas.c temp.c
	${CC} ${CFLAGS} ${CPPFLAGS} ${TARGET} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} >cg2PthRas.c
	@ ${RM} temp.i temp.c

cg2FlSD.c: cg2FlS.c
	@ ${RM} $@; ${LN} ${LNOPT} cg2FlS.c cg2FlSD.c
cg2FlSG.c: cg2FlS.c
	@ ${RM} $@; ${LN} ${LNOPT} cg2FlS.c cg2FlSG.c

.KEEP_STATE:
