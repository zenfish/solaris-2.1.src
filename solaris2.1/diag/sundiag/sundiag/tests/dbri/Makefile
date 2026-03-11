#ident   "@(#)Makefile 1.13 92/10/01 SMI"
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
PROGRAM = audbri
OS=SVR4
#specify "OS=" for 4.x builds

WIN=OL
#specify "WIN=" for sunview test builds

REV=NEW
#specify "REV=" if built for 4.o.X 

ARCH=sun4
#This is for 5.0DR only since 'arch' is not available

OLINCDIR= $(OPENWINHOME)/include
#DATAFILES = audbri_hdli.data audbri_loli.data audbri_sbmic.data music.au
DATAFILES = music.au
INCLUDES= $(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h
LIBS    = -lm

UCBLIB  = /usr/ucblib

SVLIBS  =  -lm      # Sunview
OLLIBS =   -lm 		# Xview
 
SVR4LIBS= -lnsl /usr/lib/libaio.so.1 /opt/SUNWspro/SC2.0/cg89/libm.a 

INCLUDES= audioio.h audbri.h audbri_msg.h audio_filehdr.h audbri_g711.h \
        archdep.h $(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h

SOURCES = audbri.c audbri_globals.c audbri_msg.c  audbri_tests.c \
        audbri_utils.c audbri_fft.c audbri_g711.c audbri_calc.c

DESTDIR =

#specify DBX=-g for dbx version
DBX	=-g

CFLAGS  = $(DBX) -D$(REV) -D`arch` -I$(INCDIR)
SVR4CFLAGS = $(DBX) -D$(ARCH) -D$(OS) -D$(WIN) -I$(INCDIR)
LDFLAGS	= $(DBX)
LINTFLAGS= -D$(REV) -D`arch` -I$(INCDIR)

OBJECTS =$(SOURCES:.c=.o) dft.o
LINTFILES = $(SOURCES:.c=.ln)

.KEEP_STATE:
##### beginning of dependency lines #####

all:    $(DATAFILES) $(INCLUDES) $(PROGRAM)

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

dft.o:  dft.s svr4dft.s
	@if [ $(ARCH) = "sun4" ]; then \
		if [ $(OS) ]; then \
			if [ $(OS) = "SVR4" ]; then \
				as -o dft.o svr4dft.s; \
			fi \
		else \
			as -Ff0 -o dft.o dft.s; \
		fi \
	fi


$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ]; then \
		set -x ;\
		cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS) $(SVR4LIBS) ;\
	elif [ $(WIN) ]; then \
		set -x ; \
		cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS) ;\
	else \
		set -x ; \
		cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS); \
	fi

install: all FRC
	@if [ $(DESTDIR) ]; then \
		set -x; \
		install -s $(PROGRAM) $(DESTDIR); \
		install $(DATAFILES) $(DESTDIR); \
	else \
		set -x; \
		install $(PROGRAM) $(DATAFILES) ../../bin; \
	fi

clean: FRC
	rm -f  $(PROGRAM) $(OBJECTS) $(LINTFILES) core 

$(OBJECTS) : audioio.h audbri.h audbri_msg.h audio_filehdr.h audbri_g711.h \
        archdep.h 

#lint: $(LINTFILES)
#        lint $(LINTFLAGS) $(LINTFILES) $(LIBS)

info: FRC
	sccs info

include ../../include/Makefile.end

