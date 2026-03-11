#
#	@(#)Makefile 1.14 91/06/19 Copyright(c) Sun Microsystems, Inc.
#
#       Makefile for Sundiag newtest test template.
#
.DEFAULT:
	sccs get -G$@ $@

OS=SVR4
# specify OS=SVR4 for svr4 version

include ../../include/Makefile.macros
REV=NEW
# specify "REV=" if built for 4.0.X

DBX=-O
# specify DBX=-g for dbx version

DESTDIR =
PROGRAM = tapetest 
INCDIR	= ../../include
INCLUDES= ./tapetest.h ./tapetest_msg.h $(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h ./xtreg.h
LIBS    = -lnsl

SOURCES	= tapetest.c recon.c tapetest_msg.c
OBJECTS	  = $(SOURCES:.c=.o)
LINTFILES = $(SOURCES:.c=.ln)

CFLAGS	= $(DBX) -D$(REV) -D$(OS) -D`arch` -I$(INCDIR)
LDFLAGS	= $(DBX)
LINTFLAGS= -D$(REV) -I$(INCDIR)

.KEEP_STATE:

##### beginning of dependency lines #####

all:	$(INCLUDES) $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ]; then \
	  set -x; \
	  cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS); \
	else \
	  set -x; \
	  cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS); \
	fi
	
install: all FRC
	@if [ $(DESTDIR) ]; then \
	  set -x; \
	  install -s $(PROGRAM) $(DESTDIR); \
	else \
	  set -x; \
	  install $(PROGRAM) ../../bin; \
	fi
		
clean: FRC
	rm -f $(PROGRAM) $(OBJECTS) $(LINTFILES) core

lint: $(LINTFILES)
	lint $(LINTFLAGS) $(LINTFILES)

info: FRC
	sccs info

include ../../include/Makefile.end
