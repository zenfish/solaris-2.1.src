# @(#)Makefile	1.47	92/08/20 SMI

# what we want to build - by default

PROGS = audiotool

audiotool.bin: Makefile.master audiotool

all: Makefile.master include.subdirs includes subdirs $(PROGS)

# profiled build needs lots of different opts: static link,
# no classing engine since there's no static libdl (which ce depends
# on).
all.profiled:
	$(MAKE) CFLAGS="-O -pg -DPROFILED" LDFLAGS="-pg -Bstatic" \
		VARIANT_DIR=_profiled LDLIBS.ce="" DEFS="$(DEFS)" all

all.debug:
	$(MAKE) CFLAGS="-g -DDEBUG" LDFLAGS="-g" DEFS="$(DEFS)" \
	    VARIANT_DIR=_debugged all

# make sure Makefile.master exists before going any further
# all of our subdir's will include it from here ....

MASTER_MAKEFILE = ../../Makefile.master

# just make sure Makefile.master exists in this directory ...
Makefile.master: $(MASTER_MAKEFILE)
	@if [ ! -f Makefile.master ] ; then \
		echo linking $(MASTER_MAKEFILE) to Makefile.master ;\
		ln -s $(MASTER_MAKEFILE) Makefile.master ; fi


# Interesting directories
LIBAUDIO = libaudio

PANEL = atool

# the audio dir
AUDIO = .

# for V3 build - Makefile.master
CMDS = $(PROGS)
INFOFILE=audiotool.info
CETYPES = audiotool.types.ce
MANSECT=1

# Output programs
_TOOLLIBRARY = audiotool.xv.a
TOOLLIBRARY = $(OBJDIR)/$(_TOOLLIBRARY)

# Library source files
LIBCSRCS = atool_ctl.c atool_file.c atool_edit.c \
	atool_sel_xv.c at_sel_tcp.c at_sel_repl.c at_sel_cvt.c atool_tt.c \
	at_sel_atoms.c holdbutton.c atool_debug.c
LIBCCSRCS = Undolist.cc PlayRecord.cc undolist_c.cc
LIBHDRS = Undolist.h PlayRecord.h undolist_c.h atool_sel_impl.h atool_sel.h \
	version.h holdbutton.h atool_debug.h atool_ttce.h

# Include master (OpenWindows) Makefile 
include Makefile.master
# Include generic panel Makefile
include Makefile.panel

# include/icon subdir's
INCLUDEDIRS = icon include

# Library subdirectories
PANELSUBDIRS =  meter loadsave segment config playctl reclevel
LIBDIRS = $(LIBAUDIO) guide
GUIDESUBDIRS= guide/include guide/libguide guide/libguidexv 
#MALLOC = /usr/lib/debug/malloc.o
MALLOC = malloc_nodebug.o

LIBRARIES = $(PANELSUBDIRS:%=%/$(OBJDIR)/%_panel.xv.a) \
	$(LIBAUDIO)/$(OBJDIR)/libAudio.a

# for XView debugging :-(
#XV_OBJDIR = /net/galactic/ow3/lib/libxview/selection
#XV_OBJS = sel_item.o sel_data.o sel_own.o sel_req.o sel_util.o selection.o
#EXT_XV_OBJS = $(XV_OBJS:%=$(XV_OBJDIR)/%)
EXT_XV_OBJS =

SUBDIRS = $(INCLUDEDIRS) $(PANELSUBDIRS) $(LIBDIRS)

# additional compiler flags
DEFS= 
CPPFLAGS += -I$(LIBAUDIO) $(DEFS)

# need to override rules for C++ because we don't want dependencies on
# XView code here ...
CC_CPPFLAGS = $(TARG_FLAG) -I$(AUDIO)/include -I$(LIBAUDIO) $(DEFS)
CCFLAGS = $(CFLAGS)
COMPILE.cc=$(CCC) $(CCFLAGS) $(CC_CPPFLAGS) -c
LINK.cc=$(CCC) $(CCFLAGS) $(LDFLAGS)

# other libraries to link to (ref'd in Makefile.panel)

# only link to this if debugging ...
DEBUG_MALLOC_LIBS=/usr/lib/debug/mallocmap.o /usr/lib/debug/malloc.o
SUNOS_MALLOC_DEBUG=malloc/$(OBJDIR)/libmalloc.a
# SUNOS_MALLOC_DEBUG=${DEBUG_MALLOC_LIBS}
# SVR4_MALLOC_DEBUG=malloc/$(OBJDIR)/libmalloc.a
SVR4_MALLOC_DEBUG=

LDLIBS = $(LIBRARIES)
_debug := LDLIBS = $(LIBRARIES) $($(TARG_SYS)_MALLOC_DEBUG) 

# these are the "required" lib's needed to link audiotool. they're usually
# automatically linked in by the CC program, however, to achieve static
# linkage of libC.a, these need to be explicitly added to the command
# line with a -Bstatic appended to the end.... 
SVR4_REQLIBS	= -lnsl -lw -ldl -lc
XFP_REQLIBS	= -lnsl -lw -ldl -lc
SUNOS_REQLIBS	= -ldl -lc
REQLIBS		= $($(TARG_SYS)_REQLIBS)

audiotool: $(OBJDIR)/audiotool

$(OBJDIR)/audiotool: $(OBJDIR)/audiotool.o $(PANEL.xvlib) $(LIBRARIES)
	$(LOAD.cc) -o $@ $(LDFLAGS) $(OBJDIR)/audiotool.o $(EXT_XV_OBJS) \
		   $(LDLIBS.xv) $(LDLIBS.sys) -lm $(REQLIBS) -Bstatic

# target for doing a quick link (no dependencies)
audiotool.link:
	$(LOAD.cc) -o $(OBJDIR)/audiotool $(LDFLAGS) \
		   $(OBJDIR)/audiotool.o $(EXT_XV_OBJS) \
		   $(LDLIBS.xv) $(LDLIBS.sys) -lm $(REQLIBS) -Bstatic

# make sure all the .o's depend on $(OBJDIR)
$(OBJDIR)/audiotool.o: $(OBJDIR)

audiotool.static: $(OBJDIR)/audiotool.static
$(OBJDIR)/audiotool.static: $(OBJDIR)/audiotool.o $(PANEL.xvlib)
	$(LOAD.cc) -Bstatic -o $@ $(LDFLAGS) $(OBJDIR)/audiotool.o \
		$(EXT_XV_OBJS) $(LDLIBS.xv) $(LDLIBS.sys) -lm

include.subdirs: $$(SUBDIRS)
	@for i in $? ; do		\
	    (cd $$i; echo making includes in $$i; $(MAKE) -e includes) ; done

all.alint: FRC
	?@for i in . $(PANELSUBDIRS) libaudio ; do	\
	    (cd $$i; echo making alint in $$i; $(MAKE) -e alint) ; done
	
all.strings:
	-?$(RM) -f $(DOMAIN).po
	?@for i in . $(SUBDIRS) $(GUIDESUBDIRS) ; do		\
	    (cd $$i; echo creating strings for $$i; $(MAKE) strings) \
	done
	
# these are broken up because only paneldirs is dependent on the bloody
# OW environment.... 

subdirs: incdirs paneldirs libdirs

incdirs: $$(INCLUDEDIRS)
	@for i in $? ; do		\
	    (cd $$i; echo making $$i; $(MAKE) -e DEFS="$(DEFS)" ) ; done

libdirs: $$(LIBDIRS)
	@for i in $? ; do		\
	    (cd $$i; echo making $$i; $(MAKE) -e DEFS="$(DEFS)" ) ; done

paneldirs: $$(PANELSUBDIRS)
	@for i in $? ; do		\
	    (cd $$i; echo making $$i; \
		$(MAKE) -e XVOPTS="$(XVOPTS)" DEFS="$(DEFS)" \
			OPENWINHOME="$(OPENWINHOME)" \
			XVIEW_LIBDIR="$(XVIEW_LIBDIR)" \
			X_LIBDIR="$(X_LIBDIR)") ; done

library: subdirs $(PANEL.xvlib) $(TOOLLIBRARY)

# this rule is to run a cmd in all the audiotool dir's. 
# example: "make APPLYCMD='sccs info'" will run 'sccs info'
# in all the audiotool directories....

APPLYCMD=sccs info
apply: FRC
	?@for i in . $(SUBDIRS) $(GUIDESUBDIRS) ; do		\
	    (cd $$i; echo running $(APPLYCMD) in $$i; eval $(APPLYCMD)) ; done
	

tmplibdir:
	?mkdir $@

$(TOOLLIBRARY): tmplibdir FRC
	@$(RM) tmplibdir/*
	@(cd tmplibdir;			\
	for i in $(LIBRARIES) $(PANEL.xvlib) ; do	\
	    ar x ../$$i ; done ;	\
	ar cr $(TOOLLIBRARY) *.o)
	@mv tmplibdir/$(TOOLLIBRARY) .
	@ar r $(TOOLLIBRARY) $(MALLOC)
	@ranlib $(TOOLLIBRARY)
	@$(RM) -rf tmplibdir
	@echo $(TOOLLIBRARY) is made

FRC:

fast_install: install_atool_bins

install:: install_ce install_atool_bins install_sources install_subdir_info install_man all.strings install_strings

# make sure cmds to build ce stuff exist....
audiotool.types.ce: audiotool.types
	$(TT_TYPE_COMP) audiotool.types

install_atool_bins::
	-@for i in ${CMDS} ; do \
	    echo "installing $$i"; \
	    if [ -f ${PRODBINDIR}/$$i ]; then \
	    rm ${PRODBINDIR}/$$i; \
	    fi; \
	    install -m 755 $(OBJDIR)/$$i ${PRODBINDIR}/$$i; \
	done


install_ce: audiotool.types.ce
	@CEPATH=${DESTDIR}/lib/cetables; export CEPATH; \
		$(CE_DB_MERGE) network -from_ascii audiotool.types.ce

install_man:: audiotool.1
	@if [ ! -d ${MANDIR}/man${MANSECT} ]; then \
		mkdir -p ${MANDIR}/man${MANSECT}; \
	fi 
	install -m 644 audiotool.1 ${MANDIR}/man${MANSECT}/audiotool.${MANSECT}

install_sources::
	@echo sorry, no sources to install yet
#	-for i in ${CFILES_USER} ${HDRSALL} ; do \
#		install -m 644 $$i ${DESTDIR}${SRCDIR}; \
#	done

# base of OW source tree
BASEDIR=../../../..
# where to put them
LOCALE_DIR=$(BASEDIR)/locale/templates/LC_MESSAGES
install_strings:: filter_labels.sh $(DOMAIN).po
	@echo "installing message strings in $(LOCALE_DIR) ..."
	@if [ -d $(LOCALE_DIR) ] ; then \
		/bin/sh filter_labels.sh $(DOMAIN).po > \
			$(LOCALE_DIR)/$(DOMAIN).po ; \
	else \
		echo "$(LOCALE_DIR): no such dir, strings not installed"; \
 	fi

clean:: $$(SUBDIRS) icon
	@for i in $? ; do		\
	    (cd $$i; echo cleaning $$i ; $(MAKE) -e clean ) ; done

spotless:: $$(SUBDIRS) icon
	@for i in $? ; do		\
	    (cd $$i; echo scrubbing $$i ; $(MAKE) -e spotless ) ; done
