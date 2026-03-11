##
#
# Makefile for the Xlib client library
#
# @(#)Makefile	23.49 92/06/23
#
##

#
# Copyright (c) 1990 by Sun Microsystems, Inc.
#

SOURCEDIR		= ../..

SHDIR			= ${SOURCEDIR}/bin/xnews/libshapes
DGADIR			= ${SOURCEDIR}/lib/libdga/${DIR.targetarch}/shared

include ${SOURCEDIR}/config/Master.cfg

reordered::	buildreorderedoptimized
SVR4-REORDER	= svr4-reorder

REORDER.OPT-sun4-svr4	= -xF
REORDER.OPTIONS		= ${REORDER.OPT${TARGET_ARCH}}
f.SHARED		= -O2 ${REORDER.OPTIONS}

REORDER.Tooldir	= ${SOURCEDIR}/proto-tool-Obj-sun4
REORDER.Tools	= as_filter pacman pacorder
ASOPTION		= -Qpath ${REORDER.Tooldir} -Qoption as -split_functions
f.REORDERED		= -O2 ${ASOPTION}
LIBRARY			= X11
LIBRARY.tool		=
LIBRARY.deliverable	= ${LIBRARY}
TOOL			=
DELIVERABLE		= deliverable
STATIC			= static
SHARED			= shared
LIBMAJORVER		= 4
LIBMINORVER		= 3
OBJECTS			= ${SAOBJS} ${SOOBJS}
OBJECTS.sa		= ${SAOBJS}
SOURCES			= ${OBJECTS:%.o=%.c}
FILES.lib		= XErrorDB XKeysymDB
DEFINES 		= ${XLIBDEFINES}
#DEFINES 		= ${XLIBDEFINES} -DDIRECT_XLIB
LDOPTS			= -lsocket -lnsl -lc -ldl

HEADERS			= ${FILES.lib}
INCLUDE			= -I${SOURCEDIR}/include -I${SOURCEDIR}/include/X11 \
			  -I${SOURCEDIR}/bin/xnews/libshapes/include

DERIVEDFILES		=

MAKE.install.target	= install_MIT

INSTALL.directory	= ${DEST.lib}
INSTALL.lintlib.dir	= ${DEST.lib.lint}
INSTALL.tool.directory	=

include ${RULESET.library}

SYMVER-sun4-svr4	= 1
SYMVER-sun4		= 1.0
SYMVER			= ${SYMVER${TARGET_ARCH}}       

install_MIT: ${FILES.lib}
	@for file in ${FILES.lib} ; do \
	  if cmp -s $$file ${DEST.lib}/$$file ; \
	    then : ; \
	    else \
		${ECHO} "$$file 	=> ${DEST.lib}" ; \
		${TINSTALL} $$file ${DEST.lib} ; \
	  fi \
	done
	(\
		cd ${INSTALL.directory};	\
		${RM} libX.a libX.sa.${SYMVER} libX.so.${SYMVER} libX.so; \
		${LN} libX11.a libX.a;		\
		${LN} libX11.sa.${LIBVER} libX.sa.${SYMVER};\
		${LN} libX11.so.${LIBVER} libX.so.${SYMVER};\
		${LN} libX.so.${LIBVER} libX.so;\
	)


# Lint Notes:
# structure alignment errors can safely be ignored.
# complaints about qevent can be ignored too.

# The following are from libXau...
AUTH.o=	AuDispose.o \
	AuFileName.o \
	AuGetAddr.o \
	AuRead.o
AUTH.c= ${AUTH.o:%.o=%.c}

${AUTH.c}: ../libXau/$$@
	${RM} $@
	cp ../libXau/$@ $@

SAOBJS =\
	evtomask.o \
	globals.o 

SOOBJS =\
	Context.o \
	Depths.o \
	GetGCVals.o \
	GetNrmHint.o \
	GetRGBCMap.o \
	GetTxtProp.o \
	GetWMCMapW.o \
	GetWMProto.o \
	Iconify.o \
	ParseCmd.o \
	PixFormats.o \
	PropAlloc.o \
	Quarks.o \
	ReconfWM.o \
	SetNrmHint.o \
	SetRGBCMap.o \
	SetTxtProp.o \
	SetWMCMapW.o \
	SetWMProps.o \
	SetWMProto.o \
	StrToText.o \
	TextToStr.o \
	WMGeom.o \
	Withdraw.o \
	XAllCells.o \
	XAllPlanes.o \
	XAllowEv.o \
	XAutoRep.o \
	XBackgnd.o \
	XBdrWidth.o \
	XBell.o \
	XBorder.o \
	XChAccCon.o \
	XChActPGb.o \
	XChClMode.o \
	XChCmap.o \
	XChGC.o \
	XChKeyCon.o \
	XChPntCon.o \
	XChProp.o \
	XChSaveSet.o \
	XChWAttrs.o \
	XChWindow.o \
	XChkIfEv.o \
	XChkMaskEv.o \
	XChkTypEv.o \
	XChkTypWEv.o \
	XChkWinEv.o \
	XCirWin.o \
	XCirWinDn.o \
	XCirWinUp.o \
	XClDisplay.o \
	XClear.o \
	XClearArea.o \
	XConfWind.o \
	XConnDis.o \
	XConvSel.o \
	XCopyArea.o \
	XCopyCmap.o \
	XCopyGC.o \
	XCopyPlane.o \
	XCrBFData.o \
	XCrCmap.o \
	XCrCursor.o \
	XCrGC.o \
	XCrGlCur.o \
	XCrPFBData.o \
	XCrPixmap.o \
	XCrWindow.o \
	XCursor.o \
	XDefCursor.o \
	XDelProp.o \
	XDestSubs.o \
	XDestWind.o \
	XDisName.o \
	XDrArc.o \
	XDrArcs.o \
	XDrLine.o \
	XDrLines.o \
	XDrPoint.o \
	XDrPoints.o \
	XDrRect.o \
	XDrRects.o \
	XDrSegs.o \
	XErrDes.o \
	XErrHndlr.o \
	XEvToWire.o \
	XFSSaver.o \
	XFetchName.o \
	XFillArc.o \
	XFillArcs.o \
	XFillPoly.o \
	XFillRect.o \
	XFillRects.o \
	XFlush.o \
	XFont.o \
	XFontInfo.o \
	XFontNames.o \
	XFreeCmap.o \
	XFreeCols.o \
	XFreeCurs.o \
	XFreeEData.o \
	XFreeGC.o \
	XFreePix.o \
	XGCMisc.o \
	XGeom.o \
	XGetAtomNm.o \
	XGetColor.o \
	XGetDflt.o \
	XGetFPath.o \
	XGetFProp.o \
	XGetGeom.o \
	XGetHColor.o \
	XGetHints.o \
	XGetIFocus.o \
	XGetImage.o \
	XGetKCnt.o \
	XGetMoEv.o \
	XGetPCnt.o \
	XGetPntMap.o \
	XGetProp.o \
	XGetSOwner.o \
	XGetSSaver.o \
	XGetStCmap.o \
	XGetWAttrs.o \
	XGrButton.o \
	XGrKey.o \
	XGrKeybd.o \
	XGrPointer.o \
	XGrServer.o \
	XHost.o \
	XIfEvent.o \
	XImText.o \
	XImText16.o \
	XImUtil.o \
	XInitExt.o \
	XInsCmap.o \
	XIntAtom.o \
	XKeyBind.o \
	XKeysymStr.o \
	XKillCl.o \
	XLiHosts.o \
	XLiICmaps.o \
	XLiProps.o \
	XListExt.o \
	XLoadFont.o \
	XLookupCol.o \
	XLowerWin.o \
	XMacros.o \
	XMapRaised.o \
	XMapSubs.o \
	XMapWindow.o \
	XMaskEvent.o \
	XMisc.o \
	XModMap.o \
	XMoveWin.o \
	XNextEvent.o \
	XOpenDis.o \
	XParseCol.o \
	XParseGeom.o \
	XPeekEvent.o \
	XPeekIfEv.o \
	XPending.o \
	XPmapBgnd.o \
	XPmapBord.o \
	XPolyReg.o \
	XPolyTxt.o \
	XPolyTxt16.o \
	XPutBEvent.o \
	XPutImage.o \
	XQuBest.o \
	XQuColor.o \
	XQuColors.o \
	XQuCurShp.o \
	XQuExt.o \
	XQuKeybd.o \
	XQuPntr.o \
	XQuStipShp.o \
	XQuTextE16.o \
	XQuTextExt.o \
	XQuTileShp.o \
	XQuTree.o \
	XRaiseWin.o \
	XRdBitF.o \
	XRecolorC.o \
	XReconfWin.o \
	XRegion.o \
	XRepWindow.o \
	XRestackWs.o \
	XRotProp.o \
	XSelInput.o \
	XSendEvent.o \
	XSetBack.o \
	XSetCRects.o \
	XSetClMask.o \
	XSetClOrig.o \
	XSetDashes.o \
	XSetFPath.o \
	XSetFont.o \
	XSetFore.o \
	XSetFunc.o \
	XSetHints.o \
	XSetIFocus.o \
	XSetLStyle.o \
	XSetPMask.o \
	XSetPntMap.o \
	XSetSOwner.o \
	XSetSSaver.o \
	XSetStCmap.o \
	XSetState.o \
	XSetStip.o \
	XSetTSOrig.o\
	XSetTile.o \
	XStBytes.o \
	XStColor.o \
	XStColors.o \
	XStNColor.o \
	XStName.o \
	XStrKeysym.o \
	XSync.o \
	XSynchro.o \
	XText.o \
	XText16.o \
	XTextExt.o \
	XTextExt16.o \
	XTrCoords.o \
	XUndefCurs.o \
	XUngrabBut.o \
	XUngrabKbd.o \
	XUngrabKey.o \
	XUngrabPtr.o \
	XUngrabSvr.o \
	XUninsCmap.o \
	XUnldFont.o \
	XUnmapSubs.o \
	XUnmapWin.o \
	XVisUtil.o \
	XWarpPtr.o \
	XWinEvent.o \
	XWindow.o \
	XWrBitF.o \
	XlibInt.o \
	Xrm.o \
	Xstreams.o \
	${AUTH.o}

#SOOBJS =\
	Context.o \
	Depths.o \
	GetGCVals.o \
	GetNrmHint.o \
	GetRGBCMap.o \
	GetTxtProp.o \
	GetWMCMapW.o \
	GetWMProto.o \
	Iconify.o \
	ParseCmd.o \
	PixFormats.o \
	PropAlloc.o \
	Quarks.o \
	DReconfWM.o \
	SetNrmHint.o \
	SetRGBCMap.o \
	SetTxtProp.o \
	SetWMCMapW.o \
	SetWMProps.o \
	SetWMProto.o \
	StrToText.o \
	TextToStr.o \
	WMGeom.o \
	Withdraw.o \
	XAllCells.o \
	XAllPlanes.o \
	XAllowEv.o \
	XAutoRep.o \
	DXBackgnd.o \
	DXBdrWidth.o \
	XBell.o \
	XBorder.o \
	XChAccCon.o \
	XChActPGb.o \
	XChClMode.o \
	XChCmap.o \
	DXChGC.o \
	XChKeyCon.o \
	XChPntCon.o \
	XChProp.o \
	XChSaveSet.o \
	DXChWAttrs.o \
	XChWindow.o \
	XChkIfEv.o \
	XChkMaskEv.o \
	XChkTypEv.o \
	XChkTypWEv.o \
	XChkWinEv.o \
	XCirWin.o \
	XCirWinDn.o \
	XCirWinUp.o \
	DXClDisplay.o \
	DXClear.o \
	DXClearArea.o \
	XConfWind.o \
	XConnDis.o \
	XConvSel.o \
	DXCopyArea.o \
	XCopyCmap.o \
	DXCopyGC.o \
	DXCopyPlane.o \
	XCrBFData.o \
	XCrCmap.o \
	XCrCursor.o \
	DXCrGC.o \
	XCrGlCur.o \
	XCrPFBData.o \
	DXCrPixmap.o \
	DXCrWindow.o \
	XCursor.o \
	XDefCursor.o \
	XDelProp.o \
	XDestSubs.o \
	DXDestWind.o \
	XDisName.o \
	DXDrArc.o \
	DXDrArcs.o \
	DXDrLine.o \
	DXDrLines.o \
	DXDrPoint.o \
	DXDrPoints.o \
	DXDrRect.o \
	DXDrRects.o \
	DXDrSegs.o \
	XErrDes.o \
	XErrHndlr.o \
	XEvToWire.o \
	XFSSaver.o \
	XFetchName.o \
	DXFillArc.o \
	DXFillArcs.o \
	DXFillPoly.o \
	DXFillRect.o \
	DXFillRects.o \
	XFlush.o \
	DXFont.o \
	XFontInfo.o \
	XFontNames.o \
	XFreeCmap.o \
	XFreeCols.o \
	XFreeCurs.o \
	XFreeEData.o \
	DXFreeGC.o \
	DXFreePix.o \
	DXGCMisc.o \
	XGeom.o \
	XGetAtomNm.o \
	XGetColor.o \
	XGetDflt.o \
	XGetFPath.o \
	XGetFProp.o \
	DXGetGeom.o \
	XGetHColor.o \
	XGetHints.o \
	XGetIFocus.o \
	DXGetImage.o \
	XGetKCnt.o \
	XGetMoEv.o \
	XGetPCnt.o \
	XGetPntMap.o \
	XGetProp.o \
	XGetSOwner.o \
	XGetSSaver.o \
	XGetStCmap.o \
	DXGetWAttrs.o \
	XGrButton.o \
	XGrKey.o \
	XGrKeybd.o \
	XGrPointer.o \
	DXGrServer.o \
	XHost.o \
	XIfEvent.o \
	DXImText.o \
	DXImText16.o \
	XImUtil.o \
	XInitExt.o \
	XInsCmap.o \
	XIntAtom.o \
	XKeyBind.o \
	XKeysymStr.o \
	XKillCl.o \
	XLiHosts.o \
	XLiICmaps.o \
	XLiProps.o \
	XListExt.o \
	DXLoadFont.o \
	XLookupCol.o \
	XLowerWin.o \
	XMacros.o \
	XMapRaised.o \
	XMapSubs.o \
	DXMapWindow.o \
	XMaskEvent.o \
	XMisc.o \
	XModMap.o \
	XMoveWin.o \
	XNextEvent.o \
	DXOpenDis.o \
	XParseCol.o \
	XParseGeom.o \
	XPeekEvent.o \
	XPeekIfEv.o \
	XPending.o \
	DXPmapBgnd.o \
	XPmapBord.o \
	DXPolyTxt16.o \
	XPolyReg.o \
	DXPolyTxt.o \
	XPutBEvent.o \
	DXPutImage.o \
	XQuBest.o \
	XQuColor.o \
	XQuColors.o \
	XQuCurShp.o \
	XQuExt.o \
	XQuKeybd.o \
	XQuPntr.o \
	XQuStipShp.o \
	XQuTextE16.o \
	XQuTextExt.o \
	XQuTileShp.o \
	XQuTree.o \
	DXRaiseWin.o \
	XRdBitF.o \
	XRecolorC.o \
	DXReconfWin.o \
	XRegion.o \
	XRepWindow.o \
	XRestackWs.o \
	XRotProp.o \
	XSelInput.o \
	XSendEvent.o \
	DXSetBack.o \
	DXSetCRects.o \
	DXSetClMask.o \
	DXSetClOrig.o \
	DXSetDashes.o \
	XSetFPath.o \
	DXSetFont.o \
	DXSetFore.o \
	DXSetFunc.o \
	XSetHints.o \
	XSetIFocus.o \
	DXSetLStyle.o \
	DXSetPMask.o \
	XSetPntMap.o \
	XSetSOwner.o \
	XSetSSaver.o \
	XSetStCmap.o \
	DXSetState.o \
	DXSetStip.o \
	DXSetTSOrig.o\
	DXSetTile.o \
	XStBytes.o \
	XStColor.o \
	XStColors.o \
	XStNColor.o \
	XStName.o \
	XStrKeysym.o \
	XSync.o \
	XSynchro.o \
	DXText.o \
	DXText16.o \
	XTextExt.o \
	XTextExt16.o \
	XTrCoords.o \
	XUndefCurs.o \
	XUngrabBut.o \
	XUngrabKbd.o \
	XUngrabKey.o \
	XUngrabPtr.o \
	DXUngrabSvr.o \
	XUninsCmap.o \
	DXUnldFont.o \
	XUnmapSubs.o \
	DXUnmapWin.o \
	XVisUtil.o \
	XWarpPtr.o \
	XWinEvent.o \
	DXWindow.o \
	XWrBitF.o \
	DXlibInt.o \
	Xrm.o \
	Xstreams.o \
	${AUTH.o}

#OBJECTS.shared.sa.imported =\
	${SHDIR}/di/pathUtil.o

#OBJECTS.shared.imported =\
	${DGADIR}/dga_Xrequests.o \
	${DGADIR}/win_grab.o \
	${DGADIR}/cmap_grab.o \
	${DGADIR}/rtn_grab.o \
	${DGADIR}/dga_db.o \
	${SHDIR}/user/x11ras.o \
	${SHDIR}/di/class.o \
	${SHDIR}/di/context.o \
	${SHDIR}/di/raster.o \
	${SHDIR}/di/screen.o \
	${SHDIR}/di/shape.o \
	${SHDIR}/di/edgeTab.o \
	${SHDIR}/di/cmap.o \
	${SHDIR}/di/cursor.o \
	${SHDIR}/di/wid.o \
	${SHDIR}/di/fract.o \
	${SHDIR}/di/halftn.o \
	${SHDIR}/di/rtm.o \
	${SHDIR}/di/ct.o \
	${SHDIR}/di/path.o \
	${SHDIR}/di/pathWiden.o \
	${SHDIR}/di/pathTrans.o \
	${SHDIR}/di/pattern.o \
	${SHDIR}/di/transform.o \
	${SHDIR}/di/colorTable.o \
 	${SHDIR}/di/areaShape.o \
	${SHDIR}/di/error.o \
	${SHDIR}/di/conic.o \
	${SHDIR}/di/cubic.o \
	${SHDIR}/di/glyph.o \
	${SHDIR}/di/packRas.o \
	${SHDIR}/di/testband.o \
	${SHDIR}/di/pathApply.o \
	${SHDIR}/di/ellipse.o \
	${SHDIR}/di/frTransc.o \
	${SHDIR}/di/mpg.o \
	${SHDIR}/di/mpg_wid.o \
	${SHDIR}/di/pathDash.o \
	${SHDIR}/di/pathFlat.o \
	${SHDIR}/di/pipeArea.o \
	${SHDIR}/di/pipeCurve.o \
	${SHDIR}/di/pipeHol.o \
	${SHDIR}/di/pipeVec.o \
	${SHDIR}/di/shapeUtil.o \
	${SHDIR}/di/vecShape.o \
	${SHDIR}/di/cubicflt.o \
	${SHDIR}/di/global.o \
	${SHDIR}/di/flareaShape.o \
	${SHDIR}/di/flconic.o \
	${SHDIR}/di/flcubic.o \
	${SHDIR}/di/flellipse.o \
	${SHDIR}/di/flpathWiden.o \
	${SHDIR}/dd/init.o \
	${SHDIR}/dd/cg4Ras.o \
	${SHDIR}/dd/m1Cmap.o \
	${SHDIR}/dd/cg8Ras.o \
	${SHDIR}/dd/m8Cmap.o \
	${SHDIR}/dd/m1Ras.o \
	${SHDIR}/dd/m32Cmap.o \
	${SHDIR}/dd/scrRas.o \
	${SHDIR}/dd/winGrab.o \
	${SHDIR}/dd/pathRas.o \
	${SHDIR}/dd/bw2Ras.o \
	${SHDIR}/dd/m8Ras.o \
	${SHDIR}/dd/m32Ras.o \
	${SHDIR}/dd/ctrlRas.o \
	${SHDIR}/dd/dbufGrab.o \
	${SHDIR}/dd/mem/memDspTab.o \
	${SHDIR}/dd/mem/memHT.o \
	${SHDIR}/dd/mem/memFlS.o \
	${SHDIR}/dd/mem/memFlGlS.o \
	${SHDIR}/dd/mem/memImS.o \
	${SHDIR}/dd/mem/memPtS.o \
	${SHDIR}/dd/mem/memTxGlS.o \
	${SHDIR}/dd/mem/memStGlS.o \
	${SHDIR}/dd/mem/memVcS2.o \
	${SHDIR}/dd/mem/memDVcS.o \
	${SHDIR}/dd/mem/memCmpS.o \
	${SHDIR}/dd/mem1/m1CpR.o \
	${SHDIR}/dd/mem1/m1CpSD.o \
	${SHDIR}/dd/mem1/m1CpSG.o \
	${SHDIR}/dd/mem1/m1FlS.o \
	${SHDIR}/dd/mem1/m1StSD.o \
	${SHDIR}/dd/mem1/m1StSG.o \
	${SHDIR}/dd/mem1/m1TxSD.o \
	${SHDIR}/dd/mem1/m1TxSG.o \
	${SHDIR}/dd/mem1/m1PthRas.o \
	${SHDIR}/dd/mem1/m1FlGlS.o \
	${SHDIR}/dd/mem8/m8FlS.o \
	${SHDIR}/dd/mem8/m8CpSD.o \
	${SHDIR}/dd/mem8/m8CpSG.o \
	${SHDIR}/dd/mem8/m8CpSPD.o \
	${SHDIR}/dd/mem8/m8CpSPG.o \
	${SHDIR}/dd/mem8/m8StSPD.o \
	${SHDIR}/dd/mem8/m8StSPG.o \
	${SHDIR}/dd/mem8/m8TxGlRD.o \
	${SHDIR}/dd/mem8/m8TxGlRG.o \
	${SHDIR}/dd/mem8/m8TxGlRPD.o \
	${SHDIR}/dd/mem8/m8TxGlRPG.o \
	${SHDIR}/dd/mem8/m8TxSD.o \
	${SHDIR}/dd/mem8/m8TxSG.o \
	${SHDIR}/dd/mem8/m8TxSPD.o \
	${SHDIR}/dd/mem8/m8TxSPG.o \
	${SHDIR}/dd/mem8/m8FlGlS.o \
	${SHDIR}/dd/mem32/m32CpSD.o \
	${SHDIR}/dd/mem32/m32CpSG.o \
	${SHDIR}/dd/mem32/m32CpSPD.o \
	${SHDIR}/dd/mem32/m32CpSPG.o \
	${SHDIR}/dd/mem32/m32FlGlRPD.o \
	${SHDIR}/dd/mem32/m32FlGlRPG.o \
	${SHDIR}/dd/mem32/m32StSPD.o \
	${SHDIR}/dd/mem32/m32StSPG.o \
	${SHDIR}/dd/mem32/m32TxGlRD.o \
	${SHDIR}/dd/mem32/m32TxGlRG.o \
	${SHDIR}/dd/mem32/m32TxGlRPD.o \
	${SHDIR}/dd/mem32/m32TxGlRPG.o \
	${SHDIR}/dd/mem32/m32TxSD.o \
	${SHDIR}/dd/mem32/m32TxSG.o \
	${SHDIR}/dd/mem32/m32TxSPD.o \
	${SHDIR}/dd/mem32/m32TxSPG.o \
	${SHDIR}/dd/cg6/cg6Rop.o \
	${SHDIR}/dd/cg6/cg6Cursor.o \
	${SHDIR}/dd/cg6/cg6PiArea.o \
	${SHDIR}/dd/cg6/cg6PiHol.o \
	${SHDIR}/dd/cg6/cg6PiVc.o \
	${SHDIR}/dd/cg6/cg6Ras.o \
	${SHDIR}/dd/cg6/cg6Trns.o \
	${SHDIR}/dd/cg6/cg6Ctx.o \
	${SHDIR}/dd/cg6/cg6CpSI.o \
	${SHDIR}/dd/cg6/cg6TxSI.o \
	${SHDIR}/dd/cg6/cg6FlGlSI.o \
	${SHDIR}/dd/cg6/cg6FlArea.o \
	${SHDIR}/dd/cg6/cg6Curve.o \
	${SHDIR}/dd/cg6/cg6PthRas.o \
	${SHDIR}/dd/cg6/cg6PthTrns.o \
	${SHDIR}/dd/cg6/cg6FlS.o \
	${SHDIR}/dd/cg6/cg6TxGlS.o \
	${SHDIR}/dd/cg6/cg6StGlS.o \
	${SHDIR}/dd/cg6/cg6Vc.o \
	${SHDIR}/dd/cg6/cg6Util.o \
	${SHDIR}/dd/cg6/cg6Rache.o \
	${SHDIR}/dd/gt/gtRas.o \
	${SHDIR}/dd/gt/gtMpg.o \
	${SHDIR}/dd/gt/gtCurs.o \
	${SHDIR}/dd/gt/gtWid.o \
	${SHDIR}/dd/gt/gtCt.o \
	${SHDIR}/dd/gt/gtFlGlSI.o \
	${SHDIR}/dd/gt/gtFlSI.o \
	${SHDIR}/dd/gt/gtCpSI.o \
	${SHDIR}/dd/gt/gtTxSI.o \
	${SHDIR}/dd/gt/gtTxGlS.o \
	${SHDIR}/dd/gt/gtStGlS.o \
	${SHDIR}/dd/gt/gtPthRas.o \
	${SHDIR}/dd/gt/gt_setupI.o \
	${SHDIR}/dd/gt/gt_lut.o \
	${SHDIR}/dd/gt/gtVcSI.o \
	${SHDIR}/dd/cg12/cg12CpS.o \
	${SHDIR}/dd/cg12/cg12FlGlS.o \
	${SHDIR}/dd/cg12/cg12Ras.o \
	${SHDIR}/dd/cg12/cg12Util.o \
	${SHDIR}/dd/cg12/cg12_16bitCpS.o \
	${SHDIR}/dd/cg12/cg12_shmem.o \
	${SHDIR}/dd/cg12/cg12gpsi.o \
	${SHDIR}/dd/cg12/cg12mmap.o \
	${SHDIR}/dd/cg2/cg2CpS.o \
	${SHDIR}/dd/cg2/cg2FlGlS.o \
	${SHDIR}/dd/cg2/cg2FlSD.o \
	${SHDIR}/dd/cg2/cg2FlSG.o \
	${SHDIR}/dd/cg2/cg2OsR.o \
	${SHDIR}/dd/cg2/cg2PthRas.o \
	${SHDIR}/dd/cg2/cg2Ras.o \
	${SHDIR}/dd/cg2/cg2StGlS.o \
	${SHDIR}/dd/cg2/cg2TxGlR.o \
	${SHDIR}/dd/cg2/cg2TxGlS.o \
	${SHDIR}/dd/cg2/cg2TxR.o \
	${SHDIR}/dd/cg2/cg2TxS.o \
	${SHDIR}/dd/cg2/gpRas.o

#OBJECTS.optimized.imported= \
	${OBJECTS.shared.sa.imported} \
	${OBJECTS.shared.imported}

#OBJECTS.debug.imported= ${OBJECTS.optimized.imported}
#OBJECTS.gprof.imported= ${OBJECTS.optimized.imported}


#
#	Reordering targets, rules and defines. Maybe should be move to 
#	 RULESETS.library
#
MAKE.reord.target	= $${LIBRARY.reordered} $${LIBRARY.reordered.sa}
CFLAGS.reordered	= ${CFLAGS.shared} ${ASOPTION}
DIR.reordered		= ${DIR.targetarch}/reordered
DIR.reordered.sa	= ${DIR.targetarch}/reordered.sa
DATASETS		= CommonA olwm clock perf cmdtoolA texteditA \
			  mailtoolA cmA filemgrA

NameSpace:	MakeNameSpace CFiles
	@MakeNameSpace

MakeNameSpace:	MakeNameSpace.c
	${CC} -o MakeNameSpace MakeNameSpace.c

CFiles:	
	@rm -f SOURCE
	@for i in ${SOURCES} ; do \
		echo $$i >> SOURCE ; \
	done
	@awk 'BEGIN{FS="."} {print $$1}' SOURCE | sort > CFiles
	@rm SOURCE

mapfile:
	rm -f X11.mapfile
	ls Obj-sun4/reordered/*.o > X11.mapfile

buildreorderedoptimized:: ${DIR.reordered} ${DIR.reordered.sa} \
				${MAKE.reord.target}

${DIR.reordered}/XMacros.o := CFLAGS.reordered = ${CFLAGS.shared}

${DIR.reordered} ${DIR.reordered.sa}:
	@if [ \! -d $@ ] ; then \
		${DINSTALL} $@ ; \
	fi

${DIR.reordered}/%.o: ${DIR.reordered} %.c ${HEADERS}
		${COMPILE.c} ${CFLAGS.reordered} -o $@ $<


${DIR.reordered.sa}/%.o: ${DIR.reordered.sa} %.c ${HEADERS}
		${COMPILE.c} ${CFLAGS.shared.sa} -o $@ $<

LIBRARY.name.reordered     = ${LIBRARY:%=lib%.so.reord.${LIBVER}}
LIBRARY.reordered          = ${LIBRARY.name.reordered:%=${DIR.targetarch}/%}
LIBRARY.installed.reordered= ${LIBRARY.name.shared:%=${INSTALL.directory}/%}
OBJECTS.reordered          = ${OBJECTS:%=${DIR.reordered}/%}

LIBRARY.name.reordered.sa     = ${LIBRARY:%=lib%.sa.reord.${LIBVER}}
LIBRARY.reordered.sa          = ${LIBRARY.name.reordered.sa:%=${DIR.targetarch}/%}
LIBRARY.installed.reordered.sa= ${LIBRARY.name.shared.sa:%=${INSTALL.directory}/%}
OBJECTS.reordered.sa          = ${OBJECTS.sa:%=${DIR.reordered.sa}/%}

install_reordered: ${INSTALL.directory} \
			${LIBRARY.reordered} ${LIBRARY.reordered.sa}
	${TINSTALL} ${LIBRARY.reordered} ${LIBRARY.installed.reordered}
	${TINSTALL} ${LIBRARY.reordered.sa} ${LIBRARY.installed.reordered.sa}
	${RANLIB} ${LIBRARY.installed.reordered.sa}

${LIBRARY.reordered}: ${REORDER.Tools} NameSpace $${OBJECTS.reordered} \
						mapfile pacorder pacman
	@if [ -f $@ ] ; then ${RM} $@ ; fi
	@( cd ../ReorderingTools; make install_tool)
	@(cd Reordering.data; make)
	@nm Obj-sun4/reordered/*.o | \
		awk -f Reordering.data/cvr.awk > libX11.nmlist
	@${ECHO} ${REORDER.Tooldir}/pacman -p libX11.nmlist -c pacscript
	@(cd Reordering.data; \
	  ${SOURCEDIR}/../proto-tool-Obj-sun4/pacman -p ../libX11.nmlist -c pacscript ; \
	  cat ${DATASETS} | awk '{print $$1,$$2}' > x11.order )
	@${ECHO} ${REORDER.Tooldir}/pacorder Reordering.data/x11.order \
			X11.mapfile LNK $@
	@${REORDER.Tooldir}/pacorder Reordering.data/x11.order \
			X11.mapfile LNK $@
	@sh LNK
	@rm LNK
#	@mv $@ ${LIBRARY.shared}
		

${LIBRARY.reordered.sa}: $${OBJECTS.reordered.sa}
	@if [ "x${OBJECTS.reordered.sa}" != "x" ] ; then \
		if [ -f ${LIBRARY.reordered.sa} ] ; then \
			${RM} ${LIBRARY.reordered.sa} ; \
		fi ; \
		${ECHO} ${AR} ${AROPT} ${LIBRARY.reordered.sa} ; \
		for file in . ${OBJECTS.shared.sa} ; do \
			[ "." = "$$file" ] || ${ECHO} " $$file"; \
		done; \
		${AR} ${AROPT} ${LIBRARY.reordered.sa} ${OBJECTS.reordered.sa} ; \
		${RANLIB} $@ ; \
#		@mv $@ ${LIBRARY.shared.sa} ; \
	fi

REORDER.Tooldir-sun4-svr4	= ${SOURCEDIR}/proto-tool-Obj-sun4-svr4
REORDER.Tools-sun4-svr4		= fixnmlist pacman-svr4
BUILDPACNMLIST			= ../ReorderingTools/fixnmlist
PACMAN-svr4			= ${REORDER.Tooldir-sun4-svr4}/pacman-svr4
MAPFILE				= Reordering.data/x11.order

svr4-reorder:	${REORDER.Tools-sun4-svr4}
	@${ECHO} "Reordering libX11"
	@nm -p ${LIBRARY.shared}        | awk '$$2=="t"||$$2=="T"{print $$0}' | \
		sort +2 > AddrSymb
	@nm -p -r ${DIR.targetarch}/shared/*.o | \
		awk '$$2=="t"||$$2=="T"{print $$3}' > FileSymb
	@${BUILDPACNMLIST} AddrSymb FileSymb
	( cd Reordering.data ; make; rm -f pacman.nmlist ; cp ../pacman.nmlist . ; \
	../${REORDER.Tooldir-sun4-svr4}/pacman-svr4 -p pacman.nmlist -c pacscript.svr4 ; \
	cat ${DATASETS} > x11.order )
	@${ECHO} "Linking library using mapfile ${MAPFILE}"
	@${SHLIBCMD} ${PURETEXT} ${HNAME} -M ${MAPFILE} -o ${LIBRARY.shared} ${OBJECTS.shared} ${LDOPTS}

pacman-svr4:
	@if [ \! -f ${SOURCEDIR}/proto-tool-Obj-sun4-svr4/pacman-svr4 ] ; then \
		( cd ../ReorderingTools; make install_tool) ; \
	fi

fixnmlist:
	@if [ \! -f ../ReorderingTools/fixnmlist ] ; then \
		( cd ../ReorderingTools; make install_tool) ; \
	fi

as_filter:
	@if [ \! -f ${SOURCEDIR}/proto-tool-Obj-sun4/as ] ; then \
		( cd ../ReorderingTools; make install_tool) ; \
	fi 
	
pacman:
	@if [ \! -f ${SOURCEDIR}/proto-tool-Obj-sun4/pacman ] ; then \
		( cd ../ReorderingTools; make install_tool) ; \
	fi 
pacorder:
	@if [ \! -f ${SOURCEDIR}/proto-tool-Obj-sun4/pacorder ] ; then \
		( cd ../ReorderingTools; make install_tool) ; \
	fi
## 
## 
## DB_DEFINES = -DERRORDB=\"$(LIBDIR)/XErrorDB\"
## 
## X11LIB=libX11.a
## X11LIB_P=libX11_p.a
## XLIB=libX.a
## LIBMAJORVER = 1
## LIBMINORVER = 0
## X11LIBSO=libX11.so.$(LIBMAJORVER).$(LIBMINORVER)
## XLIBSO=libX.so.$(LIBMAJORVER).$(LIBMINORVER)
## X11LIBSA=libX11.sa.$(LIBMAJORVER).$(LIBMINORVER)
## XLIBSA=libX.sa.$(LIBMAJORVER).$(LIBMINORVER)
## MITMAJORVER = 4
## MITMINORVER = 3
## MITLIBSO = libX11.so.$(MITMAJORVER).$(MITMINORVER)
## MITLIBSA = libX11.sa.$(MITMAJORVER).$(MITMINORVER)
## 
## # Only use -pic when you really need it.
## ${X11LIBSO} ${XLIBSO} ${X11LIBSA} ${XLIBSA} := PIC = -pic
## CFLAGS += ${PIC}
## 
## static: ${X11LIB} ${XLIB} 
## 
## dynamic: ${X11LIBSO} ${XLIBSO} \
## 	${X11LIBSA} ${XLIBSA} 
## 
## ${X11LIBSO}: $(OBJS)
## 	-rm -f $@
## 	ld -o $@ $(OBJS)
## 
## ${X11LIBSA}: $(SAOBJS)
## 	-rm -f $@
## 	ar $(AROPT) $@ $(SAOBJS)
## 	ranlib $@
## 
## staticinstall: 
## 	if [ \! -d ${LIBDIR} ] ; then ${DINSTALL} ${LIBDIR} ; fi
## 	(cd ${LIBDIR}; rm -f ${X11LIB} ${XLIB} XErrorDB)
## 	${TINSTALL} ${X11LIB} ${LIBDIR}/${X11LIB}	
## 	${TINSTALL} XErrorDB ${LIBDIR}
## 	ranlib -t $(LIBDIR)/${X11LIB}
## 	-(cd $(LIBDIR); \
## 		ln -s ${X11LIB} ${XLIB}; \
## 	)
## 
## dynamicinstall:
## 	if [ \! -d ${LIBDIR} ] ; then ${DINSTALL} ${LIBDIR} ; fi
## 	(cd ${LIBDIR}; rm -f ${X11LIBSO} ${X11LIBSA} ${XLIBSO} ${XLIBSA})
## 	${TINSTALL} ${X11LIBSO} ${LIBDIR}/${X11LIBSO}	
## 	${TINSTALL} ${X11LIBSA} ${LIBDIR}/${X11LIBSA}	
## 	ranlib -t $(LIBDIR)/${X11LIBSA}
## 	-(cd $(LIBDIR); \
## 		ln -s ${X11LIBSO} ${XLIBSO}; \
## 		ln -s ${X11LIBSA} ${XLIBSA}; \
## 		ln -s ${X11LIBSO} ${MITLIBSO}; \
## 		ln -s ${X11LIBSA} ${MITLIBSA}; \
## 	)
## 
## savelibs:
## 	-mv -f ${LIBDIR}/${X11LIBSO} ${LIBDIR}/${X11LIBSO}-
## 	-mv -f ${LIBDIR}/${X11LIBSA} ${LIBDIR}/${X11LIBSA}-
## 
## XErrDes.o:
## 	$(RM) $@
## 	$(CC) $(CFLAGS) $(TARGET_ARCH) $(DB_DEFINES) -c $*.c
## 
## AUTH.o= AuDispose.o AuFileName.o AuGetAddr.o AuRead.o
## AUTH.c= ${AUTH.o:.o=.c}
## 
## ${AUTH.o}: ${@:.o=.c}
## 	$(CC) $(CFLAGS) $(TARGET_ARCH) $(DB_DEFINES) -c $*.c
## 
## ${AUTH.c}: FRC
## 	(cd ../libXau; ${MAKE} ${MAKEDEST} $@)
## 	-cmp -s ../libXau/$@ $@ || { ${RM} $@; cp ../libXau/$@ $@; }
## 
## # structure alignment errors can safely be ignored.
## # complaints about qevent can be ignored too.
## 
