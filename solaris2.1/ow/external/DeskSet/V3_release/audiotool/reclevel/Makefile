# @(#)Makefile	1.4	91/06/07

# Interesting directories
AUDIO = ..

PANEL = reclevel

# override default target in Makefile.master
all: lib

LIBCSRCS = agc.c
LIBHDRS = agc.h
LDLIBS=../meter/$(OBJDIR)/meter_panel.xv.a

include $(AUDIO)/Makefile.master
include $(AUDIO)/Makefile.panel

