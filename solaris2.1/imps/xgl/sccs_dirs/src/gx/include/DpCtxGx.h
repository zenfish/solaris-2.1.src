/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_DPCTXGX_H
#define _XGLI_DPCTXGX_H

#pragma ident	"@(#)DpCtxGx.h	1.25	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Context.h"
#include "xgli/PgonClass.h" //for mspCache
#include "xgli/LinePattern.h" //for linePattern
#include "xgli/Drawable.h" //for arg lists
#include "xgli/RefDpCtx.h"
#include "xgli/UpdateTable.h"
#include "xgli/Cmap.h"
#include "DpMgrGx.h" //for GxAddr
#include "DpDevGx.h" //for inline functions
#include "GxRegs.h"
#include "GxMac.h" //for inline functions

typedef unsigned int Bit;

//Struct for building an index value from attribute fields (for Multipolylines)
struct LineMask {
    Bit			padd:	14; //zero padded on top
    //3d only stuff (zero'd out in 2d apps)
    Xgl_boolean		linterp: 1; //interpolated colors?
    Xgl_hlhsr_mode	hlhsr:   1;
    Xgl_depth_cue_mode	depth:   2;
    Xgl_boolean	   	interp:  1; //interpolate when depth cueing?
    Xgl_boolean		zclip:	 1; //zclipping on?
    //Combined 2d/3d stuff
    Xgl_boolean		nident:	 1; //xform isn't identity?
    Xgl_line_style    	style:   2;
    Xgl_boolean	   	wide:    1; //wide lines?
    Xgl_blend_eq  	blend:   2;
    Xgl_boolean  	wdfilt:  1; //wide anti-aliasing filter?
    Xgl_line_color_sel  color:   1;
    Xgl_boolean		pthom:	 1; //point homogeneous?
    Xgl_boolean		ptcol:	 1; //point contains color?
    Xgl_boolean		ptflg:	 1; //point contains flags?
    Xgl_boolean	   	pick:    1; //picking on?
};

//Struct for building an index value from attribute fields (for Multipolylines)
union LineRendIndex { 
    LineMask 	fld;
    Xgl_usgn32 	index;
};

struct MarkMask {
    Bit			padd:	19; //zero padded on top
    //3d only stuff (zero'd out in 2d apps)
    Xgl_boolean		linterp: 1; //interpolated colors?
    Xgl_hlhsr_mode	hlhsr:   1;
    Xgl_depth_cue_mode	depth:   2;
    Xgl_boolean	   	interp:  1; //interpolate when depth cueing?
    Xgl_boolean		zclip:	 1; //zclipping on?
    //Combined 2d/3d stuff
    Xgl_boolean		nident:	 1; //xform isn't identity?
    Xgl_boolean	   	wide:    1; //wide marker?
    Xgl_blend_eq  	blend:   2;
    Xgl_boolean  	wdfilt:  1; //wide anti-aliasing filter?
    Xgl_boolean		pthom:	 1; //point homogeneous?
    Xgl_boolean	   	pick:    1; //picking on?
};

//Struct for building an index value from attribute fields (for MultiMarkers)
union MarkRendIndex { 
    MarkMask 	fld;
    Xgl_usgn32 	index;
};


struct SurfMask {
    Bit                 	padd:    28; //blank padding (always 0)
    //3d only
    Xgl_boolean			zclip:	 1; //zclipping on?
    Xgl_boolean			dist:    1; //face disting on?
    Xgl_surf_cull_mode  	cull:    2;
    
    Xgl_boolean			fcolind: 1; //front color vertex independent?
    Xgl_boolean			fcoldep: 1; //front color vertex dependent?
    //next 3 lines are common to 2d and 3d
    //Bottom (2d/3d) Word
    Xgl_boolean    		fcolfct: 1; //front color facet?
    Xgl_boolean			fcolctx: 1; //front color context?
    Xgl_surf_fill_style		fstyle:  3;
    Xgl_surf_illumination 	fillum:  3;

    Xgl_boolean			bcolind: 1; //back color vertex independent?
    Xgl_boolean			bcoldep: 1; //back color vertex dependent?
    Xgl_boolean    		bcolfct: 1; //back color facet?
    Xgl_boolean			bcolctx: 1; //back color context?
    Xgl_surf_fill_style		bstyle:  3;
    Xgl_surf_illumination 	billum:  3;

    Xgl_boolean			sil:	 1; //silhouette edges on?
    Xgl_transp_method		transp:  2;
    Xgl_hlhsr_mode	       	hlhsr:   1;
    Xgl_depth_cue_mode   	depth:   2;
    Xgl_boolean			interp:  1; //interpolate when depth cueing?
    //Common to 2d and 3d
    Xgl_boolean			fctcol:	 1; //does surface have facet colors?
    Xgl_boolean			nident:	 1; //xform isn't identity?
    Xgl_boolean			pthom:	 1; //point homogeneous?
    Xgl_boolean     		edges:   1; //edges on?
    Xgl_boolean	   		pick:    1; //picking on?
};

struct SurfFaceMsk {
    Bit 	padd:    28; //blank padding (always 0)
    Bit		top:     4; //disting and culling info; zclip
    Bit		finfo:	 10; //front face info
    Bit		binfo:	 10; //back face info
    Bit		bottom:  12; //info common to surf & lines
};

struct Indexes {
    Xgl_usgn32 top;
    Xgl_usgn32 bot;
};

//Struct for building an index value from attribute fields (for Surfaces)
union SurfRendIndex { 
    SurfMask	fld;
    SurfFaceMsk	faces;
    Indexes 	index;
};


// Masks used to determine line renderers
#define XGLI_GX_LINE_FBC	0
#define XGLI_GX_LINE_VANI	1
#define XGLI_GX_LINE_VERT	2
#define XGLI_GX_LINE_PATT	4
#define XGLI_GX_LINE_HOM	8


class XglDpCtxGx {
    friend XglDpDevGx;
 protected:
    XglDpCtxGx(XglDpDevGx*, XglContext*); //constructor
    ~XglDpCtxGx(); //destructor

    XglDpMgrGx*   hardware; // pointer to the appropriate XglDpMgrGx class
    XglDpDevGx*   dpDev; // pointer to the appropriate XglDpDevGx class
    XglSysState*  sysSt; //pointer to system state (for error handling)

    XglContext*   gctx; //pointer to generic form of context (cast from 2/3d)
    //Constants
    const Xgl_usgn32 pgonCacheLen; //number of polygons in cache at start

    //Values for renderer masks (used by 2d and 3d context)

    LineRendIndex lvan, lhom, lvtx1, lvtx2, lpat, lpunt2d, lpunt3d;
    MarkRendIndex mvan, mhom, mvtx, mpunt;
    SurfRendIndex svan, shom, sfct1, sfct2, sedge, spunt2d, sface1, sface2;
    SurfRendIndex sshade, spunt13d, spunt23d;
    SurfRendIndex tl2van;   //Li2Tlist

    Xgl_boolean canRenderMarker ;	// cached validity flags
    Xgl_pt_list_list	cachedMarker ;

    //Saved State

    //Stuff for patterned lines
    XglLinePattern* linePattern;  //current line pattern class
    Xgl_sgn32 linePatLength; //length == -1 means can't accelerate
    // bit patterns for each "quadrant" to load into Gx pattern registers
    Xgl_usgn32 lineBitPattern;	// API specified pattern (dx>=dy, dx>=-dy)
    Xgl_usgn32 lineBitPattern_reverse;	// (dx<=dy, dx<-dy)
    // other two orientations require special handling
    Xgl_sgn32  line_orientation;	// latest line orientation

    //Previous point type
    Xgl_pt_type prevPtType;
    GxAddr	tecRenderAddress;

    //Software override info
    XglPrimData linePdata;
    Xgl_pt_list linePtList;
    XglPrimData pgonPdata;
    Xgl_pt_list pgonPtList;
    Xgl_facet_list pgonFctList;
    Xgli_point_list l2tlPtList;
    Xgli_facet_list l2tlFctList;

    //Saved Xgl Lazy eval state

    Xgl_usgn32 fcolor;		// latest surface front color
    Xgl_usgn32 bcolor;		// latest surface back color
    Xgl_usgn32 lcolor;		// latest line color
    Xgl_usgn32 acolor;		// latest alternate line color
    Xgl_usgn32 mcolor;		// latest marker color
    Xgl_render_mode rendermode; // last render buffer mode set

    //cliprects, intersected with viewport
    Xgl_irect* cliprects;
    Xgl_usgn32 n_cliprects;	//size of above array

    Xgl_usgn32 tec_clipcheck;   // saved tec clip register value

    Xgl_pt_i2d fillPatPos; //x y (screen coords) pos for surface fill patterns

    //Cached Class Info

    //Cached array of pgon classification arrays for msp
    Xgli_polygon_class*	mspCache; //array of msp classifications save mallocing
    Xgl_usgn32	mspCacheSize; //size of array

    //Li1 Primitives
    void sharedLi1GetPixel(XglDrawable*, Xgl_pt_i2d*, Xgl_color*,
                           Xgl_boolean*);
    void sharedLi1SetPixel(XglDrawable*, Xgl_pt_i2d*, Xgl_color*);


    void sharedLi1NewFrame(XglDrawable*, Xgl_ctx_new_frame_action);

    int sharedLi1CopyBuffer(XglDrawable*, Xgl_bounds_i2d*, Xgl_pt_i2d*, 
			    XglRaster*);

    //Renderers
    virtual int li1MspFbc(Xgli_api_data*); //no xforms

    //Pseudo Renderers
    int li1MplinePunt(Xgli_api_data*); //do it in software
    int li1MplineError(Xgli_api_data*); //found error in attributes
    int li1MspPunt(Xgli_api_data*); //do it in software
    int li1MspError(Xgli_api_data*); //found error in attributes

    //Utility Functions
    void setLinePattern(Xgl_sgn32&); //set up pattern reg for lines
    void updateLinePattern(); //update line pattern cached info
    void updateLine(const XglStrokeGroup*, XglUpdateTable&, LineRendIndex&);
    void updateMark(XglUpdateTable&, MarkRendIndex&);
    void updateSurf(XglUpdateTable&, SurfRendIndex&);
    void updateGeneral(XglUpdateTable&, XglRefDpCtx&);
    inline void updatePickGroup(XglUpdateTable&, LineRendIndex&, 
				SurfRendIndex&, MarkRendIndex&);
    inline void updateLinePointInfo(Xgli_api_data*, LineRendIndex&);
    inline void updateSurfPointInfo(Xgli_api_data*, SurfRendIndex&);
    inline void updateSurfFctInfo(Xgli_api_data*, SurfRendIndex&);
    inline void updateTecRenderAddress(Xgl_sgn32);
    inline GxAddr getTecRenderAddress() { return tecRenderAddress; }
    Xgl_boolean bbox_is_clipped(Xgl_bbox*); //check marker clipping boundaries
    // used by both 2d and 3d contexts
    int lineClip2d(const Xgl_irect*, int); 
    window_clip(int*, int*, int*, int*, const Xgl_irect *);
};

//Inline Functions Here:

//Update picking info
inline void 
XglDpCtxGx::updatePickGroup(XglUpdateTable& udTable, 
				 LineRendIndex& lineIndex,
				 SurfRendIndex& surfIndex,
			         MarkRendIndex& markIndex)
{
    TRACE("XglDpCtxGx::updatePickGroup");
    if(udTable.getPickGroup() & XGLI_PICK_ENABLE_MASK) {
	Xgl_boolean pick = gctx->getPickEnable();
	lineIndex.fld.pick = pick;
	surfIndex.fld.pick = pick;
	markIndex.fld.pick = pick;
	udTable.clearPickGroup(XGLI_PICK_ENABLE_MASK);
    }
}

inline void 
XglDpCtxGx::updateLinePointInfo(Xgli_api_data* apiData,
				LineRendIndex& lineIndex)
{ 
    TRACE("XglDpCtxGx::updateLinePointInfo");
    if(apiData->point_data.pt_type & XGL__CLR) //do the pts have color?
	lineIndex.fld.ptcol = TRUE;
    else
	lineIndex.fld.ptcol = FALSE;

    if(apiData->point_data.pt_type & XGL__FLG) //do pts have flags?
	lineIndex.fld.ptflg = TRUE;
    else
	lineIndex.fld.ptflg = FALSE;

    if(apiData->point_data.pt_type & XGL__HOM) //are pts homogeneous?
	lineIndex.fld.pthom = TRUE;
    else
	lineIndex.fld.pthom = FALSE;
}

inline void
XglDpCtxGx::updateSurfFctInfo(Xgli_api_data* apiData,
			      SurfRendIndex& surfIndex)
{
    TRACE("XglDpCtxGx::updateSurfPointInfo");
    if(apiData->facet_data.facet_type & XGL_F__CLR)
	surfIndex.fld.fctcol = TRUE;
    else
	surfIndex.fld.fctcol = FALSE;
}

inline void 
XglDpCtxGx::updateSurfPointInfo(Xgli_api_data* apiData,
				SurfRendIndex& surfIndex)
{ 
    TRACE("XglDpCtxGx::updateSurfPointInfo");
    if(apiData->point_data.pt_type & XGL__HOM) //are pts homogeneous?
	surfIndex.fld.pthom = TRUE;
    else
	surfIndex.fld.pthom = TRUE;
}

inline void
XglDpCtxGx::updateTecRenderAddress(Xgl_sgn32 type)
{
    tecRenderAddress = 
	    &(hardware->getTec()[(type & XGL_FLT) ?
		    L_TEC_FLINEABSX : L_TEC_ILINEABSX]);
}

#endif  /* _XGLI_DPCTXGX_H */
