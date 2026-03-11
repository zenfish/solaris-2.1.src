#	Makefile for Sundiag tests.
#
#	@(#)Makefile 1.34 92/09/10 SMI;
#

OS=SVR4
#specify "OS=" for 4.x builds

REV=NEW
DBX=-O
##### Some code will compile only on new revs of the OS. specify "REV="
##### if built on older versions.

WIN=OL
# specify openlook version of tests for some graphic related ones.

DESTDIR=

# Programs that live in subdirectories, and supported on SunOS 4.x
SUBDIR= tr fddi sunpc xbox isdn dbri zebra color disk net pmem \
	serial tape vmem newtest \
	cg6 cg12 fp gt mono parallel presto sunbuttons sundials \
	sunlink audio cdrom spif vfc mp crowbar dcp

# Programs that live in subdirectories, and supported on SVR4
SUBSVR4= audio cdrom cg6.50 cg12.50 fp disk fb mp netecho pmem \
	 serial sunbuttons sundials sunlink tape vmem isdn dbri zebra \
	 prp gt.50 crowbar

.KEEP_STATE:

##### beginning of dependency lines #####

all:	FRC
	@if [ $(OS) ]; then \
	  for i in $(SUBSVR4); \
	    do (set -x; cd $$i; make $(MFLAGS) all \
			REV=$(REV) OS=$(OS) WIN=$(WIN) DBX=$(DBX)); done; \
	else \
	  for i in $(SUBDIR); \
	    do (set -x; cd $$i; make $(MFLAGS) all \
			REV=$(REV) OS=$(OS) WIN=$(WIN) DBX=$(DBX)); done; \
	fi

install: FRC
	@if [ $(OS) ]; then \
	  for i in $(SUBSVR4); \
	    do (set -x; cd $$i; make $(MFLAGS) install \
		DESTDIR=$(DESTDIR) REV=$(REV) OS=$(OS) \
		WIN=$(WIN) DBX=$(DBX)); done; \
	else \
	  for i in $(SUBDIR); \
	    do (set -x; cd $$i; make $(MFLAGS) install \
		DESTDIR=$(DESTDIR) REV=$(REV) OS=$(OS) \
		WIN=$(WIN) DBX=$(DBX)); done; \
	fi

clean: FRC
	@if [ $(OS) ]; then \
	  for i in $(SUBSVR4); \
	    do (set -x; cd $$i; make $(MFLAGS) clean ); done; \
	else \
	  for i in $(SUBDIR); \
	    do (set -x; cd $$i; make $(MFLAGS) clean ); done; \
	fi

lint: FRC
	@if [ $(OS) ]; then \
	  for i in $(SUBSVR4); \
	    do (set -x; cd $$i; make $(MFLAGS) lint \
		REV=$(REV) OS=$(OS) WIN=$(WIN)); done; \
	else \
	  for i in $(SUBDIR); \
	    do (set -x; cd $$i; make $(MFLAGS) lint \
		REV=$(REV) OS=$(OS) WIN=$(WIN)); done; \
	fi

info: FRC
	sccs info
	@if [ $(OS) ]; then \
	  for i in $(SUBSVR4); \
	    do (set -x; cd $$i; sccs info); done; \
	else \
	  for i in $(SUBDIR); \
	    do (set -x; cd $$i; sccs info); done; \
	fi

FRC:
