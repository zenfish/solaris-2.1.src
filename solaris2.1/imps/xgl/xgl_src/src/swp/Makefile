#
# @(#)Makefile 1.79 92/10/23  SMI
#
# XGL src/swp Makefile

.KEEP_STATE:

# SUBDIRS - All directories added at this level must be here.
#           If there are no other directories to add set SUBDIRS
#           to NONE.
SUBDIRS = include nurbs

# SO_SOURCES - any src files that do not have any global data go here

SO_SOURCES =				\
		Swp2dLi1SetMPix.cc	\
		Swp2dLi1SetPixRow.cc	\
		Swp3dLi1SetMPix.cc	\
		Swp3dLi1SetPixRow.cc	\
		Swp2dClipPgon.cc	\
		Swp2dClipPline.cc	\
		Swp2dLi1Atext.cc        \
		Swp2dLi1BsplCrv.cc      \
                Swp2dLi1Marc.cc         \
                Swp2dLi1Mcir.cc         \
		Swp2dLi1Mmk.cc          \
		Swp2dLi1Mpl.cc          \
		Swp2dLi1Mrect.cc	\
		Swp2dLi1Msp.cc          \
		Swp2dLi1Pgon.cc         \
		Swp2dLi1Stext.cc        \
		Swp2dLi2Mdot.cc         \
		Swp2dLi2Mell.cc         \
		Swp2dLi2Mella.cc        \
		Swp2dLi2Mpl.cc          \
		Swp2dLi2Mrect.cc	\
		Swp2dLi2Msp.cc          \
		Swp2dLi2Pgon.cc         \
		Swp2dLRend.cc		\
		Swp2dERend.cc		\
		Swp2dReRend.cc		\
		Swp2dPick.cc		\
		Swp2dSpanUtil.cc	\
		Swp3dClipPgon.cc	\
		Swp3dClipPline.cc	\
                Swp3dLi1Accum.cc        \
		Swp3dLi1Atext.cc	\
		Swp3dLi1BsplCrv.cc	\
		Swp3dLi1BsplSrf.cc	\
                Swp3dLi1ClrAccum.cc     \
		Swp3dLi1GetPix.cc	\
		Swp3dLi1Marc.cc		\
		Swp3dLi1Mcir.cc		\
		Swp3dLi1Mella.cc	\
		Swp3dLi1Mmk.cc		\
		Swp3dLi1Mpl.cc		\
		Swp3dLi1Mrect.cc	\
		Swp3dLi1Msp.cc		\
		Swp3dLi1Pgon.cc		\
		Swp3dLi1Qmesh.cc	\
		Swp3dLi1Stext.cc	\
		Swp3dLi1Tlist.cc	\
		Swp3dLi1Tstrip.cc	\
		Swp3dLi2Mdot.cc		\
		Swp3dLi2Mpl.cc		\
		Swp3dLi2MplWide.cc	\
		Swp3dLi2Msp.cc		\
		Swp3dLi2Pgon.cc		\
		Swp3dLi2PgonRend.cc	\
		Swp3dLi2Tlist.cc	\
		Swp3dLi2TriRend.cc	\
		Swp3dLi2TriRend1.cc	\
		Swp3dLi2Tstrip.cc	\
		Swp3dPick.cc		\
		SwpCtx2dDef.cc		\
		SwpCtx3dDef.cc		\
		SwpLi1Image.cc		\
		SwpLi1Nframe.cc		\
		SwpLibDef.cc



# Source names of files in all of the nurbs subdirectories
SDIR_SOURCES =				\
		NuBasis.cc		\
		NuBasisBi.cc		\
		NuBasisBiBez.cc		\
		NuBasisBiBzD.cc		\
		NuBasisBiPow.cc		\
		NuBasisTrim.cc		\
		NuBasisUni.cc		\
		NuBasisUniBez.cc	\
		NuBasisUniBzD.cc	\
		NuBasisUniFd.cc		\
		NuBasisUniPow.cc	\
		NuBasisUniSym.cc	\
		NuBiPowDeriv.cc		\
		NuCtrlPhaseI.cc		\
		NuPoint.cc		\
		NuPointArr.cc		\
		NuTrimRoot.cc		\
					\
		NuCurveGcache.cc	\
		NuPcSpan.cc		\
		NuPcSpanConv.cc		\
		NuPcSpanNurb.cc		\
		NuSpan.cc		\
		NuSpanNurb.cc		\
					\
		Arr.cc			\
		ArrTp.cc		\
		Isqrt.cc		\
		ItemList.cc		\
		NuBsearch.cc		\
		NuError.cc		\
		NuKnotArr.cc		\
		SortItemList.cc		\
					\
		NuPatch.cc		\
		NuPcPatch.cc		\
		NuPcPatchComb.cc	\
		NuPcPatchTess.cc	\
		NuSubPatch.cc		\
		NuSurfGcache.cc		\
					\
		NuCtrlCompile.cc	\
		NuCtrlDegen.cc		\
		NuCtrlFlat.cc		\
		NuCtrlPaTess.cc		\
		NuCtrlPatch.cc		\
		NuInPcPaConv.cc		\
		NuInPcPatch.cc		\
		NuOutPoint.cc		\
		NuOutPtEval.cc		\
		NuSurfPrim.cc		\
					\
		NuOutPtParam.cc		\
		NuParamPaAdj.cc		\
		NuParamPaStky.cc	\
		NuParamPaTess.cc	\
		NuParamPaTiny.cc	\
		NuParamPatch.cc		\
		NuStickyLines.cc	\
		NuStitchArr.cc		\
		NuStitchArrT.cc		\
		NuStitchSub.cc		\
					\
		NuBorderGrid.cc		\
		NuMonotone.cc		\
		NuMonotonePak.cc	\
		NuSegBez.cc		\
		NuSegLin.cc		\
		NuSegTrim.cc		\
		NuStepTCurve.cc		\
		NuTrimCoVert.cc		\
		NuTrimCompile.cc	\
		NuTrimCurve.cc		\
		NuTrimLoop.cc		\
		NuTrimPaDegen.cc	\
		NuTrimPaStit.cc		\
		NuTrimPatch.cc		\
		NuTrimPcPaCmp.cc	\
		NuTrimPcPatch.cc	\
		NuVertExtreme.cc	\
		NuVertex.cc		\
		NuVregion.cc		\
					\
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
		NuTVTypes.cc		\
		NuTVregion.cc		\
		NuTVregnCells.cc	\
		NuTVregnSplit.cc	\
		NuTVregnTess.cc		\
		NuTrimPaSub.cc		\
		NuTrimPaTess.cc		\
					\
		NuContext.cc		\
		NuDebug.cc		\
		NuGenTriStrip.cc	\
		NuGlobal.cc		\
                NuProcSilh.cc		\
		NuQuadMesh.cc		\
		NuStepAnal.cc		\
		NuStepCurve.cc		\
		NuStepSurf.cc		\
		NuTessGcache.cc		\
		NuView.cc		\
		NuViewScale.cc		\
					\
		Nurbs.cc		\
		NurbsCtx.cc		\
		NurbsError.cc		\
		NurbsGenTriStrip.cc	\
		NurbsQuadGcache.cc	\
		NurbsQuadMesh.cc	\
		NurbsTriGcache.cc	\
		NurbsWireFrame.cc	\
		NurbsWireGcache.cc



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
LIB_NAME = xglSUNWswp

# Put the object files in the appropriate directory - SA_OBJS is for
#  .o's compiled without -PIC
SA_OBJS = $(SA_SOURCES:%.cc=$(SA_DIR)/%.o)
SO_OBJS = $(SO_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

SD_SA_OBJS = $(SDIR_SOURCES:%.cc=$(SA_DIR)/%.o)
SD_OBJS = $(SDIR_SOURCES:%.cc=$(SA_DIR)-pic/%.o)

INC_DIRS = -I$(XGLHOME)/src/include -I./include -I$(OPENWINHOME)/include

# Standard target definitions
include $(XGLHOME)/cc_include.mk

# The various ways to build XGL

# Do not make loadable libraries - so we can use the debugger
debug-static-cc debug-static-sb-cc profile-static-cc : $$(SA_OBJS)
	-@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				echo " "; echo "Compiling: `pwd`" ;	\
				echo "----------------------------------------------------------" ; \
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $CCC"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi;
	-@touch .xglDoSwpLink

# Compile only - do not link
debug-cc debug-sb-cc opt-cc opt-sb-cc profile-cc tcov-cc: $$(SO_OBJS)
	-@if [ "$SUBDIRS)" != "NONE" ]; then			\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( cd $$i ;			\
				echo " "; echo "Compiling: `pwd`" ;	\
				echo "----------------------------------------------------------" ; \
				$(MAKE) $@			\
					"DO_SUBDIRS=YES"	\
					"CCC = $CCC"		\
					"CCFLAGS = $(CCFLAGS)"	\
					"LD=$(LD)"		\
					"LDFLAGS=$(LDFLAGS)"	\
					"LDLIBS=$(LDLIBS)");	\
			done;					\
		fi;						\
	fi;
	-@touch .xglDoSwpLink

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
	-@if [ "$(OSVER)" = "5" ]; then					\
	    rm -f $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;    \
	    ln -s $(LIB_NAME)$(LIB_EXT).so.$(VERSION) $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so;\
	    $(LD) $(SO_OBJS) $(SD_OBJS) $(LDFLAGS)			\
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      -lxgl$(LIB_EXT) $(LDLIBS) -lc;                            \
	else								\
	    $(LD) $(SO_OBJS) $(SD_OBJS) $(LDFLAGS)			\
	      -o $(XGLHOME)/lib/pipelines/$(LIB_NAME)$(LIB_EXT).so.$(VERSION) \
	      $(LDLIBS) ;						\
	fi;
	-@rm -f .xglDoSwpLink;
	-@echo "    Done";


# Compile and Link - target dependencies
debug: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) debug-ld ;					\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi


debug-sb: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) debug-sb-ld ;				\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

debug-static: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) debug-static-ld ;				\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

opt: $(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) opt-ld ;					\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

opt-sb: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) opt-sb-ld ;					\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

profile: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) profile-ld ;				\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

profile-static: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) profile-static-ld ;				\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

tcov: $(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION)
	@if [ "$(SUBDIRS)" != "NONE" ]; then			\
		echo "" ;					\
		echo "searching down through swp subdirs...";	\
		if [ "$(DO_SUBDIRS)" = "YES" ]; then		\
			for i in $(SUBDIRS); do			\
				( echo ">>>>> SUBDIR = "$$i" <<<<<" ;	\
				cd $$i ;			\
				$(MAKE) $@ "DO_SUBDIRS = YES"); \
			done;					\
		fi;						\
	fi;

	@if [ -f .xglDoSwpLink ] ; then				\
	    $(MAKE) tcov-ld ;					\
	else							\
	    echo "" ;						\
	    echo ">>>>> No link required <<<<<" ;		\
	fi

# Compile and Link - library dependencies
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb-db.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-db.sa.$(VERSION): $$(SA_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi

$(XGLHOME)/lib/pipelines/$(LIB_NAME).so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-sb.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi

$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-pg.sa.$(VERSION): $$(SA_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi
 
$(XGLHOME)/lib/pipelines/$(LIB_NAME)-tcov.so.$(VERSION): $$(SO_OBJS)
	-@if [ ! -f $@ ] ; then					\
		touch .xglDoSwpLink ;				\
	fi
 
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
	-@touch .xglDoSwpLink

$$(SA_DIR)-pic/%.o: %.cc
	$(COMPILE.cc) -PIC $< -o $@
	-@touch .xglDoSwpLink

