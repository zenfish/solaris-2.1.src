#
# @(#)Makefile	1.7	91/08/16 SMI
#

#
# Makefile for audiotool's private copy of libguidexv.a
#

AUDIO = ../..

target: all

# so rungxv target will work ...
PANEL=gfm

include ../../Makefile.master
include ../../Makefile.panel

HDRS = $(SOURCES.h) $(TARGETS.h)

# so clean target will work
PANEL.libs=$(LIBRARY)
PANEL.tsts=foo

SOURCES.c = gfm.c gfm_load_dir.c group.c group_data.c gutil.c

SOURCES.G = gfm.G

SOURCES.h = gdd.h gfm.h group.h group_impl.h gutil.h \
	gfm_app.pr gfm_data.pr gfm_folder.pr gfm_dotdot.pr gfm_system.pr \
	gfm_unknown.pr black.pr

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

_LIBRARY = libguidexv.a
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
