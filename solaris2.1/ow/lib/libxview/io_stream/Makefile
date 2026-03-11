##
#
# Makefile for the io_stream package of xview
#
# @(#)Makefile	20.11 91/01/22
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBPARENT		= xview
LIBPART			= io_stream
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
SOURCES			= input.c	\
			  output.c	\
			  io.c		\
			  str_strms.c	\
			  file_strms.c	\
			  othr_strms.c
SOURCES.sa		= 
OBJECTS			= ${SOURCES:%.c=%.o}
OBJECTS.sa		= ${SOURCES.sa:%.c=%.o}
HEADERS			= ${HEADERS.public} ${HEADERS.private}
HEADERS.public		= 
HEADERS.private		= io_stream.h
DERIVEDFILES		=

INCLUDE			= -I${SOURCEDIR}/include

MAKE.install.target	= # install_h

INSTALL.headers.dir	= ${DEST.include.xview}

PIC			= ${BIGPIC}

include ${RULESET.libchild}

