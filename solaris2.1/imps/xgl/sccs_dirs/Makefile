#
# @(#)Makefile 1.74 92/11/03 SMI
#
# This Makefile resides at the top of the XGL hierarchy.  It controls
# what files are moved into a release as well as starting the builds
# of all the other directories.
#
# NOTE: A link named SCCS_LINK must reside in the parent directory and
# point to the top of the SCCS hierarchy of XGL.

# SUBDIRS - any new directories added at this level must be added
#	    to the SUBDIRS macro. Note that include
#	    is always created.
SUBDIRS= bin src

# OPT_DIRS - these directories are set up with the setup-all
#	     target
OPT_DIRS = demo

# SETUP_DIRS - the directories are found in both the XGL development
#	       hierarchy and the release hierarchy.
SETUP_DIRS = include \
	     lib/pipelines \
	     lib/locale/en/LC_MESSAGES \
	     lib/xglfonts

# Default definitions for CCC and CCFLAGS
include $(XGLHOME)/mk_cc_defs.include

# Save top of tree [needed this because make setup was
# getting confused when the lib directory is on a different
# file system than the rest of the directory hierarchy.]
CURPATH = `pwd`

# To set up development hierarchy. 
setup: mk_cc_defs.include cc_include.mk inc_include.mk
	-@for i in $(SETUP_DIRS); do				\
		if [ ! -d $$i ] ; then				\
			mkdir -p $$i;				\
		fi;						\
	done 

	-@if [ ! -d include/xgl ] ; then			\
		ln -s ../src/include/xgl include/xgl;		\
	fi

	-@for i in $(SUBDIRS); do (				\
		if [ ! -d $$i ] ; then 				\
			mkdir $$i;				\
		fi;						\
		cd $$i ;					\
		echo "Setting up: `pwd`" ;			\
		if [ ! -d SCCS ] ; then 			\
			ln -s ../SCCS_LINK/$$i/SCCS ;	 	\
		fi; 						\
		$(MAKE) setup "DIRPATH = ../SCCS_LINK/$$i"); 	\
	done

	-@echo "CURPATH = "$(CURPATH);
	-@cd lib/xglfonts;					\
	echo "Setting up: `pwd`";				\
	if [ ! -d SCCS ] ; then					\
		ln -s $(XGLHOME)/SCCS_LINK/xglfonts/SCCS ;	\
	fi;							\
	$(MAKE) setup "DIRPATH= $(XGLHOME)/SCCS_LINK/xglfonts";

# To setup man page directories
setup-man: mk_cc_defs.include cc_include.mk inc_include.mk
	-@if [ ! -d man/man3 ] ; then				\
		mkdir -p man/man3;				\
	fi

	-@if [ ! -d man/SCCS ] ; then				\
		(cd man;					\
		ln -s ../SCCS_LINK/man/SCCS	);		\
	fi

	-@if [ ! -d man/man3/SCCS ] ; then			\
		(cd man/man3;					\
		ln -s ../../SCCS_LINK/man/man3/SCCS );		\
	fi

	-@cd man;						\
	$(MAKE) setup "DIRPATH = ../SCCS_LINK/man";

# To setup OPTional hierarchy (demo/example programs) 
setup-opt:
	-@for i in $(OPT_DIRS); do				\
		if [ ! -d $$i ] ; then				\
			mkdir $$i;				\
		fi;						\
		( cd $$i;					\
		echo "Setting up: `pwd`" ;			\
		if [ ! -d SCCS ] ; then				\
			ln -s ../SCCS_LINK/$$i/SCCS ;		\
		fi;						\
		$(MAKE) setup "DIRPATH = ../SCCS_LINK/$$i");	\
	done;

# To setup entire hiearchy
setup-all: mk_cc_defs.include cc_include.mk inc_include.mk setup setup-opt


# To extract everything from development area
extract: mo.script
	-@sccs get -s SCCS;

	-@for i in $(SUBDIRS) ;  do				\
		( cd $$i;					\
		echo "Extracting from: `pwd`";			\
		$(MAKE) extract );				\
	done;

	-@cd lib/xglfonts;					\
	echo "Extracting from: `pwd`";				\
	$(MAKE) extract;					\
	cd ../..;

# To extract man pages
extract-man:
	-@cd man;						\
	echo "Extracting from: `pwd`";				\
	sccs get -s SCCS;					\
	$(MAKE) extract;					\
	cd ..

# Extract from OPTional directories (demo/example programs) 
extract-opt:
	-@for i in $(OPT_DIRS); do				\
		( cd $$i;					\
		echo "Extracting from: `pwd`";			\
		$(MAKE) extract );				\
	done

# Extract everything (development stuff, man pages,
#                     and demo/example programs).
extract-all: extract extract-opt
	-@cd lib/xglfonts;					\
	echo "Extracting all from: `pwd`";			\
	$(MAKE) extract-all;					\
	cd ../..;

# Remove all .o's .nse things and .make.states
clean:
	-@rm -f *.o .nse* .make.*
	-@for i in $(SUBDIRS) ; do				\
		( cd $$i;					\
		echo "Cleaning up: `pwd`";			\
		$(MAKE) clean );				\
	done

	-@for i in $(OPT_DIRS); do				\
		( cd $$i;					\
		echo "Cleaning up: `pwd`";			\
		$(MAKE) clean );				\
	done

info: 
	-@sccs info
	-@ echo " "

	-@for i in $(SUBDIRS); do				\
		(cd $$i;					\
		echo "INFO on: `pwd`";				\
		$(MAKE) info);					\
	done

# Commands that must be run from the src directory
debug-cc debug-ld debug-sb-cc debug-sb-ld debug-static-cc debug-static-ld \
 opt-cc opt-ld opt-sb-cc opt-sb-ld profile-cc profile-ld profile-static-cc \
 profile-static-ld tcov-cc tcov-ld debug debug-sb debug-static opt opt-db \
 opt-sb profile profile-static:
	-@echo "Target $@ must be run from `pwd`/src (or below)"

