#ident @(#)Makefile	23.17 91/11/30 SMI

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
# Makefile for cg6.
#

SOURCEDIR = ../../../../..
DOT = ../../

include	../../Makefile.cfg

GETS = anal_pt.h clipTrans.h ctx.h dac.h fbc.h gly_mac.h \
hwc.h  lg_trans.h pathMac.h ras_mac.h ras.h \
rasRop.h tec.h upd_mac.h  lg_SCR.h lg_SCR.ah

LINK = cg6PthRas.c

SRC = cg6CpS.c cg6FlS.c cg6TxS.c \
cg6FlGlS.c cg6TxGlS.c cg6StGlS.c \
cg6FlArea.c cg6Curve.c cg6Cursor.c \
cg6PthRas.c cg6PthTrns.c \
cg6PiArea.c cg6PiHol.c cg6PiVc.c \
cg6Ras.c cg6Rop.c cg6Trns.c cg6Vc.c cg6Ctx.c cg6Util.c cg6Rache.c

OBJS = cg6CpSI.o cg6FlS.o cg6TxSI.o \
cg6FlGlSI.o cg6TxGlS.o cg6StGlS.o \
cg6FlArea.o cg6Curve.o cg6Cursor.o \
cg6PthRas.o cg6PthTrns.o \
cg6PiArea.o cg6PiHol.o cg6PiVc.o \
cg6Ras.o cg6Rop.o cg6Trns.o cg6Vc.o cg6Ctx.o cg6Util.o cg6Rache.o

all:	local.includes ${CG6LIB}

debug:  local.includes ${CG6LIB_G}
 
gprof:  local.includes ${CG6LIB_P}
 
checkinstall: local.includes ${CG6LIB} ${INSTALL_LIB}/${CG6LIB}

installtool: local.includes

install: local.includes ${CG6LIB}
	@ echo "Installing dd/cg6/${CG6LIB} into ${INSTALL_LIB}/${CG6LIB}"
	@ ${INSTALL} ${INSTALLOPT} ${CG6LIB} ${INSTALL_LIB}/${CG6LIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${CG6LIB}

collapseinstall: local.includes ${CG6LIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/cg6/*.o...*.a"
	@ ${RM} *.o *.a
	@ ${RM} ${LINK}

lint:   checkinstall

local.includes: ${GETS}

${INSTALL_CG6LIBS}: $${@F}
	@ echo "Installing dd/cg6/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@
 
${CG6LIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

cg6FlS.o: cg6FlS.c
	${COMPILE.c} -DCOLOR_SHAPE=sh_cg6_FLRS8pg $*.c

cg6CpSI.o: cg6CpSI.c
	${COMPILE.c} -DCOPY_SHAPE=sh_cg6_CPRS_8pg cg6CpSI.c

cg6CpSI.c: cg6CpS.c
	@ ${RM} temp.c; ${LN} ${LNOPT} cg6CpS.c temp.c
	${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} > cg6CpSI.c
	@ ${RM} temp.i temp.c

cg6TxSI.o: cg6TxSI.c
	${COMPILE.c} -DTEXTURE_SHAPE=sh_cg6_TXRSx8pg cg6TxSI.c

cg6TxSI.c: cg6TxS.c
	@ ${RM} temp.c; ${LN} ${LNOPT} cg6TxS.c temp.c
	${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${INDENT} -npro temp.i cg6TxSI.c
#	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} > cg6TxSI.c
	@ ${RM} temp.i temp.c

cg6FlGlSI.o: cg6FlGlSI.c
	${COMPILE.c} -DFILL_GLYPH_SHAPE=sh_cg6_FLGLs___ cg6FlGlSI.c

cg6FlGlSI.c: cg6FlGlS.c
	@ ${RM} temp.c; ${LN} ${LNOPT} cg6FlGlS.c temp.c
	${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} > cg6FlGlSI.c
	@ ${RM} temp.i temp.c

cg6StGlS.o: cg6StGlS.c
	${COMPILE.c} -DSTIPPLE_GLYPH_SHAPE=sh_cg6_STGLs___ cg6StGlS.c

cg6TxGlS.o: cg6TxGlS.c
	${COMPILE.c} -DTEXTURE_GLYPH_SHAPE=sh_cg6_TXGLs___ cg6TxGlS.c

# Make dependency on ../pathRas.o in order to piggy back off its dependencies
cg6PthRas.c: pathMac.h ../pathRas.c ../pathRas.o
	@ ${RM} temp.c; ${LN} ${LNOPT} ../pathRas.c temp.c
	${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
#	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} > cg6PthRas.c
#	@ ${RM} temp.i temp.c
	@ mv temp.i cg6PthRas.c
	${COMPILE.c} cg6PthRas.c
	@ ${RM} temp.c

.KEEP_STATE:
