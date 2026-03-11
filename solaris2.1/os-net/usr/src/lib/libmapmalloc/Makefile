#
#ident	"@(#)Makefile	1.1	91/07/22 SMI"
#
# Copyright (c) 1991, Sun Microsytems, Inc.
#
# lib/libmapmalloc/Makefile`
#

LIBRARY= libmapmalloc.a
VERS= .1

OBJECTS=  \
textmem.o calloc.o mallopt.o valloc.o malloc_debug.o

# libsocket build rules
objs/%.o profs/%.o pics/%.o: inet/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

objs/%.o profs/%.o pics/%.o: socket/%.c
	$(COMPILE.c) -o $@ $<
	$(POST_PROCESS_O)

# include library definitions
include ../Makefile.lib

all:=           TARGET= all
install:=       TARGET= install
clean:=         TARGET= clean
clobber:=       TARGET= clobber
lint:=          TARGET= lint

SRCS=	$(OBJECTS:%.o=%.c)

LIBS += $(DYNLIB)

.KEEP_STATE:

all: $(LIBS)

install: $(LIBS) $(ROOTLIBS) $(ROOTLINKS)

FRC:

# include library targets
include ../Makefile.targ

clean clobber lint: 
