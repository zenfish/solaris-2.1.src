#ident @(#)Makefile 23.13 92/05/07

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

GETS = pathMac.h

SRC = init.c pathRas.c bw2Ras.c cg4Ras.c cg8Ras.c  \
m1Ras.c m1Cmap.c m8Ras.c m8Cmap.c m32Ras.c m32Cmap.c \
scrRas.c winGrab.c cmapInit.c cmapGrab.c ctrlRas.c \
dbufGrab.c

OBJS = ${SRC:.c=.o}

CFLAGS += -DUSE_DYNAMIC_LOADING

all:	local.includes ${DDLIB}
	@ echo "Building dd"
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory; ${MAKE} ${MAKEDEST} all; \
	   echo "<<< from dd/$$directory" ) \
	done

populate: local.includes
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory ; ${MAKE} p_populate ; \
	   echo "<<< dd/$$directory" ) \
	done

depopulate: local.includes
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory ; ${MAKE} dep_populate ; \
	   echo "<<< dd/$$directory" ) \
	done

debug: local.includes ${DDLIB_G}
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory ; ${MAKE} ${MAKEDEST} debug ; \
	   echo "<<< dd/$$directory" ) \
	done

gprof: local.includes ${DDLIB_P}
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory ; ${MAKE} ${MAKEDEST} gprof ; \
	   echo "<<< dd/$$directory" ) \
	done

checkinstall: local.includes ${DDLIB}
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory; ${MAKE} ${MAKEDEST} checkinstall; \
	   echo "<<< dd/$$directory" ) \
	done

installtool: local.includes

install: local.includes ${DDLIB}
	@ echo "Installing dd into ${INSTALL_LIB}/${DDLIB}"
	@ ${INSTALL} ${INSTALLOPT} ${DDLIB} ${INSTALL_LIB}/${DDLIB} 
	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${DDLIB}
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory; ${MAKE} ${MAKEDEST} install; \
	   echo "<<< dd/$$directory" ) \
	done

clean:
	@ echo "Cleaning dd/*.o..*.a"
	@ ${RM} *.o *.a
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory; ${MAKE} clean; \
	   echo "<<< dd/$$directory" ) \
	done

lint: local.includes ${DDLIB} ${INSTALL_LIB}/${DDLIB}
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory ; ${MAKE} ${MAKEDEST} lint ; \
	   echo "<<< dd/$$directory" ) \
	done

collapseinstall: local.includes ${DDLIB}
	@ ${CP} ${OBJS} ${DOT}/tmp
	@ for directory in ${DD_DIRS}; do \
	 ( echo ">>> dd/$$directory"; \
	   cd $$directory; ${MAKE} ${MAKEDEST} collapseinstall; \
	   echo "<<< dd/$$directory" ) \
	done

local.includes: ${GETS}

${INSTALL_DDLIBS}: $${@F}
	@ echo "Installing dd/${@F} into $@"
	@ ${INSTALL} ${INSTALLOPT} ${@F} $@ 
	@ ${RANLIB} ${RANLIBOPT} $@

${DDLIBS}: ${OBJS}
	@ ${RM} $@
	@ ${AR} ${AROPT} $@ ${OBJS}
	@ ${RANLIB} $@

.KEEP_STATE:
