#ident @(#)Makefile	1.21 91/11/30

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
# Makefile for SPAM raster and glyph code
#
# -DDEBUG	debugging info
# -DROP_*       Specify raster operation to be performed by Set_Pixel logic. 
# -DBIT_PLANE	Activate per pixel plane enable logic.
#

SOURCEDIR	= ../../../../..
DOT		= ../../

include	../../Makefile.cfg

GETS = 		smc_disp.h smc_plngrps.h smc_spam.h smc_fb_render.h smcVc.h \
		smc_ct.h pathMac.h

DASH_SRC = 	smcDsP32.c smcDsPR32.c smcDsPO32.c smcDsPRO32.c \
		smcDsS32.c smcDsSR32.c smcDsSO32.c smcDsSRO32.c \
		smcDsP8.c smcDsPR8.c smcDsPO8.c smcDsPRO8.c \
		smcDsS8.c smcDsSR8.c smcDsSO8.c smcDsSRO8.c
COPY_SRC = 	smcCpS32.c smcCpS8.c
#GLYPH_SRC =	smcTxGlRD.c smcTxGlRG.c smcTxGlRPD.c smcTxGlRPG.c 
TXGL_SRC =	smcTxGlS32.c smcTxGlS8.c
FLGL_SRC =	smcFlGlS32.c smcFlGlS8.c
FILL_SRC = 	smcFlS32.c smcFlS8.c
TX_SRC = 	smcTxS32.c smcTxS8.c
ST_SRC = 	smcStS32.c smcStS8.c  
SRC = 		smcPat.c smcRas.c smcStGlS.c \
		smcVc.c smcCt.c smcCurs.c mem_code.c blend.c configure.c \
		smcPthRas.c \
		${COPY_SRC} ${DASH_SRC} ${FILL_SRC} ${FLGL_SRC} ${TXGL_SRC} \
		${ST_SRC} ${TX_SRC} 

OBJS = ${SRC:%.c=%.o}

CFLAGS += -I./spamlib -I./spamdev

all:	local.includes ${SMCLIB} 

debug:	local.includes ${SMCLIB_G}

gprof:	local.includes ${SMCLIB_P}

checkinstall: local.includes ${SMCLIB} ${INSTALL_LIB}/${SMCLIB}

installtool: local.includes

install: local.includes ${SMCLIB} 
	@ echo "Installing dd/smc/${SMCLIB} into ${INSTALL_LIB}/${SMCLIB}"
	@ ${INSTALL} ${INSTALLOPT} ${SMCLIB} ${INSTALL_LIB}/${SMCLIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${SMCLIB}

collapseinstall: local.includes ${SMCLIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/smc/*.o...*.a"
	@ ${RM} *.o *.a

lint:	checkinstall

local.includes: ${GETS}

${INSTALL_SMCLIBS}: $${@F}
	@ echo "Installing dd/smc/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${SMCLIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

smcCpS8.o: smcCpS.c
	${COMPILE.c} -DDEPTH=8 -DCOPY_SHAPE=sh_smc_CPs_8   $<

smcCpS32.o: smcCpS.c
	${COMPILE.c} -DDEPTH=32 -DCOPY_SHAPE=sh_smc_CPs_32 $<

smcFlS32.o: smcFlS32.c
	${COMPILE.c} -DDEPTH=32 -DFILL_SHAPE=sh_smc_FLs_32 $<

smcFlS8.o: smcFlS8.c
	${COMPILE.c} -DDEPTH=8 -DFILL_SHAPE=sh_smc_FLs_8 $<

smcTxS32.o: smcTxS.c
	${COMPILE.c} -DDEPTH=32 -DTEXTURE_SHAPE=sh_smc_TXs_32 $<

smcTxS8.o: smcTxS.c
	${COMPILE.c} -DDEPTH=8 -DTEXTURE_SHAPE=sh_smc_TXs_8 $<

smcStS32.o: smcStS.c
	${COMPILE.c} -DDEPTH=32 -DSTIPPLE_SHAPE=sh_smc_STs_32 $<

smcStS8.o: smcStS.c
	${COMPILE.c} -DDEPTH=8 -DSTIPPLE_SHAPE=sh_smc_STs_8 $<

smcFlGlS32.o: smcFlGlS.c
	${COMPILE.c} -DDEPTH=32 -DFILL_GLYPH_SHAPE=sh_smc_FLGLs_32 $<

smcFlGlS8.o: smcFlGlS.c
	${COMPILE.c} -DDEPTH=8 -DFILL_GLYPH_SHAPE=sh_smc_FLGLs_8 $<

smcTxGlS32.o: smcTxGlS.c
	${COMPILE.c} -DDEPTH=32 \
	-DSTIPPLE_GLYPH_SHAPE=sh_smc_STGLs___ \
	-DTEXTURE_GLYPH_SHAPE=sh_smc_TXGLs_32 \
	$<

smcTxGlS8.o: smcTxGlS.c
	${COMPILE.c} -DDEPTH=8 \
	-DSTIPPLE_GLYPH_SHAPE=sh_smc_STGLs___ \
	-DTEXTURE_GLYPH_SHAPE=sh_smc_TXGLs_8 \
	$<

smcStGlS.o: smcStGlS.c
	${COMPILE.c} -DSTIPPLE_GLYPH_SHAPE=sh_smc_STGLs___ $<

smcDsP32.o: smcDsP32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_32 \
	-DDASH_CSETUP=sl_cline_lpatt_32_setup \
	-DDASH_CRENDER=sl_cline_lpatt_32 \
	-DDASH_RENDER=sl_line_lpatt_32 \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_32 \
	$<

smcDsPR32.o: smcDsPR32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_32_rop \
	-DDASH_CSETUP=sl_cline_lpatt_32_rop_setup \
	-DDASH_CRENDER=sl_cline_lpatt_32_rop \
	-DDASH_RENDER=sl_line_lpatt_32_rop \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_32_rop \
	$<

smcDsPO32.o: smcDsPO32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_32_opt \
	-DDASH_CSETUP=sl_cline_lpatt_32_opt_setup \
	-DDASH_CRENDER=sl_cline_lpatt_32_opt \
	-DDASH_RENDER=sl_line_lpatt_32_opt \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_32_opt \
	$<

smcDsPRO32.o: smcDsPRO32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_32_rop_opt \
	-DDASH_CSETUP=sl_cline_lpatt_32_rop_opt_setup \
	-DDASH_CRENDER=sl_cline_lpatt_32_rop_opt \
	-DDASH_RENDER=sl_line_lpatt_32_rop_opt \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_32_rop_opt \
	$<

smcDsS32.o: smcDsS32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_32 \
	-DDASH_CSETUP=sl_cline_lsten_32_setup \
	-DDASH_CRENDER=sl_cline_lsten_32 \
	-DDASH_RENDER=sl_line_lsten_32 \
	-DDASH_SHAPE=sh_smc_L2S_lsten_32 \
	$<

smcDsSR32.o: smcDsSR32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_32_rop \
	-DDASH_CSETUP=sl_cline_lsten_32_rop_setup \
	-DDASH_CRENDER=sl_cline_lsten_32_rop \
	-DDASH_RENDER=sl_line_lsten_32_rop \
	-DDASH_SHAPE=sh_smc_L2S_lsten_32_rop \
	$<

smcDsSO32.o: smcDsSO32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_32_opt \
	-DDASH_CSETUP=sl_cline_lsten_32_opt_setup \
	-DDASH_CRENDER=sl_cline_lsten_32_opt \
	-DDASH_RENDER=sl_line_lsten_32_opt \
	-DDASH_SHAPE=sh_smc_L2S_lsten_32_opt \
	$<

smcDsSRO32.o: smcDsSRO32.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_32_rop_opt \
	-DDASH_CSETUP=sl_cline_lsten_32_rop_opt_setup \
	-DDASH_CRENDER=sl_cline_lsten_32_rop_opt \
	-DDASH_RENDER=sl_line_lsten_32_rop_opt \
	-DDASH_SHAPE=sh_smc_L2S_lsten_32_rop_opt \
 	$<

smcDsP8.o: smcDsP8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_8 \
	-DDASH_CSETUP=sl_cline_lpatt_8_setup \
	-DDASH_CRENDER=sl_cline_lpatt_8 \
	-DDASH_RENDER=sl_line_lpatt_8 \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_8 \
	$<

smcDsPR8.o: smcDsPR8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_8_rop \
	-DDASH_CSETUP=sl_cline_lpatt_8_rop_setup \
	-DDASH_CRENDER=sl_cline_lpatt_8_rop \
	-DDASH_RENDER=sl_line_lpatt_8_rop \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_8_rop \
	$<

smcDsPO8.o: smcDsPO8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_8_opt \
	-DDASH_CSETUP=sl_cline_lpatt_8_opt_setup \
	-DDASH_CRENDER=sl_cline_lpatt_8_opt \
	-DDASH_RENDER=sl_line_lpatt_8_opt \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_8_opt \
	$<

smcDsPRO8.o: smcDsPRO8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lpatt_8_rop_opt \
	-DDASH_CSETUP=sl_cline_lpatt_8_rop_opt_setup \
	-DDASH_CRENDER=sl_cline_lpatt_8_rop_opt \
	-DDASH_RENDER=sl_line_lpatt_8_rop_opt \
	-DDASH_SHAPE=sh_smc_L2S_lpatt_8_rop_opt \
	$<

smcDsS8.o: smcDsS8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_8 \
	-DDASH_CSETUP=sl_cline_lsten_8_setup \
	-DDASH_CRENDER=sl_cline_lsten_8 \
	-DDASH_RENDER=sl_line_lsten_8 \
	-DDASH_SHAPE=sh_smc_L2S_lsten_8 \
	$<

smcDsSR8.o: smcDsSR8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_8_rop \
	-DDASH_CSETUP=sl_cline_lsten_8_rop_setup \
	-DDASH_CRENDER=sl_cline_lsten_8_rop \
	-DDASH_RENDER=sl_line_lsten_8_rop \
	-DDASH_SHAPE=sh_smc_L2S_lsten_8_rop \
	$<

smcDsSO8.o: smcDsSO8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_8_opt \
	-DDASH_CSETUP=sl_cline_lsten_8_opt_setup \
	-DDASH_CRENDER=sl_cline_lsten_8_opt \
	-DDASH_RENDER=sl_line_lsten_8_opt \
	-DDASH_SHAPE=sh_smc_L2S_lsten_8_opt \
	$<

smcDsSRO8.o: smcDsSRO8.c
	${COMPILE.c} \
	-DDASH_RECT=sh_smc_L2R_lsten_8_rop_opt \
	-DDASH_CSETUP=sl_cline_lsten_8_rop_opt_setup \
	-DDASH_CRENDER=sl_cline_lsten_8_rop_opt \
	-DDASH_RENDER=sl_line_lsten_8_rop_opt \
	-DDASH_SHAPE=sh_smc_L2S_lsten_8_rop_opt \
 	$<

# Source files that are just links 

${COPY_SRC}: smcCpS.c
	@ ${RM} $@; ${LN} ${LNOPT} smcCpS.c $@ 
${TX_SRC}: smcTxS.c
	@ ${RM} $@; ${LN} ${LNOPT} smcTxS.c $@
${ST_SRC}: smcStS.c
	@ ${RM} $@; ${LN} ${LNOPT} smcStS.c $@
${FILL_SRC}: smcFlS.c
	@ ${RM} $@; ${LN} ${LNOPT} smcFlS.c $@
${FLGL_SRC}: smcFlGlS.c
	@ ${RM} $@; ${LN} ${LNOPT} smcFlGlS.c $@
${TXGL_SRC}: smcTxGlS.c
	@ ${RM} $@; ${LN} ${LNOPT} smcTxGlS.c $@
${DASH_SRC}: smcDsh.c
	@ ${RM} $@; ${LN} ${LNOPT} smcDsh.c $@

# Make dependency on ../pathRas.o in order to piggy back off its dependencies
smcPthRas.c: pathMac.h ../pathRas.c ../pathRas.o
	@ ${RM} temp.c ; ${LN} ${LNOPT} ../pathRas.c temp.c
	@ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} >smcPthRas.c
	@ ${RM} temp.i temp.c

.KEEP_STATE:
