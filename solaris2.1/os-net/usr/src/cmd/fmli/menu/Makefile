#
#ident	"@(#)Makefile	1.3	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/fmli/menu/Makefile
#
LIBRARY = libmenu.a

OBJECTS = mclose.o mctl.o mcurrent.o mcustom.o mfolder.o mdefault.o \
	mreshape.o stmenu.o

# include library definitions
include ../../../lib/Makefile.lib

# Rename TXTS
TXTS = $(LIBRARY:lib%.a=%.mk)

# inc must be first.
CPPFLAGS = -I../inc $(CPPFLAGS.master)

.KEEP_STATE:

all: $(TXTS) $(LIBS)

install: all
	@echo "$(LIBRARY) is not installed."

# include library targets
include ../../../lib/Makefile.targ
