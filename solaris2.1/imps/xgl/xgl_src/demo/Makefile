#
# @(#)Makefile 1.12 92/11/03 SMI
#
# Makefile for the demo directory
#
# The files in this directory will be released.
#

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add, SUBDIRS
#           should be set to NONE.
SUBDIRS = examples

# SETUP_DIRS - All directories needed for compilation. Should be
#              any directories that will not be linked to an
#              SCCS area. If there are no other directories
#              this should be set to NONE.
SETUP_DIRS = NONE

# EXTRACT_FILES - All files to be extracted with make extract.  Must
#                 be NONE if no files are to be extracted.
EXTRACT_FILES = install_check.c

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

# Compile and link flags

# use TYPE=DEBUG for debug run
# However, it will try to link with a debug
# version of libxgl if you do this (see LIBEXT below)
TYPE		=

CFLAGS_OPT	= -O2
CFLAGS_DEBUG	= -DXGL_DBG -g
CFLAGS4		= -D_SOLARIS1
CFLAGS5		=
CFLAGS		= $(CFLAGS_$(TYPE)) $(CFLAGS$(OSVER))

CC4		=
CC5		= $(XGLHOMELIB)/svr4_lang/SC2.0.1/acc 
CC		= $(CC$(OSVER))

LINK_FLAGOPT	=
LINK_FLAGDEBUG	= -g
LINK_FLAG	= $(LINK_FLAG$(TYPE))

ARFLAGS5	= ruv
ARFLAGS		= $(ARFLAGS$(OSVER))
RANLIB5		= @echo "SVr4 doesn't need it, so skipping: ranlib"
RANLIB		= $(RANLIB$(OSVER))

# xgl library extension
LIBOPT		= 
LIBDEBUG	= -db
LIBEXT		= $(LIB$(TYPE))

XGL_LIB		= xgl$(LIBEXT)
XGL_BIND	= -Bdynamic
SYS_LIBS	= $(DBG_LIBS) -lxview -lolgx -lX11
CPPFLAGS	= -I$(OPENWINHOME)/include -I$(XGLHOMELIB)/include
LINK_DIRS	= -L. -L$(OPENWINHOME)/lib -L$(XGLHOMELIB)/lib

#
# Library Dependency
#
xgllib-Bdynamic: FRC

#
# Force Re-Compliation
#
FRC:
	@echo "forcing remake"


# To setup this directory and any below it 
setup:
	-@for i in $(SUBDIRS); do (				\
	    if [ "$$i" != "NONE" ] ; then			\
		if [ ! -d $$i ] ; then				\
			mkdir $$i;				\
		fi;						\
		cd $$i;						\
		echo "Setting up: `pwd`";			\
		if [ ! -d SCCS ] ; then				\
			ln -s ../$(DIRPATH)/$$i/SCCS ;		\
		fi;						\
		$(MAKE) setup "DIRPATH = ../$(DIRPATH)/$$i";	\
	    fi;) 						\
	done

	-@if [ "$(SETUP_DIRS)" != "NONE" ]; then		\
		for i in $(SETUP_DIRS); do			\
			if [ ! -d $$i ] ; then			\
				mkdir $$i;			\
			fi;					\
		done;						\
	fi

# To extract files in this directory
extract: $(EXTRACT_FILES)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		for i in $(SUBDIRS); do				\
			( cd $$i;				\
			  echo "Extracting from: `pwd`" ;	\
			  $(MAKE) extract);			\
		done;						\
	fi


NONE:			# dummy target that always succeeds quietly


# Removes .o's .nse stuff and .make_state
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



PROGS = \
        install_check

PROGS_PG = \
        install_check-pg

PROGS_STATIC = \
        install_check-static

PROGS_DB = \
        install_check-db

PROGS_MLC = \
	install_check-mlc



#profile executable
$(PROGS_PG):$$(@:%.$$(VERS)=%).o  $(XGLHOMELIB)/lib/libxgl-pg.a
	$(LINK.c)  -pg \
		$(@:%.$$(VERS)=%).o \
		$(LINK_DIRS) -Bstatic -l$(XGL_LIB)-pg \
		-Bstatic $(SYS_LIBS) -o $@

#opt executable
$(PROGS):$$(@:%.$$(VERS)=%).o xgllib$$(XGL_BIND)
	-@echo XGLHOMELIB=$(XGLHOMELIB);
	$(LINK.c) \
		$(@:%.$$(VERS)=%).o \
		$(DBG_FILES) \
		$(LINK_DIRS) $(XGL_BIND)  -l$(XGL_LIB) \
		-R /opt/SUNWits/Graphics-sw/xgl-3.0/lib:/usr/openwin/lib \
		-Bdynamic $(SYS_LIBS) -o $@

#debug static executable
$(PROGS_STATIC):$$(@:%.$$(VERS)=%).o $(XGLHOMELIB)/lib/libxgl-db.a
	-@echo XGLHOMELIB=$(XGLHOMELIB);
	$(LINK.c) -g \
		$(@:%.$$(VERS)=%).o \
		$(LINK_DIRS) -Bstatic -l$(XGL_LIB)-db \
		-Bdynamic $(SYS_LIBS) -o $@

#debug dynamic executable
install_check-db.o: install_check.c
	$(CC) -g $(CPPFLAGS) $(CFLAGS) -c install_check.c -o $@

$(PROGS_DB):$$(@:%.$$(VERS)=%).o xgllib$$(XGL_BIND)
	$(LINK.c)  -g \
		$(@:%.$$(VERS)=%).o \
		$(LINK_DIRS) $(XGL_BIND) -l$(XGL_LIB)-db \
		-Bdynamic $(SYS_LIBS) -o $@


