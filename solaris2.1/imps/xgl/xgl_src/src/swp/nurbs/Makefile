#
# @(#)Makefile 1.6 92/09/03  SMI
#
# XGL src/swp/nurbs Makefile.
#

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add, SUBDIRS
#           should be set to NONE.
SUBDIRS = Basis Curve Low TravState XglIf Surf

# SETUP_DIRS - All directories needed for compilation. Should be
#	       any directories that will not be linked to an
#	       SCCS area. If there are no other directories
#	       this should be set to NONE.
SETUP_DIRS = NONE

# EXTRACT_FILES - All files to be extracted with make extract.  Must
#		  be NONE if no files are to be extracted.
EXTRACT_FILES =  NONE

# DD_RELEASE_FILES - All files needed to release XGL
#	             for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#		     for a complete source release.
SO_RELEASE_FILES = 

# Default Target - print out Help message
help:
	@echo Make commands available at this level:

# To install development hiearachy
setup:
	-@for i in $(SUBDIRS); do (				\
		if [ ! -d $$i ] ; then				\
			mkdir $$i;				\
		fi;						\
		cd $$i;						\
		echo "Setting up: `pwd`";			\
		if [ ! -d SCCS ] ; then				\
			ln -s ../$(DIRPATH)/$$i/SCCS ;		\
		fi;						\
		$(MAKE) setup "DIRPATH = ../$(DIRPATH)/$$i");	\
	done

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			if [ ! -d $$i ] ; then			\
				mkdir $$i;			\
			fi;					\
		done;						\
	fi

# To extract all files from SCCS
extract:
	-@if [ "$(EXTRACT_FILES)" != "NONE" ]; then		\
		for i in $(EXTRACT_FILES); do			\
			sccs get -s $$i ;			\
		done;						\
	fi

	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			(cd $$i;				\
			echo "Extracting from: `pwd`";		\
			$(MAKE) extract);			\
		done;						\
	fi

# Default CCC and CCFLAGS
include $(XGLHOME)/mk_cc_defs.include

# Removes .o's .nse stuff and .make_state
clean:
	-@rm -f *.o .nse* .make_state
	-@rm -f .xgl*			# temp files used during XGL make

	-@for i in $(SUBDIRS); do				\
		( cd $$i;					\
		echo "Cleaning up: `pwd`";			\
		$(MAKE) clean);					\
	done

# See who has what checked out
info:
	-@sccs info
	-@ echo " "

	-@for i in $(SUBDIRS); do				\
		(cd $$i;					\
		echo "INFO on: `pwd`";				\
		$(MAKE) info);					\
	done

# Generate a ctags file
tags:
	-@rm -f tags
	-@touch $(XGLHOME)/src/tags
	-@echo "Creating tags file in: `pwd`"
	-@find  $(XGLHOME)/src \
		\( -name '*.cc' -o -name '*.c' -o -name '*.h' \) \
	           -exec ctags -u {} \;


###############################################################
# For each target, recursively make all the SUBDIRS and then ranlib
# the library.

# To only compile
debug-cc debug-sb-cc debug-static-cc opt-cc opt-sb-cc profile-cc \
 profile-static-cc tcov-cc:
	-@for i in $(SUBDIRS) ; do				\
		(cd $$i;					\
		echo "";					\
		echo "    Compiling: "$$i" " ;			\
		echo "    --------------------------" ;		\
		$(MAKE) $@ "CCC=$(CCC)"				\
			"CCFLAGS=$(CCFLAGS)			\
				-I$(XGLHOME)/src/include -I./include	\
				-I$(OPENWINHOME)/include"	\
			"LD=$(LD)"				\
			"LDFLAGS=$(LDFLAGS)"			\
			"LDLIBS=$(LDLIBS)"			\
			"DO_SUBDIRS=YES");			\
	done

# To only link
debug-ld debug-sb-ld debug-static-ld opt-ld opt-sb-ld profile-ld \
 profile-static-ld tcov-ld:
	-@for i in $(SUBDIRS) ; do				\
		(cd $$i;					\
		echo "";					\
		echo "    Linking: "$$i" " ;			\
		echo "    --------------------------" ;		\
		$(MAKE) $@ "CCC=$(CCC)"				\
			"CCFLAGS=$(CCFLAGS)			\
				-I$(XGLHOME)/src/include -I./include	\
				-I$(OPENWINHOME)/include"	\
			"LD=$(LD)"				\
			"LDFLAGS=$(LDFLAGS)"			\
			"LDLIBS=$(LDLIBS)"			\
			"DO_SUBDIRS=YES");			\
	done

# To compile and then link
#
debug debug-sb debug-static opt opt-sb profile profile-static tcov:
	-@for i in $(SUBDIRS) ; do				\
		(cd $$i;					\
		echo "";					\
		echo "    Compiling: "$$i" " ;			\
		echo "    --------------------------" ;		\
		$(MAKE) $@ "CCC=$(CCC)"				\
			"CCFLAGS=$(CCFLAGS)			\
				-I$(XGLHOME)/src/include 	\
				-I$(OPENWINHOME)/include	\
				$(NURBS_INCS)"			\
			"LD=$(LD)"				\
			"LDFLAGS=$(LDFLAGS)"			\
			"LDLIBS=$(LDLIBS)"			\
			"QUIET=$(QUIET)"			\
			"DO_SUBDIRS=YES");			\
	done

