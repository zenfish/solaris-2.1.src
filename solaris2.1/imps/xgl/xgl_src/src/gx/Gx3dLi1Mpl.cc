
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi1Mpl.cc 1.63 92/10/23 SMI"	/* SOURCE */
 
#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Utils3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/Device.h"
#include "DpCtx3dGx.h" 



//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx3d
//     No need to overwrite if not implementing the primitives
//

//This type may be expanded to handle more complex attribute configurations
//may need to "switch on" Status to find correct renderer
int XglDpCtx3dGx::li1MultiPolyline(XglPrimData* pd)
{
    TRACE("XglDpCtx3dGx::li1MultiPolyline");

    Xgli_api_data* apiData = pd->getApiData(); //pointer to api data
    int retval;

    //connect to DGA
    XglDrawable	*drawable = itfMgr->getDevice()->getDrawable();

    //update Gx registers and line renderer
    if(udTable.primOrUpdateTableChanged() || //prim or attrs changed
       hardware->getLastDpCtx() != this || //last context wasn't this one
       apiData->point_data.pt_type != prevPtType){ //point type changed

	//Update Lazy Evaluated Attributes
	//get line attributes
	const XglStrokeGroup3d*	curStroke = ctx->getCurrentStroke();
	updateGeneral(udTable, refDpCtx);
	updateLine(curStroke, udTable, lineIndex);
	updateColorInterp(curStroke);
	updateDepthCue();
	updateHlhsr();
	updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	updateXform(apiData->point_data.pt_type);
	updateLinePointInfo(apiData, lineIndex);
	updateTecRenderAddress(apiData->point_data.pt_type);
	lineRenderer   = NULL; // invalidate renderer
	//update state
	prevPtType = apiData->point_data.pt_type;
	hardware->setLastDpCtx(this);
    }

    if(rendermode == XGL_RENDER_NONE)
	if(lineIndex.fld.pick)
	    return 0;  //more work to do, swp needs to pick
	else
	    return 1; //don't draw anything

    WIN_LOCK(drawable);// lock before getting cliplist
//    Xgl_irect_list	cliplist = drawable->getMergeClipList();

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE(" window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }


    //See if edges should be closed
    apiData->point_data.close_flag =
	    (int)(pd->getProcessFlags() & XGLI_CLOSE_FLAG);

    register GxAddr		fbc=hardware->getFbc();

    if(drawable->clipChanged() || 
       hardware->getLastDrawable() != drawable) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable);
    }

    if (lineRenderer == NULL)
	findLineRenderer(n_cliprects);

    if(ctx->getModelClipPlaneNum()) {
	Xgli_api_data newApiData; //struct with new api data
	Xgl_usgn32 nLists = XgliUtModelClipMpline(ctx, viewGrpItf,
						  apiData, &newApiData);

	if(!nLists) //everything clipped out, you're done
	    return 1;

	//Call the choosen renderer
	retval = (this->*lineRenderer)(&newApiData.point_data);

	//free new model clipped data

	Xgl_pt_list* ptLists = newApiData.point_data.pt_lists;

	for(int i = 0; i < nLists; i++, ptLists++) 
	    free((char*) ptLists->pts.f3d);

	free((char*)newApiData.point_data.pt_lists);

    } else {

	retval = (this->*lineRenderer)(&apiData->point_data);
    }

    WIN_UNLOCK(drawable); // unlock before leaving

    return retval;
}

// By including "GxLi1Mpl.cc", we can generate (hopefully) optimal
// code for all possible combinations of renderers.  In the interest
// of keeping code the size of library down, we'll only do this for
// those renderers that are considered particularly important.
//
// The define variables we can set have the following meanings:
//
//    THREE_D		3d points are used.
//
//    FBC_RENDERER	The viewing and modeling transforms are the
//			identity matrix.  Cast the 3D float data to
//			ints so that the TEC is bypassed and coords
//			are written directly to the FBC.
//
//    FBC_FLOAT		There really is no difference between floating
//			point and integer data as far as the renderers
//			are concerned.  They just move data into different
//			offsets in the TEC.  However, when renderering
//			through the FBC, we need to know the point type so
//			that the data is either passed unmolested to the
//			FBC or it's cast to ints first.  This define
//			variable *only* affects FBC renderers.  Note
//			that for 3d renderers, the only point type
//			supported is floating point.
//
//    HOMOGENEOUS	Points are homogeneous coordinates.
//
//    VERTEX_RENDERER	Vertex colors or vertex flags exist.
//
//    PATTERN_RENDERER	Line patterns must be handled.
//
//    USE_CLIPPING	More than one clip rectangle exists.
//
//    CLIPMASK		use a special mask against the TEC to reject
//			certain primitives when clipping +w only
// 
// Here's table detailing all the renderers (T=true  .=false  x=don't care)
//
//   3D FBC FBC_FLT HOM PATTERN VERTEX CLIP function name
//   -- --- ------- --- ------- ------ ---- ---------------------------------
//    T  T     T     .     .      .     .   li1MplineFbc
//    T  T     T     .     .      .     T   li1MplineFbcClip
//    T  .     x     T     .      .     .   li1MplineHomVanilla
//    T  .     x     T     .      .     T   li1MplineHomVanillaClip
//    T  .     x     T     .      T     .   li1MplineHomVertex
//    T  .     x     T     .      T     T   li1MplineHomVertexClip
//    T  .     x     T     T      .     .   li1MplineHomPattern
//    T  .     x     T     T      .     T   li1MplineHomPatternClip
//    T  .     x     T     T      T     .   li1MplineHomVertexPattern
//    T  .     x     T     T      T     T   li1MplineHomVertexPatternClip
//    T  .     x     .     .      .     .   li1MplineVanilla
//    T  .     x     .     .      .     T   li1MplineVanillaClip
//    T  .     x     .     .      T     .   li1MplineVertex
//    T  .     x     .     .      T     T   li1MplineVertexClip
//    T  .     x     .     T      .     .   li1MplinePattern
//    T  .     x     .     T      .     T   li1MplinePatternClip
//    T  .     x     .     T      T     .   li1MplineVertexPattern
//    T  .     x     .     T      T     T   li1MplineVertexPatternClip

// always 3d
#define THREE_D
// only data type in 3d is fp
#define FBC_FLOAT
// undef for the fbc renderers
#undef	CLIPMASK
#undef  HOMOGENEOUS

#define FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineFbc
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#define FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineFbcClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#define HOMOGENEOUS

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomVanilla
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomVanillaClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomVertex
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomPattern
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomPatternClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexPattern
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexPatternClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  HOMOGENEOUS

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineVanilla
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineVanillaClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineVertex
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineVertexClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplinePattern
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplinePatternClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineVertexPattern
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineVertexPatternClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#define	CLIPMASK
//no fbc rendering in this case

#define HOMOGENEOUS

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomVanillaCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomVanillaClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomPatternCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomPatternClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexPatternCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineHomVertexPatternClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  HOMOGENEOUS

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineVanillaCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineVanillaClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineVertexCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineVertexClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplinePatternCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplinePatternClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineVertexPatternCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#define VERTEX_RENDERER
#define PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineVertexPatternClipCmask
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING

#undef  FBC_FLOAT
#undef  THREE_D
