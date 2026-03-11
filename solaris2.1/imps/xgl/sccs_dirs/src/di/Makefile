#
# @(#)Makefile 1.137 92/10/23  SMI
#
# XGL src/di Makefile

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = utilities wrappers c++

# SO_SOURCES - any src files that do not have any global data go here
SO_SOURCES =				\
		ApiObject.cc		\
		Cmap.cc			\
		CmapDrawable.cc		\
		ConicData2d.cc          \
		ConicData3d.cc		\
		Context.cc		\
		Context2d.cc		\
		Context2dStack.cc	\
		Context3d.cc		\
		Context3dStack.cc	\
		DbgObject.cc		\
		Device.cc		\
                Dmap.cc                 \
                DmapTexture.cc          \
		DpCtx2d.cc		\
		DpCtx3d.cc		\
		DpDev.cc		\
		DpDevMemRas.cc		\
		DpDevRaster.cc		\
		DpDevWinRas.cc		\
		DpLib.cc		\
		DpMgr.cc		\
		Drawable.cc		\
		DrawableCgm.cc		\
		DrawableClient.cc	\
		DrawableFb.cc		\
		DrawableMem.cc		\
		DrawableRtn.cc		\
		DrawableSvr.cc		\
		DrawableXlib.cc		\
		Error.cc		\
		Gcache.cc		\
		GcachePrim.cc		\
		GcachePrimFacetList.cc	\
		GcachePrimMarker.cc	\
		GcachePrimMella.cc	\
		GcachePrimMpline.cc	\
		GcachePrimMspg.cc	\
		GcachePrimNCurve.cc	\
		GcachePrimNSurf.cc	\
		GcachePrimPgon.cc	\
		GcachePrimPtList.cc	\
		GcachePrimText.cc	\
		GcachePrimTstrip.cc	\
		GetText.cc		\
		GlobalState.cc		\
		InterfaceMgr.cc		\
		ItfMgr2d.cc		\
		ItfMgr3d.cc		\
		Light.cc		\
		LinePattern.cc		\
		Marker.cc		\
		NurbsData.cc		\
		Object.cc		\
                MipMapTexture.cc        \
		PipeCtx2d.cc		\
		PipeCtx3d.cc		\
		PipeLib.cc		\
		Pointer.cc		\
		PrimData.cc		\
		Raster.cc		\
		RasterMem.cc		\
		RasterWin.cc		\
		RasterWinRtn.cc		\
		RectData2d.cc		\
		RectData3d.cc		\
		Sfont.cc		\
		StrokeGroup.cc		\
		StrokeGroup3d.cc	\
                SwpCtx2d.cc		\
                SwpCtx3d.cc		\
		SwpLib.cc		\
		SysState.cc		\
                Texture.cc              \
		TransCopy.cc		\
		TransIdent.cc		\
		TransInvert.cc		\
		TransInvUtil.cc		\
		TransMult.cc		\
                TransPt.cc              \
                TransPtList.cc          \
		TransPtNm.cc		\
		TransRead.cc		\
		TransRotate.cc		\
		TransScale.cc		\
		TransTransl.cc		\
		TransTransp.cc		\
		TransUtil.cc		\
		TransWrite.cc		\
		Transform.cc		\
		UpdateTable.cc		\
		UpdateTable3d.cc	\
                ViewCache.cc		\
                ViewCache2d.cc		\
                ViewCache3d0.cc		\
                ViewCache3d1.cc		\
                ViewConcern2d.cc	\
                ViewConcern3d.cc	\
                ViewGrp2d.cc		\
                ViewGrp2dConfig.cc	\
                ViewGrp2dItf.cc		\
                ViewGrp3d.cc		\
                ViewGrp3dConfig.cc	\
                ViewGrp3dItf.cc		\
		XServer.cc


# Source names of files in subdirectories
SDIR_SOURCES =	Accumulation.cc         \
                Bbox.cc                 \
		ConicUtil3d.cc		\
		CopyBuffer.cc		\
                Dcue.cc                 \
                FaceDist.cc             \
		FlManager.cc		\
                Lighting.cc             \
		ListOfDpMgr.cc		\
                Normal.cc               \
                MaskAndRop.cc           \
                ModelClipMmk.cc         \
                ModelClipMpl.cc         \
                ModelClipPgon.cc        \
		ModelClipTstrip.cc	\
                PixRect.cc              \
                PixRectMem.cc           \
                PixRectMemAllocated.cc  \
                PixRectMemAssigned.cc   \
                PgonClass.cc            \
                PgonDcmp.cc		\
		PlManager.cc		\
                RefDpCtx.cc		\
                RefDpCtx2d.cc		\
                RefDpCtx3d.cc		\
		SfontUtil.cc		\
		WrapApi.cc		\
		WrapCmap.cc		\
		WrapContext.cc		\
		WrapContext2d.cc	\
		WrapContext3d.cc	\
                WrapDmapTexture.cc      \
		WrapError.cc		\
		WrapGcache.cc		\
		WrapLight.cc		\
		WrapLinePattern.cc	\
		WrapMarker.cc		\
                WrapMipMapTexture.cc    \
		WrapRasterMem.cc	\
		WrapRasterWin.cc	\
		WrapSfont.cc		\
		WrapSysState.cc		\
		WrapTransform.cc

CPLUSPLUS =     c++/_arr_map.o      \
                c++/_delete.o       \
                c++/_handler.o      \
                c++/_new.o          \
                c++/_vec.o          \
                c++/placenew.o      \
                c++/pure.o

# EXTRACT_FILES - All files to be extracted with make extract
EXTRACT_FILES = $(SO_SOURCES) xgl.modules

# DD_RELEASE_FILES - All files needed to relase XGL
#                    for a device driver writer.
DD_RELEASE_FILES = 

# SO_RELEASE_FILES - All files needed to release XGL
#                    for a complete source release.
SO_RELEASE_FILES =

# LIB_NAME - the name of the library to archive to - the
#           name is assumed to be of the form 
LIB_NAME = libxgl

# Put the object files in the appropriate directory - SA_OBJS is for
#  .o's compiled without -PIC
SA_OBJS = $(SA_SOURCES:%.cc=$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

SD_SA_OBJS = $(SDIR_SOURCES:%.cc=$(SA_DIR)/%.o)
SD_OBJS = $(SDIR_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

COMPILE.cc += -DXGL_CORE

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
				echo " "; echo "Compiling: `pwd`" ;	\
				echo "----------------------------------------------------------" ; \
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $(CCC)"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi;
	-@touch .xglDoLink

# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				echo " "; echo "Compiling: `pwd`" ;	\
				echo "----------------------------------------------------------" ; \
				$(MAKE) $@			\
					 "DO_SUBDIRS=YES"	\
					"CCC = $(CCC)"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi;
	-@touch .xglDoLink

# for SVr4 builds, it is essential to 'bake' the library name, with version
# number, into the .so so applications will subsequently link with the 
# correct library.

LIB_BAKED_NAME4X =
LIB_BAKED_NAME5X =
opt-ld := LIB_BAKED_NAME5X = -h $(LIB_NAME)$(LIB_EXT).so.$(VERSION) 
LIB_BAKED_NAME = $(LIB_BAKED_NAME$(OSVER)X)

# Link only - do not compile 
debug-ld debug-sb-ld opt-ld opt-sb-ld profile-ld tcov-ld:
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				$(MAKE) debug "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi

	-@echo " ";
	-@echo "    Linking: $(LIB_NAME)$(LIB_EXT).so.$(VERSION)";
	-@echo "    -----------------------------";
	-@if [ "$(OSVER)" = "5" ]; then					\
	    rm -f $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).so;		\
	    ln -s $(LIB_NAME)$(LIB_EXT).so.$(VERSION) $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).so;\
	    $(LD) $(SO_OBJS) $(SD_OBJS) $(CPLUSPLUS) $(LDFLAGS)		\
		-o $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).so.$(VERSION)	\
		$(LIB_BAKED_NAME) -lX11 -ldga $(LDLIBS) ;		\
	else								\
	    $(LD) $(SO_OBJS) $(SD_OBJS) $(CPLUSPLUS) $(LDFLAGS)		\
		-o $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).so.$(VERSION)	\
		$(LDLIBS) ;						\
	fi;
	-@rm -f .xglDoLink;
	-@echo "    Done";


# Compile and Link - target dependencies
debug: $(XGLHOME)/lib/$(LIB_NAME)-db.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
	    $(MAKE) debug-ld ;					\
	else							\
	    echo "No link required" ;				\
	fi

debug-sb: $(XGLHOME)/lib/$(LIB_NAME)-sb-db.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) debug-sb-ld ;				\
	else							\
		echo "No link required" ;			\
	fi

debug-static: $(XGLHOME)/lib/$(LIB_NAME)-db.sa.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) debug-static-ld ;			\
	else							\
		echo "No link required" ;			\
	fi

opt: $(XGLHOME)/lib/$(LIB_NAME).so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) opt-ld ;				\
	else							\
		echo "No link required" ;			\
	fi

opt-sb: $(XGLHOME)/lib/$(LIB_NAME)-sb.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) opt-sb-ld ;				\
	else							\
		echo "No link required" ;			\
	fi

profile: $(XGLHOME)/lib/$(LIB_NAME)-pg.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) profile-ld ;				\
	else							\
		echo "No link required" ;			\
	fi

profile-static: $(XGLHOME)/lib/$(LIB_NAME)-pg.sa.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) profile-static-ld ;			\
	else							\
		echo "No link required" ;			\
	fi

tcov: $(XGLHOME)/lib/$(LIB_NAME)-tcov.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "searching down through subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoLink ] ; then				\
		$(MAKE) tcov-ld ;				\
	else							\
		echo "No link required" ;			\
	fi

# Compile and Link - library dependencies
$(XGLHOME)/lib/$(LIB_NAME)-db.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi

$(XGLHOME)/lib/$(LIB_NAME)-sb-db.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi

$(XGLHOME)/lib/$(LIB_NAME)-db.sa.$(VERSION): $$(SA_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi

$(XGLHOME)/lib/$(LIB_NAME).so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi

$(XGLHOME)/lib/$(LIB_NAME)-sb.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi

$(XGLHOME)/lib/$(LIB_NAME)-pg.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi
 
$(XGLHOME)/lib/$(LIB_NAME)-pg.sa.$(VERSION): $$(SA_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi
 
$(XGLHOME)/lib/$(LIB_NAME)-tcov.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoLink ;				\
	fi
 
# Static Libs
debug-static-ld debug-static-sb-ld:
	-ar $(ARFLAGS) $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a $(SD_SA_OBJS) $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a
	-@rm -f .xglDoLink;

profile-static-ld:
	-@ar $(ARFLAGS) $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a $(SD_SA_OBJS) $(SA_OBJS) ; \
	ranlib $(XGLHOME)/lib/$(LIB_NAME)$(LIB_EXT).a
	-@rm -f .xglDoLink;

# Rules for .cc's on this level
$$(SA_DIR)/%.o: %.cc
	$(COMPILE.cc) $< -o $@
	-@touch .xglDoLink

$$(SA_DIR)-pic/%.o: %.cc
	$(COMPILE.cc) -PIC $< -o $@
	-@touch .xglDoLink


