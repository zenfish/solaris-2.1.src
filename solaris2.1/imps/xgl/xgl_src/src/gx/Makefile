#
# @(#)Makefile 1.44 92/10/23 SMI
#
#
# XGL src/gx Makefile
#

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = include

# SO_SOURCES - any src files that do not have any global data go here

# Removed until after Beta: Gx3dLi2Mpl.cc Gx3dLi2Md.cc Gx3dLi1Qmesh.cc Gx3dLi1Stext.cc

SO_SOURCES = \
DpCtxGx.cc 		DpCtx3dGx.cc		DpCtx2dGx.cc \
DpDevGx.cc		DpMgrGx.cc		DpLibGx.cc \
GxUtil.cc 		\
Gx2dLi1Image.cc 	Gx3dLi1Image.cc \
GxLi1GetPixel.cc	Gx3dLi1GetPixel.cc	Gx2dLi1GetPixel.cc \
GxLi1SetPixel.cc 	Gx3dLi1SetPixel.cc	Gx2dLi1SetPixel.cc \
GxLi1NewFrame.cc 	Gx3dLi1NewFrame.cc 	Gx2dLi1NewFrame.cc \
GxLi1CpyBuff.cc		Gx3dLi1CpyBuff.cc	Gx2dLi1CpyBuff.cc \
Gx3dLi1Tstrip.cc \
Gx2dLi1Mpl.cc		Gx2dLi1Msp.cc  		Gx2dLi1Mm.cc \
Gx3dLi1Mpl.cc 		Gx3dLi1Mm.cc 		Gx3dLi1Msp.cc	\
Gx2dLi1Pgon.cc		Gx3dLi1Pgon.cc \
Gx3dLi3Mdot.cc		Gx3dLi3Mspan.cc		Gx3dLi3Vec.cc \
Gx2dLi3Mdot.cc		Gx2dLi3Mspan.cc		Gx2dLi3Vec.cc \
Gx3dLi3CpyBuff.cc	Gx2dLi3CpyBuff.cc	Gx3dLi2Tlist.cc \
GxLineClip.cc
 
# EXTRACT_FILES - All files to be extracted with make extract
EXTRACT_FILES = $(SO_SOURCES)

# DD_RELEASE_FILES - All files needed to relase XGL
#                    for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES =

# LIB_NAME - the name of the library to archive to - the
#           name is assumed to be of the form 
LIB_NAME = xglSUNWcg6

# Put the object files in the appropriate directory - SA_OBJS is for
#  .o's compiled without -PIC
SA_OBJS = $(SA_SOURCES:%.cc=$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I./include -I$(OPENWINHOME)/include

# Standard target definitions
include $(XGLHOME)/cc_include.mk

# The various ways to build XGL

# Do not make loadable libraries - so we can use the debugger
debug-static-cc debug-static-sb-cc profile-static-cc: $$(SA_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $CCC"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi

# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $(CCC)"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi

# Link only - do not compile 
debug-ld debug-sb-ld opt-ld opt-sb-ld profile-ld tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi

	-@echo " ";
	-@echo "    Linking: $(LIB_NAME)$(LIB_EXT).so.$(VERSION)";
	-@echo "    -----------------------------";
	-@if [ "$(OSVER)" = "5" ]; then                        		\
	    rm -f $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;	\
	    ln -s $(LIB_NAME)$(LIB_EXT).so.$(VERSION) $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;\
	    $(LD) $(SO_OBJS) $(LDFLAGS)					\
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      -lxgl$(LIB_EXT) $(LDLIBS) -lc;				\
	else \
	    $(LD) $(SO_OBJS) $(LDFLAGS)	\
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      $(LDLIBS) ; \
	fi;
	-@echo "    Done";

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
debug-static-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/libxgl-db.a $(SA_OBJS) ; \
		ranlib $(XGLHOME)/lib/libxgl-db.a

debug-static-sb-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/libxgl-sb-db.a $(SA_OBJS) ; \
		ranlib $(XGLHOME)/lib/libxgl-sb-db.a

profile-static-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/libxgl-pg.a $(SA_OBJS) ; \
		ranlib $(XGLHOME)/lib/libxgl-pg.a

# Rules for .cc's on this level
$$(SA_DIR)/%.o: %.cc
	$(COMPILE.cc) $< -o $@

$$(SA_DIR)-pic/%.o: %.cc
	$(COMPILE.cc) -PIC $< -o $@
