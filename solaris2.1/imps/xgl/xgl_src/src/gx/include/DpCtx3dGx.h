
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _DPCTX3DGX_H
#define _DPCTX3DGX_H


// XglDpCtx3dGx object.  There is one of these per raster/context pair.
// This is where we cache computed values such as primitive colors which
// are expensive to compute but cheap to load into hardware.

#pragma ident   "@(#)DpCtx3dGx.h 1.68 92/10/27 SMI"

#include "DpCtxGx.h"
#include "xgli/DpCtx3d.h"
#include "xgli/RefDpCtx3d.h" //for refDpCtx
#include "xgli/StrokeGroup3d.h"

//Unscientific Guess at a reasonable size
const Xgl_usgn32 facetCacheLen = 128; 


class XglSysState;
class XglPrimData3d;
class XglPrimData;
class XglDpMgrGx;
class XglMarker;
class XglDpCtx3dGx; //so the typedef below works

// Typedef to make the member function pointers easier to do
typedef int (XglDpCtx3dGx::*Renderer3d)(Xgli_api_data*);

typedef int (XglDpCtx3dGx::*Renderer3d_new)(Xgli_api_point_data*);



class XglDpCtx3dGx : public XglDpCtx3d, public XglDpCtxGx {
    friend XglDpDevGx;
private:
    XglDpCtx3dGx(XglDpDevGx*, XglContext3d*); //constructor
    ~XglDpCtx3dGx(); //destructor

    //Pointer to current line renderer
    Renderer3d_new lineRenderer;

    //Pointer to current marker renderer
    Renderer3d markRenderer;
    
    //Pointer to current Msp renderer
    Renderer3d mspRenderer;

    //Pointer to current Tstrip renderer
    Renderer3d tstripRenderer;

    //Masks for choosing line renderers
    const Xgl_usgn32 lineVanMask; //choose vanilla line renderer over fbc
    const Xgl_usgn32 lineHomMask; //choose homogeneous line renderer over van
    const Xgl_usgn32 lineVtx1Mask; //choose vertex line renderer
    const Xgl_usgn32 lineVtx2Mask; //choose vertex line renderer
    const Xgl_usgn32 linePatMask; //choose patterned line renderer
    const Xgl_usgn32 linePuntMask; //punt to swp
	
    //Masks for choosing surface renderers

    const Xgl_usgn32 surfVanMaskTop; //choose vanilla renderer over fbc
    const Xgl_usgn32 surfVanMaskBot;
    const Xgl_usgn32 surfHomMaskTop; //choose homogeneous renderer over vanilla
    const Xgl_usgn32 surfHomMaskBot;
    const Xgl_usgn32 surfFace1MaskTop; //choose face distinguishing renderer
    const Xgl_usgn32 surfFace1MaskBot;
    const Xgl_usgn32 surfFace2MaskTop; //choose face distinguishing renderer
    const Xgl_usgn32 surfFace2MaskBot; //facet colors & illum dep
    const Xgl_usgn32 surfEdgeMaskTop; //choose edge renderer
    const Xgl_usgn32 surfEdgeMaskBot;
    const Xgl_usgn32 surfShadeMaskTop; //choose shading renderer
    const Xgl_usgn32 surfShadeMaskBot;
    const Xgl_usgn32 surfPunt1MaskTop; //punt to swp
    const Xgl_usgn32 surfPunt1MaskBot;
    const Xgl_usgn32 surfPunt2MaskTop; //punt to swp
    const Xgl_usgn32 surfPunt2MaskBot;
    const Xgl_usgn32 tl2VanMaskTop;    //Li2 Trilist mask
    const Xgl_usgn32 tl2VanMaskBot;

    //For Li3
    XglRefDpCtx3d	refDpCtx;

    //Boolean flag; is accumulation buffer being used?
    Xgl_boolean accum_inuse;

    // FBC Register state that we're saving (a minimal list)
    Xgl_usgn32 clipminx;
    Xgl_usgn32 clipminy;
    Xgl_usgn32 clipmaxx;
    Xgl_usgn32 clipmaxy;
    Xgl_usgn32 clipPlanes;

    Xgl_usgn32 markerColor ;		// last XGL_CTX_MARKER_COLOR
    Xgl_usgn32 lineColor ;		// last XGL_CTX_LINE_COLOR
    Xgl_usgn32 lineAltColor ;		// last XGL_CTX_LINE_ALT_COLOR
    Xgl_usgn32 edgeColor ;		// last XGL_CTX_EDGE_COLOR
    Xgl_usgn32 edgeAltColor ;		// last XGL_CTX_EDGE_ALT_COLOR
    Xgl_usgn32 textColor ;		// last XGL_CTX_SFONT_TEXT_COLOR

    LineRendIndex lineIndex; //index to compute proper line renderer
    MarkRendIndex markIndex; //index to compute proper marker renderer
    SurfRendIndex surfIndex; //index to compute proper surface renderer

    //for lazy evaluation of xforms
    Xgli_view_flag_3d checkXformsFlag;
    const XglViewConcern3d* checkXforms;


    //Cached array of facet normals to avoid malloc()ing with xgli_compute_fn()
    Xgl_pt_f3d*	facetCache; //array of facets to save mallocing
    Xgl_usgn32	facetCacheSize; //size of array

    XglContext3d* curCtx; //pointer to current ctx; check if context changed


    //Li3 Data

    Xgli_dot_control_3d		li3DotControl3d;
    Xgli_vector_control_3d	li3VectorControl3d;
    Xgli_span_control_3d	li3SpanControl3d;

    //clip mask, to implement clip +w only
    Xgl_usgn32			clipmask;

  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //

    //Li1 Primitives

    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);
    virtual int li1TriangleStrip(XglPrimData*);
    virtual int li1MultiPolyline(XglPrimData*);
    virtual int li1MultiMarker(XglPrimData*);
    virtual int li1MultiSimplePolygon(XglPrimData*);
    virtual int li1Image(Xgl_pt_f3d*, Xgl_bounds_i2d*, XglRaster*);
//    virtual int li1TriangleList(XglPrimData*);
//    virtual int li1QuadrilateralMesh(Xgl_usgn32, Xgl_usgn32, XglPrimData*);

//    virtual int li1NuBsplineCurve(Xgl_nurbs_curve*);
//    virtual int li1NuBsplineSurface(Xgl_nurbs_surf*);
    virtual int li1Polygon(XglPrimData*);
//    virtual int li1StrokeText(void*, Xgl_pt_f3d*, Xgl_pt_f3d*);

    //Li2 Primitives

//    virtual int li2MultiSimplePolygon(XglPrimData*);
//    virtual int li2MultiPolyline(XglPrimData*);
//    virtual int li2MultiPolyEdge(XglPrimData*);
//    virtual int li2MultiDot(XglPrimData*);
//    virtual int li2TriangleStrip(XglPrimData*);
    virtual int li2TriangleList(XglPrimData*);

    //Li3 Primitives
    
    virtual void li3MultiDot(const XglPrimData*, const Xgl_color*, 
			     Xgl_boolean*);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_3d*, const Xgl_color*,
				 Xgl_boolean*);
    virtual void li3MultiSpan(const Xgli_span_list_3d*, const Xgl_color*,
			      Xgl_boolean*);

    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d* ,
                                     const Xgl_pt_i2d*,
                                     Xgl_buffer_sel,
                                     XglPixRectMem*);

    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d*,
                                   const Xgl_pt_i2d*,
                                   Xgl_buffer_sel,
                                   const XglPixRectMem*);

    virtual const Xgli_dot_control_3d& li3GetDotControl() const;
    virtual const Xgli_vector_control_3d& li3GetVectorControl() const;
    virtual const Xgli_span_control_3d& li3GetSpanControl() const;
    virtual void li3SetDotControl(const Xgli_dot_control_3d&);
    virtual void li3SetVectorControl(const Xgli_vector_control_3d&);
    virtual void li3SetSpanControl(const Xgli_span_control_3d&);

    // Function to handle general context changes
    void	handleGeneralChanges(Xgl_usgn32) ;

    // Function to handle Mpline related ctx changes
    void XglDpCtx3dGx::handleLi2MplineChanges();

    void	handleMarkerChanges(Xgl_usgn32) ;
    void	cacheMarker(XglMarker *, float) ;

//
//	Renderers called by li* functions
//
    //marker renderers
    int li1MmVanilla(Xgli_api_point_data*);

    //mpline renderers
    int li1MplineFbc(Xgli_api_point_data*); //no xforms, no homogeneous points
    int li1MplineFbcClip(Xgli_api_point_data*);

    int li1MplineVanilla(Xgli_api_point_data*);
    int li1MplineVanillaClip(Xgli_api_point_data*);

    int li1MplineVertex(Xgli_api_point_data*);//thin,sld vtx color/flgs
    int li1MplineVertexClip(Xgli_api_point_data*);

    int li1MplinePattern(Xgli_api_point_data*); //thin, patterned lines
    int li1MplinePatternClip(Xgli_api_point_data*);

    int li1MplineVertexPattern(Xgli_api_point_data*);
    int li1MplineVertexPatternClip(Xgli_api_point_data*);

    int li1MplineHomVanilla(Xgli_api_point_data*);
    int li1MplineHomVanillaClip(Xgli_api_point_data*);

    int li1MplineHomVertex(Xgli_api_point_data*);//thin,sld vtx color/flgs
    int li1MplineHomVertexClip(Xgli_api_point_data*);

    int li1MplineHomPattern(Xgli_api_point_data*); //thin, patterned lines
    int li1MplineHomPatternClip(Xgli_api_point_data*);

    int li1MplineHomVertexPattern(Xgli_api_point_data*);
    int li1MplineHomVertexPatternClip(Xgli_api_point_data*);

    int li1MplineVanillaCmask(Xgli_api_point_data*);
    int li1MplineVanillaClipCmask(Xgli_api_point_data*);

    int li1MplineVertexCmask(Xgli_api_point_data*);//thin,sld vtx color/flgs
    int li1MplineVertexClipCmask(Xgli_api_point_data*);

    int li1MplinePatternCmask(Xgli_api_point_data*); //thin, patterned lines
    int li1MplinePatternClipCmask(Xgli_api_point_data*);

    int li1MplineVertexPatternCmask(Xgli_api_point_data*);
    int li1MplineVertexPatternClipCmask(Xgli_api_point_data*);

    int li1MplineHomVanillaCmask(Xgli_api_point_data*);
    int li1MplineHomVanillaClipCmask(Xgli_api_point_data*);

    int li1MplineHomVertexCmask(Xgli_api_point_data*);//thin,sld vtx color/flgs
    int li1MplineHomVertexClipCmask(Xgli_api_point_data*);

    int li1MplineHomPatternCmask(Xgli_api_point_data*); //thin, patterned lines
    int li1MplineHomPatternClipCmask(Xgli_api_point_data*);

    int li1MplineHomVertexPatternCmask(Xgli_api_point_data*);
    int li1MplineHomVertexPatternClipCmask(Xgli_api_point_data*);

    //TODO: add step function depth cue function (version of vertex)

    //tstrip renderers
    int li1TstripPunt(Xgli_api_data*); //do in swp
    int li1TstripError(Xgli_api_data*); //error condition
    int li1TstripFbc(Xgli_api_data*); //no xform
    int li1TstripVanilla(Xgli_api_data*); //no facets, no normals, no shading
    int li1TstripVanillaCmask(Xgli_api_data*); //no facets, no normals, no shading
    int li1TstripFaces(Xgli_api_data*); //simple facet and normals, no shading
    int li1TstripShade(Xgli_api_data*); //simple shading
    int li1TstripEdge(Xgli_api_data*); //tstrip with edges (w/ hollow, empty)
    //TODO: add step function depth cue function (version of shade)

    //multi simple polygon (msp) renderers
    int li1MspVanilla(Xgli_api_data *); //no fcts/norm/shade all starable
    int li1MspVanillaCmask(Xgli_api_data *); //no fcts/norm/shade all starable
    int li1MspFaces(Xgli_api_data *); //facets, normals, no shading, classify
    int li1MspShade(Xgli_api_data *); //facet shading, classify
    int li1MspEdge(Xgli_api_data *); //msp with edges (includes hollow, empty)
    
    //Utility Functions

    
    int loadXforms(LineRendIndex&, SurfRendIndex&); //TODO: obsolete. rm later
    int loadMcToCcXforms(); //TODO: add args
    int loadCcToDcXforms();

    inline void updateColorInterp(const XglStrokeGroup3d*); //new color interp
    inline void updateDepthCue(void); //update depth cue attribute info
    inline void updateHlhsr(void); //update hlhsr attribute info
    void updateXform(Xgl_pt_type); //update xform related stuff
    void update3dSurf(void); //update 3d specific general attributes
    void updateWinPixRect(XglDrawable*); //update 3d specific RefDpCtx PixRects
    void findLineRenderer(Xgl_usgn32); //TODO; combine 2d and 3d

    inline void findMspRenderer(); //TODO; combine 2d and 3d
    inline void findTstripRenderer(); //TODO; combine 2d and 3d

    int lineClip3d(Xgl_pt_f3h*, int, Xgl_usgn32, const Xgl_irect*, int);
    void volume_clip(float*, float*, Xgli_point_list*, Xgl_boolean);
};

//Inline Functions Here

//3d lines with interpolated colors
inline void XglDpCtx3dGx::updateColorInterp(const XglStrokeGroup3d* curStroke)
{
    TRACE("XglDpCtx3dGx::updateColorInterp");
    Xgl_usgn32 changeBits;
    changeBits = udTable.getLineGroup();
    if(changeBits & XGLI_3D_LINE_COLOR_INTERP_MASK) {
	lineIndex.fld.linterp = curStroke->getColorInterp();
	udTable.clearLineGroup(XGLI_3D_LINE_COLOR_INTERP_MASK);
    }
}	

inline void XglDpCtx3dGx::updateDepthCue()
{
    TRACE("XglDpCtx3dGx::updateDepthCue");
    Xgl_usgn32 changeBits = udTable.getDepthCueGroup();
    if(changeBits &
       (XGLI_3D_DEPTH_CUE_MODE_MASK |
	XGLI_3D_DEPTH_CUE_INTERP_MASK)) {
	lineIndex.fld.depth = ctx->getDepthCueMode();
	surfIndex.fld.depth = ctx->getDepthCueMode();
	lineIndex.fld.interp = ctx->getDepthCueInterp();
	surfIndex.fld.interp = ctx->getDepthCueInterp();
	udTable.clearDepthCueGroup(XGLI_3D_DEPTH_CUE_MODE_MASK |
				   XGLI_3D_DEPTH_CUE_INTERP_MASK);
    }
}

inline void XglDpCtx3dGx::updateHlhsr()
{
   TRACE("XglDpCtx3dGx::updateHlhsr");
   Xgl_usgn32 changeBits = udTable.getGeneralGroup();
   if(changeBits & XGLI_3D_HLHSR_MODE_MASK) {
       // TODO: single variable
       lineIndex.fld.hlhsr = 
       surfIndex.fld.hlhsr = 
       markIndex.fld.hlhsr = ctx->getHlhsrMode();
       udTable.clearGeneralGroup(XGLI_3D_HLHSR_MODE_MASK);
   }
}

inline void XglDpCtx3dGx::findMspRenderer()
{
    TRACE("XglDpCtx3dGx::findMspRenderer");
    //Determine proper renderer

    register SurfRendIndex state;
    state.index = surfIndex.index;

    mspRenderer = (clipmask) ? (XglDpCtx3dGx::li1MspVanillaCmask)
				:(XglDpCtx3dGx::li1MspVanilla); 
				    //default, vanilla

    if((state.index.top & surfFace1MaskTop) ||
       (state.index.bot & surfFace1MaskBot))
	mspRenderer = XglDpCtx3dGx::li1MspFaces;

    //illum dep & facet colors there
    if((state.index.bot & surfFace2MaskBot) == surfFace2MaskBot)
	mspRenderer = XglDpCtx3dGx::li1MspFaces;

    switch(state.fld.cull) { //mask off culled parts for next two tests
    case XGL_CULL_OFF:
	if(!state.fld.dist) //disting off, check only front faces
	    state.faces.binfo = 0; //zero out back face info
	//otherwise, leave both faces intact
	break;
    case XGL_CULL_FRONT:
	state.faces.finfo = 0; //zero out front face info
	break;
    case XGL_CULL_BACK:
	state.faces.binfo = 0; //zero out back face info
	break;
    }

    if((state.index.top & surfShadeMaskTop) ||
       (state.index.bot & surfShadeMaskBot))
	mspRenderer = XglDpCtx3dGx::li1MspShade;

    if((state.index.top & surfEdgeMaskTop) ||
       (state.index.bot & surfEdgeMaskBot))
	mspRenderer = XglDpCtx3dGx::li1MspEdge;
	    
    if((state.index.top & surfPunt1MaskTop) ||
       (state.index.bot & surfPunt1MaskBot))
	mspRenderer = (Renderer3d)XglDpCtxGx::li1MspPunt;

    if((state.index.top & surfPunt2MaskTop) ||
       (state.index.top & surfPunt2MaskBot))
	mspRenderer = (Renderer3d)XglDpCtxGx::li1MspPunt;
}

inline void XglDpCtx3dGx::findTstripRenderer()
{
    TRACE("XglDpCtx3dGx::findTstripRenderer");
    //Determine proper renderer

    register SurfRendIndex state;
    state.index = surfIndex.index;

    tstripRenderer = (clipmask) ? (XglDpCtx3dGx::li1TstripVanillaCmask)
			    : (XglDpCtx3dGx::li1TstripVanilla); 
				//default, vanilla

    if((state.index.top & surfFace1MaskTop) ||
       (state.index.bot & surfFace1MaskBot))
	tstripRenderer = XglDpCtx3dGx::li1TstripFaces;

    //illum dep & facet colors there
    if((state.index.bot & surfFace2MaskBot) == surfFace2MaskBot)
	tstripRenderer = XglDpCtx3dGx::li1TstripFaces;

    switch(state.fld.cull) { //mask off culled parts for next two tests
    case XGL_CULL_OFF:
	if(!state.fld.dist) //disting off, check only front faces
	    state.faces.binfo = 0; //zero out back face info
	//otherwise, leave both faces intact
	break;
    case XGL_CULL_FRONT:
	state.faces.finfo = 0; //zero out front face info
	break;
    case XGL_CULL_BACK:
	state.faces.binfo = 0; //zero out back face info
	break;
    }

    if((state.index.top & surfShadeMaskTop) ||
       (state.index.bot & surfShadeMaskBot))
	tstripRenderer = XglDpCtx3dGx::li1TstripShade;
    
    if((state.index.top & surfEdgeMaskTop) ||
       (state.index.bot & surfEdgeMaskBot))
	tstripRenderer = XglDpCtx3dGx::li1TstripEdge;
    
    if((state.index.top & surfPunt1MaskTop) ||
       (state.index.bot & surfPunt1MaskBot))
	tstripRenderer = (Renderer3d)XglDpCtx3dGx::li1TstripPunt;

    if((state.index.top & surfPunt2MaskTop) ||
       (state.index.bot & surfPunt2MaskBot))
	tstripRenderer = (Renderer3d)XglDpCtx3dGx::li1TstripPunt;
}

#endif  /* _DPCTX3DGX_H */
