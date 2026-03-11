#
# @(#)inc_include.mk 1.18 92/09/20 SMI
#
# inc_include.mk - common definitions used by all makefiles in
#	include directories

# To install development hiearchy
setup:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			if [ ! -d $$i ]; then			\
				mkdir $$i;			\
			fi;					\
		( cd $$i;					\
		echo "Setting up: `pwd`" ;			\
		if [ ! -d SCCS ] ; then				\
			ln -s ../$(DIRPATH)/$$i/SCCS ;		\
		fi;						\
		$(MAKE) setup "DIRPATH = $(DIRPATH)/$$i");	\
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
			echo "Extracting from: `pwd`" ;		\
			$(MAKE) extract);			\
		done;						\
	fi
	-@csh -f $(XGLHOME)/mo.script	# create .mo bin error files from .po files

NONE:			# dummy target that always succeeds quietly

# Remove all .o's .nse things and .make.states and source browser
clean:
	-@rm -rf .sb
	-@rm -f *.o .nse* .make.*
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
			rm -f *.o .nse* .make.* );		\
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
