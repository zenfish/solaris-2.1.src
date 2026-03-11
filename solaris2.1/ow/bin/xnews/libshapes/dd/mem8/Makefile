#ident @(#)Makefile	23.11 91/11/30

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
# Makefile for depth 8 raster and glyph code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic. 
# -DBIT_PLANE	Activate per pixel plane enable logic.
#

SOURCEDIR	= ../../../../..
DOT	= ../../

include	../../Makefile.cfg

LINK = m8CpSPD.c m8CpSPG.c m8CpSD.c m8CpSG.c \
m8StSPD.c m8StSPG.c \
m8TxGlRD.c m8TxGlRG.c m8TxGlRPD.c m8TxGlRPG.c \
m8TxSD.c m8TxSG.c m8TxSPD.c m8TxSPG.c

SRC = m8CpSD.c m8CpSG.c m8CpSPD.c m8CpSPG.c \
m8StSPD.c m8StSPG.c \
m8TxGlRD.c m8TxGlRG.c m8TxGlRPD.c m8TxGlRPG.c \
m8TxSD.c m8TxSG.c m8TxSPD.c m8TxSPG.c \
m8CpR$(TARGET).s m8FlR$(TARGET).s \
m8FlS$(TARGET).c m8VC$(TARGET).s m8Vc$(TARGET).c m8FlGlR$(TARGET).s m8FlGlS.c \
m8FlS.s

OBJS = m8CpSD.o m8CpSG.o m8CpSPD.o m8CpSPG.o \
m8StSPD.o m8StSPG.o \
m8TxGlRD.o m8TxGlRG.o m8TxGlRPD.o m8TxGlRPG.o \
m8TxSD.o m8TxSG.o m8TxSPD.o m8TxSPG.o \
m8CpR$(TARGET).o m8FlR$(TARGET).o \
m8FlS$(TARGET).o m8VC$(TARGET).o m8Vc$(TARGET).o m8FlGlR$(TARGET).o m8FlGlS.o \
m8FlS.o

all:	local.includes ${MEM8LIB} 

debug:	local.includes ${MEM8LIB_G}

gprof:	local.includes ${MEM8LIB_P}

checkinstall: local.includes ${MEM8LIB} ${INSTALL_LIB}/${MEM8LIB}

installtool: local.includes

install: local.includes ${MEM8LIB} 
	@ echo "Installing dd/mem8/${MEM8LIB} into ${INSTALL_LIB}/${MEM8LIB}"
	@ ${INSTALL} ${INSTALLOPT} ${MEM8LIB} ${INSTALL_LIB}/${MEM8LIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${MEM8LIB}

collapseinstall: local.includes ${MEM8LIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/mem8/*.o...*.a"
	@ ${RM} *.o *.a
	@ ${RM} ${LINK}

lint:	checkinstall

local.includes: ${GETS}

${INSTALL_MEM8LIBS}: $${@F}
	@ echo "Installing dd/mem8/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${MEM8LIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

m8CpSD.o: m8CpS.c
	${COMPILE.c} -DROP_DRAW -DCOPY_SHAPE=sh_mem_CPRS_8_d m8CpSD.c

m8CpSG.o: m8CpS.c
	${COMPILE.c} -DROP_GENERIC -DCOPY_SHAPE=sh_mem_CPRS_8_g m8CpSG.c

m8CpSPD.o: m8CpS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DCOPY_SHAPE=sh_mem_CPRS_8pd \
	m8CpSPD.c

m8CpSPG.o: m8CpS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE -DCOPY_SHAPE=sh_mem_CPRS_8pg \
	m8CpSPG.c

m8TxSD.o: m8TxS.c
	${COMPILE.c} -DROP_DRAW -DTEXTURE_SHAPE=sh_mem_TXRS_8_d m8TxSD.c

m8TxSG.o: m8TxS.c
	${COMPILE.c} -DROP_GENERIC -DTEXTURE_SHAPE=sh_mem_TXRS_8_g m8TxSG.c

m8TxSPD.o: m8TxS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DTEXTURE_SHAPE=sh_mem_TXRS_8pd \
	m8TxSPD.c

m8TxSPG.o: m8TxS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE \
	-DTEXTURE_SHAPE=sh_mem_TXRS_8pg m8TxSPG.c

m8StSPD.o: m8StS.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE -DSTIPPLE_SHAPE=sh_mem_STRS_8pd \
	m8StSPD.c

m8StSPG.o: m8StS.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE \
	-DSTIPPLE_SHAPE=sh_mem_STRS_8pg m8StSPG.c

m8TxGlRD.o: m8TxGlR.c
	${COMPILE.c} -DROP_DRAW -DMem_Tex_Glyph_1_8_8=sh_mem_TXGL_188_d \
	m8TxGlRD.c

m8TxGlRG.o: m8TxGlR.c
	${COMPILE.c} -DROP_GENERIC -DMem_Tex_Glyph_1_8_8=sh_mem_TXGL_188_g \
	m8TxGlRG.c

m8TxGlRPD.o: m8TxGlR.c
	${COMPILE.c} -DROP_DRAW -DBIT_PLANE \
	-DMem_Tex_Glyph_1_8_8=sh_mem_TXGL_188pd m8TxGlRPD.c

m8TxGlRPG.o: m8TxGlR.c
	${COMPILE.c} -DROP_GENERIC -DBIT_PLANE \
	-DMem_Tex_Glyph_1_8_8=sh_mem_TXGL_188pg m8TxGlRPG.c

m8CpSD.c: m8CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8CpS.c m8CpSD.c
m8CpSG.c: m8CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8CpS.c m8CpSG.c
m8CpSPD.c: m8CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8CpS.c m8CpSPD.c
m8CpSPG.c: m8CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8CpS.c m8CpSPG.c
m8TxSD.c: m8TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxS.c m8TxSD.c
m8TxSG.c: m8TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxS.c m8TxSG.c
m8TxSPD.c: m8TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxS.c m8TxSPD.c
m8TxSPG.c: m8TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxS.c m8TxSPG.c
m8StSPD.c: m8StS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8StS.c m8StSPD.c
m8StSPG.c: m8StS.c
	@ ${RM} $@; ${LN} ${LNOPT} m8StS.c m8StSPG.c
m8TxGlRD.c: m8TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxGlR.c m8TxGlRD.c
m8TxGlRG.c: m8TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxGlR.c m8TxGlRG.c
m8TxGlRPD.c: m8TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxGlR.c m8TxGlRPD.c
m8TxGlRPG.c: m8TxGlR.c
	@ ${RM} $@; ${LN} ${LNOPT} m8TxGlR.c m8TxGlRPG.c
m8FlGlS.c:  m8FlGlS.ace ${ACE}

m8FlS.o: m8FlS.s
	${CPP} ${CPPFLAGS} < $< | \
		sed "/^!/d" >/tmp/$<
	${CC} ${FRACT_INLINE} ${QOPT} /tmp/$< -c -o $@
	rm -f /tmp/$<

.KEEP_STATE:
