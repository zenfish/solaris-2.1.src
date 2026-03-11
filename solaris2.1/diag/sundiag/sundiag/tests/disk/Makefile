#
#	@(#)Makefile 1.12 91/09/30 Copyright(c) Sun Microsystems, Inc.
#

.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros

OS=SVR4
#specify "OS=" for 4.x builds

ARCH=sun4
#This is for 5.0DR only since 'arch' is not available

DBX=-g
# specify DBX=-g for dbx version

DESTDIR =
DISKLIB = libdisk.a
PROGRAM1= fstest
PROGRAM2= rawtest
INCLUDES= fstest.h fstest_msg.h rawtest.h rawtest_msg.h\
		$(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h
LIBS	=

SOURCES1= fstest.c fstest_msg.c 
SOURCES2= rawtest.c rawtest_msg.c
OBJECTS1= $(SOURCES1:.c=.o)
OBJECTS2= $(SOURCES2:.c=.o)
LINTFILES = $(SOURCES1:.c=.ln) $(SOURCES2:.c=.ln)

CFLAGS	= $(DBX) -D`arch` -I$(INCDIR)
SVR4CFLAGS= $(DBX) -D$(ARCH) -D$(OS) -I$(INCDIR)
LDFLAGS	= $(DBX)
LINTFLAGS= -D`arch` -I$(INCDIR)

NSL = -lnsl 	#This is for 5.0DR only

.KEEP_STATE:

##### beginning of dependency lines #####

.c.o:
	@if [ $(OS) ]; then \
	    set -x ; \
	    cc -c $(SVR4CFLAGS) $< ; \
	else \
	    set -x ; \
	    cc -c $(CFLAGS) $< ; \
	fi

all:	$(INCLUDES) $(PROGRAM1) $(PROGRAM2) $(DISKLIB)

$(DISKLIB): rawtest_db.o fstest_db.o
	if [ -f $(DISKLIB) ] ; then rm $(DISKLIB) ; fi
	ar cru $(DISKLIB) rawtest_db.o fstest_db.o
	@if [ $(OS) ] ; then set -x ; \
	else set -x ; ranlib $(DISKLIB); fi


$(PROGRAM1): $(OBJECTS1) $(DISKLIB)
	@if [ $(OS) ]; then \
	    set -x;\
	    cc $(LDFLAGS) -o $@ $(OBJECTS1) -L. -ldisk $(SDLIBS) $(LIBS)  $(NSL);\
	else \
	    set -x;\
	    cc $(LDFLAGS) -o $@ $(OBJECTS1) -L. -ldisk $(SDLIBS) $(LIBS)  ;\
	fi

$(PROGRAM2): $(OBJECTS2) $(DISKLIB)
	@if [ $(OS) ]; then \
	    set -x;\
	    cc $(LDFLAGS) -o $@ $(OBJECTS2) -L. -ldisk $(SDLIBS) $(LIBS)  $(NSL); \
	else \
	    set -x;\
	    cc $(LDFLAGS) -o $@ $(OBJECTS2) -L. -ldisk $(SDLIBS) $(LIBS) ; \
	fi

install: all FRC
	@if [ $(DESTDIR) ]; then \
	  set -x; \
	  install -s $(PROGRAM1) $(PROGRAM2) $(DESTDIR); \
	else \
	  set -x; \
	  install $(PROGRAM1) $(PROGRAM2) ../../bin; \
	fi
		
clean: FRC
	rm -f $(PROGRAM1) $(PROGRAM2) $(OBJECTS1) $(OBJECTS2) \
	$(OBJECTS3) $(LINTFILES) rawtest_db.o fstest_db.o core

lint: $(LINTFILES)
	lint $(LINTFLAGS) $(LINTFILES) $(LIBS)

info: FRC
	sccs info
include ../../include/Makefile.end

