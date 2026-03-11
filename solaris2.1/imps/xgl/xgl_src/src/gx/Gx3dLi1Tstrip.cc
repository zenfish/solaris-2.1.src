/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi1Tstrip.cc 1.53 92/10/28 SMI"	/* SOURCE */

#include "xgli/SysState.h"
#include "xgli/Context3d.h"
#include "xgli/utils.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/UpdateTable.h"
#include "xgli/UpdateTable3d.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/UpdateTableMasks3d.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Utils3d.h"
#include "DpCtx3dGx.h" 

int XglDpCtx3dGx::li1TriangleStrip(XglPrimData* td)
{

    TRACE("XglDpCtx3dGx::li1TriangleStrip");

    Xgli_api_data* apiData = td->getApiData(); //pointer to api data

    if (udTable.primOrUpdateTableChanged() ||
	hardware->getLastDpCtx() != this || //last context wasn't this one
	apiData->point_data.pt_type != prevPtType){ //point type changed
	updateGeneral(udTable, refDpCtx);
	updateSurf(udTable, surfIndex);
	update3dSurf();
	updateDepthCue();
	updateHlhsr();
	updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	updateXform(apiData->point_data.pt_type);
	updateSurfPointInfo(apiData, surfIndex);
	updateSurfFctInfo(apiData, surfIndex);
	findTstripRenderer();
	//update state
	prevPtType = apiData->point_data.pt_type;
	hardware->setLastDpCtx(this);
    }

    if(rendermode == XGL_RENDER_NONE)
	if(surfIndex.fld.pick)
	    return 0;  //more work to do, swp needs to pick
	else
	    return 1; //don't draw anything

    if(ctx->getModelClipPlaneNum()) {
	Xgli_api_data newApiData; //struct with new api data
	Xgl_usgn32 nLists = XgliUtModelClipTstrip(ctx, viewGrpItf,
						  apiData, &newApiData);

	Xgl_pt_list* ptLists = newApiData.point_data.pt_lists;
	Xgl_facet_list* facetLists = newApiData.facet_data.facet_list;

	if(!nLists) { //nothing left after facet clipping; free and return
	    if(ptLists)
		free((char*)ptLists);
	    if(facetLists)
		free((char*)ptLists);
	    return 1;
	}

	//Call the choosen renderer
	int retval;

	//assuming all return values are the same
	for(int i = 0; i < nLists; i++)
	    retval = (this->*tstripRenderer)(&newApiData); //call renderer

	//free new model clipped data
	for(i = 0; i < nLists; i++) { 
	    if(ptLists[i].pts.f3d)
		free((char*) ptLists[i].pts.f3d);
	    if(facetLists[i].facets.color_facets)
		free((char*) facetLists[i].facets.color_facets);
	}
	free((char*)ptLists);
	free((char*)facetLists);

	return retval;
    }
    return (this->*tstripRenderer)(apiData); //call renderer
}

// This renderer assumes:
// Can't be done by Gx, punt to software

int XglDpCtx3dGx::li1TstripPunt(Xgli_api_data*)
{
   TRACE("XglDpCtx3dGx::li1TstripPunt");
   //Give up, punt to software
   return(0);
}

// This renderer assumes:
// An illegal attribute value was detected

int XglDpCtx3dGx::li1TstripError(Xgli_api_data*)
{
   TRACE("XglDpCtx3dGx::li1TstripError"); //TODO: signal non-recoverable
   XGLI_DI_ERROR(sysSt, "di-167", XGL_3D_CTX, NULL, NULL);
   return 1; //Give up, return without doing anything
}


//No xform (draw with fbc)
int XglDpCtx3dGx::li1TstripFbc(Xgli_api_data* /*data*/)
{			       
    TRACE("XglDpCtx3dGx::li1TstripFbc()");
    return 0; //can't do it, yet
}

// This renderer assumes:
// context color, front and back
// no face disting
// no face culling
// no hlhsr
// no antialiasing
// no depth cue
// no lighting/shading
// no edges
// no picking
// solid fill
// zero clipmask
int XglDpCtx3dGx::li1TstripVanilla(Xgli_api_data* data)
{

    TRACE("Gx vanilla Tstrip renderer");

    //Set Registers (non-lazy)

    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;


    hardware->setFcolor(fcolor);

    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE("	window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgl_pt_type	      		type = point->pt_type; //what kind of point
    int				type_hom = type & XGL__HOM;


    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	hardware->getLastDrawable() != drawable) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Software override stuff
    pgonPtList.pt_type = type;


    Xgl_pt_f3h* p = (Xgl_pt_f3h*) 
	((char*) point->pt_lists[0].pts.f3d + point->geom_offset);
    Xgl_pt_f3h* base = p; //base of each triangle (lags by 2) used for swp
    Xgl_usgn32 num_pts = point->pt_lists[0].num_pts; //get # points

    if(num_pts < 3) return 1; //degenerate tstrip; draw nothing TODO: correct?

    if (type_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write first vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    Xgl_pt_f3h* pp = p; //lags by 1 (for reloading Gx hw pipeline)

    if (type_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write second vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    num_pts -= 2; //count those verticies

    for(Xgl_usgn32 i = 0; i < num_pts; i++, 
	XGLI_INCR(base, Xgl_pt_f3h*, point->pt_size), //increment base pointer
	XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size),
	XGLI_INCR(pp, Xgl_pt_f3h*, point->pt_size)) {
	hardware->waitforidle(); 
	if (type_hom)
	    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
	TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
	TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
	TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

	int drawstat; //status of drawing line segments

	if(nrect > 1) { //more than 1 clipping rectangle
	    Xgl_usgn32 nr;
	    const Xgl_irect* r;
	    for(r = rect, nr = nrect;nr--;r++) { //for each clip rectangle
		fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;

		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    if (type_hom) //reload last point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write prev vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		    if (type_hom) //reload last point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write this vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		    //Not winunlocking on purpose, is this right? TODO
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,NULL);
		    itfMgr->li1TriangleStrip(&pgonPdata, TRUE, FALSE);
		}
		if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
		    break; //everything is inside this rect;
	    }
	} else { //unobscurred window, use preloaded clip rectangle
	    XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
	    if(drawstat < 0) { // can't do in hardware
		hardware->restoreGxStatus(tec_clipcheck);
		if (type_hom) //reload last point
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write prev vertex
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		if (type_hom) //reload last point
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write this vertex
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,NULL);
		itfMgr->li1TriangleStrip(&pgonPdata, TRUE, FALSE);
	    }
	}
    }
    WIN_UNLOCK(drawable); // unlock before leaving

    return 1;  // Return successful
}


// This renderer assumes:
// context color, front and back
// no face disting
// no face culling
// no hlhsr
// no antialiasing
// no depth cue
// no lighting/shading
// no edges
// no picking
// solid fill
// non zero clipmask (cause we are clipping +w & perspective dividing)
int XglDpCtx3dGx::li1TstripVanillaCmask(Xgli_api_data* data)
{

    TRACE("Gx vanilla Tstrip renderer");

    //Set Registers (non-lazy)

    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;


    hardware->setFcolor(fcolor);

    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE("	window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgl_pt_type	      		type = point->pt_type; //what kind of point
    int				type_hom = type & XGL__HOM;


    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	hardware->getLastDrawable() != drawable) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Software override stuff
    pgonPtList.pt_type = type;


    Xgl_pt_f3h* p = (Xgl_pt_f3h*) 
	((char*) point->pt_lists[0].pts.f3d + point->geom_offset);
    Xgl_pt_f3h* base = p; //base of each triangle (lags by 2) used for swp
    Xgl_usgn32 num_pts = point->pt_lists[0].num_pts; //get # points

    if(num_pts < 3) return 1; //degenerate tstrip; draw nothing TODO: correct?

    if (type_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write first vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    Xgl_pt_f3h* pp = p; //lags by 1 (for reloading Gx hw pipeline)

    if (type_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write second vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    num_pts -= 2; //count those verticies

    for(Xgl_usgn32 i = 0; i < num_pts; i++, 
	XGLI_INCR(base, Xgl_pt_f3h*, point->pt_size), //increment base pointer
	XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size),
	XGLI_INCR(pp, Xgl_pt_f3h*, point->pt_size)) {
	hardware->waitforidle(); 
	if (type_hom)
	    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
	TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
	TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
	TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

	if ((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask) {
	    continue;
	}

	int drawstat; //status of drawing line segments

	if(nrect > 1) { //more than 1 clipping rectangle
	    Xgl_usgn32 nr;
	    const Xgl_irect* r;
	    for(r = rect, nr = nrect;nr--;r++) { //for each clip rectangle
		fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;

		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    if (type_hom) //reload last point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write prev vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		    if (type_hom) //reload last point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write this vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		    //Not winunlocking on purpose, is this right? TODO
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,NULL);
		    itfMgr->li1TriangleStrip(&pgonPdata, TRUE, FALSE);
		}
		if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
		    break; //everything is inside this rect;
	    }
	} else { //unobscurred window, use preloaded clip rectangle
	    XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
	    if(drawstat < 0) { // can't do in hardware
		hardware->restoreGxStatus(tec_clipcheck);
		if (type_hom) //reload last point
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write prev vertex
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		if (type_hom) //reload last point
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write this vertex
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,NULL);
		itfMgr->li1TriangleStrip(&pgonPdata, TRUE, FALSE);
	    }
	}
    }
    WIN_UNLOCK(drawable); // unlock before leaving

    return 1;  // Return successful
}


// This renderer assumes:
// context or facet color
// no illumination 
// can have face disting and/or face culling
// no hlhsr
// no antialiasing
// no depth cue
// no edges
// no picking
// solid fill
int XglDpCtx3dGx::li1TstripFaces(Xgli_api_data* data)
{

    TRACE("Gx face disting/culling Tstrip renderer");

    //Setup for color mapper
    Xgl_usgn32 icolor; //computed index for proper color value
    XglCmap* cmap = dpDev->cMap;

    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE("	window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of point
    Xgl_usgn32			nstep = facet->facet_size; //facet normal step
    Xgl_usgn32			cstep = facet->facet_size; //facet color step

    
    //ftype & XGL_FACET_NORMAL true if there are user supplied normals

    Xgl_surf_cull_mode cull = ctx->getSurfFaceCull();

    const Xgli_surf_attr_3d* faceAttrs; //attributes for front or back face
    Xgl_color* fcol = NULL; //pointer to list of facet colors
    Xgl_pt_f3d* fnorm = NULL; //pointer to list of facet normals
    Xgl_pt_f3d norm; //normal to use

    if(!(ftype & XGL_F__CLR))
	hardware->setFcolor(fcolor); //there are no facet colors, set ctx color

    switch(ftype) { //what about data? TODO
    case XGL_FACET_COLOR: //facet colors supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NONE: //we need to compute our own facet normals
	nstep = sizeof(Xgl_pt_f3d); //change facet normal step size
	if(point->pt_lists[0].num_pts - 2 > facetCacheSize) { //small cache
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->pt_lists[0].num_pts - 2];
	    facetCacheSize = point->pt_lists[0].num_pts - 2;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_TRIANGLE_STRIP,
			    ctx->getSurfGeomNormal(), //get order from context
			    FALSE, //don't normalize, no shading
			    0,	//"don't care" for tristrips
			    0,	//"don't care" for tristrips
			    data, //api data
			    fnorm);
	break;
    case XGL_FACET_COLOR_NORMAL: //facet normals supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NORMAL:
	fnorm = (Xgl_pt_f3d*) 
	    ((char*) facet->facet_list->facets.color_facets +
	     facet->normal_offset);
	break;
    default:
	return 0; //can't handle the data cases
    }

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	hardware->getLastDrawable() != drawable) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Software override stuff
    pgonPtList.pt_type = ptype;

    Xgl_color_normal_facet cnfacet; //there always is a normal (we make one)
    pgonFctList.facet_type = ftype;

    Xgl_pt_f3h* p = (Xgl_pt_f3h*) 
	((char*) point->pt_lists[0].pts.f3d + point->geom_offset);
    Xgl_pt_f3h* base = p; //base vertex of each triangle (p less 2) for swp

    Xgl_usgn32 num_pts = point->pt_lists[0].num_pts; //get # points

    if(num_pts < 3) return 1; //degenerate tstrip, draw nothing TODO

    if (ptype_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write first vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    Xgl_pt_f3h* pp = p; //previous point,(lags by 1) for reloading hw

    if (ptype_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write second vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    num_pts -= 2; //count those verticies

    for(Xgl_usgn32 i = 0; i < num_pts; i++, 
	XGLI_INCR(base, Xgl_pt_f3h*, point->pt_size), //increment base pointer
	XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size),
	XGLI_INCR(pp, Xgl_pt_f3h*, point->pt_size)) {
	hardware->waitforidle(); 
	if (ptype_hom)
	    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
	TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
	TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
	TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

	if (clipmask &&((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask)) {
	    continue;
	}

	int drawstat; //status of drawing line segments

	//Face distinguishing and culling
	if(ctx->getSurfNormalFlip()) {
	    norm.x = -fnorm->x; 		
	    norm.y = -fnorm->y;
	    norm.z = -fnorm->z;
	} else {
	    norm.x = fnorm->x; 		
	    norm.y = fnorm->y;
	    norm.z = fnorm->z;
	}

	faceAttrs = XgliUtFaceDistinguish(ctx, &norm, (Xgl_pt_f3d*)p);


	if((cull == XGL_CULL_OFF) || //if tri not culled, do the following
	   ((cull == XGL_CULL_BACK) && faceAttrs->front) ||
	   ((cull == XGL_CULL_FRONT) && !faceAttrs->front)) {

	    if(!ctx->getSurfFaceDistinguish()) //no face disting
		faceAttrs = ctx->getSurfFrontAttr3d();

	    if(ftype & XGL_FACET_COLOR) { //facet color supplied, use it
		cmap->getColorMapper()(cmap,fcol,&icolor,TRUE);
		hardware->setFcolor(icolor);
	    } else { //use context color of correct face
		cmap->getColorMapper()(cmap,&faceAttrs->surf_attrs->color,
				       &icolor,TRUE);
		hardware->setFcolor(icolor);
	    }

	    if(nrect > 1) { //more than 1 clipping rectangle
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(r = rect, nr = nrect;nr--;r++) { //for each clip rect
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;

		    XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			if (ptype_hom) //reload previous point
			    TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z;
			TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
			TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
			if (ptype_hom) //reload this point
			    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z;
			TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
			TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
			//Not winunlocking on purpose, is this right? TODO
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
			if(ftype & XGL_F__CLR) { //color is in normal
			    cnfacet.color = *fcol;
			    cnfacet.normal = *fnorm;
			    pgonFctList.facets.color_normal_facets = &cnfacet;
			}
			else //only a normal
			    pgonFctList.facets.normal_facets = 
			    (Xgl_normal_facet *)fnorm;
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1TriangleStrip(&pgonPdata, TRUE,
							   FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscurred window, use preloaded clip rectangle
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    if (ptype_hom) //reload previous point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z;
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		    if (ptype_hom) //reload this point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		    //Not winunlocking on purpose, is this right? TODO
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		    if(ftype & XGL_F__CLR) { //color is in normal
			cnfacet.color = *fcol;
			cnfacet.normal = *fnorm;
			pgonFctList.facets.color_normal_facets = &cnfacet;
		    }
		    else //only a normal
			pgonFctList.facets.normal_facets = 
			(Xgl_normal_facet *)fnorm;
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
		    ctx->getItfMgr()->li1TriangleStrip(&pgonPdata, TRUE,
						       FALSE);
		}
	    }
	}
	//In any case, increment the facet normal and color pointers per tri
	XGLI_INCR(fnorm,Xgl_pt_f3d*, nstep);
	XGLI_INCR(fcol, Xgl_color*, cstep);
    }
    WIN_UNLOCK(drawable); // unlock before leaving

    return 1;  // Return successful
}

// This renderer assumes:
// context color, front and back
// face disting and/or face culling
// no hlhsr
// no antialiasing
// no depth cue
// no color interp
// no edges
// no picking
// solid fill
int XglDpCtx3dGx::li1TstripShade(Xgli_api_data* data)
{

    TRACE("Gx shading Tstrip renderer");

    //Setup for color mapper
    Xgl_usgn32 icolor; //index value of color
    XglCmap* cmap = dpDev->cMap;

    //Set Registers (non-lazy)

    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //In case there are no facet colors
    hardware->setFcolor(fcolor);


    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE("	window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of point
    Xgl_usgn32			nstep = facet->facet_size; //facet normal step
    Xgl_usgn32			cstep = facet->facet_size; //facet color step

    Xgl_color* fcol = NULL; //pointer to list of facet colors
    Xgl_pt_f3d* fnorm = NULL; //pointer to list of facet normals
    Xgl_pt_f3d norm; //actual normal to use


    switch(ftype) {
    case XGL_FACET_COLOR: //facet colors supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NONE: //we need to compute our own facet normals
	nstep = sizeof(Xgl_pt_f3d); //change facet normal step size
	if(point->pt_lists[0].num_pts - 2 > facetCacheSize) { //small cache
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->pt_lists[0].num_pts - 2];
	    facetCacheSize = point->pt_lists[0].num_pts - 2;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_TRIANGLE_STRIP,
			    ctx->getSurfGeomNormal(), //get order from context
			    TRUE, //latter, may optimize, say false for noillum
			    0,	//"don't care" for tristrips
			    0,	//"don't care" for tristrips
			    data, //api data
			    fnorm);
	break;
    case XGL_FACET_COLOR_NORMAL: //facet normals supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NORMAL:
	fnorm = (Xgl_pt_f3d*) 
	    ((char*) facet->facet_list->facets.color_facets +
	     facet->normal_offset);
	break;
    default:
	return 0; //can't handle the data cases
    }

    //Decide which shader to use based on color type (rgb or index)
    void (*shader)(XglContext3d*, XglViewGrp3dItf*, Xgl_color*, 
		   Xgl_pt_f3d*, Xgl_pt_f3d*,
		   const Xgli_surf_attr_3d*, Xgl_boolean, Xgl_color*);

    if(itfMgr->getDevice()->getColorType() == XGL_COLOR_RGB)
	shader = XgliUtCalcLightingRgb;
    else
	shader = XgliUtCalcLightingIndex;

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Software overrride stuff
    pgonPtList.pt_type = ptype;

    Xgl_color_normal_facet cnfacet; //there always is a normal (we make one)
    pgonFctList.facet_type = ftype;


    Xgl_pt_f3h* p = (Xgl_pt_f3h*) 
	((char*) point->pt_lists[0].pts.f3d + point->geom_offset);
    Xgl_pt_f3h* base = p; //base of current triangle (p less 2) for swp

    Xgl_usgn32 num_pts = point->pt_lists[0].num_pts; //get # points

    if(num_pts < 3) return 1; //degenerate tstrip, draw nothing TODO

    if (ptype_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write first vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    Xgl_pt_f3h* pp = p; //previous point (lags by 1) for reloading hw

    if (ptype_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write second vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    num_pts -= 2; //count those verticies

    for(Xgl_usgn32 i = 0; i < num_pts; i++, 
	XGLI_INCR(base, Xgl_pt_f3h*, point->pt_size), //increment base pointer
	XGLI_INCR(pp, Xgl_pt_f3h*, point->pt_size),
	XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size)) {
	if (ptype_hom)
	    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
	TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
	TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
	TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

	if (clipmask &&((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask)) {
	    continue;
	}

	int drawstat; //status of drawing line segments

	//Face distinguishing and culling
	const Xgli_surf_attr_3d* faceAttrs; //attributes for front or back face

	
	//get attrs and front facing info
	if(ctx->getSurfNormalFlip()) {
	    norm.x = -fnorm->x; 		
	    norm.y = -fnorm->y;
	    norm.z = -fnorm->z;
	} else {
	    norm.x = fnorm->x; 		
	    norm.y = fnorm->y;
	    norm.z = fnorm->z;
	}
	
	faceAttrs = XgliUtFaceDistinguish(ctx, &norm, (Xgl_pt_f3d*)p);

	Xgl_surf_cull_mode cull = ctx->getSurfFaceCull();

	if((cull == XGL_CULL_OFF) || //if tri not culled, do the following
	   ((cull == XGL_CULL_BACK) && faceAttrs->front) ||
	   ((cull == XGL_CULL_FRONT) && !faceAttrs->front)) {

	    if(!ctx->getSurfFaceDistinguish()) //no face disting
		faceAttrs = ctx->getSurfFrontAttr3d();

	    Xgl_color* color = NULL; //color to shade from

	    switch(faceAttrs->surf_attrs->color_selector) {
	    case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
	    case XGL_SURF_COLOR_FACET:
		if((ftype == XGL_FACET_COLOR) ||
		   (ftype == XGL_FACET_COLOR_NORMAL)){
		    color = fcol; //use facet color, if available
		    break;
		} //no facet color supplied; use context color
	    case XGL_SURF_COLOR_CONTEXT:
		color = &faceAttrs->surf_attrs->color; //use context color
		break;
	    default:
		XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_SYSTEM,
			   "gx-10", XGL_3D_CTX, NULL, NULL);
		color = &faceAttrs->surf_attrs->color; //recover; use ctx color
		break;
	    }
	    Xgl_color scolor; //shaded color

	    switch(faceAttrs->illum_attrs->illumination) {
	    case XGL_ILLUM_NONE:
		scolor = *color; //don't shade
		break;
	    case XGL_ILLUM_PER_FACET:
		(*shader)(ctx,
			  viewGrpItf,
			  color,
			  &norm,
			  (Xgl_pt_f3d*)p,
			  (Xgli_surf_attr_3d*)faceAttrs,
			  faceAttrs->front,
			  &scolor);
		break;
	    default:
		XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_SYSTEM,
			   "gx-10", XGL_3D_CTX, NULL, NULL);
		scolor = *color; //recover; don't shade
		break;
	    }
	    cmap->getColorMapper()(cmap,&scolor,&icolor,TRUE);
	    hardware->setFcolor(icolor);

	    if(nrect > 1) { //more than 1 clipping rectangle
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(r = rect, nr = nrect;nr--;r++) { //for each clip rect
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    
		    XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			if (ptype_hom) //reload previous point
			    TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z;
			TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
			TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
			if (ptype_hom) //reload last point
			    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; //write next v
			TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
			TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
			//Not winunlocking on purpose, is this right? TODO
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
			if(ftype & XGL_F__CLR) { //color is in normal
			    cnfacet.color = *fcol;
			    cnfacet.normal = *fnorm;
			    pgonFctList.facets.color_normal_facets = &cnfacet;
			}
			else //only a normal
			    pgonFctList.facets.normal_facets = 
			    (Xgl_normal_facet *)fnorm;
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1TriangleStrip(&pgonPdata, TRUE, 
							   FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect; don't check
		}
	    } else { //unobscurred window, use preloaded clip rectangle
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    if (ptype_hom) //reload previous point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z;
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		    if (ptype_hom) //reload last point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		    //Not winunlocking on purpose, is this right? TODO
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		    if(ftype & XGL_F__CLR) { //color is in normal
			cnfacet.color = *fcol;
			cnfacet.normal = *fnorm;
			pgonFctList.facets.color_normal_facets = &cnfacet;
		    }
		    else //only a normal
			pgonFctList.facets.normal_facets = 
			(Xgl_normal_facet *)fnorm;
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 &pgonFctList);
		    ctx->getItfMgr()->li1TriangleStrip(&pgonPdata, TRUE, 
						       FALSE);
		}
	    }
	}
	//In any case, increment the facet normal and color pointers per tri
	XGLI_INCR(fnorm,Xgl_pt_f3d*, nstep);
	XGLI_INCR(fcol, Xgl_color*, cstep);
    }
    WIN_UNLOCK(drawable); // unlock before leaving

    return 1;  // Return successful
}

//Macro to find address of flag in char array containing points
//returns a pointer to Xgl_usgn32.
#define XGLI_GX_FLAG_PTR(array, pt_info, offset) \
	((Xgl_usgn32*)(&array[((pt_info)->pt_size * (offset)) + \
			     (pt_info)->flag_offset]))

int XglDpCtx3dGx::li1TstripEdge(Xgli_api_data* data)
{
    TRACE("XglDpCtx3dGx::li1TstripEdge()");

    //Setup for color mapper
    Xgl_usgn32 icolor; //index value of color
    XglCmap* cmap = dpDev->cMap;

    //Set Registers (non-lazy)

    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //In case there are no facet colors
    hardware->setFcolor(fcolor);


    //connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	TRACE("	window is obscured, don't draw anything");
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of point
    Xgl_usgn32			nstep = facet->facet_size; //facet normal step
    Xgl_usgn32			cstep = facet->facet_size; //facet color step

    Xgl_color* fcol = NULL; //pointer to list of facet colors
    Xgl_pt_f3d* fnorm = NULL; //pointer to list of facet normals
    Xgl_pt_f3d norm; //actual normal to use


    switch(ftype) {
    case XGL_FACET_COLOR: //facet colors supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NONE: //we need to compute our own facet normals
	nstep = sizeof(Xgl_pt_f3d); //change facet normal step size
	if(point->pt_lists[0].num_pts - 2 > facetCacheSize) { //small cache
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->pt_lists[0].num_pts - 2];
	    facetCacheSize = point->pt_lists[0].num_pts - 2;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_TRIANGLE_STRIP,
			    ctx->getSurfGeomNormal(), //get order from context
			    TRUE, //latter, may optimize, and false if no illum
			    0,	//"don't care" for tristrips
			    0,	//"don't care" for tristrips
			    data, //api data
			    fnorm);
	break;
    case XGL_FACET_COLOR_NORMAL: //facet normals supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NORMAL:
	fnorm = (Xgl_pt_f3d*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->normal_offset);
	break;
    default:
	return 0; //can't handle the data cases
    }

    //Decide which shader to use based on color type (rgb or index)
    void (*shader)(XglContext3d*, XglViewGrp3dItf*, Xgl_color*, 
		   Xgl_pt_f3d*, Xgl_pt_f3d*,
		   const Xgli_surf_attr_3d*, Xgl_boolean, Xgl_color*);

    if(itfMgr->getDevice()->getColorType() == XGL_COLOR_RGB)
	shader = XgliUtCalcLightingRgb;
    else
	shader = XgliUtCalcLightingIndex;

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 hardware->getLastDrawable() != drawable) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Software overrride stuff
    pgonPtList.pt_type = ptype;

    Xgl_color_normal_facet cnfacet; //there always is a normal (we make one)
    pgonFctList.facet_type = ftype;

    XglPrimData edgePrimData; //for edges
    edgePrimData.setProcessFlags(XGLI_CLOSE_FLAG); //close edges
    Xgli_api_data *apidataptr = edgePrimData.getApiData();
    Xgl_pt_list  triedge; //a single triangle edge
    char tedges[3 * sizeof(Xgl_pt_color_normal_flag_f3d)]; //largest vertex

    triedge.pt_type = ptype;
    triedge.num_pts = 3; //triangle
    triedge.num_data_values = 0;
    triedge.bbox = NULL; //ignore bounding boxes
    triedge.pts.f3d = (Xgl_pt_f3d*)tedges; //connect array to point list

    *apidataptr = *data; //copy old api data
    apidataptr->point_data.pt_type = ptype;
    apidataptr->point_data.pt_size = point->pt_size;

    Xgl_pt_f3h* p = (Xgl_pt_f3h*) 
	((char*) point->pt_lists[0].pts.f3d + point->geom_offset);
    Xgl_pt_f3h* base = p; //base of current triangle (p less 2) for swp

    Xgl_usgn32 num_pts = point->pt_lists[0].num_pts; //get # points

    
    if(num_pts < 3) return 1; //degenerate tstrip, draw nothing TODO right?
    num_pts -= 2; //count those verticies

    //copy first two points (Vo and V1) into "tedges[1]" and "tedges[2]"
    memcpy(&tedges[point->pt_size] ,p ,(size_t)point->pt_size * 2);

    if (ptype_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write first vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    Xgl_pt_f3h* pp = p; //previous point (p less 1) for hw

    if (ptype_hom)
	TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write second vertex
    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

    XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size); //get next vertex

    for(Xgl_usgn32 i = 0; i < num_pts; i++, 
	XGLI_INCR(base, Xgl_pt_f3h*, point->pt_size), //increment base pointer
	XGLI_INCR(pp, Xgl_pt_f3h*, point->pt_size),
	XGLI_INCR(p, Xgl_pt_f3h*, point->pt_size)) { //update vertex

        apidataptr->point_data.pt_lists = &triedge; //connect in new point list
        apidataptr->point_data.num_pt_lists = 1; //only one triangle pgon at a time

	if (ptype_hom)
	    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
	TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
	TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
	TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;

	//shift "tedges[1]" & "tedges[2]" to "tedges[0]" & "tedges[1]"
	memcpy(tedges, &tedges[point->pt_size], (size_t)point->pt_size * 2);
	
	//copy p into "tedges[2]"
	memcpy(&tedges[point->pt_size * 2], p, (size_t)point->pt_size);


	//Handle tristrip edge flags
	if(ptype & XGL__FLG) { //(v0->v1) is handled by v1 flag
	    //draw previous edge means draw (v2->v0)
	    //unset draw prev edge just to be safe...
	    if(*XGLI_GX_FLAG_PTR(tedges,point,2) & XGL_DRAW_PREV_EDGE){
		*XGLI_GX_FLAG_PTR(tedges,point,0) = 0;
		*XGLI_GX_FLAG_PTR(tedges,point,0) |= XGL_DRAW_EDGE;
	    }
	    //if edge is previous internal, don't draw first edge (v2->v0)
	    if(*XGLI_GX_FLAG_PTR(tedges,point,2) & XGL_PREV_EDGE_IS_INTERNAL){
		*XGLI_GX_FLAG_PTR(tedges,point,0) |= XGL_EDGE_IS_INTERNAL;
	    }
	}

	if (clipmask &&((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask)) {
	    continue;

	}

	int drawstat; //status of drawing line segments

	//Face distinguishing and culling
	const Xgli_surf_attr_3d* faceAttrs; //attributes for front or back face

	
	//get attrs and front facing info
	if(ctx->getSurfNormalFlip()) {
	    norm.x = -fnorm->x; 		
	    norm.y = -fnorm->y;
	    norm.z = -fnorm->z;
	} else {
	    norm.x = fnorm->x; 		
	    norm.y = fnorm->y;
	    norm.z = fnorm->z;
	}
	
	faceAttrs = XgliUtFaceDistinguish(ctx, &norm, (Xgl_pt_f3d*)p);

	Xgl_surf_cull_mode cull = ctx->getSurfFaceCull();

	if((cull == XGL_CULL_OFF) || //if tri not culled, do the following
	   ((cull == XGL_CULL_BACK) && faceAttrs->front) ||
	   ((cull == XGL_CULL_FRONT) && !faceAttrs->front)) {

	    if(!ctx->getSurfFaceDistinguish()) //no face disting, front attrs
		faceAttrs = ctx->getSurfFrontAttr3d();

	    Xgl_color* color = NULL; //color to shade from

	    switch(faceAttrs->surf_attrs->color_selector) {
	    case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
	    case XGL_SURF_COLOR_FACET:
		if((ftype == XGL_FACET_COLOR) ||
		   (ftype == XGL_FACET_COLOR_NORMAL)){
		    color = fcol; //use facet color, if available
		    break;
		} //no facet color supplied; use context color
	    case XGL_SURF_COLOR_CONTEXT:
		color = &faceAttrs->surf_attrs->color; //use context color
		break;
	    default:
		XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_SYSTEM,
			   "gx-10", XGL_3D_CTX, NULL, NULL);
		color = &faceAttrs->surf_attrs->color; //recover; use ctx color
		break;
	    }
	    Xgl_color scolor; //shaded color

	    switch(faceAttrs->illum_attrs->illumination) {
	    case XGL_ILLUM_NONE:
		scolor = *color; //don't shade
		break;
	    case XGL_ILLUM_PER_FACET:
		(*shader)(ctx,
			  viewGrpItf,
			  color,
			  &norm,
			  (Xgl_pt_f3d*)p,
			  (Xgli_surf_attr_3d*)faceAttrs,
			  faceAttrs->front, //TODO: right when disting is off?
			  &scolor);
		break;
	    default:
		XGLI_ERROR(sysSt, XGL_ERROR_RECOVERABLE, XGL_ERROR_SYSTEM,
			   "gx-10", XGL_3D_CTX, NULL, NULL);
		scolor = *color; //recover; don't shade
		break;
	    }
	    cmap->getColorMapper()(cmap,&scolor,&icolor,TRUE);
	    hardware->setFcolor(icolor);

	    if(nrect > 1) { //more than 1 clipping rectangle
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(r = rect, nr = nrect;nr--;r++) { //for each clip rect
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    
		    XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			if (ptype_hom) //reload previous point
			    TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write next v
			TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
			TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
			if (ptype_hom) //reload last point
			    TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; //write next v
			TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
			TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
			//Not winunlocking on purpose, is this right? TODO
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
			if(ftype & XGL_F__CLR) { //color is in normal
			    cnfacet.color = *fcol;
			    cnfacet.normal = *fnorm;
			    pgonFctList.facets.color_normal_facets = &cnfacet;
			}
			else { //only a normal
			    pgonFctList.facets.normal_facets = 
				(Xgl_normal_facet *)fnorm;
			}
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1TriangleStrip(&pgonPdata, TRUE,
							   FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscurred window, use preloaded clip rectangle
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    if (ptype_hom) //reload previous point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write next v
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
		    if (ptype_hom) //reload last point
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
		    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
		    //Not winunlocking on purpose, is this right? TODO
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)base;
		    if(ftype & XGL_F__CLR) { //color is in normal
			cnfacet.color = *fcol;
			cnfacet.normal = *fnorm;
			pgonFctList.facets.color_normal_facets = &cnfacet;
		    }
		    else //only a normal
			pgonFctList.facets.normal_facets = 
			(Xgl_normal_facet *)fnorm;
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 &pgonFctList);
		    ctx->getItfMgr()->li1TriangleStrip(&pgonPdata, TRUE, 
						       FALSE);
		}
	    }
	    //Draw edge (if not culled)
	    ctx->assignCurStrokeAsEdge(); //setup edge attributes
	    hardware->setLineRop(ctx->getRop()); //in case line changed rop
	    itfMgr->li1MultiPolyline(&edgePrimData, FALSE, FALSE);
	    hardware->setSurfRop(ctx->getRop()); //in case line changed rop
	    if (ptype_hom) //reload previous point
		TEC_FLOAT(tec, L_TEC_FTRIABSW) = pp->w;
	    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = pp->z; //write next v
	    TEC_FLOAT(tec, L_TEC_FTRIABSY) = pp->y;
	    TEC_FLOAT(tec, L_TEC_FTRIABSX) = pp->x;
	    if (ptype_hom) //reload this point
		TEC_FLOAT(tec, L_TEC_FTRIABSW) = p->w;
	    TEC_FLOAT(tec, L_TEC_FTRIABSZ) = p->z; // write next vertex
	    TEC_FLOAT(tec, L_TEC_FTRIABSY) = p->y;
	    TEC_FLOAT(tec, L_TEC_FTRIABSX) = p->x;
	}
	//In any case, increment the facet normal and color pointers per tri
	XGLI_INCR(fnorm,Xgl_pt_f3d*, nstep);
	XGLI_INCR(fcol, Xgl_color*, cstep);
    }
    WIN_UNLOCK(drawable); // unlock before leaving

    return 1;  // Return successful
}
