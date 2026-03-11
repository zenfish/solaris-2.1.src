#ident @(#)Makefile	1.6 91/11/30 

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
# Makefile for recording "device".
#
# -DDEBUG			debugging info
# -DNEWSPLATE			turn on recording

SOURCEDIR = ../../../../..
DOT = ../../

include	../../Makefile.cfg

GETS = compact.h

LINK =

SRC = recRas.c recRecord.c compact.c emit_record.c recImS.c

OBJS = recRas.o recRecord.o compact.o emit_record.o recImS.o

all:	local.includes ${RECLIB}

debug:  local.includes ${RECLIB_G}
 
gprof:  local.includes ${RECLIB_P}
 
checkinstall: local.includes ${RECLIB} ${INSTALL_LIB}/${RECLIB}

installtool: local.includes

install: local.includes ${RECLIB}
	@ echo "Installing dd/rec/${RECLIB} into ${INSTALL_LIB}/${RECLIB}"
	@ ${INSTALL} ${INSTALLOPT} ${RECLIB} ${INSTALL_LIB}/${RECLIB}
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${RECLIB}

collapseinstall: local.includes ${RECLIB}
	@ ${CP} ${OBJS} ${DOT}/tmp

clean:
	@ echo "Cleaning dd/rec/*.o...*.a"
	@ ${RM} *.o *.a
	@ ${RM} ${LINK}

lint:   checkinstall

local.includes: ${GETS}

${INSTALL_RECLIBS}: $${@F}
	@ echo "Installing dd/rec/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@
	@ ${RANLIB} ${RANLIBOPT} $@
 
${RECLIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

.KEEP_STATE:

