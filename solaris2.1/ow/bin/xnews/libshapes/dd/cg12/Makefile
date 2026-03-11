#ident @(#)Makefile	1.25 92/10/21 SMI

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
# Makefile for cg12.
#

SOURCEDIR	= ../../../../..
DOT		= ../../

include		../../Makefile.cfg

#Disable these ACCELERATION flags when acceleration is NOT desired.
CFLAGS	+= -DEGRET_ACCELERATION -DEGRET_GLYPH_ACCELERATION 
ARFLAGS	= ruc
GETS	= cg12_disp.h cg12_plngrps.h
SRC	= cg12Ras.c cg12mmap.c cg12Util.c cg12gpsi.c cg12CpS.c		\
	  cg12_16bitCpS.c cg12FlGlS.c cg12_shmem.c
OBJS	= ${SRC:.c=.o}

all:	$(GETS) ${CG12LIB}

debug:  $(GETS) ${CG12LIB_G} 
 
gprof:  $(GETS) ${CG12LIB_P} 
 
checkinstall: $(GETS) ${CG12LIB} 

install: $(GETS) ${CG12LIB}
	@ echo "Installing dd/cg12/${CG12LIB} into ${INSTALL_LIB}/${CG12LIB}"
	@ ${INSTALL} ${INSTALLOPT} ${CG12LIB} ${INSTALL_LIB}/${CG12LIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${CG12LIB}

${INSTALL_CG12LIBS}: $${@F}
	@ echo "Installing dd/cg12/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@

${CG12LIBS}: $$@($(OBJS))
	${RANLIB} $@

cg12_shmem.il: cg12_shmem.IL
	$(CPP) $(CPPFLAGS) cg12_shmem.IL >cg12_shmem.il

$(CG12LIB)(cg12_shmem.o)	\
$(CG12LIB_P)(cg12_shmem.o)	\
$(CG12LIB_G)(cg12_shmem.o): Makefile $(GETS) cg12_shmem.c cg12_shmem.il
	${COMPILE.c} cg12_shmem.c cg12_shmem.il -o cg12_shmem.o
	$(AR) $(ARFLAGS) $@ $%

$(CG12LIB)(%.o) $(CG12LIB_G)(%.o) $(CG12LIB_P)(%.o): Makefile $(GETS) %.c
	${COMPILE.c} ${ACCELERATION_FLAGS} $*.c
	$(AR) $(ARFLAGS) $@ $%

clean:
	@ echo "Cleaning dd/cg12/*.o...*.a..*.il"
	@ ${RM} *.o *.a *.il

lint:   checkinstall

.KEEP_STATE:
