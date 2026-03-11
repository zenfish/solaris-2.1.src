# Copyright (c) 1990-91, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
# Use, duplication, or disclosure by the Government is subject to
# restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
# Technical Data and Computer Software clause at DFARS 52.227-7013 and
# in similar clauses in the FAR and NASA FAR Supplement.
#
#	@(#)Makefile 1.48 92/07/06

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= jot
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 1
LIBMINORVER		= 1
SOURCES.c		= bytestring.c font.c text.c formatter.c styles.c \
			  view.c input.c color.c span.c undo.c util.c \
			  selection.c search.c print.c style_io.c
SOURCES.cps		= psinter.cps font_cps.cps color_cps.cps sel_cps.cps
SOURCES			= ${SOURCES.c} ${SOURCES.cps}
OBJECTS			= ${SOURCES.cps:%.cps=%.o} ${SOURCES.c:%.c=%.o}
HEADERS			= assert.h input.h style_priv.h jot_private.h \
			  ${SOURCES.cps:%.cps=%.c} libjot.ps

VERSION_DEFINES		=  -DLIBMAJOR=$(LIBMAJORVER) -DLIBMINOR=$(LIBMINORVER)
CPSOPTS			= ${CPS_H+C_OPTS} $(VERSION_DEFINES)
DEFINES			= ${XCLIENTDEFINES} $(VERSION_DEFINES)
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		= ${SOURCES.cps:%.cps=%.c} 

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

MAKE.install.target	= strings installsource
MAKE.clobber.target	= clobber_derived

clobber_derived:
	${RM} *.BAK

include ${RULESET.library}

installsource: Makefile.customer ${SOURCES} ${HEADERS} 
	-[ -d ${DEST.source.jot} ] || mkdir ${DEST.source.jot}
	${TINSTALL} ${SOURCES} ${HEADERS} ${DEST.source.jot}
	${TINSTALL} Makefile.customer ${DEST.source.jot}/Makefile

# Macros for string extraction

MSG_PATH                = ${SOURCEDIR}/locale/templates/LC_MESSAGES
TEXTDOMAIN              = tnt.libjot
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

