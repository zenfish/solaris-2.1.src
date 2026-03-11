/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTX2DGX_H
#define _XGLI_DPCTX2DGX_H

#pragma ident	"@(#)DpCtx2dGx.h	1.33	92/10/27 SMI"	/* SOURCE	*/


// XglDpCtx2dGx object.  There is one of these per raster/context pair.
// This is where we cache computed values such as primitive colors which
// are expensive to compute but cheap to load into hardware.

#include "DpCtxGx.h"
#include "xgli/DpCtx2d.h"
#include "xgli/RefDpCtx2d.h" //for refDpCtx
#include "xgli/Li3Structs2d.h" //for vector_exception


class XglSysState;
class XglPrimData;
class XglDpMgrGx;
class XglMarker;
class XglDpCtx2dGx; //so the typedef below works

// Typedef to make the member function pointers easier to do
typedef int (XglDpCtx2dGx::*Renderer2d)(Xgli_api_data*);

typedef int (XglDpCtx2dGx::*Renderer2d_new)(Xgli_api_point_data*);


class XglDpCtx2dGx : public XglDpCtx2d, public XglDpCtxGx {
    friend XglDpDevGx;
private:
    XglDpCtx2dGx(XglDpDevGx*, XglContext2d*); //constructor
    ~XglDpCtx2dGx(); //destructor

    //Pointer to current line renderer
    Renderer2d_new lineRenderer;
    
    //Pointer to current marker renderer
    Renderer2d markRenderer;

    //Pointer to current Msp renderer
    Renderer2d mspRenderer;

    //Pointer to current Tstrip renderer
    Renderer2d tstripRenderer;

    //Masks for choosing line renderers
    const Xgl_usgn32 lineVanMask; //choose vanilla line renderer over fbc
    const Xgl_usgn32 lineHomMask; //choose homogeneous line renderer over van
    const Xgl_usgn32 lineVtx1Mask; //choose vertex line renderer
    const Xgl_usgn32 lineVtx2Mask; //choose vertex line renderer
    const Xgl_usgn32 linePatMask; //choose patterned line renderer
    const Xgl_usgn32 linePuntMask; //punt to swp

    //Masks for choosing surface renderers

    const Xgl_usgn32 surfVanMask; //choose vanilla render over fbc renderer
    const Xgl_usgn32 surfHomMask; //choose homogeneous render over vanilla
    const Xgl_usgn32 surfFct1Mask; //choose face disting renderer
    const Xgl_usgn32 surfFct2Mask; //choose face disting renderer
    const Xgl_usgn32 surfEdgeMask; //choose edge rendering
    const Xgl_usgn32 surfPuntMask; //punt to swp

    //For Li3
    XglRefDpCtx2d	refDpCtx;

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

    LineRendIndex lineIndex; //index for getting line renderers
    MarkRendIndex markIndex; //index to compute proper marker renderer
    SurfRendIndex surfIndex; //index for getting tstrip renderers

    //for lazy evaluation of xforms
    Xgl_usgn32 checkXformsFlag;
    const XglViewConcern2d* checkXforms;

    XglDpMgrGx*   hardware; // pointer to the appropriate XglDpMgrGx class
    XglDpDevGx*   dpDev; // pointer to the appropriate XglDpDevGx class
    XglSysState*  sysSt; //pointer to system state (for error handling)
    XglContext2d* curCtx; //pointer to current context; see if context changed

    //Li3 Data

    Xgli_vector_control_2d	li3VectorControl2d;
    Xgli_span_control_2d	li3SpanControl2d;
    Xgl_boolean			doSpanPat ;
    XglPixRectMemAssigned	spanPatPr ;	/* my copy of pixrect (why?) */
    XglLinePatternProcessor	lpatProcessor ;	/* for line patterns */

    // handler for simple vector exceptions.  Pass in the cliprect that
    // was in the fbc, the fbc base address, the draw status containing the
    // exception code and the endpoints.
    // TODO: changed by bohica

    void vector_exception(const Xgli_vector_2d*, const Xgl_color*);

  //
  // Device-pipelines Dependent Functions - Redefine in Device Pipelines
  //

    //Li1 Primitives

    virtual int li1GetPixel(Xgl_pt_i2d*, Xgl_color*, Xgl_boolean*);
    virtual int li1SetPixel(Xgl_pt_i2d*, Xgl_color*);
    virtual int li1NewFrame(void);
    virtual int li1CopyBuffer(Xgl_bounds_i2d*, Xgl_pt_i2d*, XglRaster*);
    virtual int li1MultiPolyline(XglPrimData*);
    virtual int li1MultiMarker(XglPrimData*);
    virtual int li1MultiSimplePolygon(XglPrimData*);
    virtual int li1Image(Xgl_pt_f2d*, Xgl_bounds_i2d*, XglRaster*);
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


    //Li3 Primitives

    virtual void li3MultiDot(const XglPrimData*, const Xgl_color*);
    virtual Xgl_usgn32 li3Vector(const Xgli_vector_2d*, const Xgl_color*);
    virtual void li3MultiSpan(const Xgli_span_list_2d*, const Xgl_color*);

    virtual void li3CopyFromDpBuffer(const Xgl_bounds_i2d* ,
                                     const Xgl_pt_i2d*,
                                     Xgl_buffer_sel,
                                     XglPixRectMem*);

    virtual void li3CopyToDpBuffer(const Xgl_bounds_i2d*,
                                   const Xgl_pt_i2d*,
                                   Xgl_buffer_sel,
                                   const XglPixRectMem*);

    Xgl_usgn32 li3VectorGen(const Xgli_vector_2d*, const Xgl_irect_list&,
		GxAddr, Xgl_usgn32, Xgl_usgn32) ;
    void li3PatSpan(const Xgli_span_list_2d*, GxAddr);
    void li3StippleSpan(const Xgli_span_list_2d*, Xgl_usgn32 fcolor, 
			Xgl_usgn32 bcolor, GxAddr);

    virtual const Xgli_vector_control_2d& li3GetVectorControl() const;
    virtual const Xgli_span_control_2d& li3GetSpanControl() const;
    virtual void li3SetVectorControl(const Xgli_vector_control_2d&);
    virtual void li3SetSpanControl(const Xgli_span_control_2d&);
    

    // Function to handle general context changes
    void	handleGeneralChanges(Xgl_usgn32) ;

    // Function to handle Mpline related ctx changes
    void XglDpCtx2dGx::handleLi2MplineChanges();

    void	handleMarkerChanges(Xgl_usgn32) ;
    void	cacheMarker(XglMarker *, float) ;

//
//	Renderers called by li* functions
//
    //marker renderers
    int li1MmVanilla(Xgli_api_point_data*);

    //mpline renderers
    int li1MplineIntFbc(Xgli_api_point_data*); //no xforms, no homogeneous pts
    int li1MplineIntFbcClip(Xgli_api_point_data*);

    int li1MplineFloatFbc(Xgli_api_point_data*); //no xforms, no homogeneous pts
    int li1MplineFloatFbcClip(Xgli_api_point_data*);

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

    //TODO: add step function depth cue function (version of vertex)

    //msp renderers
    int li1MspVanillaIntNoClip(Xgli_api_data*); 
	    //no facets, no normals, no shading, int non-homog, 1 cliprect
    int li1MspVanillaFloatNoClip(Xgli_api_data*); 
	    //no facets, no normals, no shading, float non-homog, 1 cliprect
    int li1MspVanillaGeneral(Xgli_api_data*); //no facets, no normals, no shading
    int li1MspFct(Xgli_api_data*); //simple facet and normals, no shading
    int li1MspEdge(Xgli_api_data*); //msp with edges (includes hollow, empty)

    //Utility Functions

    int loadXforms(LineRendIndex&, SurfRendIndex&); //TODO: obsolete. rm later
    int loadMcToCcXforms(); //TODO: add args
    int loadCcToDcXforms();

    void findLineRenderer(Xgl_usgn32, Xgl_sgn32); //TODO; combine 2d and 3d
    void findMspRenderer(Xgl_usgn32, Xgl_sgn32); //TODO; combine 2d and 3d
    inline void updateFacetColor(Xgli_api_data*); //get facet color info
    void updateXform(Xgl_pt_type); //update xform related stuff

    void drawPixel(Xgl_sgn32, Xgl_sgn32, Xgl_usgn32, const Xgl_irect_list&,
		   GxAddr);

    void updateWinPixRect(XglDrawable*); //update 2d PixRects for RefDpCtx
};

//Inline Functions Here

inline void XglDpCtx2dGx::updateFacetColor(Xgli_api_data* apiData)
{
    TRACE("XglDpCtx2dGx::updateFacetColor");
    if(apiData->facet_data.facet_type & XGL_F__CLR) //does facet have color
	surfIndex.fld.fctcol = TRUE;
    else
	surfIndex.fld.fctcol = FALSE;
}

#endif  /* _XGLI_DPCTX2DGX_H */
