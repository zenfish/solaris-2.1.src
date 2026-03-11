#
# @(#)Makefile 1.12 92/10/23  SMI
#
# XGL src/swp/nurbs/Surf/TrimTess  Makefile
#

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = NONE

# SO_SOURCES - any src files that do not have any global data go here

SO_SOURCES =				\
		NuGarey.cc		\
		NuGareyStack.cc		\
		NuTVBase.cc		\
		NuTVBorBor.cc		\
		NuTVBorLin.cc		\
		NuTVLinBor.cc		\
		NuTVLinLin.cc		\
		NuTVLinLinDT.cc		\
		NuTVLinSame.cc		\
		NuTVRow.cc		\
		NuTVSideBor.cc		\
		NuTVSideLin.cc		\
		NuTVSideTrim.cc		\
		NuTVregion.cc		\
		NuTVregnCells.cc	\
		NuTVregnSplit.cc	\
		NuTVregnTess.cc		\
		NuTrimPaSub.cc		\
		NuTrimPaTess.cc         \
                NuTVTypes.cc

H_FILES =	NuGarey.h \
		NuGareyStack.h \
		NuRowEnd.h \
		NuTVBase.h \
		NuTVBorBor.h \
		NuTVBorDec.h \
		NuTVBorInc.h \
		NuTVDecBor.h \
		NuTVDecDec.h \
		NuTVDecInc.h \
		NuTVBorLin.h \
		NuTVIncBor.h \
		NuTVIncDec.h \
		NuTVIncInc.h \
		NuTVLinBor.h \
		NuTVLinDiff.h \
		NuTVLinLin.h \
		NuTVLinSame.h \
		NuTVList.h \
		NuTVRow.h \
		NuTVSide.h \
		NuTVSideBor.h \
		NuTVSideLin.h \
		NuTVSideTrim.h \
		NuTVregion.h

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
SA_OBJS = $(SA_SOURCES:%.cc=../../../$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=../../../$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I../../include -I$(OPENWINHOME)/include \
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
	-@touch ../../../.xglDoSwpLink
 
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
					"LDFLAGS=$(LDFLAGS)");  \
			done;                                   \
		fi;                                             \
	fi;
	-@touch ../../../.xglDoSwpLink

# No linking done at this level - must be done from di
debug-ld debug-sb-ld opt-ld opt-sb-ld profile-ld tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then                   \
		if [ "$(DO_SUBDIRS)" = "YES" ]; then            \
			for i in $(SUBDIRS); do                 \
				( cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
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
	@$(MAKE) debug-ld

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) debug-sb-ld
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) debug-static-ld
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-ld
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) opt-sb-ld
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) profile-ld
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION): $$(SA_OBJS)
	@$(MAKE) profile-static-ld
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION): $$(SO_OBJS)
	@$(MAKE) tcov-ld
 
 
# Static Libs
debug-static-ld debug-static-sb-ld:
 
profile-static-ld:
	-@ar rv $(XGLHOME)/lib/libxgl-pg.a $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/libxgl-pg.a


# Rules for .cc's on this level
../../../$$(SA_DIR)/%.o: %.cc
	-@echo "      >>> compiling $@"
	-@$(COMPILE.cc) $< -o $@
	-@touch ../../../.xglDoSwpLink

../../../$$(SA_DIR)-pic/%.o: %.cc
	-@echo "      >>> compiling $@"
	-@$(COMPILE.cc) -PIC $< -o $@
	-@touch ../../../.xglDoSwpLink

