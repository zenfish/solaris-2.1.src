#
# @(#)Makefile	1.14	91/08/16 SMI
#

# base of audiotool tree
AUDIO=..

all: includes

include $(AUDIO)/Makefile.master
# include $(AUDIO)/Makefile.panel

INCLUDES = c_varieties.h atool_i18n.h atool_types.h agc.h meter.h

# deskset includes that we use. sym-link them in here so all audiotool
# panels have access
DS_INCLUDES = ds_tooltalk.h ds_popup.h

includes:: multimedia $(INCLUDES) ds_includes
	cd sys; $(MAKE) includes

multimedia: FRC
	@if [ ! -h multimedia -a ! -d multimedia ] ; then \
		echo "creating sym-link: ../libaudio -> multimedia"; \
		ln -s ../libaudio multimedia; \
	fi

ds_includes: FRC
	@for i in $(DS_INCLUDES) ; do \
		if [ ! -h $$i ]; then \
			rm -f $$i; \
			echo "linking $(AUDIO)/$(DESKSET_SRC_DIR)/$$i -> ."; \
			ln -s $(AUDIO)/$(DESKSET_SRC_DIR)/$$i .; \
		fi ; \
	done

clean:: ;
spotless::
	cd sys; $(MAKE) spotless
	@for i in $(DS_INCLUDES) ; do \
		rm -f $$i; \
	done
	sccs clean

strings::

FRC:
