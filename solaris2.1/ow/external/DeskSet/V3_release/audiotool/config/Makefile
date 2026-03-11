#
# @(#)Makefile	1.6	91/06/14 SMI
#

# Interesting directories
AUDIO = ..

PANEL = config

# override default target in Makefile.master
all: lib

LIBCSRCS = defaults.c silent_params.c
LIBHDRS = defaults.h silent_params.h

include $(AUDIO)/Makefile.master
include $(AUDIO)/Makefile.panel
