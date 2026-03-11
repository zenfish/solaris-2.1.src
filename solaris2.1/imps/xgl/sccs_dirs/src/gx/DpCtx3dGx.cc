
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)DpCtx3dGx.cc 1.45 92/10/23 SMI"

#include "xgli/Context3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/PgonClass.h" //for mspCache
#include "xgli/Transform.h"
#include "xgli/ViewCache3d.h"
#include "xgli/SysState.h" //for XGLI_ERROR
#include "xgli/ItfMgr3d.h" //for updateWinPixrect
#include "xgli/Device.h"    //for getDrawable
#include "DpCtx3dGx.h"


//from XGL2.0, cg6_utils.h
#define GX_CLIP_PLUSW	(CLIP_Z(CLIP_BACK, 0) | CLIP_Z(CLIP_BACK, 1)  \
                        | CLIP_Z(CLIP_BACK, 2) | CLIP_Z(CLIP_BACK, 3))


XglDpCtx3dGx::~XglDpCtx3dGx()
{
    TRACE("XglDpCtx3dGx::~XglDpCtx3dGx");

    XGLI_DELETE_ARRAY(facetCache); //delete facet normal array
}


XglDpCtx3dGx::XglDpCtx3dGx(XglDpDevGx* dpdev, XglContext3d* context) : 
            lineVanMask(lvan.index),
            lineHomMask(lhom.index),
            lineVtx1Mask(lvtx1.index), lineVtx2Mask(lvtx2.index),
	    linePatMask(lpat.index), linePuntMask(lpunt3d.index),
	    surfVanMaskTop(svan.index.top), surfVanMaskBot(svan.index.bot),
	    surfHomMaskTop(shom.index.top), surfHomMaskBot(shom.index.bot),
	    surfFace1MaskTop(sface1.index.top), 
	    surfFace1MaskBot(sface1.index.bot), 
	    surfFace2MaskTop(sface2.index.top), 
	    surfFace2MaskBot(sface2.index.bot), 
	    surfEdgeMaskTop(sedge.index.top),
	    surfEdgeMaskBot(sedge.index.bot),
	    surfShadeMaskTop(sshade.index.top), 
	    surfShadeMaskBot(sshade.index.bot),
	    surfPunt1MaskTop(spunt13d.index.top), 
	    surfPunt1MaskBot(spunt13d.index.bot), 
	    surfPunt2MaskTop(spunt23d.index.top),
	    surfPunt2MaskBot(spunt23d.index.bot),
	    tl2VanMaskTop(tl2van.index.top), tl2VanMaskBot(tl2van.index.bot),
            XglDpCtxGx(dpdev, (XglContext*)context) , XglDpCtx3d(context), 
	    refDpCtx((XglRaster *)dpdev->rasWin, context)
{
    TRACE("XglDpCtx3dGx::XglDpCtx3dGx");

    //Set up framebuffer, abuffer, clipmask, and zbuffer PixRects for Li3 3d

    refDpCtx.setImagePixRect(dpdev->getWinPixRect());
    refDpCtx.setZbufferPixRect(dpdev->getZbufferPixRect());
    refDpCtx.setAccumBufferPixRect(dpdev->getAbufferPixRect());

    //Set up renderers
    lineIndex.index = 0; //initialize renderer array index
    markIndex.index = 0; //initialize renderer array index
    surfIndex.index.top = 0; //initialize renderer array index
    surfIndex.index.bot = 0; //initialize renderer array index

    facetCache = new Xgl_pt_f3d[facetCacheLen]; //initialize facet cache
    facetCacheSize = facetCacheLen;

    mspCache = new Xgli_polygon_class[pgonCacheLen]; //initialize pgon cache
    mspCacheSize = pgonCacheLen;

    // not doing anything with misc register (should set in dev?) (TODO)

    cachedMarker.num_pt_lists = 0 ;
    cachedMarker.pt_lists = NULL ;

    checkXformsFlag.a = XGLI_VIEW_A_MC_TO_DC | //only check MC->DC for now
	                XGLI_VIEW_A_VCLIP_ACTIVITY; //for TEC clip planes (3d)

    checkXformsFlag.b = NULL;
    checkXformsFlag.c = XGLI_VIEW_C_PARALLEL_PROJ; //parallel view projection?

    checkXforms = viewGrpItf->createViewConcern(checkXformsFlag);

    lineRenderer   = NULL;
    markRenderer   = NULL;
    mspRenderer    = NULL;
    tstripRenderer = NULL;

//TODO: see corresponding lines in DpCtx2d.cc 
   tec_clipcheck = L_TEC_CLIP_ENABLE;
   
   clipmask = GX_CLIP_PLUSW;   //reasonable initial value
}


#define RECTMAX(x, y) (((Xgl_sgn32)x > (Xgl_sgn32)y) ? (Xgl_sgn32)x : (Xgl_sgn32)y)
#define RECTMIN(x, y) (((Xgl_sgn32)x < (Xgl_sgn32)y) ? (Xgl_sgn32)x : (Xgl_sgn32)y)

//Update RefDpCtx PixRects, as needed
//Assumes drawable clip has changed
void XglDpCtx3dGx::updateWinPixRect(XglDrawable* drawable)
{

    TRACE("XglDpCtx3dGx::updateWinPixRect");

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
    const Xgl_bounds_d3d& vcb = viewGrpItf->getVclipBoundsDc();

    for(int i=0; i<nrect; ++i){
	cliprects[i].xmin = RECTMAX(vcb.xmin+win_x, irect[i].xmin);
	cliprects[i].xmax = RECTMIN(vcb.xmax+1+win_x, irect[i].xmax);
	cliprects[i].ymin = RECTMAX(vcb.ymin+win_y, irect[i].ymin);
	cliprects[i].ymax = RECTMIN(vcb.ymax+1+win_y, irect[i].ymax);
    }

    n_cliprects = nrect;

    GxAddr fbc = hardware->getFbc();

    lineRenderer = NULL; //invalidate line renderer (depends on cliplist)
	
    if(nrect == 1) { //save cliplist if window not obscured
	fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) cliprects->xmin;
	fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) cliprects->xmax - 1;
	fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) cliprects->ymin;
	fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) cliprects->ymax - 1;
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

    //Resize pixrect to match new window, and attach to refDpCtx
    dpDev->getWinPixRect()->reassign(
	hardware->getFbPixRect()->getMemoryAddress(win_x,win_y),
	win_width,
	win_height,
	hardware->getFbPixRect()->getDepth(),
	hardware->getFbPixRect()->getLineBytes());
    
    //only done for 3d
    if(dpDev->myzbuff)
	dpDev->getZbufferPixRect()->reallocate(win_width, win_height, 32);

//TODO: not supported for Mars FCS
//    if(accum_inuse && myabuff) //only update if being used and I own it
//	dpDev->getAbufferPixRect()->reallocate(win_width, win_height, 48);
}


//Load Gx with updated xforms
void XglDpCtx3dGx::updateXform(Xgl_pt_type ptype)
{
    GxAddr tec = hardware->getTec();
    if(viewGrpItf->changedComposite(checkXforms) || //xforms changed
       (ptype & XGL__HOM) != (prevPtType & XGL__HOM)) { //different
	switch(ptype & XGL__HOM) { //homogneous point value
	case XGL__HOM: //homogeneous points used
	    tec[L_TEC_MV_MATRIX] =
		L_MV_SET_AUTOLOAD_EN |
		L_MV_POINT_SIZE_3H | //homogeneous points
		L_MV_SET_I(1) | L_MV_SET_J(3) | //4x4 matrix
		L_MV_SET_DIVIDE_EN | //perpective divide
		CG6_TEC_3D_MC_TO_U ;
	    if(viewGrpItf->getApiVclipPlusW())
		clipmask = GX_CLIP_PLUSW; 
	    else
		clipmask = 0;

	    break;
	case XGL_NHOM: //non-homogeneous points
	    if(viewGrpItf->getParallelProj()) { //parallel projection
		tec[L_TEC_MV_MATRIX] = //parallel proj, non-homo points
		    L_MV_SET_AUTOLOAD_EN |
		    L_MV_POINT_SIZE_3D |
		    L_MV_SET_I(1) | L_MV_SET_J(2) | //4x3 matrix
		    CG6_TEC_3D_MC_TO_U ; //no perspective divide
		clipmask = 0;
	    } else {
		tec[L_TEC_MV_MATRIX] = //perspective projection, non-homo pts
		    L_MV_SET_AUTOLOAD_EN |
		    L_MV_POINT_SIZE_3D | //non-homogeneous points
		    L_MV_SET_I(1) | L_MV_SET_J(3) | //4x4 matrix
		    L_MV_SET_DIVIDE_EN | //perpective divide
		    CG6_TEC_3D_MC_TO_U ;

		if(viewGrpItf->getApiVclipPlusW())
		    clipmask = GX_CLIP_PLUSW; 
		else
		    clipmask = 0;
	    }
	    break;
	}
	//see if xforms need to be reloaded
	if(viewGrpItf->changedMcToDc()) //MC to DC xform changed
	    loadXforms(lineIndex, surfIndex);				     
	
	//is zclipping on?
	if(viewGrpItf->changedVclipActivity()) {			     
	    Xgl_usgn32 clip = 0; //value of Gx clip Register
	    GxAddr tec = hardware->getTec();			             
	    Xgl_clip_planes planes = viewGrpItf->getApiVclipActivity();	     
	    hardware->setZclip(planes, tec_clipcheck); //update TEC clip mask
	    if(planes & (XGL_CLIP_ZMIN | XGL_CLIP_ZMAX)) {
		lineIndex.fld.zclip = TRUE; //view z clipping is on
		surfIndex.fld.zclip = TRUE;
	    } else {							     
		lineIndex.fld.zclip = FALSE; //view z clipping is off
		surfIndex.fld.zclip = FALSE;
	    }								     
	}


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
	    const Xgl_bounds_d3d& vcb = viewGrpItf->getVclipBoundsDc();

	    if(nrect == 1){ //if >1, load all rects each primitive
		Xgl_sgn32 tem, changed=0;
		tem = RECTMAX(vcb.xmin+win_x, irect[0].xmin);
		if(cliprects[0].xmin != tem){
		    cliprects[0].xmin = tem; changed = 1;
		}
		tem = RECTMIN(vcb.xmax+1+win_x, irect[0].xmax);
		if(cliprects[0].xmax != tem){
		    cliprects[0].xmax = tem; changed = 1;
		}
		tem = RECTMAX(vcb.ymin+win_y, irect[0].ymin);
		if(cliprects[0].ymin != tem){
		    cliprects[0].ymin = tem; changed = 1;
		}
		tem = RECTMIN(vcb.ymax+1+win_y, irect[0].ymax);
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


void XglDpCtx3dGx::update3dSurf()
{
    TRACE("XglDpCtx3dGx:update3dSurf");
    Xgl_usgn32 changeBits = udTable.getSurfGeneralGroup();
    if(changeBits & //TODO: cache values for different surface primitives?
       (XGLI_3D_SURF_FACE_CULL_MASK |
	XGLI_3D_SURF_FACE_DISTINGUISH_MASK |
	XGLI_3D_SURF_SILHOUETTE_EDGE_FLAG_MASK |
	XGLI_SURF_TRANSP_METHOD_MASK)) {
	surfIndex.fld.cull = ctx->getSurfFaceCull();
	surfIndex.fld.dist = ctx->getSurfFaceDistinguish();
	surfIndex.fld.transp = ctx->getSurfTranspMethod();
	surfIndex.fld.sil = ctx->getSurfSilhouetteEdgeFlag();

	udTable.clearSurfGeneralGroup(XGLI_3D_SURF_FACE_CULL_MASK |
				      XGLI_3D_SURF_FACE_DISTINGUISH_MASK |
				      XGLI_3D_SURF_SILHOUETTE_EDGE_FLAG_MASK |
				      XGLI_SURF_TRANSP_METHOD_MASK);
    }

    changeBits = udTable.getSurfFrontGroup(); //3d portions of front group
    if(changeBits & XGLI_3D_SURF_ILLUMINATION_MASK) {
	surfIndex.fld.fillum = ctx->getSurfFrontIllumination();
	udTable.clearSurfBackGroup(XGLI_3D_SURF_ILLUMINATION_MASK);
    }

    changeBits = udTable.getSurfBackGroup(); //back group is 3d only
    if(changeBits & 
       (XGLI_SURF_FILL_STYLE_MASK |
	XGLI_SURF_COLOR_SELECTOR_MASK |
	XGLI_3D_SURF_ILLUMINATION_MASK |
	XGLI_SURF_COLOR_MASK)) {
	switch(ctx->getSurfBackColorSelector()) {
	case XGL_SURF_COLOR_CONTEXT:
	    surfIndex.fld.bcolctx = 1;
	    surfIndex.fld.bcolfct = 0;
	    surfIndex.fld.bcoldep = 0;
	    surfIndex.fld.bcolind = 0;
	    break;
	case XGL_SURF_COLOR_FACET:
	    surfIndex.fld.bcolctx = 0;
	    surfIndex.fld.bcolfct = 1;
	    surfIndex.fld.bcoldep = 0;
	    surfIndex.fld.bcolind = 0;
	    break;
	case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
	    surfIndex.fld.bcolctx = 0;
	    surfIndex.fld.bcolfct = 0;
	    surfIndex.fld.bcoldep = 1;
	    surfIndex.fld.bcolind = 0;
	    break;
	case XGL_SURF_COLOR_VERTEX_ILLUM_INDEP:
	    surfIndex.fld.bcolctx = 0;
	    surfIndex.fld.bcolfct = 0;
	    surfIndex.fld.bcoldep = 0;
	    surfIndex.fld.bcolind = 1;
	    break;
	}
	surfIndex.fld.bstyle = ctx->getSurfBackFillStyle();
	surfIndex.fld.billum = ctx->getSurfBackIllumination();
	if(changeBits & XGLI_SURF_COLOR_MASK) { //Update back surface color
	    Xgl_color color = ctx->getSurfBackColor();
	    XglCmap* cmap = dpDev->cMap;
	    cmap->getColorMapper()(cmap,&color,&bcolor,TRUE); //map other cases
	}
	udTable.clearSurfBackGroup(XGLI_SURF_FILL_STYLE_MASK |
				   XGLI_SURF_COLOR_SELECTOR_MASK |
				   XGLI_3D_SURF_ILLUMINATION_MASK |
				   XGLI_SURF_COLOR_MASK);
    }
}


void
XglDpCtx3dGx::handleGeneralChanges(Xgl_usgn32 changeBits)
{
       TRACE("XglDpCtx3dGx::handleGeneralChanges");
	register GxAddr	fbc = hardware->getFbc() ;

	refDpCtx.generalGroupChanged();
	refDpCtx.cmapChanged(); //TODO; shouldn't this be in DpDev?

//	WAIT_FOR_IDLE(fbc) ;

	if( changeBits & XGLI_PLANE_MASK_MASK )
	  hardware->setPlaneMask(ctx->getRealPlaneMask());


	if( changeBits & XGLI_ROP_MASK ) //only used by markers, so lines
	  hardware->setLineRop(ctx->getRop());

	// TODO: threshold color(?), bg color(?), newframe action(?)
	// device(?), deferral mode(?), rendering(?)

	// let li3 clear these
	// udTable.clearGeneralGroup(~0) ;		// clear them all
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
XglDpCtx3dGx::loadXforms(LineRendIndex& lineIndex, SurfRendIndex& surfIndex)
{
    TRACE("XglDpCtx3dGx::loadXforms");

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
	XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_SYSTEM,
		   "gx-9", XGL_TRANS, NULL, NULL);
	break ;
    case XGL_DATA_FLT:
    case XGL_DATA_DBL:
	{
	const Xgli_matrix_f4x4	*mat ;
	register float *ptr ;
	mat = (const Xgli_matrix_f4x4 *) viewT->getMatrixFloat() ;
	ptr = &TEC_FLOAT(tec, L_TEC_DATA00 + CG6_TEC_3D_U_TO_DC) ;
	tec[L_TEC_VDC_MATRIX] = L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_FLT) ;
	*ptr++ = (*mat)[0][0] ;
	*ptr++ = (*mat)[3][0] ;
	*ptr++ = (*mat)[1][1] ;
	*ptr++ = (*mat)[3][1] ;
	*ptr++ = 2.0 * (*mat)[2][2] ;   //CC->DC: 0 < z < 1 -> -1 < z < 1
	*ptr++ = (*mat)[3][2] - (*mat)[2][2];
	break ;
        }
    }

    // Now do it all over again for model transform.

    switch( modelT->getDataType() ) {
    case XGL_DATA_INT:
	XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_SYSTEM,
		   "gx-9", XGL_TRANS, NULL, NULL);
	break ;
    case XGL_DATA_FLT:
    case XGL_DATA_DBL:
	{
	const Xgli_matrix_f4x4	*mat ;
	register float *ptr ;
	mat = (const Xgli_matrix_f4x4 *) modelT->getMatrixFloat() ;
	tec[L_TEC_VDC_MATRIX] =
	    L_VDC_SET_VDC_EN |
	    L_VDC_SET_3D |
	    L_VDC_DATA_TYPE(L_VDC_DATA_TYPE_FLT) |
	    CG6_TEC_3D_U_TO_DC ;
	ptr = &TEC_FLOAT(tec, L_TEC_DATA00 + CG6_TEC_3D_MC_TO_U) ;
	*ptr++ = (*mat)[0][0] ;//a     [x y z w] A E I M
	*ptr++ = (*mat)[1][0] ;//b		 B F J N
	*ptr++ = (*mat)[2][0] ;//c		 C G K O
	*ptr++ = (*mat)[3][0] ;//d		 D H L P

	*ptr++ = (*mat)[0][1] ;//e
	*ptr++ = (*mat)[1][1] ;//f
	*ptr++ = (*mat)[2][1] ;//g
	*ptr++ = (*mat)[3][1] ;//h

	*ptr++ = ((*mat)[0][2] + (*mat)[0][3])/2.0;//i MC->CC; -1<z< 1 -> 0<z<1
	*ptr++ = ((*mat)[1][2] + (*mat)[1][3])/2.0;//j
	*ptr++ = ((*mat)[2][2] + (*mat)[2][3])/2.0;//k
	*ptr++ = ((*mat)[3][2] + (*mat)[3][3])/2.0;//l

	*ptr++ = (*mat)[0][3] ; //m (not always used by TEC)
	*ptr++ = (*mat)[1][3] ; //n
	*ptr++ = (*mat)[2][3] ; //o
	*ptr++ = (*mat)[3][3] ; //p
	break ;
        }
    }
    return 0 ;
}

int
XglDpCtx3dGx::loadMcToCcXforms(void)
{
    TRACE("XglDpCtx3dGx::loadMcToDcXforms3d");
    //TODO: finish
    return 0 ;
}

int
XglDpCtx3dGx::loadCcToDcXforms(void)
{
    TRACE("XglDpCtx3dGx::loadCcToDcXforms3d");
    //TODO: finish
    return 0 ;
}


void XglDpCtx3dGx::findLineRenderer(Xgl_usgn32 nrect)
{
    TRACE("XglDpCtx3dGx::findLineRenderer");

    if(lineIndex.index & linePuntMask) {
        lineRenderer = (Renderer3d_new)XglDpCtxGx::li1MplinePunt;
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

    if(clipmask){
	if (line_type & XGLI_GX_LINE_HOM) {
	    if (line_type & XGLI_GX_LINE_VANI) {
		lineRenderer = (one_clip_rect) ?
			    XglDpCtx3dGx::li1MplineHomVanillaCmask :
			    XglDpCtx3dGx::li1MplineHomVanillaClipCmask;
	    }
	    if (line_type & XGLI_GX_LINE_VERT) {
		if (line_type & XGLI_GX_LINE_PATT) {
		    lineRenderer = (one_clip_rect) ?
			    XglDpCtx3dGx::li1MplineHomVertexPatternCmask :
			    XglDpCtx3dGx::li1MplineHomVertexPatternClipCmask;
		} else {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineHomVertexCmask :
				XglDpCtx3dGx::li1MplineHomVertexClipCmask;
		}
	    } else if (line_type & XGLI_GX_LINE_PATT) {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineHomPatternCmask :
				XglDpCtx3dGx::li1MplineHomPatternClipCmask;
	    }
	} else {
	    if (line_type & XGLI_GX_LINE_VANI) {
		lineRenderer = (one_clip_rect) ?
			    XglDpCtx3dGx::li1MplineVanillaCmask :
			    XglDpCtx3dGx::li1MplineVanillaClipCmask;
	    }
	    if (line_type & XGLI_GX_LINE_VERT) {
		if (line_type & XGLI_GX_LINE_PATT) {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineVertexPatternCmask :
				XglDpCtx3dGx::li1MplineVertexPatternClipCmask;
		} else {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineVertexCmask :
				XglDpCtx3dGx::li1MplineVertexClipCmask;
		}
	    } else if (line_type & XGLI_GX_LINE_PATT) {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplinePatternCmask :
				XglDpCtx3dGx::li1MplinePatternClipCmask;
	    }
	}

    } else {
	//no clip mask

	if (line_type == XGLI_GX_LINE_FBC) {
	    lineRenderer = (one_clip_rect) ?
			XglDpCtx3dGx::li1MplineFbc :
			XglDpCtx3dGx::li1MplineFbcClip;
	    return;
	}

	if (line_type & XGLI_GX_LINE_HOM) {
	    if (line_type & XGLI_GX_LINE_VANI) {
		lineRenderer = (one_clip_rect) ?
			    XglDpCtx3dGx::li1MplineHomVanilla :
			    XglDpCtx3dGx::li1MplineHomVanillaClip;
	    }
	    if (line_type & XGLI_GX_LINE_VERT) {
		if (line_type & XGLI_GX_LINE_PATT) {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineHomVertexPattern :
				XglDpCtx3dGx::li1MplineHomVertexPatternClip;
		} else {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineHomVertex :
				XglDpCtx3dGx::li1MplineHomVertexClip;
		}
	    } else if (line_type & XGLI_GX_LINE_PATT) {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineHomPattern :
				XglDpCtx3dGx::li1MplineHomPatternClip;
	    }
	} else {
	    if (line_type & XGLI_GX_LINE_VANI) {
		lineRenderer = (one_clip_rect) ?
			    XglDpCtx3dGx::li1MplineVanilla :
			    XglDpCtx3dGx::li1MplineVanillaClip;
	    }
	    if (line_type & XGLI_GX_LINE_VERT) {
		if (line_type & XGLI_GX_LINE_PATT) {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineVertexPattern :
				XglDpCtx3dGx::li1MplineVertexPatternClip;
		} else {
		    lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplineVertex :
				XglDpCtx3dGx::li1MplineVertexClip;
		}
	    } else if (line_type & XGLI_GX_LINE_PATT) {
		lineRenderer = (one_clip_rect) ?
				XglDpCtx3dGx::li1MplinePattern :
				XglDpCtx3dGx::li1MplinePatternClip;
	    }
	}
    }
}

