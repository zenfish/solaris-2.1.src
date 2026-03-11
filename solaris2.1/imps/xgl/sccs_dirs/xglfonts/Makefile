#
# @(#)Makefile 1.4 92/09/26 SMI
#
# XGL fonts Makefile. 

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add, SUBDIRS
#           must be set to NONE.
SUBDIRS = stroke

# SETUP_DIRS - All directories needed for compilation.  Should be
#              any directories that will not be linked to an
#              SCCS area. If there are no other directories
#              this should be set to NONE.
SETUP_DIRS = NONE

# EXTRACT_FILES - All files to be extracted with make extract. Must
#		  be NONE if no files are to be extracted.
EXTRACT_FILES =	NONE

# USR_RELEASE_FILES - All files that will be released to
#                     an XGL API programmer.
USR_RELEASE_FILES = NONE

# DD_RELEASE_FILES - All files needed to release XGL
#	             for a device driver writer.
DD_RELEASE_FILES = $(USR_RELEASE_FILES)

# SO_RELEASE_FILES - All files needed to release XGL
#		     for a complete source release.
SO_RELEASE_FILES = $(DD_RELEASE_FILES)

# To install development hiearchy
setup:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			if [ ! -d $$i ]; then			\
				mkdir $$i;			\
			fi;					\
			( cd $$i;				\
			  echo "Setting up: `pwd`" ;		\
			  if [ ! -d SCCS ] ; then		\
				ln -s $(DIRPATH)/$$i/SCCS ;	\
			  fi;					\
			  $(MAKE) setup "DIRPATH = $(DIRPATH)/$$i"); \
		done;						\
	fi;

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			if [ ! -d $$i ]; then			\
				mkdir $$i;			\
			fi;					\
		done;						\
	fi

# To extract files from SCCS
extract: $(EXTRACT_FILES)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			  echo "Extracting from: `pwd`" ;	\
			  $(MAKE) extract);			\
		done;						\
	fi

extract-all:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			  echo "Extracting all from: `pwd`" ;	\
			  $(MAKE) extract-all);			\
		done;						\
	fi


NONE:			# dummy target that always succeeds quietly


# Remove all .o's .nse things and .make_states and source browser
clean:
	-@rm -rf .sb
	-@rm -f *.o .nse* .make_state
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS) ; do                        \
			( cd $$i;                               \
			echo "Cleaning up: `pwd`" ;		\
			$(MAKE) clean );                        \
		done;						\
	fi

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			( cd $$i;				\
			rm -f *.o .nse* .make_state);		\
		done;						\
	fi

# See who has what checked out
info:
	-@sccs info
	-@echo " "

	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i ;				\
			echo "INFO on: `pwd`" ;			\
			$(MAKE) info);				\
		done;						\
	fi

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			(cd $$i;				\
			echo "INFO on: `pwd`";			\
			$(MAKE) info);				\
		done;						\
	fi

# Put in targets so make won't complain
debug-cc debug-ld debug-sb-cc debug-sb-ld debug-static-cc debug-static-ld \
 opt-cc opt-ld opt-sb-cc opt-sb-ld profile-cc profile-ld profile-static-cc \
 profile-static-ld tcov-cc tcov-ld debug debug-sb debug-static opt opt-db \
 opt-sb profile profile-static:

