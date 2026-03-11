# Makefile for the OpenWindows props program
#
# @(#)Makefile	1.25 92/06/12


# Copyright (c) 1990 by Sun Microsystems, Inc.

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = props
DELIVERABLE             = deliverable
TOOL                    = #None
SOURCES                 = props.c		\
			  color_props.c		\
			  color.c		\
			  l10n_props.c		\
			  l10n_read.c
OBJECTS                 = ${SOURCES:.c=.o}
HEADERS                 = props.h		\
			  color.h		\
			  color_props.h		\
			  image.h		\
			  l10n_props.h		\
			  l10n_read.h

INCLUDE			= -I${SOURCEDIR}/include
DEFINES                 = -DSTANDALONE ${XCLIENTDEFINES}
LIBRARIES               = -lxview -lolgx ${LIBS.i18nx} -lXau \
			  ${LIB.mle} ${XCLIENTLIBS} ${INTLLIB}
SYSLIBS                 = #None

HELP                    = props.info

# Macros for string extraction
MSG_PATH                = ${SOURCEDIR}/locale/templates/LC_MESSAGES
TEXTDOMAIN              = props

MAKE.install.target     = install_help strings
INSTALL.help.dir        = ${DEST.help}
INSTALL.directory	= ${DEST.xview}
 
include ${RULESET.command}

strings: ${SOURCES} ${HEADERS} 
	-@echo "Extracting Strings:"
	@${RM} ${MSG_PATH}/${TEXTDOMAIN}.po
	@echo "domain \"${TEXTDOMAIN}\"" >> ${MSG_PATH}/${TEXTDOMAIN}.po
	-@for i in ${SOURCES} ; do					\
	    echo "$$i";							\
	    ${CC} ${DEFINES} ${INCLUDE} -E -C $$i | ${XGETTEXT}		\
		-c STRING_EXTRACTION -d${TEXTDOMAIN} -;			\
	done

