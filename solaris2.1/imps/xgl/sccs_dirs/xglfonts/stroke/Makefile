#
# @(#)Makefile 1.16 92/10/14 SMI
#
#
# Makefile for the xglfonts/stroke directory
#

SUBDIRS = 

# Default definitions for CCC and CCFLAGS
include $(XGLHOME)/mk_cc_defs.include

# fonts that the developers need
EXTRACT_FONTS = \
	Roman_M

# all the rest of the fonts shipped with XGL
# NOTE: EXTRACT_FONTS and EXTRACT_ALL_FONTS are
#       disjoint sets which together comprise the entire
#	distribution of XGL fonts.
EXTRACT_ALL_FONTS = \
	Cartographic	\
	Cartographic_M	\
	English_G	\
	Greek		\
	Greek_C		\
	Greek_M		\
	Headline	\
	Italic_C	\
	Italic_T	\
	Miscellaneous	\
	Miscellaneous_M	\
	Roman		\
	Roman_C		\
	Roman_D		\
	Roman_T		\
	Script		\
	Script_C	


MKDIR = mkdir
CD = cd 

# we assume that the ./SCCS is already made

setup:

info:
	sccs info

extract:
	-@for i in $(EXTRACT_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done

	-@if [ "$(OSVER)" = "5" ]; then					\
	    for i in $(EXTRACT_FONTS) ; do				\
		/usr/sbin/install -c . -m 644 SCCS/$$i.font ;		\
		/usr/sbin/install -c . -m 644 SCCS/$$i.phont ;		\
	    done ;							\
	else								\
	    for i in $(EXTRACT_FONTS) ; do				\
		install -m 644 SCCS/$$i.font .;				\
		install -m 644 SCCS/$$i.phont .;				\
	    done ;							\
	fi


extract-all:
	-@for i in $(EXTRACT_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done
	-@for i in $(EXTRACT_ALL_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done

	-@if [ "$(OSVER)" = "5" ]; then					\
	    for i in $(EXTRACT_FONTS) ; do				\
		/usr/sbin/install -c . -m 644 SCCS/$$i.font ;		\
		/usr/sbin/install -c . -m 644 SCCS/$$i.phont ;		\
	    done ;							\
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
		/usr/sbin/install -c . -m 644 SCCS/$$i.font ;		\
		/usr/sbin/install -c . -m 644 SCCS/$$i.phont ;		\
	    done ;							\
	else								\
	    for i in $(EXTRACT_FONTS) ; do				\
		install -m 644 SCCS/$$i.font .;				\
		install -m 644 SCCS/$$i.phont .;				\
	    done ;							\
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
		install -m 644 SCCS/$$i.font .;				\
		install -m 644 SCCS/$$i.phont .;				\
	    done ;							\
	fi


all-release:

clean:

XGL_FONT_DIR  = lib/xglfonts/stroke

release:
	-@(cd $(DESTDIR)/$(XGL_FONT_DIR) ;				\
	for i in $(EXTRACT_FONTS) ; do					\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done ;								\
	for i in $(EXTRACT_ALL_FONTS) ; do				\
		rm -f $$i.font;						\
		rm -f $$i.phont;					\
	done)

	-@if [ "$(OSVER)" = "5" ]; then					\
	    for i in $(EXTRACT_FONTS) ; do				\
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.phont ; \
	    done ;							\
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.font ; \
     	      /usr/sbin/install -c $(DESTDIR)/$(XGL_FONT_DIR) -m 644 SCCS/$$i.phont ; \
	    done ;							\
	else								\
	    for i in $(EXTRACT_FONTS) ; do				\
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
		install -m 644 SCCS/$$i.phont $(DESTDIR)/$(XGL_FONT_DIR) ; \
	    done ;							\
	    for i in $(EXTRACT_ALL_FONTS) ; do				\
		install -m 644 SCCS/$$i.font $(DESTDIR)/$(XGL_FONT_DIR) ; \
		install -m 644 SCCS/$$i.phont $(DESTDIR)/$(XGL_FONT_DIR) ; \
	    done ;							\
	fi

