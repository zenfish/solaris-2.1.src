#
#       @(#)Makefile 1.5 92/10/01 Copyright(c) Sun Microsystems, Inc.
#

.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros

OS=SVR4
#specify "OS=" for 4.x bbuilds

ARCH=sun4
# this is for 5.0(SVR4) only since arch is not available on 5.0

DBX=-g
# specify DBX=-g for dbx version

DESTDIR =
PROGRAM = cbrtest
INCLUDES= cbr.h cbr_msg.h cbrio.h cbrreg.h cbrvar.h $(ONLINEINC)/libonline.h $(INCDIR)/sdrtns.h

NETLIB = -lnsl /usr/lib/ld.so.1

LIBS	= -lkvm	
SVR4LIBS = -lelf -lm
#SVR4LIBS = ../../lib/libkvm.a -lelf -lm

SOURCES = cbr.c cbr_msg.c
OBJECTS	= $(SOURCES:.c=.o) 
LINTFILES = $(SOURCES:.c=.ln)

BSDCFLAGS	= $(DBX) -D`arch` -I$(INCDIR)
SVR4CFLAGS = -dy $(DBX) -D$(OS) -D$(ARCH) -I$(INCDIR)
LDFLAGS	= $(DBX) -L$(ONLINEDIR) -L$(TESTDIR)
LINTFLAGS= -D`arch` -I$(INCDIR)

.KEEP_STATE:

##### beginning of dependency lines #####

all:	$(INCLUDES) $(PROGRAM)

.c.o:
	@if [ $(OS) ]; then \
	   set -x; \
	   cc -c $(SVR4CFLAGS) $< ; \
	else \
	   set -x; \
	   cc -c $(BSDCFLAGS) $< ; \
	fi


$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ] ; then \
	    set -x ; \
	    cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(NETLIB) $(SVR4LIBS) ; \
	else \
	    set -x ; \
	    cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS) ; \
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
	lint $(LINTFLAGS) $(LINTFILES) $(LIBS)

info: FRC
	sccs info

include ../../include/Makefile.end
