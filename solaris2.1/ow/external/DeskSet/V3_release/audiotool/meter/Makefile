# @(#)Makefile	1.3	91/06/10 SMI

# Interesting directories
AUDIO = ..

LIBAUDIO = $(AUDIO)/libaudio

# PANEL.xvlib = $(OBJDIR)/segment_panel.xv.a
PANEL=meter

# override default target in Makefile.master
all: lib

include $(AUDIO)/Makefile.master
include $(AUDIO)/Makefile.panel

metertest: lib
	$(MAKE) -f Makefile.test

# Compiler flags
CPPFLAGS += -I$(LIBAUDIO)

# Library source files
SOURCE.h = meter.h meter_impl.h
SOURCE.c = meter.c
SOURCE.xv = meter_xv.c

# no guide files, so reset these
INFO.guide=
HDRS.guide=
SRCS.guide=
SRCS.test=
