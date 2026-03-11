#
# @(#)Makefile	1.3	91/08/16 SMI
#

# Makefile for audiotool's copy of devguide libraries


all:
	cd libguide; $(MAKE) -e DEFS="$(DEFS)" all
	cd libguidexv; $(MAKE) -e DEFS="$(DEFS)" all

includes:
	cd libguide; $(MAKE) -e DEFS="$(DEFS)" includes
	cd libguidexv; $(MAKE) -e DEFS="$(DEFS)" includes
	cd include;  $(MAKE) -e DEFS="$(DEFS)" includes

clean:
	cd libguide; $(MAKE) -e DEFS="$(DEFS)" clean
	cd libguidexv; $(MAKE) -e DEFS="$(DEFS)" clean
	cd include;  $(MAKE) -e DEFS="$(DEFS)" clean
spotless:
	cd libguide; $(MAKE) -e DEFS="$(DEFS)" spotless
	cd libguidexv; $(MAKE) -e DEFS="$(DEFS)" spotless
	cd include;  $(MAKE) -e DEFS="$(DEFS)" spotless

strings:
