# @(#)Makefile	1.3 2/22/91

# Parameters.

DESTDIR = .

SOURCES.c = pm_atoms.c
SOURCES.h = pm.h pm_atoms.h pm_proto.h

# Derived parameters.

SOURCES = \
	$(SOURCES.h) \
	$(SOURCES.c)

OBJECTS.build = \
	$(SOURCES.c:%.c=${VARIANT.objects}%.o)

LINTLIBS = \
	$(OPENWINHOME)/lib/lint/llib-lX11.ln \
	$(OPENWINHOME)/lib/lint/llib-lxview.ln

# Compiler flags.

debug := CFLAGS += -g -DDEBUG
debug := DEBUGOBJS=/usr/lib/debug/malloc.o
debug := VARIANT.objects = .debug/
debug := VARIANT.program = -debug

optimized	:= CFLAGS += -O2
optimized	:= VARIANT.objects = .optimized/
optimized	:= VARIANT.program =

CPPFLAGS += -I$(OPENWINHOME)/include

ETAGS = /usr/local/gnuemacs/etc/etags

# Standard targets.

all:	optimized debug
optimized debug:	 $$(OBJECTS.build)

lint:
	lint $(CPPFLAGS) $(LINTLIBS) $(SOURCES.c)

tags:
	$(ETAGS) $(SOURCES.c) $(SOURCES.h)

clean:
	rm -r .debug .optimized

.KEEP_STATE:

.INIT:	.debug .optimized $(SOURCES.h)

.debug .optimized:
	test -d $@ || mkdir $@

$${VARIANT.objects}%.o: %.c
	${COMPILE.c} $< -o $@
