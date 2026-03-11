#ident @(#)Makefile	24.52 92/04/02

#
# Makefile for the OpenWindows X11/NeWS server
#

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

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

#
#  Let the games begin...
#	Until we find a method of configuring for a OS dependent
#	re-ordering algorithm, this will have to suffice.
#
OPTARCH-sun4-svr4	=sun4-svr4
OPTARCH			=${OPTARCH${TARGET_ARCH}}

SVR4-REORDER		= svr4-reorder
f.OPT                   += ${reorder.OPT}
COMMAND                 = xnews
DELIVERABLE		= deliverable
TOOL            	= 
SOURCES                 = initialize.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = 
DEFINES                 = -DINITX11
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               =-lNeWS \
			 -lX11server \
			 -lX11dix \
			 -lX11server \
			 -lnucleus \
			 -lcps \
			 -lcscript \
			 -lSunOSI \
			 -lShapes \
			 -lShFB \
			 -lShMem \
			 -lShMem1 \
			 -lShMem8 \
			 -lShMem32 \
			 -lShCG2 \
			 -lShCG6 \
			 -lShCG12 \
			 -lShGT \
			 -lShREC \
			 -lShapes \
			 -lpalloc \
			 -ltypesclr \
			 -lType1 \
			 -lstextn \
			 -lcscript \
			 -lCore \
			 -lShFB \
			 -lXau \
			 $(AUDIOHOME:%=%/libaudio.a)

# WARNING: LIBDLS get linked in at the end of LIBRARIES if not compiling
# optimized.  We can possibly have some dependencies introduced by these
# libraries that are not yet resolved or we can get lucky because
# somebody else uses it.  Just keep this in mind when adding a library
# to this field.
LIBDLS =		 -lSunWIN -lSunEVQ -lhalftone -lmitshm

#
# NOTE: make sure that libc is linked in before libsunwindow.  libsunwindow
# overrides all kinds of libc functionality that the server doesn't want
# overridden.
#
SYSLIBS-sun4-svr4	= -lm -lsocket -lnsl -lintl -Bdynamic -ldl
SYSLIBS-		= -lm -lsunwindow -lpixrect
SYSLIBS			= ${SYSLIBS-${OPTARCH}}

INSTALL.directory       = ${DEST.bin}
INSTALL.tool.directory  =
DERIVEDFILES		= date.c

#
#  ... more crud involved with a temporary solution to the
#      re-order config problem.
#
HIDE-sun4-svr4		=HIDE
HIDE-			=
HIDE			=${HIDE-${OPTARCH}}

#${HIDE}MAKE.install.target	= reorder



BUILDPACNMLIST	= ../Reorder/bin/fixnmlist
PACMAN-svr4	= ${TOOL.bin}/pacman-svr4
MAPFILE 	= xnews.order

include ${RULESET.command}

SVR4.gprof	= ${LINK.c} -Y S,${SOURCEDIR}/bin/xnews/xnews/GprofFiles ${f.GPROF} \
	 -o ${COMMAND.gprof} ${OBJECTS.gprof} ${LIBS.link.gprof:sh} ${SYSLIBS} \
	 ${STDSYSLIBS} 


${COMMAND.gprof}:	GPROF.Files

GPROF.Files:	
	@if [ "${TARGET_ARCH}" = "-sun4-svr4" ] ; then \
		(cd GprofFiles; make) ; \
	fi

svr4-reorder: 
	@${ECHO} "Building reordered xnews"
	@( cd ${SOURCEDIR}/bin/xnews/Reorder; make install_tool)
	@${ECHO} "Collecting symbols"
	@nm -p ${DIR.targetarch}/xnews | \
		awk '$$2=="t"||$$2=="T"{print $$0}' | sort +2 > AddrSymb
	@rm -f FileSymb FS
	@for lib in ${LIBS.link.optimized:sh} ; do \
		echo "   $$lib"; \
		nm -p -r $$lib | \
			awk '$$2=="t"||$$2=="T"{print $$3}' > tmpfile ; \
		awk 'BEGIN{FS=":"}{printf "%s(%s):%s\n","'$$lib'",$$1,$$2}' \
			tmpfile >> FS ; \
	done
	@sort FS | uniq > FileSymb
	@${BUILDPACNMLIST} AddrSymb FileSymb
	@${ECHO} "Building order list"
	@( cp pacman.nmlist ../Reorder/Sets; cd ../Reorder/Sets; \
	  ../${PACMAN-svr4} -p pacman.nmlist -c pac.svr4 > pac.log 2>&1 ; \
	  cat A B C D E F G H I J K > xnews.order; \
	)
	@cp ../Reorder/Sets/xnews.order ${MAPFILE}
	@${ECHO} "Linking using mapfile ${MAPFILE}"
	@${CC} ${CFLAGS} ${CPPFLAGS} ${LDFLAGS} -Wl,-M ${MAPFILE} \
		-o ${DIR.targetarch}/xnews \
		${OBJECTS.optimized} \
		${LIBS.link.optimized:sh} \
		${DYNAMIC} ${SYSLIBS} ${STDSYSLIBS}
	@rm -f AddrSymb FileSymb FS tmpfile
	@mcs -d ${COMMAND.optimized}
	@mcs -d ${COMMAND.optimized}

${HIDE}reorder: xnews.o
	@echo "Is stuff in Reorder really installed?"
	(cd ${SOURCEDIR}/bin/xnews/Reorder; make install)
	${TOOL.bin}/doreorder `pwd`/${SOURCEDIR} ${TOOL.bin}
	${BINSTALL} ${SOURCEDIR}/bin/xnews/xnews/Obj-sun4/xnews+ ${INSTALL.directory}/xnews

${HIDE}xnews.o: date.c
	${CC} -c ${CFLAGS} ${f.OPT} ${LDFLAGS} -o ${DIR.targetarch}/date.o

	ld -L/usr/lib -r -o ${DIR.targetarch}/xnews.o ${DIR.targetarch}/date.o \
	${DIR.targetarch}/optimized/initialize.o \
	${LIBS.link.optimized:sh} \
	${SOURCEDIR}/bin/xnews/libm/libm.a

	${RM} ${DIR.targetarch}/date.o

OPTLDFLAGS-sun4-svr4	= -u setenv
OPTLDFLAGS-		=
OPTLDFLAGS		= ${OPTLDFLAGS-${OPTARCH}}
LDFLAGS += ${OPTLDFLAGS} -DDATE="\"xnews server built by `echo $$LOGNAME`@`uname -n` on: `date`\"" date.c

svr4-xnews.o: date.c
	${CC} -c ${CFLAGS} ${f.OPT} ${LDFLAGS} -o ${DIR.targetarch}/date.o

	ld ${OPTLDFLAGS} -L/usr/lib -r -o ${DIR.targetarch}/xnews.o \
	${DIR.targetarch}/date.o \
	${DIR.targetarch}/optimized/initialize.o \
	${LIBS.link.optimized:sh}

	${RM} ${DIR.targetarch}/date.o


# Unload libc.a first so there are no collisions with SaberC  malloc.
# Probably means we don't get the memory range checking - sigh.
saber_obj:
	#unload /lib/libc.a
	#load ${INCLUDE} ${SOURCES}\
	-L/usr/lib \
	${LIBS.link.debug:sh} \
	${SOURCEDIR}/bin/xnews/libm/libm.a \
	${SYSLIBS}
	#ignore io
	#ignore vtalrm
	#ignore pipe
	#setopt sbrk_size 31457280

.INIT:: $${DERIVEDFILES}

