/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)DpCtxGx.cc	1.23	92/10/27 SMI"	/* SOURCE	*/

#include "xgli/Cmap.h" //for getColorMapper()
#include "xgli/StrokeGroup.h"
#include "xgli/UpdateTable.h"
#include "xgli/SysState.h"
#include "xgli/Marker.h"
#include "DpMgrGx.h" //for GxAddr
#include "DpCtxGx.h"
#include "DpDevGx.h"
#include "GxRegs.h"
#include "GxMac.h"


XglDpCtxGx::XglDpCtxGx(XglDpDevGx* dev, XglContext* context) 
           : pgonCacheLen(128)
{
    TRACE("XglDpCtx3dGx::XglDpCtx3dGx");

    gctx = context; //save pointer to context (cast from 2d or 3d ctx)
    hardware = dev->hardware;
    dpDev = dev;
    sysSt = context->getSysState();

    mspCache = new Xgli_polygon_class[pgonCacheLen]; //initialize pgon cache
    mspCacheSize = pgonCacheLen;

    prevPtType = (Xgl_pt_type) -1; //start with an invalid value

    //Initialize software override info

    linePtList.bbox = NULL;
    linePtList.num_pts = 2;
    linePtList.num_data_values = 0; //don't handle datamapping
    linePdata.setApiData(1,NULL,NULL,NULL,&linePtList,NULL);

    pgonPtList.bbox = NULL;
    pgonPtList.num_pts = 0;
    pgonPtList.num_data_values = 0; //don't handle datamapping
    pgonFctList.num_facets = 1; //only send 1 msp to s/w override
    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,&pgonFctList);

    l2tlPtList.orig_num_points = l2tlPtList.current_num_points = 3;
    l2tlPtList.bbox = NULL;
    l2tlPtList.num_data_vals = 0;
    l2tlPtList.pt_type = XGL_PT_F3D;
    l2tlPtList.geom_ptr.step_size = sizeof(Xgl_pt_f3d);
    l2tlPtList.color_ptr.base_ptr = l2tlPtList.color_ptr.current_ptr = NULL;
    l2tlPtList.alt_color_ptr.base_ptr = 
	l2tlPtList.alt_color_ptr.current_ptr = NULL;
    l2tlPtList.edge_color_ptr.base_ptr = 
	l2tlPtList.edge_color_ptr.current_ptr = NULL;
    l2tlPtList.normal_ptr.base_ptr = l2tlPtList.normal_ptr.current_ptr = NULL;
    l2tlPtList.flag_ptr.base_ptr = l2tlPtList.flag_ptr.current_ptr = NULL;
    l2tlPtList.data_ptr.base_ptr = l2tlPtList.data_ptr.current_ptr = NULL;

    l2tlFctList.facet_type = XGL_FACET_NONE;

    rendermode = XGL_RENDER_DISPLAY_BUFFER; //reasonable default

    //Initialize line orientation caching
    line_orientation = -1;

    //Initialize color caching

    fcolor = 0;
    lcolor = 0;
    acolor = 0;

    fillPatPos.x = 0; //reasonable starting values
    fillPatPos.y = 0;

    //get an initial clip rectangle
    //this will get freed and replaced before we render anything.
    cliprects = new Xgl_irect[1]; 
    n_cliprects = 1;


    //Line mask values

    //if != 0, call vanilla line renderer
    lvan.index = 0;
    lvan.fld.nident = TRUE; //not the identity xform
    lvan.fld.zclip = TRUE; //zclipping is on

    //if != 0, call homogeneous line renderer
    lhom.index = 0;
    lhom.fld.pthom = TRUE; //homogeneous coordinates

    //if ==, call vertex line renderer
    lvtx1.index = 0;
    lvtx1.fld.color = XGL_LINE_COLOR_VERTEX; //vertex color set
    lvtx1.fld.ptcol = TRUE; //and there are vertex colors available

    //if != 0, call vertex line renderer
    lvtx2.index = 0;
    lvtx2.fld.ptflg = TRUE; //if there are vertex flags set

    //if != 0, call pattern line renderer
    lpat.index = 0;
    lpat.fld.style = (Xgl_line_style)0x3;

    //if != 0, call punt to software (2d)
    lpunt2d.index = 0;
    lpunt2d.fld.linterp = TRUE; //interpolated colors
    lpunt2d.fld.wide = TRUE; //wide line
    lpunt2d.fld.blend = (Xgl_blend_eq)0x3; //not default blend equation
    lpunt2d.fld.wdfilt = TRUE; //wide filter set
    lpunt2d.fld.pick = TRUE; //picking set

    //if != 0, call punt to software (3d)
    lpunt3d.index = 0;
    lpunt3d.fld.linterp = TRUE; //interpolated colors
    lpunt3d.fld.wide = TRUE; //wide line
    lpunt3d.fld.blend = (Xgl_blend_eq)0x3; //not default blend equation
    lpunt3d.fld.wdfilt = TRUE; //wide filter set
    lpunt3d.fld.hlhsr = XGL_HLHSR_Z_BUFFER; //z buffering on
    lpunt3d.fld.depth = (Xgl_depth_cue_mode)0x3; //depth cueing on
    lpunt3d.fld.pick = TRUE; //picking set

    //Surface mask values

    //if != 0, call vanilla surface renderer
    svan.index.top = 0;
    svan.index.bot = 0;
    svan.fld.nident = TRUE; //not the identity xform
    svan.fld.zclip = TRUE; //zclipping is on

    //if != 0, call homoegeneous surface renderer
    shom.index.top = 0;
    shom.index.bot = 0;
    shom.fld.pthom = TRUE; //homogeneous coordinates

    //if != 0, use facet renderer 
    sfct1.index.top = 0;
    sfct1.index.bot = 0;
    sfct1.fld.fcolfct = TRUE; //if front face is facet shaded...

    //if ==, use facet renderer (both bits must be set)
    sfct2.index.top = 0;
    sfct2.index.bot = 0;
    sfct2.fld.fcoldep = TRUE; //if front face is illum dep
    sfct2.fld.fctcol = TRUE; //and there are facet colors available
    
    //if != 0, use edge renderer
    sedge.index.top = 0;
    sedge.index.bot = 0;
    sedge.fld.edges = TRUE; //edge flag is on

    //if != 0, call punt to software renderer
    spunt2d.index.top = 0;
    spunt2d.index.bot = 0;
    spunt2d.fld.fstyle = (Xgl_surf_fill_style)0x7; //not solid fill
    spunt2d.fld.pick = TRUE; //picking on

    //if != 0, call face distinguishing renderer
    sface1.index.top = 0;
    sface1.index.bot = 0;
    sface1.fld.dist = TRUE; //face distinguishing on
    sface1.fld.cull = (Xgl_surf_cull_mode)0x3; //either face is culled
    sface1.fld.fcolfct = TRUE; //facet shading is on
    sface1.fld.fillum = (Xgl_surf_illumination)0x7; //any front face illum

    //if ==, call face distinguishing renderer (all bits must be set)
    sface2.index.top = 0;
    sface2.index.bot = 0;
    sface2.fld.fcoldep = TRUE; //front face is illum dependent
    sface2.fld.fctcol = TRUE; //facet colors available

    //if !=0, call shading renderer
    sshade.index.top = 0;
    sshade.index.bot = 0;
    sshade.fld.fillum = (Xgl_surf_illumination)0x7; //any front face illum
    sshade.fld.billum = (Xgl_surf_illumination)0x7; //any back face illum

    //if != 0, punt (interpolated color)
    spunt13d.index.top = 0;
    spunt13d.index.bot = 0;
    spunt13d.fld.fcolind = TRUE; //vertex independant color
    spunt13d.fld.fstyle = (Xgl_surf_fill_style)0x7; //non-solid fill style
    spunt13d.fld.fillum = (Xgl_surf_illumination)0x1;//color-interp,per vertex
    spunt13d.fld.bcolind = TRUE; //vertex independant color
    spunt13d.fld.bstyle = (Xgl_surf_fill_style)0x7; //non-solid fill style
    spunt13d.fld.billum = (Xgl_surf_illumination)0x1;//color-interp,per vertex
    spunt13d.fld.sil = TRUE; //sillouette edges on
    spunt13d.fld.transp = (Xgl_transp_method)0x3; //transparency on
    spunt13d.fld.hlhsr = TRUE; //zbuffering on
    spunt13d.fld.depth = (Xgl_depth_cue_mode)0x3; //depth cueing on
    spunt13d.fld.pick = TRUE; //picking on

    //if != 0, punt (highlight shading)
    spunt23d.index.top = 0;
    spunt23d.index.bot = 0;
    spunt23d.fld.fcolind = TRUE; //vertex independant color
    spunt23d.fld.fstyle = (Xgl_surf_fill_style)0x7; //non-solid fill style
    spunt23d.fld.fillum = XGL_ILLUM_HIGHLIGHT; //highlight shading
    spunt23d.fld.bcolind = TRUE; //vertex independant color
    spunt23d.fld.bstyle = (Xgl_surf_fill_style)0x7; //non-solid fill style
    spunt23d.fld.billum = XGL_ILLUM_HIGHLIGHT; //highlight shading
    spunt23d.fld.sil = TRUE; //sillouette edges on
    spunt23d.fld.transp = (Xgl_transp_method)0x3; //transparency on
    spunt23d.fld.hlhsr = TRUE; //zbuffering on
    spunt23d.fld.depth = (Xgl_depth_cue_mode)0x3; //depth cueing on
    spunt23d.fld.pick = TRUE; //picking on


    //TriList (Li2) mask values.  Currently only very simple stuff
    tl2van.index.top = 0;
    tl2van.index.bot = 0;
    tl2van.fld.dist = TRUE; //face distinguishing on
    tl2van.fld.cull = (Xgl_surf_cull_mode)0x3; //either face is culled
    tl2van.fld.fcolind = TRUE; //vertex independant color
    tl2van.fld.fcoldep = TRUE; //vertex independant color
    tl2van.fld.fcolfct = TRUE; //if front face is facet shaded...

    tl2van.fld.fstyle = (Xgl_surf_fill_style)0x7; //not solid fill
    tl2van.fld.fillum = (Xgl_surf_illumination)0x7; //any front face illum

    tl2van.fld.sil = TRUE; //sillouette edges on
    tl2van.fld.transp = (Xgl_transp_method)0x3; //transparency on
    tl2van.fld.hlhsr = TRUE; //zbuffering on
    tl2van.fld.depth = (Xgl_depth_cue_mode)0x3; //depth cueing on
    tl2van.fld.fctcol = TRUE; //and there are facet colors available

    tl2van.fld.pthom = TRUE;	//homogeneous points
    tl2van.fld.edges = TRUE; //edge flag is on
    tl2van.fld.pick = TRUE; //picking on
}


XglDpCtxGx::~XglDpCtxGx()
{
    TRACE("XglDpCtxGx::~XglDpCtxGx");

    XGLI_DELETE_ARRAY(mspCache); //delete msp classification array

    XGLI_DELETE_ARRAY(cliprects);

}


//Code common to both 2d and 3d DpCtx*dGx subclasses

void
XglDpCtxGx::updateMark(XglUpdateTable& udTable,
		       MarkRendIndex& markIndex)
{
    TRACE("XglDpCtxGx::updateMark");
    Xgl_usgn32 changeBits = udTable.getMarkerGroup();
    if(changeBits &
       (XGLI_MARKER_AA_BLEND_EQ_MASK | //check for antialiasing
	XGLI_MARKER_AA_FILTER_WIDTH_MASK |
	XGLI_MARKER_AA_FILTER_SHAPE_MASK |
	XGLI_MARKER_COLOR_SELECTOR_MASK |
	XGLI_MARKER_COLOR_MASK |
	XGLI_MARKER_MASK |
	XGLI_MARKER_SCALE_FACTOR_MASK)) {

	canRenderMarker = TRUE ;
	if( markIndex.fld.hlhsr != XGL_HLHSR_NONE )
	  canRenderMarker = FALSE ;
	if(gctx->getMarkerScaleFactor() > 1.0) //wide markers
	    markIndex.fld.wide = TRUE;
	else
	    markIndex.fld.wide = FALSE;

	if( changeBits &
	    (XGLI_MARKER_AA_BLEND_EQ_MASK |
	     XGLI_MARKER_AA_FILTER_WIDTH_MASK |
	     XGLI_MARKER_AA_FILTER_SHAPE_MASK ) )
	{
	  markIndex.fld.blend = gctx->getMarkerAaBlendEq();
	  if(gctx->getMarkerAaFilterWidth() > 1.0) /*antialiasing on*/
	      markIndex.fld.wdfilt = TRUE;
	  else
	      markIndex.fld.wdfilt = FALSE;
	  if( gctx->getMarkerAaFilterWidth() > 1.0  ||
	      gctx->getMarkerAaBlendEq() != XGL_BLEND_NONE )
	    canRenderMarker = FALSE ;
	}

	if(changeBits & XGLI_MARKER_COLOR_MASK) { //only do if needed
	    Xgl_color color = gctx->getMarkerColor();
	    XglCmap* cmap = dpDev->cMap;
	    cmap->getColorMapper()(cmap,&color,&mcolor,TRUE);
	}

	if( changeBits & (XGLI_MARKER_SCALE_FACTOR_MASK|XGLI_MARKER_MASK) )
	{
	  XglMarker*	marker = gctx->getMarker() ;
	  if( marker != (XglMarker *)xgl_marker_dot ) {
	    float	scale = gctx->getMarkerScaleFactor() ;
	    const XglPrimData	*description = marker->getActualDescription() ;
	    const Xgli_api_data	*api_data = description->getConstApiData() ;
	    const Xgli_api_point_data *points = &api_data->point_data ;

	    // First, delete previous cached information.

	    if( cachedMarker.pt_lists != NULL ) {
	      if( cachedMarker.pt_lists[0].pts.i2d != NULL )
		delete cachedMarker.pt_lists[0].pts.i2d ;
	      delete cachedMarker.pt_lists ;
	      cachedMarker.num_pt_lists = 0 ;
	    }

	    cachedMarker.num_pt_lists = points->num_pt_lists ;

	    if( cachedMarker.num_pt_lists > 0 ) {
	      cachedMarker.pt_lists =
			new Xgl_pt_list[cachedMarker.num_pt_lists] ;
	      XGLI_ASSERT( cachedMarker.pt_lists != NULL ) ;	// TODO: handle
	      cachedMarker.pt_lists[0].pts.i2d =
			new Xgl_pt_i2d[points->total_pts] ;
	      XGLI_ASSERT( cachedMarker.pt_lists[0].pts.i2d != NULL ); //TODO

	      // clone the points.  TODO: optimize?

	      Xgl_pt_list	*pl = points->pt_lists ;
	      Xgl_pt_i2d	*optr = cachedMarker.pt_lists[0].pts.i2d ;
	      Xgl_pt_i2d	p0, p1 ;
	      Xgl_usgn32	step = points->pt_size ;

	      p0.x = 0 ;
	      p0.y = 0 ;

	      // TODO: handle other point types.
	      XGLI_ASSERT(points->pt_type == XGL_PT_F2D) ;
	      XGLI_ASSERT(pl->pt_type == XGL_PT_F2D) ;

	      for(int i=0; i<cachedMarker.num_pt_lists; ++i)
	      {
		cachedMarker.pt_lists[i].pt_type = XGL_PT_I2D ;
		cachedMarker.pt_lists[i].num_pts = pl->num_pts ; ;
		cachedMarker.pt_lists[i].pts.i2d = optr ;

		Xgl_pt_f2d		*sp ;

		sp = (Xgl_pt_f2d*) ((char *)pl->pts.f2d + points->geom_offset) ;

		for(int j=0; j<cachedMarker.pt_lists[i].num_pts; ++j)
		{
		  p1.x = sp->x * scale ; 	// TODO: round?  It's more
		  p1.y = sp->y * scale ;	// complicated than adding
		  optr->x = p1.x - p0.x ;	// .5
		  optr->y = p1.y - p0.y ;
		  p0 = p1 ;
		  ++optr ;
		  XGLI_INCR(sp,Xgl_pt_f2d *,step);
		}
		++pl ;
	      }
	    }
	  }
	}	/* end of marker changes */

	udTable.clearMarkerGroup(XGLI_MARKER_AA_BLEND_EQ_MASK |
				 XGLI_MARKER_AA_FILTER_WIDTH_MASK |
				 XGLI_MARKER_AA_FILTER_SHAPE_MASK |
				 XGLI_MARKER_COLOR_SELECTOR_MASK |
				 XGLI_MARKER_COLOR_MASK |
				 XGLI_MARKER_MASK |
				 XGLI_MARKER_SCALE_FACTOR_MASK);
    }
}

void 
XglDpCtxGx::updateLine(const XglStrokeGroup* curStroke, 
		       XglUpdateTable& udTable,
		       LineRendIndex& lineIndex)
{
    TRACE("XglDpCtxGx::updateLine");

    hardware->setLineRop(gctx->getRop());

    Xgl_usgn32 changeBits = udTable.getLineGroup();
    if(changeBits &
       (XGLI_LINE_AA_BLEND_EQ_MASK | /*check for antialiasing*/
	XGLI_LINE_AA_FILTER_WIDTH_MASK | 
	XGLI_LINE_COLOR_SELECTOR_MASK |  /*color, plane mask, rop, set*/
	XGLI_LINE_STYLE_MASK |	     /*other attributes are ignored*/
	XGLI_LINE_WIDTH_SCALE_FACTOR_MASK |
	XGLI_LINE_PATTERN_MASK |
	XGLI_LINE_COLOR_MASK |
	XGLI_LINE_ALT_COLOR_MASK)) {

	if(changeBits & XGLI_LINE_PATTERN_MASK) 
	    updateLinePattern();

	lineIndex.fld.style = curStroke->getStyle();
	if(!linePatLength)  /*NULL line pattern == solid line*/
	    lineIndex.fld.style = XGL_LINE_SOLID;

	if(curStroke->getWidthScaleFactor() > 1.0) /*wide line*/
	    lineIndex.fld.wide = TRUE; /*wide line*/
	else
	    lineIndex.fld.wide = FALSE;

	lineIndex.fld.color = curStroke->getColorSelector();
	lineIndex.fld.blend = curStroke->getAaBlendEq();
	if(curStroke->getAaFilterWidth() > 1.0) /*antialiasing on*/
	    lineIndex.fld.wdfilt = TRUE;
	else
	    lineIndex.fld.wdfilt = FALSE;

	if(changeBits & XGLI_LINE_COLOR_MASK) { /*only do if needed*/
	    Xgl_color color = curStroke->getColor();
	    XglCmap* cmap = dpDev->cMap;
	    cmap->getColorMapper()(cmap,&color,&lcolor,TRUE);
	}

	if(changeBits & XGLI_LINE_ALT_COLOR_MASK) { /*only do if needed*/
	    Xgl_color color = curStroke->getAltColor();
	    XglCmap* cmap = dpDev->cMap;
	    cmap->getColorMapper()(cmap,&color,&acolor,TRUE);
	}

	udTable.clearLineGroup(XGLI_LINE_AA_BLEND_EQ_MASK |
			       XGLI_LINE_AA_FILTER_WIDTH_MASK |
			       XGLI_LINE_COLOR_SELECTOR_MASK |
			       XGLI_LINE_STYLE_MASK |
			       XGLI_LINE_WIDTH_SCALE_FACTOR_MASK |
			       XGLI_LINE_PATTERN_MASK |
			       XGLI_LINE_ALT_COLOR_MASK |
			       XGLI_LINE_COLOR_MASK);
    }
}

void XglDpCtxGx::updateGeneral(XglUpdateTable& udTable, XglRefDpCtx& refDpCtx)
{
    TRACE("XglDpCtxGx::updateGeneral");
    
    Xgl_usgn32 changeBits = udTable.getGeneralGroup();
    
    if(changeBits & XGLI_PLANE_MASK_MASK) {
	hardware->setPlaneMask(gctx->getRealPlaneMask());
    }
    
    if(changeBits & XGLI_RENDER_BUFFER_MASK) {
	rendermode = gctx->getRenderBuffer(); //where to render in device
	hardware->setRenderMode(rendermode, dpDev);
    }
    
    
    if(changeBits) { //keep  Li3 up-to-date
	refDpCtx.generalGroupChanged();
    }
    
    if(changeBits & XGLI_DEVICE_MASK) {//pixel, resize, colormapping changed
	refDpCtx.cmapChanged(); //in case we render with RefDpCtx
	//update cached colors, they could be invalid
	//currently not used, and therefore not updated (change code here
	//when you start to use one): bcolor
	void (*mapper)(Xgl_cmap, Xgl_color*, Xgl_usgn32*, Xgl_boolean);
	XglCmap* cmap = dpDev->cMap; //get current colormap
	mapper = cmap->getColorMapper();

	//update fcolor (2d/3d front surface color)
	mapper(cmap, &(Xgl_color&)gctx->getSurfFrontColor(), &fcolor, TRUE);

	//update lcolor (line color)
	mapper(cmap, &(Xgl_color&)gctx->getLineColor(), &lcolor, TRUE);

	//update acolor (alternate line color, for patterned lines)
	mapper(cmap, &(Xgl_color&)gctx->getLineAltColor(), &acolor, TRUE);
    }
    
    udTable.clearGeneralGroup(XGLI_PLANE_MASK_MASK | 
			      XGLI_DEVICE_MASK |
			      XGLI_RENDER_BUFFER_MASK);
}

void 
XglDpCtxGx::updateSurf(XglUpdateTable& udTable, 
		       SurfRendIndex& surfIndex)
{
    TRACE("XglDpCtxGx::updateSurf");
    //Update 2d/3d general group info

    hardware->setSurfRop(gctx->getRop());

    Xgl_usgn32 changeBits = udTable.getSurfGeneralGroup();
    if(changeBits & XGLI_SURF_EDGE_FLAG_MASK) {
	surfIndex.fld.edges = gctx->getSurfEdgeFlag();
	udTable.clearSurfGeneralGroup(XGLI_SURF_EDGE_FLAG_MASK);
    }
    if(changeBits & XGLI_SURF_FPAT_POSITION_MASK) {
	const Xgl_pt_i2d ppos = gctx->getSurfFrontFpatPosition();
	fillPatPos.x = ppos.x;
	fillPatPos.y = ppos.y;
    }

    //Update 2d/3d Front surface group info
    changeBits = udTable.getSurfFrontGroup();
    if (changeBits &
	(XGLI_SURF_FILL_STYLE_MASK |
	 XGLI_SURF_COLOR_SELECTOR_MASK |
	 XGLI_SURF_COLOR_MASK)) {
	switch(gctx->getSurfFrontColorSelector()) {
	case XGL_SURF_COLOR_CONTEXT:
	    surfIndex.fld.fcolctx = 1;
	    surfIndex.fld.fcolfct = 0;
	    surfIndex.fld.fcoldep = 0; //unused in 2d
	    surfIndex.fld.fcolind = 0; //unused in 2d
	    break;
	case XGL_SURF_COLOR_FACET:
	    surfIndex.fld.fcolctx = 0;
	    surfIndex.fld.fcolfct = 1;
	    surfIndex.fld.fcoldep = 0; //unused in 2d
	    surfIndex.fld.fcolind = 0; //unused in 2d
	    break;
	case XGL_SURF_COLOR_VERTEX_ILLUM_DEP: //never happens for 2d
	    surfIndex.fld.fcolctx = 0;
	    surfIndex.fld.fcolfct = 0;
	    surfIndex.fld.fcoldep = 1; //unused in 2d
	    surfIndex.fld.fcolind = 0; //unused in 2d
	    break;
	case XGL_SURF_COLOR_VERTEX_ILLUM_INDEP: //never happens for 2d
	    surfIndex.fld.fcolctx = 0;
	    surfIndex.fld.fcolfct = 0;
	    surfIndex.fld.fcoldep = 0; //unused in 2d
	    surfIndex.fld.fcolind = 1; //unused in 2d
	    break;
	}
	surfIndex.fld.fstyle = gctx->getSurfFrontFillStyle();
	if(changeBits & XGLI_SURF_COLOR_MASK) { //Update front surf color
	    Xgl_color color = gctx->getSurfFrontColor();
	    XglCmap* cmap = dpDev->cMap;
	    cmap->getColorMapper()(cmap,&color,&fcolor,TRUE);
	}
	udTable.clearSurfFrontGroup(XGLI_SURF_FILL_STYLE_MASK |
				    XGLI_SURF_FPAT_POSITION_MASK |
				    XGLI_SURF_COLOR_SELECTOR_MASK |
				    XGLI_SURF_COLOR_MASK);
    }
}


//Set up pattern register to draw patterned lines
void XglDpCtxGx::setLinePattern(Xgl_sgn32& poffset)
{
    TRACE("XglDpCtxGx::setLinePattern");

    register GxAddr		fbc = hardware->getFbc() ;

    /* Tables for patterns for quadrants 1 and 3 */
    static Xgl_usgn32 quad1[] = {0x0, 0xffff, 0xffff0000, 0xffffffff};
    static Xgl_usgn32 quad3[] = {0x0, 0xffff0000, 0xffff, 0xffffffff};

    // get register index; to figure out what regs to read from FBC
    Xgl_usgn32 ix = (fbc[L_FBC_MISC] & 0x30) >> 4;

    //get line endpoint coords from FBC; line from (x1,y1) to (x2,y2)
    Xgl_usgn32	x1, y1;
    Xgl_usgn32  x2, y2;
    switch (ix) {
	case 0:
	    x1 = fbc[L_FBC_X2]; y1 = fbc[L_FBC_Y2];
	    x2 = fbc[L_FBC_X3]; y2 = fbc[L_FBC_Y3];
	    break;
	case 1:
	    x1 = fbc[L_FBC_X3]; y1 = fbc[L_FBC_Y3];
	    x2 = fbc[L_FBC_X0]; y2 = fbc[L_FBC_Y0];
	    break;
	case 2:
	    x1 = fbc[L_FBC_X0]; y1 = fbc[L_FBC_Y0];
	    x2 = fbc[L_FBC_X1]; y2 = fbc[L_FBC_Y1];
	    break;
	case 3:
	    x1 = fbc[L_FBC_X1]; y1 = fbc[L_FBC_Y1];
	    x2 = fbc[L_FBC_X2]; y2 = fbc[L_FBC_Y2];
	    break;
    }
    Xgl_sgn32  dx = x2-x1;
    Xgl_sgn32  dy = y2-y1;
    Xgl_usgn32 patt_align;
    Xgl_sgn32  new_orientation = ((dx >= dy) << 1) | (dx >= - dy);

    // poffset is updated in each case below; add number of pixels in
    // line to poffset. since line endpoint is drawn twice, line length
    // has been reduced by 1 in the code above
    //
    // Does the above comment make any sense?  Seems like a hold-over to me.

    if (new_orientation == line_orientation) {

	// load alignment only (put off waitforidle() for as long as possible)
	switch (new_orientation) {
	    case 3:	// (dx>=dy, dx>=-dy)
		patt_align = ((poffset - x1) & 15) << 16;
		poffset += dx;
		break;
	    case 2:	// (dx>=dy, dx<-dy)
		patt_align = (15 - y1 - poffset) & 15;
		poffset -= dy;
		break;
	    case 1:	// (dx<dy, dx>=-dy)
		patt_align = (poffset - y1) & 15;
		poffset += dy;
		break;
	    case 0:	// (dx<dy, dx<-dy)
		patt_align = ((15 - x1 - poffset) & 15) << 16;
		poffset -= dx;
		break;
	}
	hardware->waitforidle(); //FBC must be idle before writing pattern regs
	fbc[L_FBC_PATTALIGN] = patt_align;

    } else {
	line_orientation = new_orientation;

	// find quadrant and load pattern and set up pattern alignment

	Xgl_usgn32	fpat = lineBitPattern;
	Xgl_usgn32	*pquad; //pointer to quad patterns 1 or 3
		
	// load pattern and alignment (put off waitforidle() for ALAP)
	switch (new_orientation) {
	    case 3:	// (dx>=dy, dx>=-dy)
		fpat = (fpat << 16) | fpat;
		patt_align = ((poffset - x1) & 15) << 16;
		poffset += dx;

		hardware->waitforidle(); //FBC must be idle before writing regs
		fbc[L_FBC_PATTALIGN] = patt_align;
		fbc[L_FBC_PATTERN0] = fpat;
		fbc[L_FBC_PATTERN1] = fpat;
		fbc[L_FBC_PATTERN2] = fpat;
		fbc[L_FBC_PATTERN3] = fpat;
		fbc[L_FBC_PATTERN4] = fpat;
		fbc[L_FBC_PATTERN5] = fpat;
		fbc[L_FBC_PATTERN6] = fpat;
		fbc[L_FBC_PATTERN7] = fpat;
		break;

	    case 2:	// (dx>=dy, dx<-dy)
		pquad = quad3;
		patt_align = (15 - y1 - poffset) & 15;
		poffset -= dy;

		hardware->waitforidle(); //FBC must be idle before writing regs
		fbc[L_FBC_PATTALIGN] = patt_align;
		fbc[L_FBC_PATTERN0] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN1] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN2] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN3] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN4] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN5] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN6] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN7] = pquad[fpat & 3];
		break;

	    case 1:	// (dx<dy, dx>=-dy)
		pquad = quad1;
		patt_align = (poffset - y1) & 15;
		poffset += dy;

		hardware->waitforidle(); //FBC must be idle before writing regs
		fbc[L_FBC_PATTALIGN] = patt_align;
		fbc[L_FBC_PATTERN7] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN6] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN5] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN4] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN3] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN2] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN1] = pquad[fpat & 3];
		fpat >>= 2;
		fbc[L_FBC_PATTERN0] = pquad[fpat & 3];
		break;

	    case 0:	// (dx<dy, dx<-dy)
		// reverse bits in fpat
		fpat = lineBitPattern_reverse;
		fpat = (fpat << 16) | fpat;
		patt_align = ((15 - x1 - poffset) & 15) << 16;
		poffset -= dx;

		hardware->waitforidle(); //FBC must be idle before writing regs
		fbc[L_FBC_PATTALIGN] = patt_align;
		fbc[L_FBC_PATTERN0] = fpat;
		fbc[L_FBC_PATTERN1] = fpat;
		fbc[L_FBC_PATTERN2] = fpat;
		fbc[L_FBC_PATTERN3] = fpat;
		fbc[L_FBC_PATTERN4] = fpat;
		fbc[L_FBC_PATTERN5] = fpat;
		fbc[L_FBC_PATTERN6] = fpat;
		fbc[L_FBC_PATTERN7] = fpat;
		break;
	}
    }
}

//Convert line pattern to Gx usable form and cache
void XglDpCtxGx::updateLinePattern()
{
    TRACE("XglDpCtxGx::updateLinePattern");

    linePattern = gctx->getLinePattern();
    if(linePattern == NULL) { //NULL line pattern means solid line
	linePatLength = 0; //solid line
	return;
    }

    linePatLength = (Xgl_sgn32)(linePattern->getLength() + .5);
    
    int bits = 0;
    int bit = 1;
    int t;

    // convert a series of lengths to a series of 1's and 0's

    if((linePatLength != 16) && 
       (linePatLength != 8) &&
       (linePatLength != 4) &&
       (linePatLength != 2) &&
       (linePatLength != 1)) { //can't be done by Gx
	linePatLength = -1; //punt if -1
	return;
    }

    int len = 0;
    const float* patArray = linePattern->getActualData();
    for (int i = 0; i < linePattern->getActualDataSize();i++) {
	t = (int)(*patArray++ + .5);
	len += t;
	if (bit)
	    bits = (bits << t) | (~(-1 << t));
	else
	    bits = bits << t;
	bit = !bit;
    }

    // replicate to fill out 16 bits
    i = 16 / len;
    while (--i > 0)
	bits = (bits << len) | bits;
    
    lineBitPattern = (Xgl_usgn32)bits;

    // pre-compute (dx<dy, dx<-dy) line pattern 
    t = (int)lineBitPattern;
    t = ((t & 0xaaaa) >> 1) | ((t & 0x5555) << 1);
    t = ((t & 0xcccc) >> 2) | ((t & 0x3333) << 2);
    t = ((t & 0xf0f0) >> 4) | ((t & 0x0f0f) << 4);
    t = ((t & 0xff00) >> 8) | ((t & 0x00ff) << 8);
    lineBitPattern_reverse = t; 
}

// This renderer assumes:
// Can't be done by Gx, punt to software

int XglDpCtxGx::li1MplinePunt(Xgli_api_data* )
{
   TRACE("XglDpCtxGx::li1MplinePunt");
   //Give up, punt to software
   return(0);
}

// This renderer assumes:
// An illegal attribute value was detected

int XglDpCtxGx::li1MplineError(Xgli_api_data* )
{
   TRACE("XglDpCtxGx::li1MplineError");
   //TODO: signal non-recoverable
   XGLI_DI_ERROR(sysSt, "di-167", XGL_3D_CTX, NULL, NULL);
   return 1; //Give up, return without doing anything
}

//Can't do at this level in hardware, call s/w pipeline
int XglDpCtxGx::li1MspPunt(Xgli_api_data*)
{
    TRACE("XglDpCtxGx::li1MspPunt");
    return 0; //punt to software
}

//Can't do at this level in hardware, call s/w pipeline
int XglDpCtxGx::li1MspError(Xgli_api_data*)
{
    TRACE("XglDpCtxGx::li1MspError"); //TODO: signal non-recoverable
    XGLI_DI_ERROR(sysSt, "di-167", XGL_3D_CTX, NULL, NULL);
    return 1; //give up
}

//No xform (draw with fbc)
int XglDpCtxGx::li1MspFbc(Xgli_api_data* /*data*/)
{
    TRACE("XglDpCtxGx::li1MspFbc");
    return 0; //can't do it, yet
}



	// Check a bounding box for clipping.  If the entire thing is
	// clipped, return TRUE.  It is the caller's responsibility to
	// initialize the tec transform and clip registers.  After this
	// function returns, the accumulated clip flags in the CLIPCHECK
	// register will reflect how the bounding box was clipped.

Xgl_boolean
XglDpCtxGx::bbox_is_clipped(Xgl_bbox* bbox )
{
    TRACE("XglDpCtxGx::bbox_is_clipped");

	// clear accumulated clip flags

        GxAddr tec = hardware->getTec();

	tec[L_TEC_CLIPCHECK] &= ~L_TEC_CLIP_ACC_ALL ;

	Xgl_usgn32	old_mv_matrix = tec[L_TEC_MV_MATRIX] ;
	Xgl_usgn32	new_mv_matrix = old_mv_matrix &
			  ~(L_MV_POINT_SIZE_MASK|L_MV_SET_AUTOLOAD_EN) ;

	// TODO: pointer types

	switch(bbox->bbox_type) {
	  case XGL_BBOX_I2D:
	    tec[L_TEC_MV_MATRIX] = new_mv_matrix | L_MV_POINT_SIZE_2D ;
	    TEC_INT(tec, L_TEC_IQUADABSY) = bbox->box.i2d.ymin ;
	    TEC_INT(tec, L_TEC_IQUADABSX) = bbox->box.i2d.xmin ;
	    TEC_INT(tec, L_TEC_IQUADABSY) = bbox->box.i2d.ymin ;
	    TEC_INT(tec, L_TEC_IQUADABSX) = bbox->box.i2d.xmax ;
	    TEC_INT(tec, L_TEC_IQUADABSY) = bbox->box.i2d.ymax ;
	    TEC_INT(tec, L_TEC_IQUADABSX) = bbox->box.i2d.xmin ;
	    TEC_INT(tec, L_TEC_IQUADABSY) = bbox->box.i2d.ymax ;
	    TEC_INT(tec, L_TEC_IQUADABSX) = bbox->box.i2d.xmax ;
	    break ;
	  case XGL_BBOX_F2D:
	    tec[L_TEC_MV_MATRIX] = new_mv_matrix | L_MV_POINT_SIZE_2D ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f2d.ymin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f2d.xmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f2d.ymin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f2d.xmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f2d.ymax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f2d.xmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f2d.ymax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f2d.xmax ;
	    break ;
	  case XGL_BBOX_F3D:
	    tec[L_TEC_MV_MATRIX] = new_mv_matrix | L_MV_POINT_SIZE_3D ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmin ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSZ) = bbox->box.f3d.zmax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSY) = bbox->box.f3d.ymax ;
	    TEC_FLOAT(tec, L_TEC_FQUADABSX) = bbox->box.f3d.xmax ;
	    break ;
	}

	tec[L_TEC_MV_MATRIX] = old_mv_matrix ;
        Xgl_boolean result = (tec[L_TEC_CLIPCHECK] & L_TEC_HIDDEN) != 0 ;

	tec[L_TEC_CLIPCHECK] = tec_clipcheck; //restore old clipcheck value
	return result;
}
