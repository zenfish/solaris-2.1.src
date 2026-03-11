#
# @(#)Makefile	1.4	91/08/16 SMI
#

# Makefile for audiotool's copy of devguide lib headers

LIBGUIDE_HDRS= gio.h guide.h guide_actions.h
LIBGUIDEXV_HDRS= gdd.h group.h gutil.h gfm.h group_impl.h gfm_ui.h

all:

includes:
	?@for i in $(LIBGUIDE_HDRS) ; do \
		if [ ! -h $$i ] ; then \
			rm -f $$i ; \
			echo linking ../libguide/$$i to . ; \
			ln -s ../libguide/$$i . ; \
		fi ; \
	done
	?@for i in $(LIBGUIDEXV_HDRS) ; do \
		if [ ! -h $$i ] ; then \
			rm -f $$i ; \
			echo linking ../libguidexv/$$i to . ; \
			ln -s ../libguidexv/$$i . ; \
		fi ; \
	done
	
clean::

spotless:
	?@for i in $(LIBGUIDE_HDRS) ; do \
		rm -f $$i ; \
	done
	?@for i in $(LIBGUIDEXV_HDRS) ; do \
		rm -f $$i ; \
	done
	sccs clean

strings:
