#
#	"@(#)Makefile 1.9 8/20/92 Copyright 1984 Sun Micro";
#

.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros

OS=SVR4
DBX=-O
ARCH=sun4
LIBS= -lnsl
PROGRAM = prp
INCLUDES= brd_dscp.h $(ONLINEINC)/libonline.h $(INCDIR)/sdrtns.h
SOURCES = prp.c report.c board.c mem.c badpage.c bad_simm.c ecc_syndrome.c

OBJECTS = $(SOURCES:.c=.o)
LINTFILES = $(SOURCES:.c=.ln)
CCFLAGS= -dy $(DBX) -D$(OS) -D$(ARCH) -I$(INCDIR)

.KEEP_STATE:
 
 ##### beginning of dependency lines #####
  
all:    $(PROGRAM)

.c.o:
	set -x
	cc -c $(CCFLAGS) $<

$(PROGRAM):  $(INCLUDES) $(OBJECTS)
	cc -o $@ $(OBJECTS) $(SDLIBS) $(LIBS)

install: all FRC
	set -x
	install $(PROGRAM) ../../bin

clean: FRC
	rm -f $(PROGRAM) $(OBJECTS) $(LINTFILES) core

info: FRC
	sccs info

include ../../include/Makefile.end
