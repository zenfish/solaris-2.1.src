#
# @(#)Makefile	1.1	92/06/24 SMI
#

# Makefile for audioplay

BASEDIR		= ..
include ${BASEDIR}/Makefile.cfg

TARGETS		= program

PROGRAM		= audioplay

PROGSRCS	= audioplay.c
PROGHDRS	=

PROGOBJS	= ${PROGSRCS:%.c=%.o}

DEPENDLIBS	= ${AUDIOLIBS}

# XXX - need X11 lib's for this for 4.x
LDLIBS		= ${INTLIBS} -lm

INCLUDE		= ${AUDIOINC}
DEFINES		= ${AUDIODEFS}

DIR.install.program = ${DEST.audio.bin}

include ${BASEDIR}/Makefile.rules
