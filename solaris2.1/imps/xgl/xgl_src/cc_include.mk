#
# @(#)cc_include.mk 1.35 92/10/23  SMI
#
# Holds common definitions used in all Makefiles

# This is used to localize a compile.  If a build is invoked from
# the current directory and not the top of the src hierarchy, only
# the current directory is compiled.
DO_SUBDIRS = NO

# SETUP_DIRS - All directories needed for compilation.  Should be
#              any directories that will not be linked to an
#              SCCS area. If there are no other directories
#              this should be set to NONE.
SETUP_DIRS = objs objs/opt-pic objs/debug-pic objs/debug-static \
		objs/profile-pic objs/profile-static objs/tcov-pic

# VERSION - shared library version.  4.x needs the minor version number
# 5.0 has major version number only.
VERSION4X = 3.0
VERSION5X = 3
VERSION = $(VERSION$(OSVER)X)

# Default definitions for CCC and CCFLAGS
include $(XGLHOME)/mk_cc_defs.include

# Setup for opt targets
opt := SA_DIR = objs/opt
opt := CCFLAGS += -O2

opt-cc := SA_DIR = objs/opt
opt-cc := CCFLAGS += -O2
opt-ld := SA_DIR = objs/opt

opt-sb := SA_DIR = objs/opt
opt-sb := CCFLAGS += -O2 -sb

opt-sb-cc := SA_DIR = objs/opt
opt-sb-cc := CCFLAGS += -O2 -sb
opt-sb-ld := SA_DIR = objs/opt

# Setup for debug targets
debug := SA_DIR = objs/debug
debug := CCFLAGS += -DXGL_DBG $(XGLMINUSG) $(XGLPLUSD)
debug := LIB_EXT = -db

debug-cc := SA_DIR = objs/debug
debug-cc := CCFLAGS += -DXGL_DBG $(XGLMINUSG) $(XGLPLUSD)
debug-ld := SA_DIR = objs/debug
debug-ld := CCFLAGS += -DXGL_DBG $(XGLMINUSG) $(XGLPLUSD) 
debug-ld := LIB_EXT = -db

debug-static := SA_DIR = objs/debug-static
debug-static := CCFLAGS += -DXGL_DBG -DXGL_NODL $(XGLMINUSG) $(XGLPLUSD)
debug-static := SA_SOURCES = $(SO_SOURCES)

debug-static-cc := SA_DIR = objs/debug-static
debug-static-cc := CCFLAGS += -DXGL_DBG -DXGL_NODL $(XGLMINUSG) $(XGLPLUSD)
debug-static-cc := SA_SOURCES = $(SO_SOURCES)
debug-static-ld := SA_DIR = objs/debug-static
debug-static-ld := SA_SOURCES = $(SO_SOURCES)
debug-static-ld := LIB_EXT = -db

debug-static-sb-cc := SA_DIR = objs/debug-static
debug-static-sb-cc := CCFLAGS += -DXGL_DBG -DXGL_NODL $(XGLMINUSG) $(XGLPLUSD) -sb
debug-static-sb-cc := SA_SOURCES = $(SO_SOURCES)
debug-static-sb-ld := SA_DIR = objs/debug-static
debug-static-sb-ld := SA_SOURCES = $(SO_SOURCES)
debug-static-sb-ld := LIB_EXT = -sb-db

debug-sb := SA_DIR = objs/debug
debug-sb := CCFLAGS += -DXGL_DBG $(XGLMINUSG) $(XGLPLUSD) -sb
debug-sb := LIB_EXT = -sb-db

debug-sb-cc := SA_DIR = objs/debug
debug-sb-cc := CCFLAGS += -DXGL_DBG $(XGLMINUSG) $(XGLPLUSD) -sb
debug-sb-ld := LIB_EXT = -sb-db
debug-sb-ld := SA_DIR = objs/debug

# Profile Library
profile := SA_DIR = objs/profile
profile := CCFLAGS +=  -DXGL_NODL -O -pg
profile:= LIB_EXT = -pg

profile-cc := SA_DIR = objs/profile
profile-cc := CCFLAGS +=  -DXGL_NODL -O -pg
profile-ld := SA_DIR = objs/profile
profile-ld := LIB_EXT = -pg

profile-static := SA_SOURCES = $(SO_SOURCES)
profile-static := SA_DIR = objs/profile-static
profile-static := CCFLAGS += -DXGL_NODL -O -pg
profile-static := LIB_EXT = -pg

profile-static-cc := SA_SOURCES = $(SO_SOURCES)
profile-static-cc := SA_DIR = objs/profile-static
profile-static-cc := CCFLAGS += -DXGL_NODL -O -pg
profile-static-ld := SA_DIR = objs/profile-static
profile-static-ld := SA_SOURCES = $(SO_SOURCES)
profile-static-ld := LIB_EXT = -pg

# tcov library
tcov := SA_DIR = objs/tcov
tcov := CCFLAGS += -a +d
tcov := LIB_EXT = -tcov

tcov-cc := SA_DIR = objs/tcov
tcov-cc := CCFLAGS += -a +d
tcov-ld := LIB_EXT = -tcov
tcov-ld := SA_DIR = objs/tcov

# To extract all files from SCCS
extract: $$(EXTRACT_FILES)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			echo "Extracting from: `pwd`" ;		\
			$(MAKE) extract);			\
		done;						\
	fi

NONE:			# dummy target that always succeeds quietly

# To install development hiearchy
setup:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		for i in $(SUBDIRS); do (                       \
			if [ ! -d $$i ] ; then                  \
				mkdir $$i;                      \
			fi;                                     \
			cd $$i;					\
			echo "Setting up: `pwd`" ;		\
			if [ ! -d SCCS ] ; then                 \
				ln -s ../$(DIRPATH)/$$i/SCCS ;  \
			fi;                                     \
			$(MAKE) setup "DIRPATH = ../$(DIRPATH)/$$i");   \
		done;                                           \
	fi;

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then                \
		for i in $(SETUP_DIRS); do                      \
			if [ ! -d $$i ] ; then                  \
				mkdir $$i;                      \
			fi;                                     \
		done;                                           \
	fi
 
# Remove .o's .nse stuff and .make.state and source browser (.sb)
clean:
	-@rm -rf .sb
	-@rm -f *.o .nse* .make.*
	-@rm -rf *.il	           # Inline assembler code used by the GS.
	-@rm -f .xgl*		   # temp files used during XGL make

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			(cd $$i	;				\
			rm -f *.o .nse* .make.* ) ;		\
		done						\
	fi

	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			echo "Cleaning up: `pwd`" ;		\
			$(MAKE) clean);				\
		done;						\
	fi

# See who has what checked out
info:
	-@sccs info
	-@echo " "

	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			echo "INFO on: `pwd`" ;			\
			$(MAKE) info);				\
		done;						\
	fi

# To compile and then link
#   don't need this anymore...now these targets do both a compile
#   and link inside the subdirectory makefiles
#debug debug-sb debug-static opt opt-db opt-sb profile profile-static \
# tcov: $$@-cc $$@-ld

