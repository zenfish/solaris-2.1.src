#
#ident	"@(#)Makefile	1.5	92/07/14 SMI"
#
# Copyright (c) 1989 by Sun Microsystems, Inc.
#
# lib/nametoaddr/tcpip/nis
#
LIBRARY= libnis.a
VERS= .1

OBJECTS= tcpip.o tcpip_nis.o local_files.o

# include library definitions
include ../../../Makefile.lib

# set exclusively to avoid libnis.so being built up.
# do not change ordering of includes and DYNLIB
DYNLIB= nis.so$(VERS)
LIBLINKS= nis.so

CPPFLAGS += -DYP
LINTFLAGS=
LDLIBS = -lnsl -lc

LIBS += $(DYNLIB)

.KEEP_STATE:

objs/%.o profs/%.o pics/%.o: ../%.c
	$(COMPILE.c) -o $@ $<

all: $(LIBS)

install: $(ROOTLIBS) $(ROOTLINKS)

# include library targets
include ../../../Makefile.targ
