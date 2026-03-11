# @(#)Makefile	1.4 92/02/25 psping SMI
#
#         Copyright (C) 1991  Sun Microsystems, Inc
#                   All rights reserved.
#           Notice of copyright on this source code
#           product does not indicate publication.
# 
# RESTRICTED RIGHTS LEGEND: Use, duplication, or disclosure by 
# the U.S. Government is subject to restrictions as set forth 
# in subparagraph (c)(1)(ii) of the Rights in Technical Data
# and Computer Software Clause at DFARS 252.227-7013 (Oct. 1988) 
# and FAR 52.227-19 (c) (June 1987).
#
# Sun Microsystems, Inc.
# 2550 Garcia Avenue
# Mountain View, California 94043
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND                 = psping
DELIVERABLE             = deliverable
TOOL                    = # None
SOURCES.c               = psping.c
SOURCES.cps             = psping_cps.cps
SOURCES                 = ${SOURCES.c} ${SOURCES.cps}
OBJECTS                 = ${SOURCES.c:.c=.o}
HEADERS                 = ${SOURCES.cps:%.cps=%.h} psping.icon
DEFINES                 = ${XCLIENTDEFINES}
INCLUDE                 = -I${SOURCEDIR}/include
LIBRARIES               = -lxview -lolgx -lX11 ${CPSCLIENTLIBS} ${XCLIENTLIBS}
SYSLIBS			=
DERIVEDFILES		= ${SOURCES.cps:%.cps=%.h}
CPSOPTS			= ${CPS_H_ONLY_OPTS}
MANPAGE                 = psping.6

INSTALL.directory       = ${DEST.demo}
INSTALL.tool.directory  =
INSTALL.manpage.dir     = ${DEST.man6}
MAKE.install.target	= install_man

include ${RULESET.command}
