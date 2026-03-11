#ident @(#)Makefile	23.8 91/11/30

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
# Makefile for depth 32 raster and glyph code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic. 
# -DBIT_PLANE	Activate per pixel plane enable logic.
#

SOURCEDIR	= ../../../../..
DOT	= ../../

include	../../Makefile.cfg

GETS =

LINK = m32CpSD.c m32CpSG.c m32CpSPD.c m32CpSPG.c \
m32FlGlRPD.c m32FlGlRPG.c \
m32StSPD.c m32StSPG.c \
m32TxGlRD.c m32TxGlRG.c m32TxGlRPD.c m32TxGlRPG.c \
m32TxSD.c m32TxSG.c m32TxSPD.c m32TxSPG.c

SRC = m32CpSD.c m32CpSG.c m32CpSPD.c m32CpSPG.c \
m32FlGlRPD.c m32FlGlRPG.c \
m32StSPD.c m32StSPG.c \
m32TxGlRD.c m32TxGlRG.c m32TxGlRPD.c m32TxGlRPG.c \
m32TxSD.c m32TxSG.c m32TxSPD.c m32TxSPG.c

OBJS = m32CpSD.o m32CpSG.o m32CpSPD.o m32CpSPG.o \
m32FlGlRPD.o m32FlGlRPG.o \
m32StSPD.o m32StSPG.o \
m32TxGlRD.o m32TxGlRG.o m32TxGlRPD.o m32TxGlRPG.o \
m32TxSD.o m32TxSG.o m32TxSPD.o m32TxSPG.o

all:	local.includes ${MEM32LIB} 

debug:	local.includes ${MEM32LIB_G}

gprof:	local.includes ${MEM32LIB_P}

checkinstall: local.includes ${MEM32LIB} ${INSTALL_LIB}/${MEM32LIB}

installtool: local.includes

install: local.includes ${MEM32LIB} 
	@ echo "Installing dd/mem32/${MEM32LIB} into ${INSTALL_LIB}/${MEM32LIB}"
	@ ${INSTALL} ${INSTALLOPT} ${MEM32LIB} ${INSTALL_LIB}/${MEM32LIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${MEM32LIB}

collapseinstall: local.includes ${MEM32LIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/mem32/*.o...*.a"
	@ ${RM} *.o *.a
	@ ${RM} ${LINK}

lint:	checkinstall

local.includes: ${GETS}

${INSTALL_MEM32LIBS}: $${@F}
	@ echo "Installing dd/mem32/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${MEM32LIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

m32CpSD.o: m32CpS.c
	${COMPILE.c} -DROP_DRAW -DCOPY_SHAPE=sh_mem_CPRS_32_d m32CpSD.c

m32CpSG.o: m32CpS.c
	${COMPILE.c} -DROP_GENERIC -DCOPY_SHAPE=sh_mem_CPRS_32_g m32CpSG.c

m32CpSPD.o: m32CpS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DCOPY_SHAPE=sh_mem_CPRS_32pd \
	m32CpSPD.c

m32CpSPG.o: m32CpS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE -DCOPY_SHAPE=sh_mem_CPRS_32pg \
	m32CpSPG.c

m32TxSD.o: m32TxS.c
	${COMPILE.c} -DROP_DRAW -DTEXTURE_SHAPE=sh_mem_TXRS_32_d m32TxSD.c

m32TxSG.o: m32TxS.c
	${COMPILE.c} -DROP_GENERIC -DTEXTURE_SHAPE=sh_mem_TXRS_32_g m32TxSG.c

m32TxSPD.o: m32TxS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DTEXTURE_SHAPE=sh_mem_TXRS_32pd \
	m32TxSPD.c

m32TxSPG.o: m32TxS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE \
	-DTEXTURE_SHAPE=sh_mem_TXRS_32pg  m32TxSPG.c

m32StSPD.o: m32StS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DSTIPPLE_SHAPE=sh_mem_STRS_32pd \
	m32StSPD.c

m32StSPG.o: m32StS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE \
	-DSTIPPLE_SHAPE=sh_mem_STRS_32pg  m32StSPG.c

m32FlGlRPD.o: m32FlGlR.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE			\
	-DMem_Fill_Glyph_1_32=sh_mem_FLGL_132pd			\
	-DMem_Fill_Glyph_Opt8_1_32=sh_mem_FLGLo8_132pd		\
	-DMem_Fill_Glyph_Opt16_1_32=sh_mem_FLGLo16_132pd	\
	-DMem_Fill_Glyph_Opt32_1_32=sh_mem_FLGLo32_132pd	\
	m32FlGlRPD.c

m32FlGlRPG.o: m32FlGlR.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE			\
	-DMem_Fill_Glyph_1_32=sh_mem_FLGL_132pg			\
	-DMem_Fill_Glyph_Opt8_1_32=sh_mem_FLGLo8_132pg		\
	-DMem_Fill_Glyph_Opt16_1_32=sh_mem_FLGLo16_132pg	\
	-DMem_Fill_Glyph_Opt32_1_32=sh_mem_FLGLo32_132pg	\
	m32FlGlRPG.c

m32TxGlRD.o: m32TxGlR.c
	${COMPILE.c} -DROP_DRAW -DMem_Tex_Glyph_1_32_32=sh_mem_TXGL_13232_d \
	m32TxGlRD.c

m32TxGlRG.o: m32TxGlR.c
	${COMPILE.c} -DROP_GENERIC \
	-DMem_Tex_Glyph_1_32_32=sh_mem_TXGL_13232_g m32TxGlRG.c

m32TxGlRPD.o: m32TxGlR.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE \
	-DMem_Tex_Glyph_1_32_32=sh_mem_TXGL_13232pd m32TxGlRPD.c

m32TxGlRPG.o: m32TxGlR.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE \
	-DMem_Tex_Glyph_1_32_32=sh_mem_TXGL_13232pg m32TxGlRPG.c

m32CpSD.c: m32CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32CpS.c m32CpSD.c
m32CpSG.c: m32CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32CpS.c m32CpSG.c
m32CpSPD.c: m32CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32CpS.c m32CpSPD.c
m32CpSPG.c: m32CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32CpS.c m32CpSPG.c
m32TxSD.c: m32TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxS.c m32TxSD.c
m32TxSG.c: m32TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxS.c m32TxSG.c
m32TxSPD.c: m32TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxS.c m32TxSPD.c
m32TxSPG.c: m32TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxS.c m32TxSPG.c
m32StSPD.c: m32StS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32StS.c m32StSPD.c
m32StSPG.c: m32StS.c
	@ ${RM} $@; ${LN} ${LNOPT} m32StS.c m32StSPG.c
m32FlGlRPD.c: m32FlGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m32FlGlR.c m32FlGlRPD.c
m32FlGlRPG.c: m32FlGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m32FlGlR.c m32FlGlRPG.c
m32TxGlRD.c: m32TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxGlR.c m32TxGlRD.c
m32TxGlRG.c: m32TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxGlR.c m32TxGlRG.c
m32TxGlRPD.c: m32TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxGlR.c m32TxGlRPD.c
m32TxGlRPG.c: m32TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m32TxGlR.c m32TxGlRPG.c

.KEEP_STATE:
