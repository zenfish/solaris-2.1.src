#ident @(#)Makefile	23.12 92/10/08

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
# Makefile for depth 1 raster and glyph code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic. 
# -DBIT_PLANE	Activate per pixel plane enable logic.
#

SOURCEDIR	= ../../../../..
DOT	= ../../

include	../../Makefile.cfg

GETS =

LINK = m1CpSD.c m1CpSG.c m1StSD.c m1StSG.c m1TxSD.c m1TxSG.c m1PthRas.c

SRC = m1CpSD.c m1CpSG.c m1CpR.c m1StSD.c m1StSG.c \
m1TxSD.c m1TxRS.c m1PthRas.c m1FlGlS.ace m1FlS.c m1m8TxS.c m1m32TxS.c

OBJS = m1CpSD.o m1CpSG.o m1CpR.o m1StSD.o m1StSG.o \
m1TxSD.o m1TxSG.o m1PthRas.o m1FlGlS.o m1FlS.o m1m8TxS.o  m1m32TxS.o 

all:	local.includes ${MEM1LIB} 

debug:	local.includes ${MEM1LIB_G}

gprof:	local.includes ${MEM1LIB_P}

checkinstall: local.includes ${MEM1LIB} ${INSTALL_LIB}/${MEM1LIB}

installtool: local.includes

install: local.includes ${MEM1LIB} 
	@ echo "Installing dd/mem1/${MEM1LIB} into ${INSTALL_LIB}/${MEM1LIB}"
	@ ${INSTALL} ${INSTALLOPT} ${MEM1LIB} ${INSTALL_LIB}/${MEM1LIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${MEM1LIB}

collapseinstall: local.includes ${MEM1LIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/mem1/*.o...*.a"
	@ ${RM} *.o *.a
	@ ${RM} ${LINK}

lint:	checkinstall

local.includes: ${GETS}

${INSTALL_MEM1LIBS}: $${@F}
	@ echo "Installing dd/mem1/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${MEM1LIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@
 
m1CpSD.o: m1CpS.c
	${COMPILE.c} -DROP_DRAW    -DCOPY_SHAPE=sh_mem_CPRS_1_d    m1CpSD.c

m1CpSG.o: m1CpS.c
	${COMPILE.c} -DROP_GENERIC -DCOPY_SHAPE=sh_mem_CPRS_1_g    m1CpSG.c

m1CpR.o: m1CpR.c
	${COMPILE.c} -DROP_DRAW    -DCOPY_SHAPE=sh_mem_CPRS_1      m1CpR.c

m1TxSD.o: m1TxS.c
	${COMPILE.c} -DROP_DRAW    -DTEXTURE_SHAPE=sh_mem_TXRS_1_d m1TxSD.c

m1TxSG.o: m1TxS.c
	${COMPILE.c} -DROP_GENERIC -DTEXTURE_SHAPE=sh_mem_TXRS_1_g m1TxSG.c

m1m8TxS.o: m1m8TxS.c
	${COMPILE.c} -DROP_GENERIC -Dm1_TXRS_from_DEST_DEPTH=m1_TXRS_from_m8 -DDEST_STORE=Unsgn8  m1m8TxS.c

m1m32TxS.o: m1m32TxS.c
	${COMPILE.c} -DROP_GENERIC -Dm1_TXRS_from_DEST_DEPTH=m1_TXRS_from_m32 -DDEST_STORE=Unsgn32 m1m32TxS.c

m1StSD.o: m1StS.c
	${COMPILE.c} -DROP_DRAW    -DSTIPPLE_SHAPE=sh_mem_STRS_1_d m1StSD.c

m1StSG.o: m1StS.c
	${COMPILE.c} -DROP_GENERIC -DSTIPPLE_SHAPE=sh_mem_STRS_1_g m1StSG.c

# Make dependency on ../pathRas.o in order to piggy back off its dependencies
m1PthRas.c: pathMac.h ../pathRas.c ../pathRas.o
	@ ${RM} temp.c; ${LN} ${LNOPT} ../pathRas.c temp.c
	${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} >m1PthRas.c
	@ ${RM} temp.i temp.c

m1FlGlS.c: m1FlGlS.ace ${ACE}

m1CpSD.c: m1CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1CpS.c m1CpSD.c
m1CpSG.c: m1CpS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1CpS.c m1CpSG.c
m1TxSD.c: m1TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1TxS.c m1TxSD.c
m1TxSG.c: m1TxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1TxS.c m1TxSG.c
m1StSD.c: m1StS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1StS.c m1StSD.c
m1StSG.c: m1StS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1StS.c m1StSG.c
m1m8TxS.c: m1altTxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1altTxS.c m1m8TxS.c
m1m32TxS.c: m1altTxS.c
	@ ${RM} $@; ${LN} ${LNOPT} m1altTxS.c m1m32TxS.c

.KEEP_STATE:
