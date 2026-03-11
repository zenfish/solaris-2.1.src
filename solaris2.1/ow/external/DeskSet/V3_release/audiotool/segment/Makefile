# @(#)Makefile	1.10	91/06/02 SMI

# Interesting directories
AUDIO = ..

LIBAUDIO = $(AUDIO)/libaudio

# PANEL.xvlib = $(OBJDIR)/segment_panel.xv.a
PANEL=segment

# override default target in Makefile.master
all: lib

include $(AUDIO)/Makefile.master
include $(AUDIO)/Makefile.panel

# Compiler flags
CPPFLAGS += -I$(LIBAUDIO)

# Library source files
SOURCE.h = segment_canvas.h segment_canvas_impl.h \
		basic_cursor.pr xhair_cursor.pr
SOURCE.c = segment.c
SOURCE.xv = segment_xv.c

# no guide files, so reset these
INFO.guide=
HDRS.guide=
SRCS.guide=
SRCS.test=
