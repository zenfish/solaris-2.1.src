/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1Mpl.cc	1.37 92/10/28 SMI"	/* SOURCE */


#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/StrokeGroup.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache2d.h"
#include "xgli/ItfMgr2d.h"
#include "DpCtx2dGx.h" 


//
// Device-pipelines Dependent LI Primitives -
//     Default functions in XglDpCtx2d
//     No need to overwrite if not implementing the primitives
//

//This type may be expanded to handle more complex attribute configurations
//may need to "switch on" Status to find correct renderer
int XglDpCtx2dGx::li1MultiPolyline(XglPrimData* pd)
{
    TRACE("XglDpCtx2dGx::li1MultiPolyline");

    Xgli_api_data* apiData = pd->getApiData(); //pointer to api data
    int retval;

    // connect to DGA
    XglDrawable		*drawable=itfMgr->getDevice()->getDrawable();

    //update Gx registers and line renderer
    if(udTable.primOrUpdateTableChanged() || //prim or attrs changed
       hardware->getLastDpCtx() != this || //last ctx wasn't this one
       apiData->point_data.pt_type != prevPtType) { //point type changed

	//Update Lazy Evaluated Attributes
	//get line attributes
	const XglStrokeGroup* curStroke = ctx->getCurrentStroke();
	updateGeneral(udTable, refDpCtx);
	updateLine(curStroke, udTable, lineIndex);
	updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	updateXform(apiData->point_data.pt_type);
	updateLinePointInfo(apiData, lineIndex);
	updateTecRenderAddress(apiData->point_data.pt_type);
	lineRenderer = NULL; // invalidate renderer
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
    Xgl_irect_list	cliplist=drawable->getMergeClipList();

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE(" window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }

    //See if edges should be closed
    apiData->point_data.close_flag =
	    (int)(pd->getProcessFlags() & XGLI_CLOSE_FLAG);

    register GxAddr		fbc=hardware->getFbc();

    if (drawable->clipChanged() || 
	(hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable);
    }

    if (lineRenderer == NULL)
	findLineRenderer(cliplist.num_irects, apiData->point_data.pt_type);

    //No model clipping in 2d

    retval = (this->*lineRenderer)(&apiData->point_data);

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
//
// Here's table detailing all the renderers (T=true  .=false  x=don't care)
//
//   3D FBC FBC_FLT HOM PATTERN VERTEX CLIP function name
//   -- --- ------- --- ------- ------ ---- ---------------------------------
//    .  T     T     .     .      .     .   li1MplineFloatFbc
//    .  T     T     .     .      .     T   li1MplineFloatFbcClip
//    .  T     .     .     .      .     .   li1MplineIntFbc
//    .  T     .     .     .      .     T   li1MplineIntFbcClip
//    .  .     x     T     .      .     .   li1MplineHomVanilla
//    .  .     x     T     .      .     T   li1MplineHomVanillaClip
//    .  .     x     T     .      T     .   li1MplineHomVertex
//    .  .     x     T     .      T     T   li1MplineHomVertexClip
//    .  .     x     T     T      .     .   li1MplineHomPattern
//    .  .     x     T     T      .     T   li1MplineHomPatternClip
//    .  .     x     T     T      T     .   li1MplineHomVertexPattern
//    .  .     x     T     T      T     T   li1MplineHomVertexPatternClip
//    .  .     x     .     .      .     .   li1MplineVanilla
//    .  .     x     .     .      .     T   li1MplineVanillaClip
//    .  .     x     .     .      T     .   li1MplineVertex
//    .  .     x     .     .      T     T   li1MplineVertexClip
//    .  .     x     .     T      .     .   li1MplinePattern
//    .  .     x     .     T      .     T   li1MplinePatternClip
//    .  .     x     .     T      T     .   li1MplineVertexPattern
//    .  .     x     .     T      T     T   li1MplineVertexPatternClip


// always 2d
#undef  THREE_D
// undef for the fbc renderers
#undef  HOMOGENEOUS

#define FBC_RENDERER
#define FBC_FLOAT
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineFloatFbc
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#define FBC_RENDERER
#define FBC_FLOAT
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineFloatFbcClip
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#define FBC_RENDERER
#undef  FBC_FLOAT
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING
#define FUNC_NAME li1MplineIntFbc
#include "include/GxLi1MplRdrs.cc"
#undef  FUNC_NAME // to keep warning messages from popping up

#define FBC_RENDERER
#undef  FBC_FLOAT
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#define USE_CLIPPING
#define FUNC_NAME li1MplineIntFbcClip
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

#undef  FBC_RENDERER
#undef  VERTEX_RENDERER
#undef  PATTERN_RENDERER
#undef  USE_CLIPPING

#undef  THREE_D
