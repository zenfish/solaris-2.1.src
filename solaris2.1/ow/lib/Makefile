##
#
# Makefile for X11/NeWS Client Libraries
#
# @(#)Makefile 23.43 92/06/01
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
##

SOURCEDIR	= ..

include ${SOURCEDIR}/config/Master.cfg

#
# 	IMPORTANT: compat must be before any lib* directories
#		that have corresponding compat/lib* directories
#

SUBDIRS		=		\
		  compat	\
		  libcps	\
		  libmisc	\
		  libpalloc	\
		  libX11	\
		  libXau	\
		  libXdmcp      \
		  libXext	\
		  libXinput	\
		  libXaw	\
		  libXt		\
		  libXmu	\
		  libXol	\
		  ${I18N_LIBS}	\
		  libwire	\
		  libjot	\
		  libhelp	\
		  ${MOWN_LIBS}	\
		  libpixmem	\
		  app-defaults	\
		  spot_help	\
		  imakeconfig   \
		  libolgx	\
		  libxview	\
		  ${LIBS.sundae}\
		  libxvps	\
		  libdga

include ${RULESET.step}

