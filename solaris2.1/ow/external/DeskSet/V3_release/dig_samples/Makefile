#
# @(#)Makefile	1.14 3/13/91 Copyright 1989-1991 Sun Microsystem, Inc.
#
# The icons found in this directory are used by the deskset either during
# runtime or compilation.  Runtime icons need to be installed in their
# default spot for the tools to use.
#
# Interesting Variables:
#
#



DIG_SOURCE_FILES =  \
        xview_dnd.c \
        xview_dnd2.c \
	xview_sel.c \
        olit_sel.c  \
	olit_dnd.c  \
        ttsend.c    \
        ttreceive.c \
        ce_simple.c \
        ce_map1.c   \
	dig_program.c \
	gen.c

DIG_UTIL_FILES = \
	ce_ascii_db \
	data.df	\
	dig_program.types \
	parrot.ps \
	README
	
         
DIG_ICONS = \
        busy_site.icon \
        drop_site.icon \
        reject_site.icon \
	dig.icon \
	spreadsheet.icon \
	spreadsheet.icon.bitmap 

DIG_HEADERS = \
        ttdig.h

DIG_MAKEFILE = \
	Makefile.customer \
	Makefile.dig_program
     

DIG     = $(DIG_SOURCE_FILES) $(DIG_UTIL_FILES) $(DIG_ICONS) $(DIG_HEADERS) $(DIG_MAKEFILE)
DIG_DIR = $(DESTDIR)/share/src/dig_samples 

PATH_TO_SUBROOT=../..
include $(PATH_TO_SUBROOT)/Makefile.master


.KEEP_STATE:

all: $(DIG)

install: install_dig

fast_install: install_dig

install_dig: $(DIG)
	@echo ""; echo "--- Installing DIG samples ---"; echo ""
	@set -x ; \
	install -d $(DIG_DIR) ; \
	for i in $(DIG) ; do \
		install -m 644 $$i $(DIG_DIR) ; \
	done
	@echo ""

# 
# This is needed for the XView Makefile.master
# 
install_sources:

clean::
	rm -f *.o *.pg core *.orig *.rej ; sccs clean
