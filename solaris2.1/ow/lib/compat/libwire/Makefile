# shared:
#	cc -pic -c $(INCLUDES) $(CFILES)
#	ld -o libwire.so.${SVERSION} $(OBJS)
#	rm $(OBJS)
##
#
# Makefile for the NeWS Wire Service
#
# @(#)Makefile	1.28 92/02/14
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY			= wire
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= # static
SHARED			= shared
LIBMAJORVER		= 1
LIBMINORVER		= 0
SOURCES.cps		= args_cps.cps \
			  connection_cps.cps \
			  synch_cps.cps
SOURCES.c		= connection.c error.c synch.c tag.c token.c util.c \
			  args.c
SOURCES			= ${SOURCES.c} ${SOURCES.cps}
OBJECTS			= ${SOURCES.c:%.c=%.o}
HEADERS			= wire_private.h synch_cps.h connection_cps.h \
			  args_cps.h
CPSOPTS			= ${CPS_H_ONLY_OPTS}
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
DERIVEDFILES		=

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

MAKE.clobber.target	= clobber_derived
#MAKE.install.target	= installsource

clobber_derived:
	${RM} synch_cps.h connection_cps.h *.BAK

include ${RULESET.library}

installsource: Makefile.customer ${SOURCES} ${HEADERS} 
	-[ -d ${DEST.source.wire} ] || mkdir ${DEST.source.wire}
	${TINSTALL} ${SOURCES} ${HEADERS} ${DEST.source.wire}
	${TINSTALL} Makefile.customer ${DEST.source.wire}/Makefile
