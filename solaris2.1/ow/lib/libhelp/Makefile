
# Copyright (c) 1991, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
# Use, duplication, or disclosure by the Government is subject to
# restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
# Technical Data and Computer Software clause at DFARS 52.227-7013 and
# in similar clauses in the FAR and NASA FAR Supplement.
#
#   	 @(#)Makefile 1.8 92/05/06 SMI

# Makefile for libhelp.a


SOURCEDIR               = ../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY                 = help
LIBRARY.tool            =
LIBRARY.deliverable     = ${LIBRARY}
TOOL                    =
DELIVERABLE             = deliverable
STATIC                  = static
SHARED                  = shared
LIBMAJORVER             = 1
LIBMINORVER             = 0
SOURCES.c               = help_file.c helplib.c
SOURCES.cps             = helplib_cps.cps
SOURCES			= ${SOURCES.c} ${SOURCES.cps}
OBJECTS                 = ${SOURCES.c:%.c=%.o} ${SOURCES.cps:%.cps=%.o}
HEADERS                 = help_file.h ${SOURCES.cps:%.cps=%.h}

CPSOPTS			= ${CPS_H+C_OPTS}
DEFINES                 =
INCLUDE                 = -I${SOURCEDIR}/include
DERIVEDFILES            = ${SOURCES.cps:%.cps=%.h} ${SOURCES.cps:%.cps=%.c}

INSTALL.directory       = ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory  =

MAKE.clobber.target     = clobber_derived
MAKE.install.target	= installsource

clobber_derived:
	${RM} *.BAK

include ${RULESET.library}

installsource: Makefile.customer ${SOURCES} ${HEADERS} 
	-[ -d ${DEST.source.help} ] || mkdir ${DEST.source.help}
	${TINSTALL} ${SOURCES} ${HEADERS} ${DEST.source.help}
	${TINSTALL} Makefile.customer ${DEST.source.help}/Makefile
