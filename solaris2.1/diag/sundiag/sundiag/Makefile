#
#	@(#)Makefile 1.28 92/09/11 SMI;
#
.DEFAULT:
	sccs get -G$@ $@

OS=SVR4
#specify "OS=" for 4.x builds

WIN=OL
#specify "WIN=" for sunview version of sundiag

REV=NEW

# specify DBX=-g for dbx version
DBX=-O

DESTDIR=
##### DESTDIR needs to be specified as an absolute directory #####

SUNDIAGDIR=usr/diag/sundiag
##### to be appended after $(DESTDIR) #####

DCPBINARY= dcptest
##### DCP releated binary, to be removed for export.

# Programs that live in subdirectories, and have makefiles of their own.
SUBDIR_OL= include lib probe xview tests 
SUBDIR_SV= include lib probe sunview tests 

BINARIES= audbri autest bpptest cbrtest cdtest cg12 cg6test diagscrnprnt \
dispatcher fbtest fputest fstest gttest isdntest lpvitest mptest nettest \
pmem probe prp rawtest sptest sunbuttons sundiag sundiagup sundials \
sunlink tapetest vmem
# Directories that must exist before make install
DIRS= $(DESTDIR)/$(SUNDIAGDIR)

.KEEP_STATE:

##### beginning of dependency lines #####

all: get_ref_file what_rev FRC
	@if [ $(WIN) ]; then \
	  for i in $(SUBDIR_OL); do \
	    set -x; \
	    (cd $$i; make $(MFLAGS) all OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	  done; \
	else \
	  for i in $(SUBDIR_SV); do \
	    set -x; \
	    (cd $$i; make $(MFLAGS) all OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=); \
	  done; \
	fi
	chmod +x what_rev
	chmod +x get_ref_file

install: get_ref_file what_rev FRC
	@if [ $(DESTDIR) ]; then \
	  for i in $(DIRS); do \
	    set -x; rm -rf $$i; mkdir -p $$i; \
	  done; \
	  if [ $(WIN) ]; then \
	    for i in $(SUBDIR_OL); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) install OS=$(OS) \
		DESTDIR=$(DESTDIR)/$(SUNDIAGDIR) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	    done; \
	  else \
	    for i in $(SUBDIR_SV); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) install OS=$(OS) \
		DESTDIR=$(DESTDIR)/$(SUNDIAGDIR) REV=$(REV) DBX=$(DBX) WIN=); \
	    done; \
	  fi; \
	  chmod +x what_rev; \
	  cp what_rev $(DESTDIR)/$(SUNDIAGDIR); \
	  chmod +x get_ref_file; \
	  if [ $(WIN) ]; then \
		if [ $(OS) ]; then\
		for i in $(BINARIES); do \
			strip bin/$$i; \
			mcs -c bin/$$i; \
		done;\
		fi; \
	    get_ref_file -i $(DESTDIR)/$(SUNDIAGDIR) \
		 -o $(DESTDIR)/$(SUNDIAGDIR) -w; \
	  else \
	    get_ref_file -i $(DESTDIR)/$(SUNDIAGDIR) \
		 -o $(DESTDIR)/$(SUNDIAGDIR); \
	  fi; \
	else \
	  set -x; rm -rf bin; mkdir bin; \
	  if [ $(WIN) ]; then \
	    for i in $(SUBDIR_OL); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) install OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	    done; \
	  else \
	    for i in $(SUBDIR_SV); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) install OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=); \
	    done; \
	  fi; \
	  chmod +x what_rev; \
	  cp what_rev bin; \
	  chmod +x get_ref_file; \
	  if [ $(WIN) ]; then \
		if [ $(OS) ]; then\
		for i in $(BINARIES); do \
			strip bin/$$i; \
			mcs -c bin/$$i; \
		done;\
		fi; \
	    get_ref_file -i bin -o bin -w; \
	  else \
	    get_ref_file -i bin -o bin; \
	  fi; \
	fi

international:
	rm -f $(DESTDIR)/$(SUNDIAGDIR)/($DCPBINARY)

clean: FRC
	  rm -f what_rev get_ref_file
	  @if [ $(WIN) ]; then \
	    for i in $(SUBDIR_OL); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) clean OS=$(OS) REV=$(REV) WIN=$(WIN)); \
	    done; \
	  else \
	    for i in $(SUBDIR_SV); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) clean OS=$(OS) REV=$(REV) WIN=); \
	    done; \
	  fi

lint: FRC
	  @if [ $(WIN) ]; then \
	    for i in $(SUBDIR_OL); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) lint OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	    done; \
	  else \
	    for i in $(SUBDIR_SV); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) lint OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=); \
	    done; \
	  fi

info: FRC
	  sccs info
	  @if [ $(WIN) ]; then \
	    for i in $(SUBDIR_OL); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) info OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=$(WIN)); \
	    done; \
	  else \
	    for i in $(SUBDIR_SV); do \
	      set -x; \
	      (cd $$i; make $(MFLAGS) info OS=$(OS) REV=$(REV) DBX=$(DBX) WIN=); \
	    done; \
	  fi

FRC:
