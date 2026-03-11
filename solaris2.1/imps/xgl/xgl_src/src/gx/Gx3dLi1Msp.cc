/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx3dLi1Msp.cc	1.50	92/10/28 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/UpdateTableMasks3d.h"
#include "xgli/Device.h"
#include "xgli/PgonClass.h"
#include "xgli/Utils3d.h"  //for utility definitions
#include "xgli/PrimData.h" //for edges
#include "DpCtx3dGx.h" 

int XglDpCtx3dGx::li1MultiSimplePolygon(XglPrimData* pd)
{

    TRACE("XglDpCtx3dGx::li1MultiSimplePolygon");

    Xgli_api_data* apiData = pd->getApiData(); //pointer to api data

    if (udTable.primOrUpdateTableChanged() || //prim or attrs changed
	hardware->getLastDpCtx() != this || //last ctx used not this one
	prevPtType != apiData->point_data.pt_type) { //point type changed
	updateGeneral(udTable, refDpCtx);
	updateSurf(udTable, surfIndex);
	update3dSurf();
	updateDepthCue();
	updateHlhsr();
	updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	updateXform(apiData->point_data.pt_type);
	updateSurfPointInfo(apiData, surfIndex);
	updateSurfFctInfo(apiData, surfIndex);
	findMspRenderer();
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
	Xgl_usgn32 nLists = XgliUtModelClipPgon(ctx, viewGrpItf,
						apiData, &newApiData);

	if(!nLists) //if entirely clipped out, you're done
	    return 1;

	int retval = (this->*mspRenderer)(&newApiData); //call renderer

	//free new model clipped data
	Xgl_pt_list* ptLists = newApiData.point_data.pt_lists;

	for(int i = 0; i < nLists; i++, ptLists++)
	    free((char*) ptLists->pts.f3d);
	free((char*)newApiData.point_data.pt_lists);

	return retval;
    }	
    return (this->*mspRenderer)(apiData); //call renderer

}



//Assumes all pgons are starrable, (global user flag set)

int XglDpCtx3dGx::li1MspVanilla(Xgli_api_data* data)
{
    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //
    // Do Rendering
    //

    // Set up Gx hardware registers:

    //Color already set in dispatcher
    hardware->setFcolor(fcolor);

    //Connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgl_pt_type	      		type = point->pt_type; //what kind of point
    int				type_hom = type & XGL__HOM;
    Xgl_pt_f3d*	fnorm = NULL; //facet normal pointer
    Xgl_facet_flags		user_flags = (Xgl_facet_flags)0;

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_normal_flag_f3d)]; 

    pgonPtList.pt_type = type;

    Xgl_pt_f3h* rest = NULL; //rest of point list (for s/w override)


    //If user gave us flags use them; else classify each pgon
    if(data->flags & XGL_FACET_FLAG_SIDES_ARE_3){
	user_flags = XGL_FACET_FLAG_SIDES_ARE_3;
    } else if (data->flags & XGL_FACET_FLAG_SIDES_ARE_4){
	user_flags = XGL_FACET_FLAG_SIDES_ARE_4;
    }
    if(data->flags & XGL_FACET_FLAG_SHAPE_CONVEX){
	user_flags |= XGL_FACET_FLAG_SHAPE_CONVEX;
    }
    if(!user_flags){
	//Get Facet normal, to classify msp's
	//Get a bigger normal cache, if needed
	if(point->num_pt_lists > facetCacheSize) { //can't use cached size
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->num_pt_lists]; //realloc larger
	    facetCacheSize = point->num_pt_lists;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_MULTI_SIMPLE_POLYGON,
			    ctx->getSurfGeomNormal(), //get order from context
			    FALSE, //no illumination
			    0,	//only used by quadmesh
			    0,	//only used by quadmesh
			    data, //api data
			    fnorm);


	//See if pgonclassify cache is big enough. If not, resize it.
	if(point->num_pt_lists > mspCacheSize) { //can't use array, too small
	    delete mspCache;
	    mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	    mspCacheSize = point->num_pt_lists;
	}
	XgliUtClassifyMsp(point, fnorm, mspCache); //classify all msp polygons
    }

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    for (Xgl_usgn32 i = 0; i < point->num_pt_lists; i++) {
	if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	if(!user_flags && !(mspCache[i] & 
	     (XGL_PGON_SIDES_ARE_3 |
	      XGL_PGON_TRISTAR |
	      XGL_PGON_CONV_ONEBOUND))) {
	    //Not winunlocking on purpose, is this right? TODO
	    pgonPtList.num_pts = point->pt_lists[i].num_pts;
	    pgonPtList.pts.f3d = point->pt_lists[i].pts.f3d;
	    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,NULL);
	    ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
	    continue; //don't process this one, go to the next
	}

	Xgl_pt_f3h *base = (Xgl_pt_f3h*) 
	    ((char*) point->pt_lists[i].pts.f3d + point->geom_offset);
	Xgl_pt_f3h *start = base;
	XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++
	//do until remain == 0
	for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;) {  
	    if(remain > 3) { //draw a quad
		pgonPtList.num_pts = 4; //s/w draw a triangle

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		//save position for software override
		rest = start; 

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		if(remain == 4)
		    remain -= 4; //last quad
		else
		    remain -= 2; //not the last quad
	    } else if(remain == 3) { //draw a triangle
		pgonPtList.num_pts = 3; //s/w draw a triangle

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		//save position for software override
		rest = start; 

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		remain -= 3;
	    } else { //degenerate polygon, skip
		continue;
	    }
	    int drawstat; //status of drawing quad or triangle
	    if(nrect > 1) {
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(nr = nrect, r = rect;nr--;r++) {

		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_DRAW(fbc,&drawstat);
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			//Not winunlocking on purpose, is this right? TODO
			//load first point
		        memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscured window, use preloaded clip rect per segment
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //load first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 2));
		    }
		    //array to load
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 NULL);
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, TRUE,
							    FALSE);
		}
	    }	
	}
    }
    WIN_UNLOCK(drawable); // unlock before leaving


    return 1;  // Return successful
}


//Assumes all pgons are starrable, (global user flag set).  CLIPMASK
//  (for +w clipping) is in use

int XglDpCtx3dGx::li1MspVanillaCmask(Xgli_api_data* data)
{
    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //
    // Do Rendering
    //

    // Set up Gx hardware registers:

    //Color already set in dispatcher
    hardware->setFcolor(fcolor);

    //Connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgl_pt_type	      		type = point->pt_type; //what kind of point
    int				type_hom = type & XGL__HOM;
    Xgl_pt_f3d*	fnorm = NULL; //facet normal pointer
    Xgl_facet_flags		user_flags = (Xgl_facet_flags)0;

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_normal_flag_f3d)]; 

    pgonPtList.pt_type = type;

    Xgl_pt_f3h* rest = NULL; //rest of point list (for s/w override)


    //If user gave us flags use them; else classify each pgon
    if(data->flags & XGL_FACET_FLAG_SIDES_ARE_3){
	user_flags = XGL_FACET_FLAG_SIDES_ARE_3;
    } else if (data->flags & XGL_FACET_FLAG_SIDES_ARE_4){
	user_flags = XGL_FACET_FLAG_SIDES_ARE_4;
    }
    if(data->flags & XGL_FACET_FLAG_SHAPE_CONVEX){
	user_flags |= XGL_FACET_FLAG_SHAPE_CONVEX;
    }
    if(!user_flags){
	//Get Facet normal, to classify msp's
	//Get a bigger normal cache, if needed
	if(point->num_pt_lists > facetCacheSize) { //can't use cached size
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->num_pt_lists]; //realloc larger
	    facetCacheSize = point->num_pt_lists;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_MULTI_SIMPLE_POLYGON,
			    ctx->getSurfGeomNormal(), //get order from context
			    FALSE, //no illumination
			    0,	//only used by quadmesh
			    0,	//only used by quadmesh
			    data, //api data
			    fnorm);


	//See if pgonclassify cache is big enough. If not, resize it.
	if(point->num_pt_lists > mspCacheSize) { //can't use array, too small
	    delete mspCache;
	    mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	    mspCacheSize = point->num_pt_lists;
	}
	XgliUtClassifyMsp(point, fnorm, mspCache); //classify all msp polygons
    }

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    for (Xgl_usgn32 i = 0; i < point->num_pt_lists; i++) {
	if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	if(!user_flags && !(mspCache[i] & 
	     (XGL_PGON_SIDES_ARE_3 |
	      XGL_PGON_TRISTAR |
	      XGL_PGON_CONV_ONEBOUND))) {
	    //Not winunlocking on purpose, is this right? TODO
	    pgonPtList.num_pts = point->pt_lists[i].num_pts;
	    pgonPtList.pts.f3d = point->pt_lists[i].pts.f3d;
	    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,NULL);
	    ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
	    continue; //don't process this one, go to the next
	}

	Xgl_pt_f3h *base = (Xgl_pt_f3h*) 
	    ((char*) point->pt_lists[i].pts.f3d + point->geom_offset);
	Xgl_pt_f3h *start = base;
	XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++
	//do until remain == 0
	for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;) {  
	    if(remain > 3) { //draw a quad
		pgonPtList.num_pts = 4; //s/w draw a triangle

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		//save position for software override
		rest = start; 

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		if(remain == 4)
		    remain -= 4; //last quad
		else
		    remain -= 2; //not the last quad
	    } else if(remain == 3) { //draw a triangle
		pgonPtList.num_pts = 3; //s/w draw a triangle

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		//save position for software override
		rest = start; 

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (type_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		remain -= 3;
	    } else { //degenerate polygon, skip
		continue;
	    }
	    if ((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask) {
		continue;
	    }
	    int drawstat; //status of drawing quad or triangle
	    if(nrect > 1) {
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(nr = nrect, r = rect;nr--;r++) {

		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_DRAW(fbc,&drawstat);
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			//Not winunlocking on purpose, is this right? TODO
			//load first point
		        memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscured window, use preloaded clip rect per segment
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //load first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 2));
		    }
		    //array to load
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 NULL);
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, TRUE,
							    FALSE);
		}
	    }	
	}
    }
    WIN_UNLOCK(drawable); // unlock before leaving


    return 1;  // Return successful
}

//Check each pgon to see if it is starrable, render starrable ones,
//punt to software non-starrable ones.

int XglDpCtx3dGx::li1MspFaces(Xgli_api_data* data)
{
    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //
    // Do Rendering
    //

    // Set up Gx hardware registers:

    //Setup color mapper
    Xgl_usgn32 icolor = 0; //index value of color
    XglCmap* cmap = dpDev->cMap;


    //Connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return 1;
    }


    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of facet
    Xgl_usgn32			nstep = facet->facet_size; //fnormal step size
    Xgl_usgn32			cstep = facet->facet_size; //fcolor step size

    Xgl_surf_cull_mode cull = ctx->getSurfFaceCull();

    const Xgli_surf_attr_3d* faceAttrs; //attributes for front or back face
    Xgl_color* fcol = NULL; //pointer to list of facet colors
    Xgl_pt_f3d* fnorm = NULL; //pointer to list of facet normals
    Xgl_pt_f3d norm; //actual normal to use

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rect in cliplist

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Get facet color and facet normal pointers and step sizes
    switch(ftype) {
    case XGL_FACET_COLOR: //facet colors supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NONE: //we need to compute our own facet normals
	nstep = sizeof(Xgl_pt_f3d); //change facet normal step size
	//Get a bigger normal cache, if needed
	if(point->num_pt_lists > facetCacheSize) { //can't use cached size
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->num_pt_lists]; //realloc larger
	    facetCacheSize = point->num_pt_lists;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_MULTI_SIMPLE_POLYGON,
			    ctx->getSurfGeomNormal(), //get order from context
			    FALSE, //no illumination
			    0,	//only used by quadmesh
			    0,	//only used by quadmesh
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

    //See if pgonclassify cache is big enough. If not, resize it.
    if(point->num_pt_lists > mspCacheSize) { //can't use array, too small
	delete mspCache;
	mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	mspCacheSize = point->num_pt_lists;
    }
    XgliUtClassifyMsp(point, fnorm, mspCache); //classify all msp polygons

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_normal_flag_f3d)]; 

    pgonPtList.pt_type = ptype;

    Xgl_color_normal_facet cnfacet; //there always is a normal (we make one)
    pgonFctList.facet_type = ftype;

    Xgl_pt_f3h* rest = NULL; //rest of point list (for s/w override)

    //Loop over each polygon
    for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	 XGLI_INCR(fnorm, Xgl_pt_f3d*, nstep)) {
	if(mspCache[i] & XGL_PGON_DEGENERATE) continue; //skip this one

	if(!(mspCache[i] & 
	     (XGL_PGON_SIDES_ARE_3 |
	      XGL_PGON_TRISTAR |
	      XGL_PGON_CONV_ONEBOUND))) {
	    //Not winunlocking on purpose, is this right? TODO
	    pgonPtList.num_pts = point->pt_lists[i].num_pts;
	    pgonPtList.pts.f3d = point->pt_lists[i].pts.f3d;
	    if(ftype & XGL_F__CLR) { //color is in normal
		pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
		cnfacet.color = *fcol;
		cnfacet.normal = *fnorm;
		pgonFctList.facets.color_normal_facets = &cnfacet;
	    }
	    else {//only a normal
		pgonFctList.facet_type = XGL_FACET_NORMAL; 
		pgonFctList.facets.normal_facets = 
		    (Xgl_normal_facet *)fnorm;
	    }
	    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,&pgonFctList);
	    ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
	    continue; //don't process this one, go to the next
	}
	    
	//Compute color based on which way facet faces, and facet colors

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

	Xgl_pt_f3h *base = (Xgl_pt_f3h*) 
	    ((char*) point->pt_lists[i].pts.f3d + point->geom_offset);

	faceAttrs = XgliUtFaceDistinguish(ctx, &norm, (Xgl_pt_f3d*)base);

	if(((cull == XGL_CULL_FRONT) && faceAttrs->front) || //TODO: simplify
	   ((cull == XGL_CULL_BACK) && !faceAttrs->front)) continue;

	if(!ctx->getSurfFaceDistinguish()) //no face disting, get front attrs
	    faceAttrs = ctx->getSurfFrontAttr3d();

	if(ftype & XGL_FACET_COLOR) { //use facet color if available
	    //TODO: optimize on equal facet colors (so ColorMapper used less)
	    cmap->getColorMapper()(cmap,fcol,&icolor,TRUE);
	    hardware->setFcolor(icolor); 
	} else { //otherwise, use approprate context color
	    cmap->getColorMapper()(cmap,&faceAttrs->surf_attrs->color,
				   &icolor, TRUE);
	    hardware->setFcolor(icolor);
	}

	//set up rest of polygon
	Xgl_pt_f3h *start = base;
	XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

	//do until remain == 0
	for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;) {  
	    if(remain > 3) { //draw a quad
		pgonPtList.num_pts = 4; //if s/w draws this quad

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		//save position for software override
		rest = start; 

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		if(remain == 4)
		    remain -= 4; //last quad
		else
		    remain -= 2; //not the last quad
	    } else if(remain == 3) { //draw a triangle
		pgonPtList.num_pts = 3; //if s/w draws this triangle

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		//save position for software override
		rest = start; 

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		remain -= 3;
	    } else { //degenerate polygon
		continue;
	    }
	    if (clipmask &&((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask)) {
		continue;
	    }
	    int drawstat; //status of drawing quad or triangle
	    if(nrect > 1) {
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(nr = nrect, r = rect;nr--;r++) {
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_DRAW(fbc,&drawstat);
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			//load first point
		        memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 

			if(ftype & XGL_F__CLR) { //color is in normal
			    pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
			    cnfacet.color = *fcol;
			    cnfacet.normal = *fnorm;
			    pgonFctList.facets.color_normal_facets = &cnfacet;
			}
			else {//only a normal
			    pgonFctList.facet_type = XGL_FACET_NORMAL; 
			    pgonFctList.facets.normal_facets = 
				(Xgl_normal_facet *)fnorm;
			}
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscurred window, use preloaded clip rectangle
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //load first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 2));
		    }
		    //array to load
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 

		    if(ftype & XGL_F__CLR) { //color is in normal
			pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
			cnfacet.color = *fcol;
			cnfacet.normal = *fnorm;
			pgonFctList.facets.color_normal_facets = &cnfacet;
		    }
		    else {//only a normal
			pgonFctList.facet_type = XGL_FACET_NORMAL; 
			pgonFctList.facets.normal_facets = 
			    (Xgl_normal_facet *)fnorm;
		    }
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 &pgonFctList);
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, TRUE,
							    FALSE);
		}
	    }	
	}
    }

    WIN_UNLOCK(drawable); // unlock before leaving


    return 1;  // Return successful
}






//Check each pgon to see if it is starrable, render & shade  starrable ones,
//punt to software non-starrable ones.

int XglDpCtx3dGx::li1MspShade(Xgli_api_data* data)
{
    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //Setup color mapper
    Xgl_usgn32 icolor = 0; //index value of color
    XglCmap* cmap = dpDev->cMap;

    // Set up Gx hardware registers:



    //Connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);// lock before getting cliplists

    if(drawable->windowIsObscured()) { //window covered or closed
	WIN_UNLOCK(drawable);
	return 1;
    }


    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of facet
    Xgl_usgn32			nstep = facet->facet_size; //fnormal step size
    Xgl_usgn32			cstep = facet->facet_size; //fcolor step size

    Xgl_surf_cull_mode cull = ctx->getSurfFaceCull();

    const Xgli_surf_attr_3d* faceAttrs; //attributes for front or back face
    Xgl_color* fcol = NULL; //pointer to list of facet colors
    Xgl_pt_f3d* fnorm = NULL; //pointer to list of facet normals
    Xgl_pt_f3d norm; //actual normal to use

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Get facet color and facet normal pointers and step sizes
    switch(ftype) {
    case XGL_FACET_COLOR: //facet colors supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NONE: //we need to compute our own facet normals
	nstep = sizeof(Xgl_pt_f3d); //change facet normal step size
	//Get a bigger normal cache, if needed
	if(point->num_pt_lists > facetCacheSize) { //can't use cached size
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->num_pt_lists]; //realloc larger
	    facetCacheSize = point->num_pt_lists;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_MULTI_SIMPLE_POLYGON,
			    ctx->getSurfGeomNormal(), //get order from context
			    TRUE, //normalize for illumination
			    0,	//only used by quadmesh
			    0,	//only used by quadmesh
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

    //See if pgonclassify cache is big enough. If not, resize it.
    if(point->num_pt_lists > mspCacheSize) { //msp cached array, too small
	delete mspCache;
	mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	mspCacheSize = point->num_pt_lists;
    }
    XgliUtClassifyMsp(point, fnorm, mspCache); //classify all msp polygons

    //Decide which shader to use based on color type (rgb or index)
    void (*shader)(XglContext3d*, XglViewGrp3dItf*, Xgl_color*, 
		   Xgl_pt_f3d*, Xgl_pt_f3d*, const Xgli_surf_attr_3d*,
		   Xgl_boolean, Xgl_color*);

    if(itfMgr->getDevice()->getColorType() == XGL_COLOR_RGB)
	shader = XgliUtCalcLightingRgb;
    else
	shader = XgliUtCalcLightingIndex;
	

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_normal_flag_f3d)]; 

    pgonPtList.pt_type = ptype;

    Xgl_color_normal_facet cnfacet; //there always is a normal (we make one)
    pgonFctList.facet_type = ftype;

    Xgl_pt_f3h* rest; //rest of point list (for s/w override)

    //Loop over each polygon
    for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	 XGLI_INCR(fnorm, Xgl_pt_f3d*, nstep)) {
	if(mspCache[i] & XGL_PGON_DEGENERATE) continue; //skip this one

	if(!(mspCache[i] & 
	     (XGL_PGON_SIDES_ARE_3 |
	      XGL_PGON_TRISTAR |
	      XGL_PGON_CONV_ONEBOUND))) {
	    //Not winunlocking on purpose, is this right? TODO
	    pgonPtList.num_pts = point->pt_lists[i].num_pts;
	    pgonPtList.pts.f3d = point->pt_lists[i].pts.f3d;
	    if(ftype & XGL_F__CLR) { //color is in normal
		pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
		cnfacet.color = *fcol;
		cnfacet.normal = *fnorm;
		pgonFctList.facets.color_normal_facets = &cnfacet;
	    }
	    else {//only a normal
		pgonFctList.facet_type = XGL_FACET_NORMAL; 
		pgonFctList.facets.normal_facets = 
		    (Xgl_normal_facet *)fnorm;
	    }
	    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,&pgonFctList);
	    ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
	    continue; //don't process this one, go to the next
	}
	    
	//Compute color based on which way facet faces, and facet colors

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

	Xgl_pt_f3h *base = (Xgl_pt_f3h*) 
	    ((char*) point->pt_lists[i].pts.f3d + point->geom_offset);

	faceAttrs = XgliUtFaceDistinguish(ctx, &norm, (Xgl_pt_f3d*)base);

	if(((cull == XGL_CULL_FRONT) && faceAttrs->front) || //TODO: simplify
	   ((cull == XGL_CULL_BACK) && !faceAttrs->front)) continue;

	if(!ctx->getSurfFaceDistinguish()) //no face disting, get front attrs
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
	    color = &faceAttrs->surf_attrs->color; //recover; use context color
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
		      (Xgl_pt_f3d*)base,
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
	//TODO: optimize on nonshaded, context color case
	//TODO: optimize on facet colors that are the same
	cmap->getColorMapper()(cmap,&scolor,&icolor,TRUE);
	hardware->setFcolor(icolor);



	//set up rest of polygon
	Xgl_pt_f3h *start = base;
	XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

	//do until remain == 0
	for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;) {  
	    if(remain > 3) { //draw a quad
		pgonPtList.num_pts = 4; // if s/w draws this quad

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		//save position for software override
		rest = start; 

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		if(remain == 4)
		    remain -= 4; //last quad
		else
		    remain -= 2; //not the last quad
	    } else if(remain == 3) { //draw a triangle
		pgonPtList.num_pts = 3; // if s/w draws this triangle

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		//save position for software override
		rest = start; 

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		remain -= 3;
	    } else { //degenerate polygon, skip
		continue;
	    }
	    if (clipmask &&((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask)) {
		continue;
	    }
	    int drawstat; //status of drawing quad or triangle
	    if(nrect > 1) {
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(nr = nrect, r = rect;nr--;r++) {
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_DRAW(fbc,&drawstat);
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			//load first point
		        memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 

			if(ftype & XGL_F__CLR) { //color is in normal
			    pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
			    cnfacet.color = *fcol;
			    cnfacet.normal = *fnorm;
			    pgonFctList.facets.color_normal_facets = &cnfacet;
			}
			else {//only a normal
			    pgonFctList.facet_type = XGL_FACET_NORMAL; 
			    pgonFctList.facets.normal_facets = 
				(Xgl_normal_facet *)fnorm;
			}
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscurred window, use preloaded clip rectangle
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //load first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 2));
		    }
		    //array to load
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 

		    if(ftype & XGL_F__CLR) { //color is in normal
			pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
			cnfacet.color = *fcol;
			cnfacet.normal = *fnorm;
			pgonFctList.facets.color_normal_facets = &cnfacet;
		    }
		    else {//only a normal
			pgonFctList.facet_type = XGL_FACET_NORMAL; 
			pgonFctList.facets.normal_facets = 
			    (Xgl_normal_facet *)fnorm;
		    }
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 &pgonFctList);
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, TRUE,
							    FALSE);
		}
	    }	
	}
    }
    //restore api prim data...

    WIN_UNLOCK(drawable); // unlock before leaving


    return 1;  // Return successful
}

//Any solid, hollow or empty pgon with an edge
int XglDpCtx3dGx::li1MspEdge(Xgli_api_data* data)
{
    TRACE("XglDpCtx3dGx::li1MspEdge");

    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //Setup color mapper
    Xgl_usgn32 icolor; //index value of color
    XglCmap* cmap = dpDev->cMap;

    // Set up Gx hardware registers:


    //Connect to DGA
    XglDrawable* drawable = itfMgr->getDevice()->getDrawable();

    WIN_LOCK(drawable);

    if(drawable->windowIsObscured()) { //window covered or closed;
	WIN_UNLOCK(drawable);
	return 1;
    }

    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of facet
    Xgl_usgn32			nstep = facet->facet_size; //facet normal step
    Xgl_usgn32			cstep = facet->facet_size; //facet color step

    Xgl_surf_cull_mode cull = ctx->getSurfFaceCull();

    const Xgli_surf_attr_3d* faceAttrs; //attributes for front or back face
    Xgl_color* fcol = 0; //pointer to list of facet colors
    Xgl_pt_f3d* fnorm = 0; //pointer to list of facet normals
    Xgl_pt_f3d norm; //actual normal to use

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

    if (drawable->clipChanged() || //if clip change or different drawable
	 (hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable); //not always needed, but cheap
    }

    //Get facet color and facet normal pointers and step sizes
    switch(ftype) {
    case XGL_FACET_COLOR: //facet colors supplied, get them
	fcol = (Xgl_color*) 
	    ((char*) facet->facet_list->facets.color_facets + 
	     facet->color_offset);
    case XGL_FACET_NONE: //we need to compute our own facet normals
	nstep = sizeof(Xgl_pt_f3d); //change facet normal step size
	//Get a bigger normal cache, if needed
	if(point->num_pt_lists > facetCacheSize) { //can't use cached size
	    delete facetCache;
	    facetCache = new Xgl_pt_f3d[point->num_pt_lists]; //realloc larger
	    facetCacheSize = point->num_pt_lists;
	}
	fnorm = facetCache;
	XgliUtComputeFn(XGL_OP_XGL_MULTI_SIMPLE_POLYGON,
			    ctx->getSurfGeomNormal(), //get order from context
			    TRUE, //normalize for illumination
			    0,	//only used by quadmesh
			    0,	//only used by quadmesh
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

    //See if pgonclassify cache is big enough. If not, resize it.
    if(point->num_pt_lists > mspCacheSize) { //msp cached array too small
	delete mspCache;
	mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	mspCacheSize = point->num_pt_lists;
    }
    XgliUtClassifyMsp(point, fnorm, mspCache); //classify all msp polygons

    //Decide which shader to use based on color type (rgb or index)
    void (*shader)(XglContext3d*, XglViewGrp3dItf*, Xgl_color*, 
		   Xgl_pt_f3d*, Xgl_pt_f3d*, const Xgli_surf_attr_3d*,
		   Xgl_boolean, Xgl_color*);

    if(itfMgr->getDevice()->getColorType() == XGL_COLOR_RGB)
	shader = XgliUtCalcLightingRgb;
    else
	shader = XgliUtCalcLightingIndex;
	

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_normal_flag_f3d)]; 

    pgonPtList.pt_type = ptype;

    Xgl_color_normal_facet cnfacet; //there always is a normal (we make one)
    pgonFctList.facet_type = ftype;

    Xgl_pt_f3h* rest = NULL; //rest of point list (for s/w override)

    XglPrimData edgePrimData; //for edges
    edgePrimData.setProcessFlags(XGLI_CLOSE_FLAG); //close edges
    Xgli_api_data *apidataptr = edgePrimData.getApiData();
    *apidataptr = *data; //copy old api data
    apidataptr->point_data.num_pt_lists = 1; //only one pgon at a time
    

    //Loop over each polygon
    for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	 XGLI_INCR(fnorm, Xgl_pt_f3d*, nstep)) {
	if(mspCache[i] & XGL_PGON_DEGENERATE) continue; //skip this one

	if(!(mspCache[i] & 
	     (XGL_PGON_SIDES_ARE_3 |
	      XGL_PGON_TRISTAR |
	      XGL_PGON_CONV_ONEBOUND))) {
	    //Not winunlocking on purpose, is this right? TODO
	    pgonPtList.num_pts = point->pt_lists[i].num_pts;
	    pgonPtList.pts.f3d = point->pt_lists[i].pts.f3d;
	    if(ftype & XGL_F__CLR) { //color is in normal
		pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
		cnfacet.color = *fcol;
		cnfacet.normal = *fnorm;
		pgonFctList.facets.color_normal_facets = &cnfacet;
	    }
	    else {//only a normal
		pgonFctList.facet_type = XGL_FACET_NORMAL; 
		pgonFctList.facets.normal_facets = 
		    (Xgl_normal_facet *)fnorm;
	    }
	    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				 &pgonFctList);
	    ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
	    continue; //don't process this one, go to the next
	}
	    
	//Compute color based on which way facet faces, and facet colors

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

	Xgl_pt_f3h *base = (Xgl_pt_f3h*) 
	    ((char*) point->pt_lists[i].pts.f3d + point->geom_offset);

	faceAttrs = XgliUtFaceDistinguish(ctx, &norm, (Xgl_pt_f3d*)base);

	if(((cull == XGL_CULL_FRONT) && faceAttrs->front) || //TODO: simplify
	   ((cull == XGL_CULL_BACK) && !faceAttrs->front)) continue;

	if(!ctx->getSurfFaceDistinguish()) //no face disting, get front attrs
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
	    color = &faceAttrs->surf_attrs->color; //recover; use context color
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
		      (Xgl_pt_f3d*)base,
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
	//TODO: optimize on nonshaded, context color case
	//TODO: optimize on facet colors that are the same
	cmap->getColorMapper()(cmap,&scolor,&icolor,TRUE);
	hardware->setFcolor(icolor);


	//set up rest of polygon
	Xgl_pt_f3h *start = base;
	XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++
	//do until remain == 0
	for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;) {  
	    if(remain > 3) { //draw a quad
		pgonPtList.num_pts = 4; //if override, draw a triangle

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		//save position for software override
		rest = start; 

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FQUADABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		if(remain == 4)
		    remain -= 4; //last quad
		else
		    remain -= 2; //not the last quad
	    } else if(remain == 3) { //draw a triangle
		
		pgonPtList.num_pts = 3; //if override, draw a triangle

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = base->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		//save position for software override
		rest = start; 

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		XGLI_INCR(start, Xgl_pt_f3h*, point->pt_size); //start++

		if (ptype_hom)
		    TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
		TEC_FLOAT(tec, L_TEC_FTRIABSZ) = start->z;
		TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		remain -= 3;
	    } else {
		continue;
	    }
	    if (clipmask &&((fbc[L_FBC_CLIPCHECK] & clipmask) == clipmask)) {
		continue;
	    }
	    int drawstat; //status of drawing quad or triangle
	    if(nrect > 1) {
		Xgl_usgn32 nr;
		const Xgl_irect* r;
		for(nr = nrect, r = rect;nr--;r++) {
		    fbc[L_FBC_CLIPMINX] = (Xgl_usgn32) r->xmin;
		    fbc[L_FBC_CLIPMAXX] = (Xgl_usgn32) r->xmax - 1;
		    fbc[L_FBC_CLIPMINY] = (Xgl_usgn32) r->ymin;
		    fbc[L_FBC_CLIPMAXY] = (Xgl_usgn32) r->ymax - 1;
		    XGLI_GX_DRAW(fbc,&drawstat);
		    if(drawstat < 0) { // can't do in hardware
			hardware->restoreGxStatus(tec_clipcheck);
			//load first point
		        memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 

			if(ftype & XGL_F__CLR) { //color is in normal
			    pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
			    cnfacet.color = *fcol;
			    cnfacet.normal = *fnorm;
			    pgonFctList.facets.color_normal_facets = &cnfacet;
			}
			else {//only a normal
			    pgonFctList.facet_type = XGL_FACET_NORMAL; 
			    pgonFctList.facets.normal_facets = 
				(Xgl_normal_facet *)fnorm;
			}
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		    if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			break; //everything is inside this rect
		}
	    } else { //unobscurred window, use preloaded clip rectangle
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //load first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
			       (size_t)(point->pt_size * 2));
		    }
		    //array to load
		    pgonPtList.pts.f3d = (Xgl_pt_f3d*)sw_prim; 

		    if(ftype & XGL_F__CLR) { //color is in normal
			pgonFctList.facet_type = XGL_FACET_COLOR_NORMAL; 
			cnfacet.color = *fcol;
			cnfacet.normal = *fnorm;
			pgonFctList.facets.color_normal_facets = &cnfacet;
		    }
		    else {//only a normal
			pgonFctList.facet_type = XGL_FACET_NORMAL; 
			pgonFctList.facets.normal_facets = 
			    (Xgl_normal_facet *)fnorm;
		    }
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					 &pgonFctList);
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, TRUE,
							    FALSE);
		}
	    }
	}
	//Now, draw edge
	ctx->assignCurStrokeAsEdge(); //setup edge attributes
	apidataptr->point_data.pt_lists = &point->pt_lists[i];
	hardware->setLineRop(ctx->getRop()); //to restore rop from polyline
	itfMgr->li1MultiPolyline(&edgePrimData, FALSE, FALSE);
	hardware->setSurfRop(ctx->getRop()); //to restore rop from polyline
    }

    WIN_UNLOCK(drawable); // unlock before leaving


    return 1;  // Return successful
}
