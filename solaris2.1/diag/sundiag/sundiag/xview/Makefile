#
# 	@(#)Makefile 1.20 92/09/09 Copyright 1991 Sun Microsystems, Inc.
#
#	Makefile file for SunDiag
#

OS=SVR4
REV=NEW

DESTDIR	=
INCDIR	= ../include
ONLINEDIR = ../../lib
OWINCDIR= ${OPENWINHOME}/include
ARCH	= `arch`

PROGRAM = sundiag
PROGRAM2= dispatcher
PROGRAM3= sundiagup
PROGRAM4= diagscrnprnt
SOURCES = sundiag.c panel.c panelprocs.c data.c cf.c tests.c perfmon.c \
	  status.c rpcprocs.c option.c opfile.c tty.c ttyprocs.c msq.c \
	  eeprom.c schedule.c sundiag_msg.c batch.c
SOURCE2 = $(PROGRAM2).c
SOURCE3 = $(PROGRAM3).c
SOURCE4 = $(PROGRAM4).c 

INCLUDES= sundiag.h procs.h struct.h tty.h sundiag_msg.h perfmon_meter.h\
	  diagscrnprnt.h $(INCDIR)/testnames.h\
	  $(ONLINEDIR)/include/libonline.h sundiag.info

ICONS   = sundiag.icon failed.icon sundiag.mask.icon
ONLINELIB = $(ONLINEDIR)/libonline.a

# specify DBX=-g for dbx version
DBX	= -O

CFLAGS	= $(DBX) -D$(ARCH) -D$(OS) -D$(REV) -I$(OWINCDIR) -I$(INCDIR) 
LDFLAGS = $(DBX)
LINTFLAGS = -D$(ARCH) -D$(OS) -D$(REV) -I$(OWINCDIR) -I$(INCDIR)

UCBLIBDIR= /usr/ucblib
SVR4LIBPATH = -L/opt/openwin/lib -L/usr/openwin/lib
SVR4LIBS = -lsocket -lrpcsvc -lnsl -lxview -lolgx -lX11 -lintl -lkvm -lelf \
		-lcurses
4XLIBPATH = -L/usr/openwin/lib
4XLIBS  = -lpixrect -lxview -lolgx -lX11 -lcurses -ltermcap -lrpcsvc -lkvm

OBJECTS = $(SOURCES:.c=.o)
LINTFILES = $(SOURCES:.c=.ln)

.KEEP_STATE:

##### beginning of dependency lines #####

all: $(INCLUDES) $(ICONS) $(PROGRAM) $(PROGRAM2) $(PROGRAM3) $(PROGRAM4)

$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ]; then \
	  set -x; \
	  cc $(LDFLAGS) $(SVR4LIBPATH) -o $@ $(OBJECTS) \
		$(ONLINELIB) $(SVR4LIBS);\
	else \
	  set -x; \
	  cc $(LDFLAGS) $(4XLIBPATH) -o $@ $(OBJECTS) \
		$(ONLINELIB) $(4XLIBS); \
	fi

$(PROGRAM2): $(PROGRAM2).o
	cc $(LDFLAGS) -o $@ $(PROGRAM2).o $(ONLINELIB)

$(PROGRAM3): $(PROGRAM3).o
	cc $(LDFLAGS) -o $@ $(PROGRAM3).o

$(PROGRAM4): $(PROGRAM4).o 
	@if [ $(OS) ]; then \
	  set -x; \
	  cc $(LDFLAGS) $(SVR4LIBPATH) -o $@ $(PROGRAM4).o $(ONLINELIB) \
	  -lsocket -lX11 -lnsl ; \
	else \
	  set -x; \
	  cc $(LDFLAGS) $(4XLIBPATH) -o $@ $(PROGRAM4).o $(ONLINELIB) \
	  -lX11 ; \
	fi

src: $(INCLUDES) $(ICONS) $(SOURCES) $(SOURCE2) $(SOURCE3) $(SOURCE4)

install: all FRC
	@if [ $(DESTDIR) ]; then \
	  set -x; \
	  install -s $(PROGRAM) $(DESTDIR); \
	  install -s $(PROGRAM2) $(DESTDIR); \
	  install -s $(PROGRAM3) $(DESTDIR); \
	  install -s $(PROGRAM4) $(DESTDIR); \
	  install -s sundiag.info $(DESTDIR); \
	else \
	  set -x; \
	  install $(PROGRAM) ../bin; \
	  install $(PROGRAM2) ../bin; \
	  install $(PROGRAM3) ../bin; \
	  install $(PROGRAM4) ../bin; \
	  install sundiag.info ../bin; \
	fi

clean:
	rm -f $(PROGRAM) $(PROGRAM2) $(PROGRAM3) $(PROGRAM4) $(OBJECTS) \
	      $(PROGRAM2).o $(PROGRAM3).o $(PROGRAM4).o \
	      $(LINTFILES) $(PROGRAM2).ln $(PROGRAM3).ln \
	      $(PROGRAM4).ln core

lint: $(LINTFILES) $(PROGRAM2).ln $(PROGRAM3).ln $(PROGRAM4).ln
	lint $(LINTFLAGS) $(LINTFILES) $(LIBS)
	lint $(LINTFLAGS) $(PROGRAM2).ln
	lint $(LINTFLAGS) $(PROGRAM3).ln
	lint $(LINTFLAGS) $(PROGRAM4).ln

info: FRC
	sccs info

FRC:

