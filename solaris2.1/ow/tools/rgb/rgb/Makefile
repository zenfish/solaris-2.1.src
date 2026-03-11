##
#
# Makefile for the MIT X11 rgb program
#
# @(#)Makefile	23.11 91/11/28
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= rgb
DELIVERABLE		= deliverable
TOOL			= tool
SOURCES			= rgb.c
OBJECTS			= ${SOURCES:.c=.o}
DEFINES			= -DNDBM -DOPENWIN
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		=
SYSLIBS			= ${LIBDBM}

INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

FILE			= rgb.txt
INSTALL.file.dir	= ${DEST.lib}

MAKE.install.target	= install_file run.rgb

include ${RULESET.command}

#
#run.rgb: ${TOOL.bin}/${COMMAND}
#	@absoluteToolPath=`cd ${TOOL.bin}; pwd`; \
#		cd ${INSTALL.file.dir}; \
#		$${absoluteToolPath}/rgb rgb < rgb.txt
#	@echo "Created rgb database in" ${INSTALL.file.dir}
# 
#
# This is much simpler ... - JMP
#
run.rgb: ${TOOL.bin}/${COMMAND}
	${TOOL.bin}/${COMMAND} ${INSTALL.file.dir}/rgb < rgb.txt
	@echo "Created rgb database in" ${INSTALL.file.dir}

