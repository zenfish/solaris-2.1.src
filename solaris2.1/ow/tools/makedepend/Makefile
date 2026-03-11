##
#
# Makefile for ACE
#
# @(#)Makefile	23.3 90/07/23
#
##

#
# Copyright (c) 1988 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

include ${SOURCEDIR}/config/Master.cfg

COMMAND			= makedepend
COMMAND.deliverable	=
COMMAND.tool		= ${COMMAND}
SOURCES			= include.c main.c parse.c pr.c cppsetup.c
OBJECTS			= ${SOURCES:.c=.o}
DEFINES			= '-DINCLUDEDIR="/usr/include"'
HEADERS			= def.h
LIBRARIES		=
INSTALL.directory	=
INSTALL.tool.directory	= ${TOOL.bin}

include ${RULESET.command}

 DEFINES = '-DINCLUDEDIR="/usr/include"'

makedepend: $(OBJS)
	$(CC) -o $@ $(OBJS)  $(LDFLAGS)

depend: ${SRCS} ${HDRS}
	$(DEPEND) -s "# DO NOT DELETE" $(CFLAGS) $(SRCS)

# DO NOT DELETE

include.o: def.h
main.o: def.h
parse.o: def.h
pr.o: def.h
cppsetup.o: def.h
