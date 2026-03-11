#	Makefile for sunlink.
#
#	@(#)Makefile 1.19 92/10/01 SMI;
#

.DEFAULT:
	sccs get -G$@ $@
	
include ../../include/Makefile.macros

#
# Define the SunOS release number, default is 4.0.  If you want to build the
# program under a different OS release redefine this macro or do it on the
# command line.  ie. specify "OS=" if built for 3.x
#
#OS=_4.0
#disable this since it will be used for 5.0 merge 10/11/90
#

OS=SVR4

PROGRAM=	sunlink
DESTDIR=
INCLUDES = syncmode.h syncstat.h hsparam.h dltest.h $(INCDIR)/sdrtns.h\
	$(ONLINEINC)/libonline.h
LIBS    = -lnsl -lelf 

SOURCES = sunlink.c dlprims.c common.c
OBJECTS = $(SOURCES:.c=.o)
LINTFILES = $(SOURCES:.c=.ln)

DBX=-O
# specify DBX=-g for dbx version

CFLAGS= $(DBX) -D$(OS) -I${INCDIR} -D`arch`
LDFLAGS = $(DBX)
LINTFLAGS= -D$(OS) -I$(INCDIR)

.KEEP_STATE:

all:	${INCLUDES} ${PROGRAM}

$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ]; then \
	  set -x; \
	  ${CC} $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS); \
	else \
	  set -x; \
	  ${CC} $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS); \
	fi

install: all
	@if [ $(DESTDIR) ]; then \
	  set -x; \
	  install -s sunlink ${DESTDIR}; \
	else \
	  set -x; \
	  install sunlink ../../bin; \
	fi

clean:
	rm -f ${PROGRAM} $(OBJECTS) $(LINTFILES) core

lint: $(LINTFILES)
	lint $(LINTFLAGS) $(LINTFILES)

info: FRC
	sccs info

include ../../include/Makefile.end
