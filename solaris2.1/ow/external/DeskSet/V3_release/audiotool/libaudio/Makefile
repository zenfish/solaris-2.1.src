#
# @(#)Makefile        1.28     92/03/18 SMI
#

all: libaudio demolibaudio

# first read the master Makefile
AUDIO = ..
include $(AUDIO)/Makefile.master

# set the object file directory

SUNOS_DIR=
SVR4_DIR=-svr4
TARG_DIR=$($(TARG_SYS)_DIR)

VARIANT_DIR=

OBJDIR=$(ARCH)$(TARG_DIR)$(VARIANT_DIR)

LIBRARY = $(OBJDIR)/libAudio.a
TESTCSRCS = test_ulaw2linear.c test_dbl2int.c play.c

libaudio: $(LIBRARY)
libAudio: $(LIBRARY)

DEMOLIBRARY=$(OBJDIR)/libaudio.a
demolibaudio: $(DEMOLIBRARY)

$(OBJDIR):; ?mkdir $(OBJDIR)

# override ${INCLUDE} w/something benign so we don't get 
# OW stuff from Makefile.master
INCLUDE =

# need to override rules for C++ because we don't want dependencies on
# XView code here from Makefile.master
DEFS=
CPPFLAGS += -I$(AUDIO)/include $(DEFS)
CC_CPPFLAGS = $(TARG_FLAG) -I$(AUDIO)/include $(DEFS)
COMPILE.cc=$(CCC) $(CCFLAGS) $(CC_CPPFLAGS) -c
CCFLAGS = $(CFLAGS)

# using ANSI compiler
CC = $(ACC)

INLINES = Audio_inline.h AudioStream_inline.h AudioUnixfile_inline.h
LIBIHDRS = libaudio.h audio_errno.h audio_hdr.h audio_filehdr.h \
		audio_device.h archdep.h \
		AudioDetect.h AudioTypes.h AudioError.h AudioDebug.h \
		Audio.h AudioHdr.h AudioStream.h \
		AudioUnixfile.h AudioFile.h AudioDevice.h AudioPipe.h \
		AudioBuffer.h AudioZBuffer.h AudioExtent.h AudioList.h \
		AudioTypeConvert.h AudioTypePcm.h \
		AudioLib.h libaudio_c.h zmalloc.h $(INLINES)
LIBPHDRS = libaudio_impl.h silence_detect.h audio_encode.h tsm.h
REALSRCS = filehdr.c device_ctl.c hdr_misc.c silence.c g721.c g723.c \
		tsm.c zmalloc.c
DERIVEDSRC = g711.c cosmult.c g72x_tables.c
LIBCSRCS = $(REALSRCS) $(DERIVEDSRC)
LIBCCSRCS = Audio.cc AudioHdr.cc AudioExtent.cc AudioList.cc \
		AudioStream.cc AudioBuffer.cc AudioZBuffer.cc \
		AudioUnixfile.cc AudioFile.cc AudioPipe.cc AudioDevice.cc \
		AudioCopy.cc AudioLib.cc \
		AudioDetect.cc \
		AudioTypePcm.cc \
		AudioError.cc AudioDebug.cc \
		libaudio_c.cc

LIBSRCS =	$(LIBCSRCS) $(LIBCCSRCS) $(LIBSSRCS) $(LIBOTHERCSRCS)
LLIBSRCS =	$(LIBCSRCS:.c=.ln) $(LIBOTHERCSRCS:.c=.ln)
LIBHDRS =	$(LIBIHDRS) $(LIBPHDRS)
_LIBOBJS =	$(LIBCSRCS:.c=.o) $(LIBCCSRCS:.cc=.o) $(LIBSSRCS:.s=.o) \
		$(LIBSUBDIROBJS)  $(LIBOTHERCSRCS:.c=.o)
LIBOBJS =	$(_LIBOBJS:%=$(OBJDIR)/%)
$(LIBOBJS):	$(OBJDIR)

# sources that go in to Demo lib only (basically all the C sources
# w/o the time scale modification code).

DEMOSRCS = filehdr.c device_ctl.c hdr_misc.c silence.c g721.c g723.c \
		cosmult.c g711.c g72x_tables.c
_DEMOOBJS = $(DEMOSRCS:.c=.o)
DEMOOBJS = $(_DEMOOBJS:%=$(OBJDIR)/%)

LDLIBS +=	-lm

AGENPROG = gen_g711
CGENPROG = gen_cosmult
FGENPROG = gen_g72x_tables

LIBMANS = audio_intro.3 audio_hdr.3 audio_filehdr.3 audio_misc.3 \
		audio_device.3 audio_convert.3 \
		audio_g711.3 silence_detect.3 g721.3 g723.3 tsm.3

ALL = debug

# DBX = -g
opt	:=	DBX = -O
profile	:=	DBX = -pg -O
debug	:=	DBX = -g
debug	:=	LDFLAGS += -Bstatic
debug	:=	LDLIBS += /usr/lib/debug/malloc.o

.PRECIOUS:	$(LIBRARY) $(LINTLIBRARY)

# Remove old symbol table info - needed for sun386 compat
# $(LIBRARY): $$@($$(LIBOBJS))
#	$(AR) rc $@ $?
#	-@$(AR) d $@ __.SYMDEF ''  > /dev/null 2>&1
#	$(RANLIB) $@
#	$(RM) $?
#
# This fixes the default library rules for the above
# .c.a:
#	$(COMPILE.c) -o $% $<
#
# This fixes the default library rules
# .cc.a:
#	$(COMPILE.cc) -o $% $<

# compile rules for using OBJDIR

$(OBJDIR)/%.o: %.c
	$(COMPILE.c) -o $@ $<
$(OBJDIR)/%.o: %.cc
	$(COMPILE.cc) -o $@ $<

# $(LIBRARY): $(OBJDIR)/$(LIBRARY)

$(LIBRARY): $(LIBOBJS)
	$(RM) $@
	$(AR) qc $@ $(LIBOBJS)
	$(RANLIB) $@

$(DEMOLIBRARY): $(DEMOOBJS)
	$(RM) $@
	$(AR) qc $@ $(DEMOOBJS)
	$(RANLIB) $@

huh:
	@echo $(ALLLIBS) 

# The library contains only the static ulaw<->linear conversion table

$(OBJDIR)/gen_%: gen_%.c
	$(LINK.c) -o $@ $< $(LDLIBS)

g711.c: $(OBJDIR)/$(AGENPROG)
	$(OBJDIR)/$(AGENPROG) > $@

$(OBJDIR)/$(CGENPROG): $(CGENPROG).c g711.c
	$(LINK.c) -o $@ $(CGENPROG).c g711.c $(LDLIBS)

cosmult.c: $(OBJDIR)/$(CGENPROG)
	$(OBJDIR)/$(CGENPROG) > $@

g72x_tables.c: $(OBJDIR)/$(FGENPROG)
	$(OBJDIR)/$(FGENPROG) > $@

includes:: $(LIBHDRS)

# Rules for test programs
test_ulaw2linear: test_ulaw2linear.c
	$(LINK.c) -o $@ $@.c $(LIBRARY) $(LDLIBS)

test_dbl2int: test_dbl2int.c
	$(LINK.c) -o $@ $@.c $(LIBRARY) $(LDLIBS)

test:
	test_ulaw2linear
	test_dbl2int

# Rules for command line programs : play
# huh??
# LDFLAGS += -L.
# LDLIBS += -l$(LIBRARY:lib%.a=%)

# Echo all the names of 'real' source files
files:
	@?echo $(LIBHDRS) $(REALSRCS)

alint::
	-?alint -s -F $(CFLAGS) $(CPPFLAGS) -lm $(LIBCSRCS)

clean::
	$(RM) $(OBJDIR)/$(AGENPROG) $(OBJDIR)/$(CGENPROG)  \
		$(OBJDIR)/$(FGENPROG) $(DERIVEDSRC)
	$(RM) $(LIBRARY) $(OBJDIR)/*.o *.orig *.rej .make.state .nse* core

tags: $(LIBSRCS) $(LIBHDRS)
	etags -b $(LIBSRCS) $(LIBHDRS)

spotless:: clean
	sccs clean

strings::
