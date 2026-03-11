#
# @(#)Makefile	1.6	91/08/16 SMI
#

#
# Makefile for audiotool private copy of libguide.a
#

target: all

AUDIO=../..

include ../../Makefile.master
include ../../Makefile.panel

HDRS = $(SOURCES.h) $(TARGETS.h)

# so clean target will work
PANEL.libs=$(LIBRARY)
PANEL.tsts=foo

SOURCES.c = guide.c gio.c gio_path.c guide_actions.c

SOURCES.h = guide.h gio.h guide_actions.h

SOURCES = $(SOURCES.G) $(SOURCES.h) $(SOURCES.c)

TARGETS.c = $(SOURCES.G:%.G=%_ui.c) $(STUBS.G:%.G=%_stubs.c)

TARGETS.h = $(SOURCES.G:%.G=%_ui.h) $(SOURCES.l:%.l=%.h) $(SOURCES.y:%.y=%.h)

TARGETS.other =	$(SOURCES.G:%.G=%.info)

TARGETS = $(TARGETS.h) $(TARGETS.c)

_OBJECTS = $(SOURCES.c:%.c=%.o) $(TARGETS.c:%.c=%.o)

OBJECTS = $(_OBJECTS:%=$(OBJDIR)/%)

# for Makefile.panel targets
SRCS = $(SOURCES.c) $(TARGETS.c)

$(OBJECTS): $(OBJDIR)

_LIBRARY = libguide.a
LIBRARY = $(OBJDIR)/$(_LIBRARY)

# Make information.

.KEEP_STATE:
.PRECIOUS: $(LIBRARY)

# Standard targets.

all:	 $(SOURCES) $(TARGETS) $(LIBRARY)
objects: $(SOURCES.c) $(TARGETS.c) $(TARGETS.h) $(OBJECTS)
sources: $(SOURCES)
targets: $(SOURCES) $(TARGETS)

$(LIBRARY): $(OBJECTS)
	$(RM) $@
	$(AR) qv $@ $(OBJECTS)
	$(RANLIB) $@
