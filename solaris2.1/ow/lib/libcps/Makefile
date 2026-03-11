##
#
# Makefile for the cps (NeWS client interface) library
#
# @(#)Makefile	23.23 92/08/17
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

f.OPT			+= ${reorder.OPT}
LIBRARY			= cps
LIBRARY.tool		= # None
LIBRARY.deliverable	= ${LIBRARY}
TOOL			= # None
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 1
LIBMINORVER		= 1

SOURCES.c		= ctops.c \
			  psio.c \
			  psiofprntf.c \
			  pstoc.c
SOURCES.cps		= opensrvr.cps \
			  psmacros.cps
# The following are from libXau...
AUTH.c			= AuDispose.c \
			  AuFileName.c \
			  AuGetAddr.c \
			  AuRead.c

SOURCES			= ${SOURCES.c} ${SOURCES.cps} ${AUTH.c}
HEADERS			= ${SOURCES.cps:%.cps=%.h} gettext.h

#   Under SunOS 4.x libI18N is static only, so we have to go through
#   some contortions to get it included in libcps to maintain binary
#   compatability with programs linked against the OWv3.0[beta] libraries.
#
OBJECTS.imported	= ${I18NLIBS:-l%=${SOURCEDIR}/lib/lib%/${DIR.targetarch}/lib%.a}
OBJECTS			= ${SOURCES.c:%.c=%.o} ${AUTH.c:%.c=%.o} ${SOURCES.cps:%.cps=%.o}
OBJECTS.shared.imported	= ${OBJECTS.imported}
OBJECTS.shared.sa.imported	= ${OBJECTS.imported}

# The `-n' is an undocumented cps option that prevents cps from emitting
# an include for <NeWS/psmacros.h>.  Since we are using cps to create
# psmacros.h, we certainly don't want to have it try to include itself...
CPSOPTS			= ${CPS_H+C_OPTS} -n
DEFINES			= ${XLIBDEFINES}
INCLUDE			= -I${SOURCEDIR}/include

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

MAKE.install.target	= strings installsource

DERIVEDFILES		= opensrvr.c opensrvr.h psmacros.c psmacros.h *.BAK ${AUTH.c}

include ${RULESET.library}

opensrvr.c opensrvr.h: opensrvr.cps
	${CPS} ${CPSOPTS} -f psfile opensrvr.cps

psmacros.c psmacros.h: psmacros.cps

${AUTH.c}: ../libXau/$$@
	${RM} $@
	cp -p ../libXau/$@ $@

installsource: Makefile.customer ${SOURCES} 
	-[ -d ${DEST.source.cps} ] || mkdir ${DEST.source.cps}
	${TINSTALL} Makefile.customer ${DEST.source.cps}/Makefile
	${TINSTALL} ${SOURCES} ${DEST.source.cps}
	${RM} ${DEST.root}/${DEST.include.base}/Xau
	${LN} X11 ${DEST.root}/${DEST.include.base}/Xau

# Macros for string extraction

MSG_PATH                = ${SOURCEDIR}/locale/templates/LC_MESSAGES
TEXTDOMAIN              = tnt.libcps
MSGUNIQ                 = ${SOURCEDIR}/locale/templates/LC_MESSAGES/msguniq

strings: ${SOURCES} ${HEADERS} ${MSGUNIQ}
	-@echo "Extracting Strings:"
	@${RM} ${MSG_PATH}/${TEXTDOMAIN}.po
	-@for i in ${SOURCES.c} ; do \
	    echo "$$i"; \
	    ${CC} ${DEFINES} ${INCLUDE} -E -C $$i | ${XGETTEXT} -; \
	done; \
	${MSGUNIQ} ${MSG_PATH}/${TEXTDOMAIN}.po > \
		${MSG_PATH}/${TEXTDOMAIN}.po.new; \
	${MV} ${MSG_PATH}/${TEXTDOMAIN}.po.new ${MSG_PATH}/${TEXTDOMAIN}.po 


${OBJECTS.imported}:
	cd ${@D:%/${DIR.targetarch}=%}; make opt
