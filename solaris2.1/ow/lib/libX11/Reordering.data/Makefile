##
#
# Makefile for shared header files
#
# @(#)Makefile	1.4 91/10/17
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR	= ../../..

include ${SOURCEDIR}/config/Master.cfg

SUBDIRS		= data

HEADERS-sun4		= pacscript cvr.awk
HEADERS-sun4-svr4	= pacscript.svr4
HEADERS	= ${HEADERS${TARGET_ARCH}}

include ${RULESET.step}

