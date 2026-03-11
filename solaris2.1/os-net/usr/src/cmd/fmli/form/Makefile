#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#
# cmd/fmli/form/Makefile
#
LIBRARY = libform.a

OBJECTS = fcheck.o fclose.o fctl.o fcurrent.o fcustom.o fdefault.o \
	frefresh.o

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
