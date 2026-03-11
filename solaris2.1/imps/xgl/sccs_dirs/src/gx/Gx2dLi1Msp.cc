/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Gx2dLi1Msp.cc	1.29	92/10/28 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context2d.h"
#include "xgli/ItfMgr2d.h"
#include "xgli/PipeCtx2d.h"
#include "xgli/UpdateTableMasks.h"
#include "xgli/Device.h"
#include "xgli/PgonClass.h"
#include "DpCtx2dGx.h" 
#include <string.h>

#define STORE_PT(pt, base)	\
   y=pt[1]; x=pt[0];TEC_FLOAT(base,1)=y; TEC_FLOAT(base,0)=x; 


int XglDpCtx2dGx::li1MultiSimplePolygon(XglPrimData* pd)
{

    TRACE("XglDpCtx2dGx::li1MultiSimplePolygon");

    Xgli_api_data* apiData = pd->getApiData(); //pointer to api data
   int retval;

    // connect to DGA
    XglDrawable		*drawable=itfMgr->getDevice()->getDrawable();

    if (udTable.primOrUpdateTableChanged() || //prim or attr changed
	hardware->getLastDpCtx() != this || //last ctx used not this one
	prevPtType != apiData->point_data.pt_type) { //point type changed
	updateGeneral(udTable, refDpCtx);
	updateSurf(udTable, surfIndex);
	updateFacetColor(apiData);
	updatePickGroup(udTable, lineIndex, surfIndex, markIndex);
	updateXform(apiData->point_data.pt_type);
	updateSurfPointInfo(apiData, surfIndex);
	updateSurfFctInfo(apiData, surfIndex);
	mspRenderer = NULL; // invalidate renderer
	//update state
	prevPtType = apiData->point_data.pt_type;
	hardware->setLastDpCtx(this);
    }
    if(rendermode == XGL_RENDER_NONE)
	if(surfIndex.fld.pick)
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

    if (drawable->clipChanged() || 
	(hardware->getLastDrawable() != drawable)) {
	updateWinPixRect(drawable);
	hardware->setLastDrawable(drawable);
    }

    if (mspRenderer == NULL){
	findMspRenderer(cliplist.num_irects, apiData->point_data.pt_type);
    }

    retval = (this->*mspRenderer)(apiData); //call renderer

    WIN_UNLOCK(drawable); // unlock before leaving
 
    return retval;
}


//Assumes all pgons are starrable, (global user flag set), single clip rect,
//  integer non-homogeneous coordinates 

int XglDpCtx2dGx::li1MspVanillaIntNoClip(Xgli_api_data* data)
{
    TRACE("XglDpCtx3dGx::li1MspVanillaIntNoClip()");

    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_f2d)]; //TODO is this the biggest?
    int override_setup = 0;	//setup only for 1st override

    if(data->flags & XGL_FACET_FLAG_SIDES_ARE_3){
	//we are rendering only triangles

	hardware->setFcolor(fcolor);

	Xgli_api_point_data*    point = &data->point_data;

	int drawstat; //status of drawing triangle

	int num_pl = (int)point->num_pt_lists;
	if(--num_pl < 0){
	    return 1;  // Return successful
	};


	Xgl_pt_list *pl = point->pt_lists;
	float *pptr = (float *)&(pl->pts.i2d->x);
	do {
	    do {
		do {
		    Xgl_usgn32 geom_offset = point->geom_offset;
		    Xgl_usgn32 ps = point->pt_size;
		    float x,y;
	    
		    XGLI_INCR(pptr, float*, geom_offset);

		    STORE_PT(pptr, tec+L_TEC_ITRIABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_ITRIABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_ITRIABSX)

		    ++pl;
		    pptr = (float *)&(pl->pts.i2d->x);
		    --num_pl;

		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];
		} while ((drawstat | num_pl) >= 0);

		while (drawstat & L_FBC_FULL)
		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	    } while ((drawstat | num_pl) >= 0);

	    if(drawstat < 0) { // can't do in hardware
		hardware->restoreGxStatus(tec_clipcheck);
		//Not winunlocking on purpose, is this right? TODO
		//copy the points

		Xgl_pt_list *prev_pl = pl-1;
		Xgl_pt_i2d *start = (Xgl_pt_i2d*)&(prev_pl->pts.i2d->x);
		memcpy(sw_prim, start, (size_t)point->pt_size * 3);

		if(!override_setup){
		    override_setup = 1;
		    pgonPtList.pt_type = point->pt_type;
//		    pgonFctList.facet_type = XGL_FACET_NONE;
		    pgonPtList.num_pts = 3;
		    pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
		}
		ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
	    }
	} while (num_pl >= 0);

	return 1;  // Return successful

    } else if(data->flags & XGL_FACET_FLAG_SIDES_ARE_4){
	//we are rendering only quads.  Let the GX punt those not starrable

	hardware->setFcolor(fcolor);

	Xgli_api_point_data*    point = &data->point_data;

	int drawstat; //status of drawing triangle

	int num_pl = (int)point->num_pt_lists;
	if(--num_pl < 0){
	    return 1;  // Return successful
	};

	Xgl_pt_list *pl = point->pt_lists;
	float *pptr = (float *)&(pl->pts.i2d->x);
	do {
	    do {
		do {
		    Xgl_usgn32 geom_offset = point->geom_offset;
		    Xgl_usgn32 ps = point->pt_size;
		    float x,y;
	    
		    XGLI_INCR(pptr, float*, geom_offset);

		    STORE_PT(pptr, tec+L_TEC_IQUADABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_IQUADABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_IQUADABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_IQUADABSX)

		    ++pl;
		    pptr = (float *)&(pl->pts.i2d->x);
		    --num_pl;

		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];
		} while ((drawstat | num_pl) >= 0);

		while (drawstat & L_FBC_FULL)
		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	    } while ((drawstat | num_pl) >= 0);

	    if(drawstat < 0) { // can't do in hardware
		hardware->restoreGxStatus(tec_clipcheck);
		//Not winunlocking on purpose, is this right? TODO
		//copy the points

//		Xgl_pt_i2d *start = 
//			(Xgl_pt_i2d*)XGLI_OFFSET(pptr, -3 * point->pt_size);
		Xgl_pt_list *prev_pl = pl-1;
		Xgl_pt_i2d *start = (Xgl_pt_i2d*)&(prev_pl->pts.i2d->x);
		memcpy(sw_prim, start, (size_t)point->pt_size * 4);

		//array to load
		if(!override_setup){
		    override_setup = 1;
		    pgonPtList.pt_type = point->pt_type;
//		    pgonFctList.facet_type = XGL_FACET_NONE;
		    pgonPtList.num_pts = 4;
		    pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
		}
		ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
	    }
	} while (num_pl >= 0);

	return 1;  // Return successful

    } else if(data->flags & XGL_FACET_FLAG_SHAPE_CONVEX){
	//the caller promises that all pgons are starrable

	hardware->setFcolor(fcolor);

	Xgli_api_point_data*    point = &data->point_data;

	int drawstat; //status of drawing quad or triangle

	Xgl_pt_i2d* rest; //rest of point list (for s/w override)
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists; i++) {

	    Xgl_pt_i2d *base = (Xgl_pt_i2d*) 
		((char*) point->pt_lists[i].pts.i2d + point->geom_offset);
	    Xgl_pt_i2d *start = base;
	    XGLI_INCR(start, Xgl_pt_i2d*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){ 
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //if s/w draws quad

		    TEC_INT(tec, L_TEC_IQUADABSY) = base->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = base->x;

		    rest = start; //save place for swp override
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2d*, point->pt_size); //start++

		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2d*, point->pt_size); //start++
		    
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //if s/w draws triangle

		    TEC_INT(tec, L_TEC_ITRIABSY) = base->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = base->x;

		    rest = start; //save place for swp override

		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2d*, point->pt_size); //start++

		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //copy first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
		    }
		    //array to load
		    if(!override_setup){
			override_setup = 1;
			pgonPtList.pt_type = point->pt_type;
//			pgonFctList.facet_type = XGL_FACET_NONE;
			pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
		    }
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		}
	    }
	}

	return 1;  // Return successful

    } else {
	//flags are no help.  go to general routine which classifies the pgons
	return li1MspVanillaGeneral(data);
    }

}



//Assumes all pgons are starrable, (global user flag set), single clip rect,
//  floating non-homogeneous coordinates

int XglDpCtx2dGx::li1MspVanillaFloatNoClip(Xgli_api_data* data)
{
    TRACE("XglDpCtx3dGx::li1MspVanillaFloatNoClip()");

    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_f2d)]; //TODO is this the biggest?
    int override_setup = 0;	//setup only for 1st override

    if(data->flags & XGL_FACET_FLAG_SIDES_ARE_3){
	//we are rendering only triangles

	hardware->setFcolor(fcolor);

	Xgli_api_point_data*    point = &data->point_data;

	int drawstat; //status of drawing triangle

	int num_pl = (int)point->num_pt_lists;
	if(--num_pl < 0){
	    return 1;  // Return successful
	};


	Xgl_pt_list *pl = point->pt_lists;
	float *pptr = (float *)&(pl->pts.f2d->x);
	do {
	    do {
		do {
		    Xgl_usgn32 geom_offset = point->geom_offset;
		    Xgl_usgn32 ps = point->pt_size;
		    float x,y;
	    
		    XGLI_INCR(pptr, float*, geom_offset);

		    STORE_PT(pptr, tec+L_TEC_FTRIABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_FTRIABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_FTRIABSX)

		    ++pl;
		    pptr = (float *)&(pl->pts.f2d->x);
		    --num_pl;

		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];
		} while ((drawstat | num_pl) >= 0);

		while (drawstat & L_FBC_FULL)
		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	    } while ((drawstat | num_pl) >= 0);

	    if(drawstat < 0) { // can't do in hardware
		hardware->restoreGxStatus(tec_clipcheck);
		//Not winunlocking on purpose, is this right? TODO
		//copy the points

		Xgl_pt_list *prev_pl = pl-1;
		Xgl_pt_f2d *start = (Xgl_pt_f2d*)&(prev_pl->pts.f2d->x);
		memcpy(sw_prim, start, (size_t)point->pt_size * 3);

		if(!override_setup){
		    override_setup = 1;
		    pgonPtList.pt_type = point->pt_type;
//		    pgonFctList.facet_type = XGL_FACET_NONE;
		    pgonPtList.num_pts = 3;
		    pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
		}
		ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
	    }
	} while (num_pl >= 0);

	return 1;  // Return successful

    } else if(data->flags & XGL_FACET_FLAG_SIDES_ARE_4){
	//we are rendering only quads.  Let the GX punt those not starrable

	hardware->setFcolor(fcolor);

	Xgli_api_point_data*    point = &data->point_data;

	int drawstat; //status of drawing triangle

	int num_pl = (int)point->num_pt_lists;
	if(--num_pl < 0){
	    return 1;  // Return successful
	};

	Xgl_pt_list *pl = point->pt_lists;
	float *pptr = (float *)&(pl->pts.f2d->x);
	do {
	    do {
		do {
		    Xgl_usgn32 geom_offset = point->geom_offset;
		    Xgl_usgn32 ps = point->pt_size;
		    float x,y;
	    
		    XGLI_INCR(pptr, float*, geom_offset);

		    STORE_PT(pptr, tec+L_TEC_FQUADABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_FQUADABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_FQUADABSX)

		    XGLI_INCR(pptr, float*, ps);
		    STORE_PT(pptr, tec+L_TEC_FQUADABSX)

		    ++pl;
		    pptr = (float *)&(pl->pts.f2d->x);
		    --num_pl;

		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];
		} while ((drawstat | num_pl) >= 0);

		while (drawstat & L_FBC_FULL)
		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	    } while ((drawstat | num_pl) >= 0);

	    if(drawstat < 0) { // can't do in hardware
		hardware->restoreGxStatus(tec_clipcheck);
		//Not winunlocking on purpose, is this right? TODO
		//copy the points

		Xgl_pt_list *prev_pl = pl-1;
		Xgl_pt_f2d *start = (Xgl_pt_f2d*)&(prev_pl->pts.f2d->x);
		memcpy(sw_prim, start, (size_t)point->pt_size * 4);

		if(!override_setup){
		    override_setup = 1;
		    pgonPtList.pt_type = point->pt_type;
//		    pgonFctList.facet_type = XGL_FACET_NONE;
		    pgonPtList.num_pts = 4;
		    pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
		    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
		}
		ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
	    }
	} while (num_pl >= 0);

	return 1;  // Return successful

    } else if(data->flags & XGL_FACET_FLAG_SHAPE_CONVEX){
	//the caller promises that all pgons are starrable

	hardware->setFcolor(fcolor);

	Xgli_api_point_data*    point = &data->point_data;

	int drawstat; //status of drawing quad or triangle

	Xgl_pt_f2d* rest; //rest of point list (for s/w override)
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists; i++) {

	    Xgl_pt_f2d *base = (Xgl_pt_f2d*) 
		((char*) point->pt_lists[i].pts.f2d + point->geom_offset);
	    Xgl_pt_f2d *start = base;
	    XGLI_INCR(start, Xgl_pt_f2d*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){ 
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //if s/w draws quad

		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		    rest = start; //save place for swp override
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2d*, point->pt_size); //start++

		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2d*, point->pt_size); //start++
		    
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //if s/w draws triangle

		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		    rest = start; //save place for swp override

		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2d*, point->pt_size); //start++

		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
		XGLI_GX_DRAW(fbc,&drawstat); //macro to speed things up
		if(drawstat < 0) { // can't do in hardware
		    hardware->restoreGxStatus(tec_clipcheck);
		    //Not winunlocking on purpose, is this right? TODO
		    //copy first point
		    memcpy(sw_prim, base, (size_t)point->pt_size);
		    if(pgonPtList.num_pts == 4) { //a quad
			memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
		    } else { //a triangle
			memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
		    }
		    if(!override_setup){
			override_setup = 1;
			pgonPtList.pt_type = point->pt_type;
//			pgonFctList.facet_type = XGL_FACET_NONE;
			pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
		    }
		    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		}
	    }
	}

	return 1;  // Return successful

    } else {
	//flags are no help.  go to general routine which classifies the pgons
	return li1MspVanillaGeneral(data);
    }

}



int XglDpCtx2dGx::li1MspVanillaGeneral(Xgli_api_data* data)
{
    TRACE("XglDpCtx3dGx::li1MspVanillaGeneral()");

    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //
    // Do Rendering
    //

    // Set up Gx hardware registers:

    //Color already set in dispatcher
    hardware->setFcolor(fcolor);

    Xgli_api_point_data*    	point = &data->point_data;
    Xgl_pt_type	      		type = point->pt_type; //what kind of point
    int				type_hom = type & XGL__HOM;
    Xgl_facet_flags		user_flags = (Xgl_facet_flags)0;

    int drawstat; //status of drawing quad or triangle

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; //for each clip rectangle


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
	//See if pgonclassify cache is big enough. If not, resize it.
	if(point->num_pt_lists > mspCacheSize) { //can't use array, too small
	    delete mspCache;
	    mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	    mspCacheSize = point->num_pt_lists;
	}
	XgliUtClassifyMsp(point, NULL, mspCache); //classify all msp polygons
    }

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_f2d)]; //TODO is this the biggest?

    pgonPtList.pt_type = type;
    pgonFctList.facet_type = XGL_FACET_NONE;

    if(type & XGL_FLT) {
	Xgl_pt_f2h* rest; //rest of point list (for s/w override)
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists; i++) {
	    if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	    if(!user_flags && !(mspCache[i] & 
		 (XGL_PGON_SIDES_ARE_3 |
		  XGL_PGON_TRISTAR |
		  XGL_PGON_CONV_ONEBOUND))) {
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.num_pts = point->pt_lists[i].num_pts;
		pgonPtList.pts.f2d = point->pt_lists[i].pts.f2d;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				     NULL);
		ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
		continue; //don't process this one, go to the next
	    }

	    Xgl_pt_f2h *base = (Xgl_pt_f2h*) 
		((char*) point->pt_lists[i].pts.f2d + point->geom_offset);
	    Xgl_pt_f2h *start = base;
	    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //if s/w draws quad

		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		    rest = start; //save place for swp override
		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++
		    
		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //if s/w draws triangle

		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		    rest = start; //save place for swp override

		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

		    if (type_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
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
			    pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
						 NULL);
			    ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								    TRUE,
								    FALSE);
			}
			if((drawstat & L_FBC_DRAW_FULL) == L_FBC_DRAW_FULL)
			    break; //everything is inside this rect
		    }
		} else { //unobscurred window, use preloaded clip rect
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
			pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		}	
	    }
	}
    } else { //must be integer data
	Xgl_pt_i2h* rest; //rest of point list (for s/w override)
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists; i++) {
	    if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	    if(!user_flags && !(mspCache[i] & 
		 (XGL_PGON_SIDES_ARE_3 |
		  XGL_PGON_TRISTAR |
		  XGL_PGON_CONV_ONEBOUND))) {
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.num_pts = point->pt_lists[i].num_pts;
		pgonPtList.pts.i2d = point->pt_lists[i].pts.i2d;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				     NULL);
		ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
		continue; //don't process this one, go to the next
	    }

	    Xgl_pt_i2h *base = (Xgl_pt_i2h*) 
		((char*) point->pt_lists[i].pts.i2d + point->geom_offset);
	    Xgl_pt_i2h *start = base;
	    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){ 
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //if s/w draws quad

		    if (type_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = base->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = base->x;

		    rest = start; //save place for swp override
		    if (type_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

		    if (type_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++
		    
		    if (type_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //if s/w draws triangle

		    if (type_hom) {
			TEC_INT(tec, L_TEC_ITRIABSW) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = base->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = base->x;

		    rest = start; //save place for swp override
		    if (type_hom) {
			TEC_INT(tec, L_TEC_ITRIABSW) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

		    if (type_hom) {
			TEC_INT(tec, L_TEC_ITRIABSW) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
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
			    //copy first point
			    memcpy(sw_prim, base, (size_t)point->pt_size);
			    if(pgonPtList.num_pts == 4) { //a quad
				memcpy(&sw_prim[point->pt_size], rest,
				       (size_t)(point->pt_size * 3));
			    } else { //a triangle
				memcpy(&sw_prim[point->pt_size], rest,
				       (size_t)(point->pt_size * 2));
			    }
			    //array to load
			    pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			    pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
						 NULL);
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
			//copy first point
			memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     NULL);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		}	
	    }
	}
    }

    return 1;  // Return successful
}



//Check each pgon to see if it is starrable, render starrable ones,
//punt to software non-starrable ones.

int XglDpCtx2dGx::li1MspFct(Xgli_api_data* data)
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

    //in case no facet colors
    hardware->setFcolor(fcolor);


    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of facet
    Xgl_usgn32			cstep = facet->facet_size; //fcolor step size
    Xgl_facet_flags		user_flags = (Xgl_facet_flags)0;

    const Xgli_surf_attr_2d* faceAttrs = ctx->getSurfAttr();
    Xgl_color* fcol = NULL;

    if(ftype & XGL_F__CLR) 
	fcol = (Xgl_color*) ((char*) facet->facet_list->facets.color_facets + 
			     facet->color_offset);

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rect in cliplist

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
	//See if pgonclassify cache is big enough. If not, resize it.
	if(point->num_pt_lists > mspCacheSize) { //msp cached array, too small
	    delete mspCache;
	    mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	    mspCacheSize = point->num_pt_lists;
	}
	XgliUtClassifyMsp(point, NULL, mspCache); //classify all msp polygons
    }

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_f2d)]; //TODO is this the biggest?

    pgonPtList.pt_type = ptype;

    pgonFctList.facet_type = ftype;
    pgonFctList.num_facets = 1; //only send 1 msp to s/w override

    int drawstat; //status of drawing quad or triangle
    if(ptype & XGL_FLT) {
	Xgl_pt_f2h* rest; //rest of point list (for s/w override)
	//Loop over each polygon
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	     XGLI_INCR(fcol, Xgl_color*, cstep)) {
	    if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	    if(!user_flags && !(mspCache[i] & 
		 (XGL_PGON_SIDES_ARE_3 |
		  XGL_PGON_TRISTAR |
		  XGL_PGON_CONV_ONEBOUND))) {
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.num_pts = point->pt_lists[i].num_pts;
		pgonPtList.pts.f2d = point->pt_lists[i].pts.f2d;
		pgonFctList.facets.color_facets = (Xgl_color_facet *)fcol;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				     &pgonFctList);
		ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
		continue; //don't process this one, go to the next
	    }
	    
	    Xgl_pt_f2h *base = (Xgl_pt_f2h*) 
		((char*) point->pt_lists[i].pts.f2d + point->geom_offset);

	    //TODO: optimize on equal facet colors (so ColorMapper used less)
	    if(ftype & XGL_F__CLR) {
		cmap->getColorMapper()(cmap,fcol,&icolor,TRUE);
		hardware->setFcolor(icolor);
	    }
	    //set up rest of polygon
	    Xgl_pt_f2h *start = base;
	    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //if s/w has to draw quad

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		    rest = start; //save place for swp override
		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //if s/w has to draw triangle

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		    rest = start; //save place for swp override
		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++
		    
		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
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
			    pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			    pgonFctList.facets.color_facets = 
				(Xgl_color_facet *)fcol;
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
			pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			pgonFctList.facets.color_facets = 
				(Xgl_color_facet *)fcol; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata,
								TRUE,
								FALSE);
		    }
		}
	    }
	}
    } else { //points must be integer
	Xgl_pt_i2h* rest; //rest of point list (for s/w override)
	//Loop over each polygon
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	     XGLI_INCR(fcol, Xgl_color*, cstep)) {
	    if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	    if(!user_flags && !(mspCache[i] & 
		 (XGL_PGON_SIDES_ARE_3 |
		  XGL_PGON_TRISTAR |
		  XGL_PGON_CONV_ONEBOUND))) {
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.num_pts = point->pt_lists[i].num_pts;
		pgonPtList.pts.i2d = point->pt_lists[i].pts.i2d;
		pgonFctList.facets.color_facets = (Xgl_color_facet *)fcol;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				     &pgonFctList);
		ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
		continue; //don't process this one, go to the next
	    }
	    
	    Xgl_pt_i2h *base = (Xgl_pt_i2h*) 
		((char*) point->pt_lists[i].pts.i2d + point->geom_offset);

	    //TODO: optimize on equal facet colors (so ColorMapper used less)
	    if(ftype & XGL_F__CLR) {
		cmap->getColorMapper()(cmap,fcol,&icolor,TRUE);
		hardware->setFcolor(icolor);
	    }

	    //set up rest of polygon
	    Xgl_pt_i2h *start = base;
	    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; // if s/w draws quad

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = base->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = base->x;

		    rest = start; //save start for swp override
		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSW) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; // if s/w draws triangle

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_ITRIABSW) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = base->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = base->x;

		    rest = start; //save start for swp override
		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_ITRIABSW) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++
		    
		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_ITRIABSW) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSZ) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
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
			    //copy first point
			    memcpy(sw_prim, base, (size_t)point->pt_size);
			    if(pgonPtList.num_pts == 4) { //a quad
				memcpy(&sw_prim[point->pt_size], rest,
				       (size_t)(point->pt_size * 3));
			    } else { //a triangle
				memcpy(&sw_prim[point->pt_size], rest,
				       (size_t)(point->pt_size * 2));
			    }
			    //array to load
			    pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			    pgonFctList.facets.color_facets = 
				(Xgl_color_facet *)fcol;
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
			//copy first point
			memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			pgonFctList.facets.color_facets = 
				(Xgl_color_facet *)fcol; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, 
							TRUE, FALSE);
		    }
		}
	    }
	}
    }

    return 1;  // Return successful
}

//solid hollow, empty, pgon with edge (or just hollow)
int XglDpCtx2dGx::li1MspEdge(Xgli_api_data* data)
{
    TRACE("XglDpCtx3dGx::li1MspEdge()");

    // get pointers to hardware
    register GxAddr		tec = hardware->getTec() ;
    register GxAddr		fbc = hardware->getFbc() ;

    //
    // Do Rendering
    //

    // Set up Gx hardware registers:

    //Setup color mapper
    Xgl_usgn32 icolor; //index value of color
    XglCmap* cmap = dpDev->cMap;

    hardware->setFcolor(fcolor);

    Xgli_api_point_data*    	point = &data->point_data;
    Xgli_api_facet_data*	facet = &data->facet_data;
    Xgl_pt_type	      		ptype = point->pt_type; //what kind of point
    int				ptype_hom = ptype & XGL__HOM;
    Xgl_facet_type	      	ftype = facet->facet_type; //what kind of facet
    Xgl_usgn32			cstep = facet->facet_size; //fcolor step size
    Xgl_facet_flags		user_flags = (Xgl_facet_flags)0;

    const Xgli_surf_attr_2d* faceAttrs = ctx->getSurfAttr();
    Xgl_color* fcol = NULL;
    if(ftype & XGL_F__CLR)
	fcol = (Xgl_color*) ((char*) facet->facet_list->facets.color_facets + 
			     facet->color_offset);

    const Xgl_irect* rect = cliprects; //clip against each clip rectangle
    Xgl_usgn32 nrect = n_cliprects; // for each clip rectangle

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
	//See if pgonclassify cache is big enough. If not, resize it.
	if(point->num_pt_lists > mspCacheSize) { //msp cached array too small
	    delete mspCache;
	    mspCache = new Xgli_polygon_class[point->num_pt_lists]; //alloc larger
	    mspCacheSize = point->num_pt_lists;
	}
	XgliUtClassifyMsp(point, NULL, mspCache); //classify all msp polygons
    }

    int drawstat; //status of drawing quad or triangle

    //Software override stuff
    //size of largest possible quad
    char sw_prim[4 * sizeof(Xgl_pt_color_f2d)]; //TODO is this the biggest?

    pgonPtList.pt_type = ptype;

    pgonFctList.facet_type = ftype;

    XglPrimData edgePrimData; //for edges
    edgePrimData.setProcessFlags(XGLI_CLOSE_FLAG); //close edges
    Xgli_api_data *apidataptr = edgePrimData.getApiData();
    *apidataptr = *data; //copy old api data
    apidataptr->point_data.num_pt_lists = 1; //only one pgon at a time

    if(ptype & XGL_FLT) {
	Xgl_pt_f2h* rest; //rest of point list (for s/w override)
	//Loop over each polygon
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	     XGLI_INCR(fcol, Xgl_color*, cstep)) {
	    if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	    if(!user_flags && !(mspCache[i] & 
		 (XGL_PGON_SIDES_ARE_3 |
		  XGL_PGON_TRISTAR |
		  XGL_PGON_CONV_ONEBOUND))) {
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.num_pts = point->pt_lists[i].num_pts;
		pgonPtList.pts.f2d = point->pt_lists[i].pts.f2d;
		pgonFctList.facets.color_facets = (Xgl_color_facet *)fcol;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				     &pgonFctList);
		ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
		continue; //don't process this one, go to the next
	    }
	    
	    Xgl_pt_f2h *base = (Xgl_pt_f2h*) 
		((char*) point->pt_lists[i].pts.f2d + point->geom_offset);

	    //TODO: optimize on equal facet colors (so ColorMapper used less)
	    if(ftype & XGL_F__CLR) {
		cmap->getColorMapper()(cmap,fcol,&icolor,TRUE);
		hardware->setFcolor(icolor);
	    }

	    //set up rest of polygon
	    Xgl_pt_f2h *start = base;
	    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //in case s/w draws this quad

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = base->x;

		    rest = start; //save place for swp override
		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FQUADABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FQUADABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FQUADABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //in case s/w draws this triangle

		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = base->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = base->x;

		    rest = start; //save place for swp override
		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_f2h*, point->pt_size); //start++
		    
		    if (ptype_hom) {
			TEC_FLOAT(tec, L_TEC_FTRIABSW) = base->w;
			TEC_FLOAT(tec, L_TEC_FTRIABSZ) = 0.0;
		    }
		    TEC_FLOAT(tec, L_TEC_FTRIABSY) = start->y;
		    TEC_FLOAT(tec, L_TEC_FTRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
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
			    pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			    pgonFctList.facets.color_facets = 
				(Xgl_color_facet *)fcol;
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
			pgonPtList.pts.f2d = (Xgl_pt_f2d*)sw_prim; 
			pgonFctList.facets.color_facets = 
						(Xgl_color_facet *)fcol; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, 
							TRUE, FALSE);
		    }
		}
	    }
	    //Now, draw edge
	    ctx->assignCurStrokeAsEdge(); //setup edge attributes
	    apidataptr->point_data.pt_lists = &point->pt_lists[i]; //current
	    hardware->setLineRop(ctx->getRop()); //to restore rop from polyline
	    itfMgr->li1MultiPolyline(&edgePrimData, FALSE, FALSE);
	    hardware->setSurfRop(ctx->getRop()); //to restore rop from polyline
	}
    } else { //points must be integer
	Xgl_pt_i2h* rest; //rest of point list (for s/w override)
	//Loop over each polygon
	for (Xgl_usgn32 i = 0; i < point->num_pt_lists;i++, 
	     XGLI_INCR(fcol, Xgl_color*, cstep)) {
	    if(point->pt_lists[i].num_pts < 3) continue; //skip this one

	    if(!user_flags && !(mspCache[i] & 
		 (XGL_PGON_SIDES_ARE_3 |
		  XGL_PGON_TRISTAR |
		  XGL_PGON_CONV_ONEBOUND))) {
		//Not winunlocking on purpose, is this right? TODO
		pgonPtList.num_pts = point->pt_lists[i].num_pts;
		pgonPtList.pts.i2d = point->pt_lists[i].pts.i2d;
		pgonFctList.facets.color_facets = (Xgl_color_facet *)fcol;
		pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
				     &pgonFctList);
		ctx->getItfMgr()->li1Polygon(&pgonPdata, TRUE, FALSE);
		continue; //don't process this one, go to the next
	    }
	    
	    Xgl_pt_i2h *base = (Xgl_pt_i2h*) 
		((char*) point->pt_lists[i].pts.i2d + point->geom_offset);

	    //TODO: optimize on equal facet colors (so ColorMapper used less)
	    if(ftype & XGL_F__CLR) {
		cmap->getColorMapper()(cmap,fcol,&icolor,TRUE);
		hardware->setFcolor(icolor);
	    }
	    //set up rest of polygon
	    Xgl_pt_i2h *start = base;
	    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

	    //until remain == 0
	    for(Xgl_usgn32 remain = point->pt_lists[i].num_pts;remain;){
		if(remain > 3) { //draw a quad
		    pgonPtList.num_pts = 4; //in case s/w draws this quad

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSY) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = base->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = base->x;

		    rest = start; //save start for swp override
		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSY) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSY) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_IQUADABSY) = base->w;
			TEC_INT(tec, L_TEC_IQUADABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_IQUADABSY) = start->y;
		    TEC_INT(tec, L_TEC_IQUADABSX) = start->x;
		    if(remain == 4)
			remain -= 4; //last quad
		    else
			remain -= 2; //not the last quad
		} else if(remain == 3) { //draw a triangle
		    pgonPtList.num_pts = 3; //in case s/w draws this triangle

		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_ITRIABSY) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = base->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = base->x;

		    rest = start; //save start for swp override
		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_ITRIABSY) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;

		    XGLI_INCR(start, Xgl_pt_i2h*, point->pt_size); //start++
		    
		    if (ptype_hom) {
			TEC_INT(tec, L_TEC_ITRIABSY) = base->w;
			TEC_INT(tec, L_TEC_ITRIABSX) = 0;
		    }
		    TEC_INT(tec, L_TEC_ITRIABSY) = start->y;
		    TEC_INT(tec, L_TEC_ITRIABSX) = start->x;
		    remain -= 3;
		} else { //degenerate polygon, skip
		    continue;
		}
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
			    //copy first point
			    memcpy(sw_prim, base, (size_t)point->pt_size);
			    if(pgonPtList.num_pts == 4) { //a quad
				memcpy(&sw_prim[point->pt_size], rest,
				       (size_t)(point->pt_size * 3));
			    } else { //a triangle
				memcpy(&sw_prim[point->pt_size], rest,
				       (size_t)(point->pt_size * 2));
			    }
			    //array to load
			    pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			    pgonFctList.facets.color_facets = 
				(Xgl_color_facet *)fcol;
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
			//copy first point
			memcpy(sw_prim, base, (size_t)point->pt_size);
			if(pgonPtList.num_pts == 4) { //a quad
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 3));
			} else { //a triangle
			    memcpy(&sw_prim[point->pt_size], rest,
				   (size_t)(point->pt_size * 2));
			}
			//array to load
			pgonPtList.pts.i2d = (Xgl_pt_i2d*)sw_prim; 
			pgonFctList.facets.color_facets = 
						(Xgl_color_facet *)fcol; 
			pgonPdata.setApiData(1,NULL,NULL,NULL,&pgonPtList,
					     &pgonFctList);
			ctx->getItfMgr()->li1MultiSimplePolygon(&pgonPdata, 
								TRUE,
								FALSE);
		    }
		}
	    }
	    //Now, draw edge
	    ctx->assignCurStrokeAsEdge(); //setup edge attributes
	    apidataptr->point_data.pt_lists = &point->pt_lists[i]; //current
	    hardware->setLineRop(ctx->getRop()); //to restore rop from polyline
	    itfMgr->li1MultiPolyline(&edgePrimData, FALSE, FALSE);
	    hardware->setSurfRop(ctx->getRop()); //to restore rop from polyline
	}
    }

    return 1;  // Return successful
}
