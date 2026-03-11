#
# Makefile for GT utilities 
#
#   This makefile keeps track of which packages
#   need to be remade by checking the datestamp
#   on the package's directory against a datestamp
#   kept in a file called .<pkgname>.built
#
#
#

#
#	Locate the source directory
#
SRCDIR:sh = cd ../..; pwd

#
# 	The list of packages
#
GFX_PKGS = gtconfig probe quicktest

#
# 	Create .<pkg>.built out of the package names
#
GFX_BUILD = $(GFX_PKGS:%=$(DATESTAMP)/%_built) 

# 	The datestamp directory
#
DATESTAMP = .stamp

#
# 	We are actually building the .<pkg>.built files
# 	but since they depend on the packages, the
# 	package will get built along the way
#
all: $(DATESTAMP) $(GFX_BUILD)
	echo "### Done building Graphics packages"

#
# 	Each .<pkg>.built file depends on <pkg>, which
# 	means you must cd into the <pkg> directory and
# 	run 'make' before the date$(DATESTAMP) file can be
# 	updated
#
$(GFX_BUILD): $$(@:$(DATESTAMP)/%_built=%)
	@touch $@

#
# 	If the user specified one package to be
# 	built, attempt to build that package
#
$(GFX_PKGS): $(DATESTAMP) $$(@:%=force_%)
$(GFX_PKGS:%=force_%):
	@echo "### Building package $(@:force_%=%)"
	@(cd $(@:force_%=%); $(MAKE) SRC=$(SRCDIR))

#
# 	In case the stamp directory gets erased
#
$(DATESTAMP):
	mkdir $(DATESTAMP)


#
#	Clean up if requested
#
clean:
	-@for foo in $(GFX_PKGS) ; \
		do (echo Cleaning $$foo...; cd $$foo; $(MAKE) clean SRC=$(SRCDIR)); \
	done

#
#	In case we abort the build, don't
# 	remove the datestamp files
#
.PRECIOUS: $(GFXBUILD)
