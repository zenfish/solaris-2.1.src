#
# @(#)Makefile	1.1	92/06/24 SMI
#

# Makefile for audioconvert

BASEDIR		= ..
include ${BASEDIR}/Makefile.cfg

TARGETS		= cplusplusprog

CPLUSPLUSPROG	= audioconvert

PROGSRCS	= \
		  convert.cc \
		  file.cc \
		  main.cc \
		  parse.cc

PROGHDRS	= convert.h parse.h

PROGOBJS	= ${PROGSRCS:%.cc=%.o}

DEPENDLIBS	= ${AUDIOLIBS}

LDLIBS		= ${INTLIBS} -lm

INCLUDE		= ${AUDIOINC}
DEFINES		= ${AUDIODEFS}

DIR.install.program = ${DEST.audio.bin}

include ${BASEDIR}/Makefile.rules
