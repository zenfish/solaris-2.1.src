#ident @(#)Makefile	23.20 92/01/21 LIBSHAPES SMI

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

SOURCEDIR	= ../../..
CONFIGDIR	= ${SOURCEDIR}/config
DOT	= ./

include ${CONFIGDIR}/Templates/${OWCONFIG}.cfg

all::
include Makefile.cfg

all::			opt
deliverable::		all
tool::
installtool::
optimized::		opt
installoptimized::	opt
installgprof::		gprof
installdebug::		debug
install::		optimized
checkinstall:		install
lint::
lintlib::
clobber:: clean

ushapes ushapesdebug :=	DICONFIG = -DSH_USER -DWINDOWGRABBER
ushapes:		install
ushapesdebug:		debug


populate	:= MAKETARG= populate
depopulate	:= MAKETARG= depopulate
opt		:= MAKETARG= all
debug		:= MAKETARG= debug
gprof		:= MAKETARG= gprof
clean		:= MAKETARG= clean

populate	:: step
depopulate	:: step
opt		:: step
debug		:: step
gprof		:: step
clean		:: step


FRC::

step::	${SRC_DIRS} FRC
	@echo "====["`date`" <${MAKETARG}>]===="
	@for i in . ${SRC_DIRS}; do \
	    ( \
		if [ "x$$i" != "x." ] ; then \
		    cd $$i; \
		    echo "----["`${PWDCMD}`"]----"; \
		    ${MAKE} ${MAKEDEST} ${MAKETARG}; \
		fi \
	    ) \
	 done
	@echo "====["`date`" <done>]===="

populate:: ${SRC} ${INC_SRC} ${GETS}
depopulate::
	@ ${RM} .INIT
	sccs clean

clean:: ${SRC_DIRS}
	@ ${RM} .INIT

Makefile.cfg:
	@ ${SCCSGET} Makefile.cfg

${SRC_DIRS}:
	@-${MKDIR} $@; ${LN} ${LNOPT} `cd SCCS/..;pwd`/$@/SCCS $@/SCCS

${INSTALL_DIRS}:
	@-${MKDIR} $@

.INIT:	include/Makefile
	@( \
	    cd include; \
	    echo "----["`${PWDCMD}`"]----"; \
	    ${MAKE} ${MAKEDEST} all \
	 )
	@ ${TOUCH} .INIT

collapseinstall:
	echo " the collapseinstall target was removed by plocher."
	echo " email me if you still use this."

#collapseinstall: ${SRC_DIRS} ${INSTALL_DIRS}
#	@-${RM} -r tmp
#	@ ${MKDIR} tmp
#	@ for directory in ${SRC_DIRS}; do \
#	 ( echo ">>> $$directory"; \
#	   cd $$directory ; ${MAKE} ${MAKEDEST} collapseinstall ; \
#	   echo "<<< $$directory" ) \
#	done
#	@ ${AR} ${AROPT} tmp/${SHAPESLIB} tmp/*.o
#	@ ${RANLIB} tmp/${SHAPESLIB}
#	@ echo "Installing ${SHAPESLIB} into ${INSTALL_LIB}/${SHAPESLIB}"
#	@ ${INSTALL} ${INSTALLOPT} tmp/${SHAPESLIB} ${INSTALL_LIB}/${SHAPESLIB}
#	@ ${RANLIB} ${RANLIBOPT} ${INSTALL_LIB}/${SHAPESLIB}
#	@ ${RM} -r tmp

