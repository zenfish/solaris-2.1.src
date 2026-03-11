#
#       Makefile for Sundiag tests.
#
#       @(#)Makefile 1.21 92/05/20 SMI;
#
#       The makefile covers new environment(sunview & openlool)
#       and OS(SVR4 and BSD(4.x)). Two make flags are introduced
#       WIN and OS. Their default values are:
#               WIN= OL  (openlook)
#               OS = SVR4(5.0DR)
#
#       invoke make as followed :
#
#       ---------------------------------------------------
#             \OS|                        |
#       window \ |   SVR4(5.0DR)          |     4.x
#       ---------+------------------------+----------------
#       sunview  |  make WIN= (error)     | make OS= WIN=
#       ---------+------------------------+----------------
#       openlook |  make (default)        | make OS=
#       ---------------------------------------------------
#
#       note: (1)`make WIN=` tries to make a sunview version of test
#                under 5.0DR. This is an error condition.
#             (2)`make OS= WIN=` will make sunview version of test
#                under 4.x. The target produced is mono.
#             (3)`make` will make openlook version of test for 5.0DR.
#                The target produced is mono.ol
#             (4)`make OS=` will make openlook version of test for 4.x.
#                The target produced is mono.ol.
#

#.SUFFIXES: .ol.o .ol $(SUFFIXES)

.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros
PROGRAM1 = bpptest
PROGRAM2 = lpvitest

OS=SVR4
#specify "OS=" for 4.x builds

WIN=OL
#specify "WIN=" for sunview test builds

ARCH=sun4
#This is for 5.0DR only since 'arch' is not available

OLINCDIR= $(OPENWINHOME)/include
INCLUDES= $(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h
UCBLIB  = /usr/ucblib

#SVLIBS  = -lsuntool -lsunwindow -lpixrect -lm      # Sunview
#OLLIBS = -L$(OPENWINHOME)/lib -lpixrect -sun4 -lx11 -lm -lcps# Xview
#SVR4LIBS= $(UCBLIB)/librpcsoc.so  -lx11 -lnsl /usr/lib/ld.so.1
 
SVLIBS  = -lpixrect -lm        #Sunview
OLLIBS =  -lm 		 	#Xview
SVR4LIBS= -lnsl
 

INCLUDES= zebra.h zebra_msg.h bpp_io.h lpviio.h\
                $(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h

SOURCES1 = bpp.c zebra_msg.c
SOURCES2 = lpvi.c zebra_msg.c

DESTDIR =

#specify DBX=-g for dbx version
DBX	=-g

CFLAGS	= $(DBX) -I$(INCDIR) 
SVR4CFLAGS = $(DBX) -D$(ARCH) -D$(OS) -D$(WIN) -I$(INCDIR)
LDFLAGS	= $(DBX)
LINTFLAGS= -I$(INCDIR)

OBJECTS1 =$(SOURCES1:.c=.o)
OBJECTS2 =$(SOURCES2:.c=.o)
LINTFILES = $(SOURCES1:.c=.ln) $(SOURCES2:.c=.ln)

IMAGE1= 57fonts.300
IMAGE2= 57fonts.400
RAS_IMAGES= $(IMAGE1) $(IMAGE2)

.KEEP_STATE:
##### beginning of dependency lines #####

.c.o:
	@if [ $(OS) ]; then \
	set -x ;\
		cc -c $(SVR4CFLAGS) -I$(OLINCDIR) $< ; \
	elif [ $(WIN) ]; then \
		set -x ; \
		cc -c $(CFLAGS) -D$(WIN) -I$(OLINCDIR) $< ; \
	else \
		set -x ;\
		cc -c $(CFLAGS) $< ; \
	fi

all: $(INCLUDES) $(PROGRAM1) $(PROGRAM2)

$(PROGRAM1): $(OBJECTS1)
	@if [ $(OS) ]; then \
		set -x ;\
		cc $(LDFLAGS) -o $@ $(OBJECTS1) $(SDLIBS) $(OLLIBS) $(SVR4LIBS) ;\
	elif [ $(WIN) ]; then \
		set -x ; \
		cc $(LDFLAGS) -o $@ $(OBJECTS1) $(SDLIBS) $(OLLIBS) ;\
	else \
		set -x ; \
		cc $(LDFLAGS) -o $@ $(OBJECTS1) $(SDLIBS) $(SVLIBS); \
	fi

$(PROGRAM2): $(OBJECTS2)
	@if [ $(OS) ]; then \
		set -x ;\
		cc $(LDFLAGS) -o $@ $(OBJECTS2) $(SDLIBS) $(OLLIBS) $(SVR4LIBS) ;\
	elif [ $(WIN) ]; then \
		set -x ; \
		cc $(LDFLAGS) -o $@ $(OBJECTS2) $(SDLIBS) $(OLLIBS) ;\
	else \
		set -x ; \
		cc $(LDFLAGS) -o $@ $(OBJECTS2) $(SDLIBS) $(SVLIBS); \
	fi

install: all $(RAS_IMAGES) FRC
	@if [ $(DESTDIR) ]; then \
		set -x; \
		install -s $(PROGRAM1) $(PROGRAM2) $(DESTDIR); \
		install $(RAS_IMAGES) $(DESTDIR); \
	else \
		set -x; \
		install $(PROGRAM1) $(PROGRAM2) $(RAS_IMAGES) ../../bin; \
	fi

clean: FRC
	rm -f  $(PROGRAM1) $(PROGRAM2) $(OBJECTS1) $(OBJECTS2) $(LINTFILES) core 

$(OBJECTS) : zebra.h zebra_msg.h bpp_io.h lpviio.h

lint: $(LINTFILES)
	lint $(LINTFLAGS) $(LINTFILES) $(LIBS)

info: FRC
	sccs info
include ../../include/Makefile.end

