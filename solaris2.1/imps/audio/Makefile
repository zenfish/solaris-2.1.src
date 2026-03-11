#
# @(#)Makefile	1.6	92/06/30 SMI
#

# Makefile for audio platform tools

BASEDIR		= .
include ${BASEDIR}/Makefile.cfg


TARGETS		= subdirs files sources
TARGETS.install	= instcustmakefile

SUBDIRS		= include \
		  man \
		  $(GUIDESRC) \
		  libAudio \
		  libaudio \
		  audioplay \
		  audiorecord \
		  audioconvert \
		  gaintool \
		  soundtool \
		  radio \
		  sounds

FILES		= README
SOURCES		= Makefile.config

DIR.install.sources	= ${DEST.audio.demo.src}
DIR.install.files	= ${DEST.audio.demo}

include ${BASEDIR}/Makefile.rules
