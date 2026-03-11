#ident @(#)Makefile	1.12 92/09/18

#
# Makefile for the OpenWindows scripts 
#

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

#####
#
# REMIND - Why is this here? - JMP
#
OPTARCH-sun4-svr4       =sun4-svr4
OPTARCH                 =${OPTARCH${TARGET_ARCH}}
#
#####

SCRIPT			= mkdirhier \
			  objectwatcher \
			  xmkmf \
			  xdpr \
			  openwin \
			  xmakemap 
			  # startx 

INSTALL.script.dir	= ${DEST.bin}

MAKE.install.target	= install_script

include ${RULESET.include}

startx: startx.cpp
	$(RM) $@
	@echo "REMIND: This should be {OPENWINHOME}/lib, right? - JMP"
	${CPP} -DXINITDIR=/usr/lib/X11 < $@.cpp | \
	sed -e '/^#  *[0-9][0-9]*  *.*$$/d' >$@
	chmod 755 $@

