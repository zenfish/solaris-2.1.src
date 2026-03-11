#
#	@(#)Makefile 1.9 92/10/01 Copyright(c) Sun Microsystems, Inc.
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
PROGRAM = mptest
INCLUDES= mptest.h mptest_msg.h $(ONLINEINC)/libonline.h\
	$(INCDIR)/sdrtns.h

NETLIB = -lnsl /usr/lib/ld.so.1

LIBS	= -lkvm	
SVR4LIBS = -lelf -lm
#SVR4LIBS = ../../lib/libkvm.a -lelf -lm

SOURCES	= mptest.c mptest_msg.c mputil.c dataio.c cache.c mplock.c shmem.c
OBJECTS	= $(SOURCES:.c=.o) 
LINTFILES = $(SOURCES:.c=.ln)

BSDCFLAGS	= $(DBX) -D`arch` -I$(INCDIR)
SVR4CFLAGS = -dy $(DBX) -D$(OS) -D$(ARCH) -I$(INCDIR)
LDFLAGS	= $(DBX) -L$(ONLINEDIR) -L$(TESTDIR)
LINTFLAGS= -D`arch` -I$(INCDIR)

.KEEP_STATE:

##### beginning of dependency lines #####

all:	$(PROGRAM)

ldstublock.o : ldstublock.s svr4_ldstublock.s
	@if [ $(ARCH) = "sun4" ]; then \
		if [ $(OS) ]; then \
			if [ $(OS) = "SVR4" ]; then \
				as -o ldstublock.o svr4_ldstublock.s; \
			fi \
		else \
			as -Ff0 -o ldstublock.o ldstublock.s; \
		fi \
	fi

.c.o:
	@if [ $(OS) ]; then \
	   set -x; \
	   cc -c $(SVR4CFLAGS) $< ; \
	else \
	   set -x; \
	   cc -c $(BSDCFLAGS) $< ; \
	fi


$(PROGRAM): $(INCLUDES) $(OBJECTS) ldstublock.o
	@if [ $(OS) ] ; then \
	    set -x ; \
	    cc $(LDFLAGS) -o $@ $(OBJECTS) ldstublock.o $(SDLIBS) $(NETLIB) $(SVR4LIBS) ; \
	else \
	    set -x ; \
	    cc $(LDFLAGS) -o $@ $(OBJECTS) ldstublock.o $(SDLIBS) $(LIBS) ; \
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
	rm -f $(PROGRAM) $(OBJECTS) $(LINTFILES) svr4_ldstublock.o ldstublock.o core

lint: $(LINTFILES)
	lint $(LINTFLAGS) $(LINTFILES) $(LIBS)

info: FRC
	sccs info

include ../../include/Makefile.end
