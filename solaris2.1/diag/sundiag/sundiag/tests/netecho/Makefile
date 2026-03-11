#
# @(#)Makefile	1.5 10/22/92 Sun Microsystems, Inc.
# Copyright (c) 1991 by Sun Microsystems, Inc.
#

.DEFAULT:
	sccs get -G$@ $@

# Sundiag default macros.
include ../../include/Makefile.macros

# specify DBX = -g for dbx version
DBX = -O

# specify OS = SVR4 for SunOS 5.x else SunOS 4.x is assumed.
OS = SVR4

DESTDIR =
PROGRAM =	nettest
INCLUDES =	$(INCDIR)/sdrtns.h $(ONLINEINC)/libonline.h errmsg.h net.h
SOURCES	=	netecho.c target.c icmpecho.c arp.c errmsg.c
LNSOURCES =	$(SOURCES) lint.c
OBJECTS	=	$(SOURCES:.c=.o)
LINTFILES =	$(LNSOURCES:.c=.ln)

CPPFLAGS =	-D$(OS) -D`arch` -I$(INCDIR) -DNETDEBUG
CFLAGS	=	$(DBX)
LDFLAGS	= 
LINTFLAGS =

LIBS =
SVR4LIBS =	-lrpcsvc -lsocket -lnsl

.KEEP_STATE:

##### beginning of dependency lines #####

all:	$(INCLUDES) $(PROGRAM)

$(PROGRAM): $(OBJECTS)
	@if [ $(OS) ]; then \
	  set -x; \
	  cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(SVR4LIBS); \
	else \
	  set -x; \
	  cc $(LDFLAGS) -o $@ $(OBJECTS) $(SDLIBS) $(LIBS); \
	fi

lint: $(INCLUDES) $(LINTFILES)
	@if [ $(OS) ]; then \
	  set -x; \
	  $(LINT.c) $(LINTFILES) $(SVR4LIBS); \
	else \
	  set -x; \
	  $(LINT.c) $(LINTFILES) $(LIBS); \
	fi

$(OBJECTS): $(INCLUDES)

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

info: FRC
	sccs info

include ../../include/Makefile.end
