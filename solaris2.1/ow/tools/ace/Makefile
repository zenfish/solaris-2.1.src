# Makefile for ACE
#
# @(#)Makefile	23.10 92/06/28

# Copyright (c) 1988 by Sun Microsystems, Inc.

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= ace
DELIVERABLE		= # Not a deliverable
TOOL			= tool
SOURCES			= yylex.c	\
			  gram.c	\
			  allocation.c	\
			  print.c	\
			  match.c	\
			  const.c	\
			  tradeoff.c	\
			  main.c
OBJECTS			= ${SOURCES:.c=.o}
HEADERS			= allocation.h	\
			  const.h	\
			  match.h	\
			  print.h	\
			  tree.h	\
			  yylex.h
DEFINES			=
INCLUDE			= -I${SOURCEDIR}/include
LIBRARIES		=
INSTALL.directory	= ${DEST.bin}
INSTALL.tool.directory	= ${TOOL.bin}

include ${RULESET.command}

manual: ace.ps		# Print the manual
	lpr ace.ps
