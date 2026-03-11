#
# @(#)Makefile 1.12 92/10/23  SMI
#
# XGL src/swp/nurbs/Surf Makefile
#

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = Eval Param TrimCompile TrimTess

# SO_SOURCES - any src files that do not have any global data go here

SO_SOURCES =				\
		NuPatch.cc		\
		NuPcPatch.cc		\
		NuPcPatchComb.cc	\
		NuPcPatchTess.cc	\
		NuSubPatch.cc           \
		NuSurfGcache.cc      

H_FILES =				\
		NuPatch.h		\
		NuPatchArr.h		\
		NuPcPatch.h		\
		NuPcPatchList.h		\
		NuSubPatch.h            \
		NuSurfGcache.h


# EXTRACT_FILES - All files to be extracted with make extract
EXTRACT_FILES = $(SO_SOURCES) $(H_FILES)

# DD_RELEASE_FILES - All files needed to relase XGL
#                    for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES =

# Put the object files in the appropriate directory - SA_OBJS is for
#  .o's compiled without -PIC
SA_OBJS = $(SA_SOURCES:%.cc=../../$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=../../$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I../include -I$(OPENWINHOME)/include \
	-I$(XGLHOME)/src/swp/nurbs/Basis -I$(XGLHOME)/src/swp/nurbs/Curve \
	-I$(XGLHOME)/src/swp/nurbs/Low -I$(XGLHOME)/src/swp/nurbs/Surf \
	-I$(XGLHOME)/src/swp/nurbs/Surf/Eval \
	-I$(XGLHOME)/src/swp/nurbs/Surf/Param \
	-I$(XGLHOME)/src/swp/nurbs/Surf/TrimCompile \
	-I$(XGLHOME)/src/swp/nurbs/Surf/TrimTess \
	-I$(XGLHOME)/src/swp/nurbs/TravState

# Standard target definitions
include $(XGLHOME)/cc_include.mk 

# All compilations go into swp objs area
SETUP_DIRS = NONE

# The various ways to build XGL

# Do not make loadable libraries - so we can use the debugger
debug-static-cc debug-static-sb-cc profile-static-cc: $$(SA_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				$(MAKE) $@                      \
					"DO_SUBDIRS=YES"        \
					"CCC = $(CCC)"          \
					"CCFLAGS = $(CCFLAGS)"  \
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi;
	-@touch ../../.xglDoSwpLink
 
# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				echo "";			\
				echo "    Linking: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) $@                      \
					"DO_SUBDIRS=YES"	\
					"CCC = $(CCC)"          \
					"CCFLAGS = $(CCFLAGS)"  \
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi;
	-@touch ../../.xglDoSwpLink

# Link only
# No linking at this level - must be done at swp 
# NOTE: Still must drop down to subdirs though (pass a target
#       without a -ld to subdirs)
#
debug-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) debug "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

debug-sb-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) debug-sb "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

opt-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) opt "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

opt-sb-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) opt-sb "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

profile-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) profile "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

profile-static-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) profile-static "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi;

	-@ar rv $(XGLHOME)/lib/libxgl-pg.a $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/libxgl-pg.a

tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				(cd $$i; echo "";		\
				echo "    Compiling: "$$i" " ;	\
				echo "    --------------------------" ; \
				$(MAKE) tcov "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi

# Compile and Link - target dependencies
debug: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.so.$(VERSION)

debug-sb: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION)

debug-static: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION)

opt: $(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION)

opt-sb: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION)

profile: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION)

profile-static: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION)

tcov: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION)

# Compile and Link - library dependencies
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-ld "DO_SUBDIRS = YES"

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-sb-ld "DO_SUBDIRS = YES"
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) debug-static-ld "DO_SUBDIRS = YES"
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-ld "DO_SUBDIRS = YES"
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-sb-ld "DO_SUBDIRS = YES"
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) profile-ld "DO_SUBDIRS = YES"
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) profile-static-ld "DO_SUBDIRS = YES"
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) tcov-ld "DO_SUBDIRS = YES"
 
 
# Static Libs
debug-static-ld debug-static-sb-ld:
	-@ar rv $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a
 
# Rules for .cc's on this level
../../$$(SA_DIR)/%.o: %.cc
	-@echo "      >>> compiling $@" 
	-@$(COMPILE.cc) $< -o $@
	-@touch ../../.xglDoSwpLink

../../$$(SA_DIR)-pic/%.o: %.cc
	-@echo "      >>> compiling $@" 
	-@$(COMPILE.cc) -PIC $< -o $@
	-@touch ../../.xglDoSwpLink

