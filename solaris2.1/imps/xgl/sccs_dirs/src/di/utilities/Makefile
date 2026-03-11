#
# @(#)Makefile 1.29 92/10/23  SMI
#
# XGL src/di/utilities  Makefile

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = NONE
#
# Note! Any files in this directory must also be listed in ../Makefile
#
# SO_SOURCES - any src files that do not have any global data go here
SO_SOURCES =	Accumulation.cc         \
                Bbox.cc                 \
		ConicUtil3d.cc		\
		CopyBuffer.cc		\
                Dcue.cc                 \
		FaceDist.cc		\
		FlManager.cc		\
		Lighting.cc		\
		ListOfDpMgr.cc		\
                Normal.cc               \
		MaskAndRop.cc		\
		ModelClipMmk.cc		\
		ModelClipMpl.cc		\
		ModelClipPgon.cc	\
		ModelClipTstrip.cc	\
		PixRect.cc		\
		PixRectMem.cc		\
		PixRectMemAllocated.cc	\
		PixRectMemAssigned.cc	\
		PgonClass.cc		\
		PgonDcmp.cc		\
		PlManager.cc		\
		RefDpCtx.cc		\
		RefDpCtx2d.cc		\
		RefDpCtx3d.cc		\
		SfontUtil.cc

# EXTRACT_FILES - All files to be extracted with make extract
EXTRACT_FILES = $(SO_SOURCES)

# DD_RELEASE_FILES - All files needed to relase XGL
#                    for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES =

# Put the object files in the appropriate directory - SA_OBJS is for
#  .o's compiled without -PIC
SA_OBJS = $(SA_SOURCES:%.cc=../$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=../$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I./include -I$(OPENWINHOME)/include

# Standard target definitions
include $(XGLHOME)/cc_include.mk 

# all compilations go in do objs directory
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
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi;
	-@touch ../.xglDoLink
 
# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				$(MAKE) $@                      \
					"DO_SUBDIRS=YES"	\
					"CCC = $(CCC)"          \
					"CCFLAGS = $(CCFLAGS)"  \
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi;
	-@touch ../.xglDoLink

# No linking done at this level - must be done from di
debug-ld debug-sb-ld opt-ld opt-sb-ld profile-ld tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;                      \
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;                                   \
		fi;                                             \
	fi
 
# Compile and Link - target dependencies
debug: $(XGLHOME)/lib/$(LIB_NAME)-db.so.$(VERSION)

debug-sb: $(XGLHOME)/lib/$(LIB_NAME)-sb-db.so.$(VERSION)

debug-static: $(XGLHOME)/lib/$(LIB_NAME)-db.sa.$(VERSION)

opt: $(XGLHOME)/lib/$(LIB_NAME).so.$(VERSION)

opt-sb: $(XGLHOME)/lib/$(LIB_NAME)-sb.so.$(VERSION)

profile: $(XGLHOME)/lib/$(LIB_NAME)-pg.so.$(VERSION)

profile-static: $(XGLHOME)/lib/$(LIB_NAME)-pg.sa.$(VERSION)

tcov: $(XGLHOME)/lib/$(LIB_NAME)-tcov.so.$(VERSION)
 
# Compile and Link - library dependencies
$(XGLHOME)/lib/$(LIB_NAME)-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-ld
 
$(XGLHOME)/lib/$(LIB_NAME)-sb-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-sb-ld
 
$(XGLHOME)/lib/$(LIB_NAME)-db.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) debug-static-ld
 
$(XGLHOME)/lib/$(LIB_NAME).so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-ld
 
$(XGLHOME)/lib/$(LIB_NAME)-sb.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-sb-ld
 
$(XGLHOME)/lib/$(LIB_NAME)-pg.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) profile-ld
 
$(XGLHOME)/lib/$(LIB_NAME)-pg.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) profile-static-ld
 
$(XGLHOME)/lib/$(LIB_NAME)-tcov.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) tcov-ld
 
# Static Libs
debug-static-ld debug-static-sb-ld:
 
profile-static-ld:

# Rules for .cc's on this level
../$$(SA_DIR)/%.o: %.cc
	$(COMPILE.cc) $< -o $@
	-@touch ../.xglDoLink

../$$(SA_DIR)-pic/%.o: %.cc
	$(COMPILE.cc) -PIC $< -o $@
	-@touch ../.xglDoLink

