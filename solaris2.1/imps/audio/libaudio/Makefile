# Makefile for C++ Audio Library (libAudio.a) 
#
# @(#)Makefile	1.3	92/09/03 SMI
#

BASEDIR		= ..
include ${BASEDIR}/Makefile.cfg


TARGETS		= library files

LIBRARY		= Audio

LIBCSRCS        = filehdr.c \
		  device_ctl.c \
		  hdr_misc.c \
		  silence.c \
		  g721.c \
		  g723.c \
		  tsm.c \
		  zmalloc.c

LIBCCSRCS	= Audio.cc \
		  AudioHdr.cc \
		  AudioExtent.cc \
		  AudioList.cc \
		  AudioStream.cc \
		  AudioBuffer.cc \
		  AudioUnixfile.cc \
		  AudioFile.cc \
		  AudioPipe.cc \
		  AudioRawPipe.cc \
		  AudioDevice.cc \
		  AudioCopy.cc \
		  AudioLib.cc \
		  AudioDetect.cc \
		  AudioTypePcm.cc \
		  AudioTypeG721.cc \
		  AudioTypeChannel.cc \
		  AudioTypeSampleRate.cc \
		  Fir.cc \
		  Resample.cc \
		  AudioError.cc \
		  AudioDebug.cc \
		  libaudio_c.cc

GENSRCS		= g711.c \
		  cosmult.c \
		  g72x_tables.c

LIBSRCS		= ${LIBCSRCS} ${LIBCCSRCS} ${GENSRCS}

INLINE_HDRS	= Audio_inline.h \
		  AudioStream_inline.h \
		  AudioUnixfile_inline.h

PUB_HDRS	= libaudio.h \
		  audio_errno.h \
		  audio_hdr.h \
		  audio_filehdr.h \
		  audio_encode.h \
		  audio_device.h \
		  audio_types.h \
		  archdep.h \
		  AudioDetect.h \
		  AudioTypes.h \
		  AudioError.h \
		  AudioDebug.h \
		  Audio.h \
		  AudioHdr.h \
		  AudioStream.h \
		  AudioUnixfile.h \
		  AudioFile.h \
		  AudioDevice.h \
		  AudioPipe.h \
		  AudioRawPipe.h \
		  AudioBuffer.h \
		  AudioExtent.h \
		  AudioList.h \
		  AudioTypeConvert.h \
		  AudioTypePcm.h \
		  AudioTypeG721.h \
		  AudioTypeChannel.h \
		  AudioTypeSampleRate.h \
		  Fir.h \
		  Resample.h \
		  AudioLib.h \
		  libaudio_c.h \
		  zmalloc.h

PRIV_HDRS	= libaudio_impl.h \
		  silence_detect.h \
		  tsm.h

#
# These are all the (only) header files that actually get installed
#
FILES		=  archdep.h libaudio.h audio_errno.h audio_hdr.h \
		   audio_filehdr.h audio_device.h audio_encode.h \
		   audio_types.h

LIBHDRS		= ${PUB_HDRS} ${PRIV_HDRS} ${INLINE_HDRS}


LIBOBJS		= ${LIBCSRCS:%.c=%.o} ${GENSRCS:%.c=%.o} ${LIBCCSRCS:%.cc=%.o}

INCLUDE		= ${AUDIOINC}
DEFINES		= 

DIR.install.files = ${DEST.audio.demo.include.multimedia}

include ${BASEDIR}/Makefile.rules

# NOTE: $(OBJDIR) expands to obj-$(ARCH). we don't care about debugged,
# profiled, or optimized variants of these programs.

AGENPROG	= $(OBJDIR)/gen_g711
CGENPROG	= $(OBJDIR)/gen_cosmult
FGENPROG	= $(OBJDIR)/gen_g72x_tables

$(AGENPROG): gen_g711.c
	$(CC) -o $@ ${LDFLAGS} ${INCLUDE} ${CFLAGS} ${DEFS} ${SYSDEFS} \
		  gen_g711.c -lm

g711.c: $(AGENPROG)
	$(AGENPROG) > $@

$(CGENPROG): gen_cosmult.c g711.c
	$(CC) -o $@ ${LDFLAGS} ${INCLUDE} ${CFLAGS} ${DEFS} ${SYSDEFS} \
		  gen_cosmult.c g711.c -lm

cosmult.c: $(CGENPROG)
	$(CGENPROG) > $@

$(FGENPROG): gen_g72x_tables.c
	$(CC) -o $@ ${LDFLAGS} ${INCLUDE} ${CFLAGS} ${DEFS} ${SYSDEFS} \
		  gen_g72x_tables.c -lm

g72x_tables.c: $(FGENPROG)
	$(FGENPROG) > $@
