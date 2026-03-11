#
# @(#)Makefile 1.38 92/11/03 SMI
#
# Makefile for the demo/examples directory
#
# The files in this directory are programs from the
# Programmer's Manual.  They will be released.
#

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add, SUBDIRS
#           should be set to NONE.
SUBDIRS = NONE

# SETUP_DIRS - All directories needed for compilation. Should be
#              any directories that will not be linked to an
#              SCCS area. If there are no other directories
#              this should be set to NONE.
SETUP_DIRS = NONE

# EXTRACT_FILES - All files to be extracted with make extract.  Must
#                 be NONE if no files are to be extracted.
EXTRACT_FILES =	NONE

# DD_RELEASE_FILES - All files needed to release XGL
#                    for a device driver writer.
DD_RELEASE_FILES = $(EXTRACT_FILES)

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES = $(EXTRACT_FILES)


# to get OS major version number...for differences
# between 4.x and SVr4
OSVER:sh=/usr/bin/uname -r | /usr/bin/cut -f1 -d.

# to set up a default for XGLHOME
XGLHOMELIB:sh=echo ${XGLHOME-/opt/SUNWits/Graphics-sw/xgl-3.0}


MAKEFILE = ex.mk

SCRIPTS = \
# utility scripts go here if needed

ALL_FILES = $(EXTRACT_FILES) $(SCRIPTS) $(MAKEFILE)

info:
	sccs info

# To setup this directory and any below it 
setup:
	-@for i in $(SUBDIRS); do (				\
	    if [ "$$i" != "NONE" ]; then			\
		if [ ! -d $$i ] ; then				\
			mkdir $$i;				\
		fi;						\
		cd $$i;						\
		echo "Setting up: `pwd`";			\
		if [ ! -d SCCS ] ; then				\
			ln -s ../$(DIRPATH)/$$i/SCCS ;		\
		fi;						\
		$(MAKE) setup "DIRPATH = ../$(DIRPATH)/$$i";	\
	    fi;)						\
	done

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			if [ ! -d $$i ] ; then			\
				mkdir $$i;			\
			fi;					\
		done;						\
	fi

# To extract files in this directory
extract:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			  echo "Extracting from: `pwd`" ;	\
			  $(MAKE) extract);			\
		done;						\
	fi


NONE:			# dummy target that always succeeds quietly

all-release:

clean:
	rm -f *.o *.BAK

install-release: $(ALL_FILES)
	-@if [ ! -d $(DESTDIR)/usr/demo/xgl/examples ] ;                 \
	    then mkdir -p $(DESTDIR)/usr/demo/xgl/examples ;             \
	 fi;
	  -for i in $(EXTRACT_FILES); do	      \
	 	install -m 644 $$i $(DESTDIR)/usr/demo/xgl/examples ;	      \
	  done
#	  -for i in $(SCRIPTS); do	      \
#	 	install -m 755 $$i $(DESTDIR)/usr/demo/xgl/examples ;	      \
#	  done
	install -m 644 $(MAKEFILE) $(DESTDIR)/usr/demo/xgl/examples/Makefile

