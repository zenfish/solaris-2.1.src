/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtx2dGx.cc	1.35	92/10/27 SMI"	/* SOURCE	*/


/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ident  "@(#)DpCtx3dGx.cc 1.6 92/06/30 SMI"

#include "xgli/Context2d.h"
#include "xgli/StrokeGroup.h"
#include "xgli/Transform.h"
#include "xgli/ViewCache2d.h"
#include "xgli/SysState.h" //for XGLI_ERROR
#include "xgli/ItfMgr2d.h" //for updateWinPixrect
#include "DpCtx2dGx.h"


XglDpCtx2dGx::~XglDpCtx2dGx()
{
    TRACE("XglDpCtx2dGx::~XglDpCtx2dGx");

    XGLI_DELETE_ARRAY(mspCache); //delete msp classification array

}


XglDpCtx2dGx::XglDpCtx2dGx(XglDpDevGx* dpdev, XglContext2d* context) : 
            lineVanMask(lvan.index),
	    lineHomMask(lhom.index),
            lineVtx1Mask(lvtx1.index), lineVtx2Mask(lvtx2.index),
	    linePatMask(lpat.index), linePuntMask(lpunt2d.index),
	    surfVanMask(svan.index.bot),
	    surfHomMask(shom.index.bot),
	    surfFct1Mask(sfct1.index.bot), 
	    surfFct2Mask(sfct2.index.bot), 
	    surfEdgeMask(sedge.index.bot),
	    surfPuntMask(spunt2d.index.bot),
            XglDpCtxGx(dpdev, (XglContext *)context), XglDpCtx2d(context),
	    refDpCtx((XglRaster *)dpdev->rasWin, context)
{
    TRACE("XglDpCtx2dGx::XglDpCtx2dGx");

    //Set up framebuffer and zbuffer PixRects for Li3 3d
    refDpCtx.setImagePixRect(dpdev->getWinPixRect());

    cachedMarker.num_pt_lists = 0 ;
    cachedMarker.pt_lists = NULL ;

    lineIndex.index = 0; //initialize renderer array index
    markIndex.index = 0; //initialize renderer array index
    surfIndex.index.top = 0; //initialize renderer array index
    surfIndex.index.bot = 0; //initialize renderer array index

    mspCache = new Xgli_polygon_class[100]; //initialize facet cache
    mspCacheSize = 100; //unscientific guess of a good size

    checkXformsFlag = XGLI_VIEW_A_MC_TO_DC | //only check MC->DC for now
		      XGLI_VIEW_A_VCLIP_BOUNDS_DC | //does viewport match
		      XGLI_VIEW_A_VIEWPORT_DC |  //window boundarys?
		      XGLI_VIEW_A_API_VDC_MAP; //if so, can skip TEC

    checkXforms = viewGrpItf->createViewConcern(checkXformsFlag);
    doSpanPat = FALSE;

    lineRenderer   = NULL;
    markRenderer   = NULL;
    mspRenderer    = NULL;
    tstripRenderer = NULL;

 //TODO: this method of maintaing the clipcheck is ugly.  routine setZclip
//should simply set L_TEC_CLIP_ENABLE on if it is enabling either z-plane,
//and (optionally) off otherwise.  There is no need for setZclip to read
//back the TEC clipcheck register as it does currently
   tec_clipcheck = L_TEC_CLIP_ENABLE;
//	L_TEC_CLIP_XMIN |
//	L_TEC_CLIP_XMAX |
//	L_TEC_CLIP_YMIN |
//	L_TEC_CLIP_YMAX;
}

#define RECTMAX(x, y) (((Xgl_sgn32)x > (Xgl_sgn32)y) ? (Xgl_sgn32)x : (Xgl_sgn32)y)
#define RECTMIN(x, y) (((Xgl_sgn32)x < (Xgl_sgn32)y) ? (Xgl_sgn32)x : (Xgl_sgn32)y)

//Update RefDpCtx PixRects, as needed
//Assumes drawable clip has changed
void XglDpCtx2dGx::updateWinPixRect(XglDrawable* drawable)
{
    TRACE("XglDpCtx2dGx::updateWinPixRect");

    //Assume WINLOCK already called
    //Assumed called only if drawable changed (for performance)

    if(drawable->windowIsObscured()) //window covered or closed
	return; //do nothing if window is not visible

    const Xgl_irect_list &cliplist = drawable->getMergeClipList();
    Xgl_usgn32 nrect = cliplist.num_irects; //number of clip rectangles
    const Xgl_irect* irect = cliplist.rects; //each clip rectangle

    Xgl_usgn32 win_x = drawable->getWindowX();
    Xgl_usgn32 win_y = drawable->getWindowY();
    Xgl_usgn32 win_width = drawable->getWindowWidth();
    Xgl_usgn32 win_height = drawable->getWindowHeight();
    
    //merge the window clip list with the vdc clip to get the cached clip list
    XGLI_DELETE_ARRAY(cliprects);
    cliprects = new Xgl_irect[nrect];
    const Xgl_bounds_d2d& vcb = viewGrpItf->getVclipBoundsDc();
    const Xgl_clip_planes planes = ctx->getClipPlanes();

    for(int i=0; i<nrect; ++i){
	cliprects[i].xmin = (planes & XGL_CLIP_XMIN)?
	    RECTMAX(vcb.xmin+win_x, irect[i].xmin) : irect[i].xmin;

	cliprects[i].xmax = (planes & XGL_CLIP_XMAX)?
	    RECTMIN(vcb.xmax+1+win_x, irect[i].xmax) : irect[i].xmax;

	cliprects[i].ymin = (planes & XGL_CLIP_YMIN)?
	    RECTMAX(vcb.ymin+win_y, irect[i].ymin) : irect[i].ymin;

	cliprects[i].ymax = (planes & XGL_CLIP_YMAX)? 
	    RECTMIN(vcb.ymax+1+win_y, irect[i].ymax) : irect[i].ymax;
    }

    n_cliprects = nrect;

    GxAddr fbc = hardware->getFbc();

    lineRenderer = NULL; //invalidate line renderer (depends on cliplist)
    mspRenderer = NULL; //invalidate msp renderer (depends on cliplist)
	
    if(nrect == 1) { //save cliplist if window not obscured
	fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) irect->xmin;
	fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) irect->xmax - 1;
	fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) irect->ymin;
	fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) irect->ymax - 1;
	refDpCtx.setClipMaskPixRect(drawable->getMergeClipMask(), TRUE);
    } else {
	refDpCtx.setClipMaskPixRect(drawable->getMergeClipMask(), FALSE);
    }
    //update window offset (ignored for blits)
    fbc[L_FBC_RASTEROFFX] = win_x;
    fbc[L_FBC_RASTEROFFY] = win_y;

    //update fill pattern offset registers (so hardware draws patterns
    //using XGL_CTX_SURF_FRONT_FPAT_POSITION

    hardware->waitforidle();
    fbc[L_FBC_PATTALIGN] = ((fillPatPos.x - win_x) & 0xff) << 16 |
	                   ((fillPatPos.y - win_y) & 0xff);


    dpDev->getWinPixRect()->reassign(
	hardware->getFbPixRect()->getMemoryAddress(win_x,win_y),
	win_width,
	win_height,
	hardware->getFbPixRect()->getDepth(),
	hardware->getFbPixRect()->getLineBytes());

}


//Load Gx with updated xforms
void XglDpCtx2dGx::updateXform(Xgl_pt_type ptype)
{
    GxAddr tec = hardware->getTec();
    if(viewGrpItf->changedComposite(checkXforms) || //xforms changed
       (ptype & XGL__HOM) != (prevPtType & XGL__HOM)) { //different
	switch(ptype & XGL__HOM) { //homogneous point value
	case XGL__HOM: //homogeneous points used
	    tec[L_TEC_MV_MATRIX] =
		L_MV_SET_AUTOLOAD_EN |
		L_MV_POINT_SIZE_2H |
		L_MV_SET_I(0) | L_MV_SET_J(3) | //"3x3" matrix
		L_MV_SET_DIVIDE_EN | //perpective divide
		CG6_TEC_3D_MC_TO_U ;
	    break;
	case XGL_NHOM: //non-homogeneous points
	    tec[L_TEC_MV_MATRIX] =
		L_MV_SET_AUTOLOAD_EN |
		L_MV_POINT_SIZE_2D |
		L_MV_SET_I(0) | L_MV_SET_J(1) | //3x2 matrix
		CG6_TEC_3D_MC_TO_U ; //no perspective divide
	    break;
	}
	//see if xforms need to be reloaded
	if(viewGrpItf->changedMcToDc()) //MC to DC xform changed
	    loadXforms(lineIndex, surfIndex);				     
	
	//redo cached clip rects -- clip list (n_cliprects) hasnn't changed, 
	//so we can reuse previous list
	//NOTE: we may not be holding the winlock here.  If not, we
	// observe any clip changes later when we acquire the lock

	//TODO: pass this in from caller
	XglDrawable	*drawable = itfMgr->getDevice()->getDrawable();

 	const Xgl_irect_list &cliplist = drawable->getMergeClipList();
	Xgl_usgn32 nrect = cliplist.num_irects; //number of clip rectangles
	const Xgl_irect* irect = cliplist.rects; //each clip rectangle
	if(nrect == n_cliprects){//if != , wait till we process the clip change

	    Xgl_usgn32 win_x = drawable->getWindowX();
	    Xgl_usgn32 win_y = drawable->getWindowY();
	    Xgl_usgn32 win_width = drawable->getWindowWidth();
	    Xgl_usgn32 win_height = drawable->getWindowHeight();
    
	    //merge the window clip list with the vdc clip 
	    const Xgl_bounds_d2d& vcb = viewGrpItf->getVclipBoundsDc();
	    const Xgl_clip_planes planes = ctx->getClipPlanes();

	    if(nrect == 1){ //if >1, load all rects each primitive
		Xgl_sgn32 tem, changed=0;

		tem = (planes & XGL_CLIP_XMIN)?
		    RECTMAX(vcb.xmin+win_x, irect[0].xmin) : irect[0].xmin;
		if(cliprects[0].xmin != tem){
		    cliprects[0].xmin = tem; changed = 1;
		}

		tem = (planes & XGL_CLIP_XMAX)?
		    RECTMIN(vcb.xmax+1+win_x, irect[0].xmax) : irect[0].xmax;
		if(cliprects[0].xmax != tem){
		    cliprects[0].xmax = tem; changed = 1;
		}

		tem = (planes & XGL_CLIP_YMIN)?
		    RECTMAX(vcb.ymin+win_y, irect[0].ymin) : irect[0].ymin;
		if(cliprects[0].ymin != tem){
		    cliprects[0].ymin = tem; changed = 1;
		}

		tem = (planes & XGL_CLIP_YMAX)?
		    RECTMIN(vcb.ymax+1+win_y, irect[0].ymax) : irect[0].ymax;
		if(cliprects[0].ymax != tem){
		    cliprects[0].ymax = tem; changed = 1;
		}

		if(changed){
		    GxAddr fbc = hardware->getFbc();
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) cliprects->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) cliprects->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) cliprects->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) cliprects->ymax - 1;
		}
	    }
	}
    }
}


void
XglDpCtx2dGx::handleGeneralChanges(Xgl_usgn32 changeBits)
{
        TRACE("XglDpCtx2dGx::handleGeneralChanges");
	register GxAddr	fbc = hardware->getFbc() ;

	refDpCtx.generalGroupChanged();
	refDpCtx.cmapChanged(); //TODO; shouldn't this be in DpDev?

//	WAIT_FOR_IDLE(fbc) ;

	if( changeBits & XGLI_PLANE_MASK_MASK )
	  hardware->setPlaneMask(ctx->getRealPlaneMask());



	if( changeBits & XGLI_ROP_MASK )
	{ //only used by markers, so should be lines
	    hardware->setLineRop(ctx->getRop());
	}

	// TODO: threshold color(?), bg color(?), newframe action(?)
	// device(?), deferral mode(?), rendering(?)

	udTable.clearGeneralGroup(~0) ;		// clear them all
}

	// This function loads the GX matrix with the given model
	// and view transforms.

	// TODO: cache transforms in hardware?
	// TODO: doesn't view transform depend on window size?  Where do
	// we handle that.
	// TODO: find cases where we can combine MV and VDC
	// TODO: what about identity matrix?



//TODO: obsolete; remove when McToCc and CcToDc versions in use
int
XglDpCtx2dGx::loadXforms(LineRendIndex& lineIndex, SurfRendIndex& surfIndex)
{
    TRACE("XglDpCtx2dGx::loadXforms");
    register GxAddr	tec = hardware->getTec() ;
    XglTransform* modelT = viewGrpItf->getMcToCc();
    XglTransform* viewT = viewGrpItf->getCcToDc();

    register Xgl_trans_group modelInfo = modelT->getMemberRecord();
    register Xgl_trans_group viewInfo = viewT->getMemberRecord();

    if((modelInfo & XGL_TRANS_GROUP_IDENTITY) &&
       (viewInfo & XGL_TRANS_GROUP_IDENTITY)) {
	lineIndex.fld.nident = FALSE;
	surfIndex.fld.nident = FALSE;
    } else {
	lineIndex.fld.nident = TRUE;
	surfIndex.fld.nident = TRUE;
    }

    switch( viewT->getDataType() ) {
    case XGL_DATA_INT:
	{
	const Xgli_matrix_i3x3 *mat ;
	register Xgl_sgn32 *ptr ;
	mat = (const Xgli_matrix_i3x3 *) viewT->getMatrixInt() ;
	ptr = &TEC_INT(tec, L_TEC_DATA00 + CG6_TEC_3D_U_TO_DC) ;
	tec[L_TEC_VDC_MATRIX] = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_INT);
	*ptr++ = (*mat)[0][0] ; //[row][col]
	*ptr++ = (*mat)[2][0] ; 
	*ptr++ = (*mat)[1][1] ;
	*ptr++ = (*mat)[2][1] ;
	break ;
        }
    case XGL_DATA_FLT:
    case XGL_DATA_DBL:
	{
	const Xgli_matrix_f3x3 *mat ;
	register float *ptr ;
	mat = (const Xgli_matrix_f3x3 *) viewT->getMatrixFloat() ;
	ptr = &TEC_FLOAT(tec, L_TEC_DATA00 + CG6_TEC_3D_U_TO_DC) ;
	tec[L_TEC_VDC_MATRIX] = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_FLT);
	*ptr++ = (*mat)[0][0] ; //[row][col]
	*ptr++ = (*mat)[2][0] ;
	*ptr++ = (*mat)[1][1] ;
	*ptr++ = (*mat)[2][1] ;
        }
	break ;
    }
    // Now do it all over again for model transform.

    switch( modelT->getDataType() ) {
    case XGL_DATA_INT:
	{
	const Xgli_matrix_i3x3 *mat ;
	register Xgl_sgn32 *ptr ;
	mat = (const Xgli_matrix_i3x3 *) modelT->getMatrixInt() ;
	ptr = &TEC_INT(tec, L_TEC_DATA00 + CG6_TEC_3D_MC_TO_U) ;
	tec[L_TEC_VDC_MATRIX] =
	    L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_INT) |
	    L_VDC_SET_VDC_EN |
	    L_VDC_SET_2D |
	    CG6_TEC_3D_U_TO_DC ;
	*ptr++ = (*mat)[0][0] ; //a   [x y 0 w]  A D G J
	*ptr++ = (*mat)[1][0] ; //b              B E H K
	*ptr++ = (*mat)[2][0] ; //c              0 0 0 0
	*ptr++ = (*mat)[0][1] ; //d              C F I L
	*ptr++ = (*mat)[1][1] ; //e
	*ptr++ = (*mat)[2][1] ; //f
	*ptr++ = 0; //g    don't always use this part, but load it anyway
	*ptr++ = 0; //h
	*ptr++ = 0; //i
	*ptr++ = (*mat)[0][2] ; //j
	*ptr++ = (*mat)[1][2] ; //k
	*ptr++ = (*mat)[2][2] ; //l
	break ;
        }
    case XGL_DATA_FLT:
    case XGL_DATA_DBL:
	{
	const Xgli_matrix_f3x3 *mat ;
	register float *ptr ;
	mat = (const Xgli_matrix_f3x3 *) modelT->getMatrixFloat() ;
	ptr = &TEC_FLOAT(tec, L_TEC_DATA00 + CG6_TEC_3D_MC_TO_U) ;
	tec[L_TEC_VDC_MATRIX] =
	    L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_FLT) |
	    L_VDC_SET_VDC_EN |
	    L_VDC_SET_2D |
   	    CG6_TEC_3D_U_TO_DC ;
	*ptr++ = (*mat)[0][0] ;
	*ptr++ = (*mat)[1][0] ;
	*ptr++ = (*mat)[2][0] ;
	*ptr++ = (*mat)[0][1] ;
	*ptr++ = (*mat)[1][1] ;
	*ptr++ = (*mat)[2][1] ;
	*ptr++ = 0.0; //don't always use this part, but load it anyway
	*ptr++ = 0.0;
	*ptr++ = 0.0;
	*ptr++ = (*mat)[0][2] ;
	*ptr++ = (*mat)[1][2] ;
	*ptr++ = (*mat)[2][2] ;
	break ;
        }
    }
    // TODO: test to see if a 4x3 matrix will suffice.
    return 0 ;
}

int
XglDpCtx2dGx::loadMcToCcXforms(void)
{
    TRACE("XglDpCtx2dGx::loadMcToCcXforms2d");
    //TODO: finish
    return 0 ;
}

int
XglDpCtx2dGx::loadCcToDcXforms(void)
{
    TRACE("XglDpCtx2dGx::loadCcToDcXforms2d");
    //TODO: finish
    return 0 ;
}

void XglDpCtx2dGx::findMspRenderer(Xgl_usgn32 nrect, Xgl_sgn32 pt_type)
{
    TRACE("XglDpCtx2dGx::findMspRenderer");
    //Determine proper renderer

    register SurfRendIndex state;
    state.index = surfIndex.index;

    if(nrect > 1 || (pt_type & XGL__HOM)){
	mspRenderer = XglDpCtx2dGx::li1MspVanillaGeneral; //default, vanilla
    } else {
	mspRenderer = (pt_type & XGL_FLT)?
		    XglDpCtx2dGx::li1MspVanillaFloatNoClip :
		    XglDpCtx2dGx::li1MspVanillaIntNoClip ;
    }

    if(state.index.bot & surfFct1Mask)
	mspRenderer = XglDpCtx2dGx::li1MspFct; //facet shading

    if((state.index.bot & surfFct2Mask) == surfFct2Mask)
	mspRenderer = XglDpCtx2dGx::li1MspFct; //facet shading

    if(state.index.bot & surfEdgeMask)
	mspRenderer = XglDpCtx2dGx::li1MspEdge;

    if(state.index.bot & surfPuntMask)
	mspRenderer = (Renderer2d)XglDpCtxGx::li1MspPunt;
}

void XglDpCtx2dGx::findLineRenderer(Xgl_usgn32 nrect, Xgl_sgn32 pt_type)
{
    TRACE("XglDpCtx2dGx::findLineRenderer");

    if(lineIndex.index & linePuntMask) {
        lineRenderer = (Renderer2d_new)XglDpCtxGx::li1MplinePunt;
	return;
    }

    // setup bit vector to determine proper renderer

    int line_type     = XGLI_GX_LINE_FBC;
    int one_clip_rect = (nrect == 1);

    if (lineIndex.index & lineVanMask)
        line_type |= XGLI_GX_LINE_VANI;

    if (((lineIndex.index & lineVtx1Mask) == lineVtx1Mask) ||
                (lineIndex.index & lineVtx2Mask))
        line_type |= XGLI_GX_LINE_VERT;

    if (lineIndex.index & linePatMask)
        line_type |= XGLI_GX_LINE_PATT;

    if (lineIndex.index & lineHomMask)
	line_type |= XGLI_GX_LINE_HOM;

    // now select the renderer

    if (line_type == XGLI_GX_LINE_FBC) {
	if (pt_type & XGL_FLT) {
	    lineRenderer = (one_clip_rect) ?
			    XglDpCtx2dGx::li1MplineFloatFbc :
			    XglDpCtx2dGx::li1MplineFloatFbcClip;
	} else {
	    lineRenderer = (one_clip_rect) ?
			    XglDpCtx2dGx::li1MplineIntFbc :
			    XglDpCtx2dGx::li1MplineIntFbcClip;
	}
	return;
    }

    if (line_type & XGLI_GX_LINE_HOM) {
	if (line_type & XGLI_GX_LINE_VANI) {
	    lineRenderer = (one_clip_rect) ?
			    XglDpCtx2dGx::li1MplineHomVanilla :
			    XglDpCtx2dGx::li1MplineHomVanillaClip;
	}

	if (line_type & XGLI_GX_LINE_VERT) {
	    if (line_type & XGLI_GX_LINE_PATT) {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx2dGx::li1MplineHomVertexPattern :
				XglDpCtx2dGx::li1MplineHomVertexPatternClip;
	    } else {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx2dGx::li1MplineHomVertex :
				XglDpCtx2dGx::li1MplineHomVertexClip;
	    }
	} else if (line_type & XGLI_GX_LINE_PATT) {
	    lineRenderer = (one_clip_rect) ?
			    XglDpCtx2dGx::li1MplineHomPattern :
			    XglDpCtx2dGx::li1MplineHomPatternClip;
	}
    } else {
	if (line_type & XGLI_GX_LINE_VANI) {
	    lineRenderer = (one_clip_rect) ?
			    XglDpCtx2dGx::li1MplineVanilla :
			    XglDpCtx2dGx::li1MplineVanillaClip;
	}

	if (line_type & XGLI_GX_LINE_VERT) {
	    if (line_type & XGLI_GX_LINE_PATT) {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx2dGx::li1MplineVertexPattern :
				XglDpCtx2dGx::li1MplineVertexPatternClip;
	    } else {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx2dGx::li1MplineVertex :
				XglDpCtx2dGx::li1MplineVertexClip;
	    }
	} else if (line_type & XGLI_GX_LINE_PATT) {
	    lineRenderer = (one_clip_rect) ?
			    XglDpCtx2dGx::li1MplinePattern :
			    XglDpCtx2dGx::li1MplinePatternClip;
	}
    }
}

