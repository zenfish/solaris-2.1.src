
# Copyright (c) 1991, Sun Microsystems, Inc.  RESTRICTED RIGHTS LEGEND:
# Use, duplication, or disclosure by the Government is subject to
# restrictions as set forth in subparagraph (c)(1)(ii) of the Rights in
# Technical Data and Computer Software clause at DFARS 52.227-7013 and
# in similar clauses in the FAR and NASA FAR Supplement.
#
#   	 @(#)Makefile 1.6 91/03/25 SMI

# Makefile for libhelp.a


SOURCEDIR               = ../../..

include ${SOURCEDIR}/config/Master.cfg

LIBRARY                 = audio
LIBRARY.tool            = ${LIBRARY}
LIBRARY.deliverable     = ${LIBRARY}
TOOL                    = tool
DELIVERABLE             = deliverable
STATIC                  = static
SHARED                  = shared
LIBMAJORVER             = 1
LIBMINORVER             = 0
SOURCES.c               = filehdr.c device_ctl.c hdr_misc.c silence.c g721.c \
			  g721_states.c g721_tables.c ulaw2linear.c cosmult.c \
			  fmultanexp.c fmultwanmant.c quani.c 

SOURCES			= ${SOURCES.c}
OBJECTS                 = ${SOURCES.c:%.c=%.o}
HEADERS                 = Audio.h AudioBuffer.h AudioError.h AudioHdr.h \
			  AudioStream.h AudioStream_inline.h \
			  AudioTypeConvert.h AudioTypes.h AudioUnixfile.h \
			  AudioUnixfile_inline.h Audio_inline.h archdep.h \
			  audio_device.h audio_hdr.h libaudio.h libaudio_c.h \
			  libaudio_impl.h audio_errno.h audio_filehdr.h \
			  silence_detect.h audio_g721.h ulaw2linear.h

DEFINES                 = ${XLIBDEFINES}
INCLUDE                 = -I../include -I${SOURCEDIR}/include
DERIVEDFILES            = 

INSTALL.directory       = 
INSTALL.tool.directory  = ../proto${TARGET_ARCH}

include ${RULESET.library}
