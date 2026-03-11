#ident   "@(#)Makefile 1.4 92/08/17 SMI"

.DEFAULT:
	sccs get -G$@ $@

include ../../include/Makefile.macros

ARCH=sun4
#This is for 5.0DR only since 'arch' is not available

DBX=-g
# specify DBX=-g for dbx version

DESTDIR =
PROGRAM = isdntest
INCLUDES= isdn.h globals.h \
	$(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h
LIBS	= -lm

SOURCES	= main.c ad_test.c ll_test.c rw_test.c hdlc_reader.c tran_reader.c \
	  writer.c util.c globals.c

OBJECTS	= $(SOURCES:.c=.o)
LINTFILES = $(SOURCES:.c=.ln)

CFLAGS	= $(DBX) -D$(ARCH) -I$(INCDIR)
SVR4CFLAGS= $(DBX) -D$(ARCH) -D$(OS) -I$(INCDIR)
LDFLAGS	= $(DBX)
LINTFLAGS= -D$(ARCH) -I$(INCDIR)

NSL = -lnsl     #This is for 5.0DR only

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


all:	$(DATAFILES) $(INCLUDES) $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS) $(NSL);\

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
	rm -f $(PROGRAM) $(OBJECTS) $(LINTFILES) core

lint: $(LINTFILES)
	lint $(LINTFLAGS) $(LINTFILES) $(LIBS)

info: FRC
	sccs info

include ../../include/Makefile.end
