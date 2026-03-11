##
#
# Makefile for npsiSun server include files
#
# @(#)Makefile	1.5 92/01/20
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

HEADERS			= dlutil.h dni.h sungeneric.h sunosi.h \
			  sunevq.h evq_data.h evq_input.h evq_ioctl.h \
			  time.h xnewscopy.h

MAKE.install.target	= install_h
HEADERS.public		= ${HEADERS}
INSTALL.headers.dir	= ${DEST.include.server}

include ${RULESET.include}



