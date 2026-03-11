
# Copyright (c) 1991, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
# Use, duplication, or disclosure by the Government is subject to
# restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
# Technical Data and Computer Software clause at DFARS 52.227-7013 and
# in similar clauses in the FAR and NASA FAR Supplement.
#
#   	 @(#)Makefile	1.4	91/09/09 SMI

# Makefile for libradio.a


SOURCEDIR               = ../../../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY                 = radio
LIBRARY.tool            =
LIBRARY.deliverable     = ${LIBRARY}
TOOL                    =
DELIVERABLE             = deliverable
STATIC                  = static
SHARED                  = shared
LIBMAJORVER             = 1
LIBMINORVER             = 0
SOURCES.c               = netbroadcast.c radio_network.c radio_subr.c \
			  radio_rcfile.c agc.c

SOURCES			= ${SOURCES.c}
OBJECTS                 = ${SOURCES.c:%.c=%.o}
HEADERS                 = netbroadcast.h radio_network.h radio.h audio_agc.h \
			  group.h guide.h

DEFINES                 =
INCLUDE                 = -I../../include -I${SOURCEDIR}/include
DERIVEDFILES            = 

INSTALL.directory       = .
INSTALL.tool.directory  =

include ${RULESET.library}
