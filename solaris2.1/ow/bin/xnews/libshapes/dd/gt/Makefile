#ident @(#)Makefile	1.16 92/10/30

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
# Makefile for GT frame buffer Shapes device dependent procedures.
#

SOURCEDIR = ../../../../..
DOT = ../../

include	../../Makefile.cfg

# use indent to make macroized code readable/debugable
INDENT= indent
INDENTOPTS= -st -l60 -i2	#read stdin 60 character lines 2 space tab stops

LINK = 

GETS =	gt.h gtRas.h gt_access.h gtreg.h gtmcb.h \
	gt_lut.h gt_fcs.h ras_mac.h rasRop.h gly_mac.h \
	fbio.h hk_fb_regs.h pathMac.h $(GT_SIM_GETS)


SRC  =	gtRas.c gtMpg.c gtCurs.c gtWid.c gtCt.c \
	gtFlGlS.c gtFlS.c gtCpS.c \
	gtTxS.c gtTxGlS.c gtStGlS.c \
	gt_setup.c gt_lut.c gtVcS.c $(GT_SIM_SRC)
	

OBJS =	gtRas.o gtMpg.o gtCurs.o gtWid.o gtCt.o \
	gtFlGlSI.o gtFlSI.o gtCpSI.o \
	gtTxSI.o gtTxGlS.o gtStGlS.o gtPthRas.o \
	gt_setupI.o gt_lut.o gtVcSI.o $(GT_SIM_OBJS)

#########################	
# Uncomment the following lines to build for the simulator
# GT_FLAGS can be used to pass options to the compiler for GT
# for example -DGT_SIM will build the gt library to use the hawk simulator
#
#CFLAGS += ${GT_FLAGS}
#
#
# To build for the simulator we need to have a hawk simulator source tree
# in a subdirectroy of dd/gt
# To build for the simulator from scratch these header files are required
#GT_SIM_GETS = sim/src/hk_fb_defs.h sim/src/fb_globals.h
#
#GT_SIM_OBJS = gt_sim.o
#GT_SIM_SRC  = gt_sim.c
#########################

all:	local.includes ${GTLIB}

debug:  local.includes ${GTLIB_G} 
 
gprof:  local.includes ${GTLIB_P} 

clean:
	@ echo "Cleaning dd/gt/*.o...*.a"
	@ ${RM} *.o *.a

lint:  

local.includes: ${GETS}
 
${GTLIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

gt_setupI.c: gt_setup.c
	@ ${RM} temp.c; ${LN} ${LNOPT} gt_setup.c temp.c
	@ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${INDENT} ${INDENTOPTS} > gt_setupI.c
	@ ${RM} temp.i temp.c

gtCpSI.o: gtCpSI.c
	${COMPILE.c} -DCOPY_SHAPE=sh_gt_CPRS__pg gtCpSI.c

gtCpSI.c: gtCpS.c
	@ ${RM} temp.c; ${LN} ${LNOPT} gtCpS.c temp.c
	@ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ cat temp.i | ${INDENT} ${INDENTOPTS} | ${SED} -e '/^$$/d' > gtCpSI.c 
	@ ${RM} temp.i temp.c

gtFlSI.o: gtFlSI.c
	${COMPILE.c} -DFILL_SHAPE=sh_gt_FLRSs_pg gtFlSI.c

gtFlSI.c: gtFlS.c
	@ ${RM} temp.c; ${LN} ${LNOPT} gtFlS.c temp.c
	@ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${INDENT} ${INDENTOPTS} > gtFlSI.c
	@ ${RM} temp.i temp.c

gtTxSI.o: gtTxSI.c
	${COMPILE.c} -DTEXTURE_SHAPE=sh_gt_TXRSsx_pg gtTxSI.c

gtTxSI.c: gtTxS.c
	@ ${RM} temp.c; ${LN} ${LNOPT} gtTxS.c temp.c
	@ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	@ cat temp.i | ${INDENT} ${INDENTOPTS} | ${SED} -e '/^$$/d' > gtTxSI.c
	@ ${RM} temp.i temp.c


gtFlGlSI.o: gtFlGlSI.c
	${COMPILE.c} -DFILL_GLYPH_SHAPE=sh_gt_FLGLs___ gtFlGlSI.c

gtFlGlSI.c: gtFlGlS.c
	 @ ${RM} temp.c; ${LN} ${LNOPT} gtFlGlS.c temp.c
	 @ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	 @ cat temp.i | ${INDENT} ${INDENTOPTS} | ${SED} -e '/^$$/d' >gtFlGlSI.c
	 @ ${RM} temp.i temp.c

gtTxGlS.o: gtTxGlS.c
	${COMPILE.c} -DTEXTURE_GLYPH_SHAPE=sh_gt_TXGLs___ gtTxGlS.c

gtStGlS.o: gtStGlS.c
	${COMPILE.c} -DSTIPPLE_GLYPH_SHAPE=sh_gt_STGLs___ gtStGlS.c

# Make dependency on ../pathRas.o in order to piggy back off its dependencies
gtPthRas.c: pathMac.h ../pathRas.c ../pathRas.o
	@ ${RM} temp.c ; ${LN} ${LNOPT} ../pathRas.c temp.c
	@ ${CC} ${CFLAGS} ${CPPFLAGS} ${TARGET} -P temp.c
	@ ${SED} -e '/^$$/d' temp.i | ${CB} ${CBOPTS} >gtPthRas.c
	@ ${RM} temp.i temp.c

gtVcSI.c: gtVcS.c
	 @ ${RM} temp.c; ${LN} ${LNOPT} gtVcS.c temp.c
	 @ ${CC} ${CFLAGS} ${CPPFLAGS} -P temp.c
	 @ cat temp.i | ${INDENT} ${INDENTOPTS} | ${SED} -e '/^$$/d' >gtVcSI.c
	 @ ${RM} temp.i temp.c

.KEEP_STATE:
