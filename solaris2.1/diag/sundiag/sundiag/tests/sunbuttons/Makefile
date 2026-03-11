#
#	@(#)Makefile 1.10 92/10/01 Copyright(c) Sun Microsystems, Inc.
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
.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros
DBX=-O
# specify DBX=-g for dbx version

OS=SVR4
#specify "OS=" for 4.x builds

WIN=OL
#specify "WIN=" for sunview test builds

ARCH=sun4
#This is for 5.0DR only since 'arch' is not available

ACC=acc
#This is for the ansii C compiler

ONLINEDIR= ../../../lib
ONTESTDIR= ../../lib
ONLINEINC=../../../lib/include

UCBLIBDIR= /usr/ucblib
DESTDIR =
PROGRAM = sunbuttons

INCDIR=   ../../include
OLINCDIR= ${OPENWINHOME}/include
INCLUDES= buttons.h button_icon.h off_off_icon.h off_on_icon.h \
	  on_off_icon.h on_on_icon.h button_mask_icon.h $(INCDIR)/sdrtns.h\
	  $(ONLINEINC)/libonline.h

SVLIBS	= -lsuntool -lsunwindow -lpixrect	# Sunview
4XOLLIBS = -lxview -lX11 -lolgx
SVR4LIBS = -lelf -lnsl -lxview -lX11 -lintl -lolgx
ONLINELIB = $(ONLINEDIR)/libonline.a $(ONTESTDIR)/libtest.a 

SOURCES	= sunbuttons.c 
SOURCES2 = diag.c 
OBJECTS	= $(WIN:%=x_)$(SOURCES:.c=.o) $(WIN:%=x_)$(SOURCES2:.c=.o)
LINTFILES = $(SOURCES:.c=.ln)

CFLAGS	= $(DBX) -D`arch` -D$(WIN) -I$(INCDIR)
SVR4CFLAGS = $(DBX) -D$(ARCH) -D$(OS) -D$(WIN) -DSYSV

LDFLAGS	= $(DBX)
LINTFLAGS= -D`arch` -I$(INCDIR)

.KEEP_STATE:

##### beginning of dependency lines #####

.c.o:
	@if [ $(OS) ]; then \
	    set -x ;\
	    $(ACC) -c $(SVR4CFLAGS) -I$(OLINCDIR) $< ; \
	elif [ $(WIN) ]; then \
	    set -x ; \
	    $(ACC) -c $(CFLAGS) -D$(WIN) -I$(OLINCDIR) $< ; \
	else \
	    set -x ;\
	    cc -c $(CFLAGS) $< ; \
	fi


all:	$(INCLUDES) $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ]; then \
	    set -x ;\
	    $(ACC) $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(SVR4LIBS) ;\
	elif [ $(WIN) ]; then \
	    set -x ; \
	    $(ACC) $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(4XOLLIBS) ;\
	else \
	    set -x ; \
	    cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(SVLIBS); \
	fi

# $(PROGRAM): $(OBJECTS)
#	cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS)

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
