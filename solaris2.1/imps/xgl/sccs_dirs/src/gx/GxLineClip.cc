/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GxLineClip.cc	1.4	92/10/27 SMI"	/* SOURCE	*/

#include "xgli/SysState.h"
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/StrokeGroup3d.h"
#include "xgli/Drawable.h"
#include "xgli/RasterWin.h"
#include "xgli/ViewCache3d.h"
#include "xgli/Utils3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/Device.h"
#include "xgli/Transform.h"
#include "DpCtxGx.h" 
#include "DpCtx3dGx.h" 


int XglDpCtx3dGx::lineClip3d(Xgl_pt_f3h		*pt1,
			     int		pt_size,
			     Xgl_usgn32		pt_hom,
			     const Xgl_irect	*cliprect,
			     int		status1)
{
    TRACE("XglDpCtx3dGx::lineClip3d");

    // check for if this is an exception we can handle,
    // otherwise pass it off to the 2D clipper
    if (!(status1 & L_FBC_TEC_INTERSECT)) {
	return XglDpCtxGx::lineClip2d(cliprect, status1);
    }

    GxAddr	tec  = hardware->getTec();
    GxAddr	fbc  = hardware->getFbc();
    Xgl_usgn32	save_vdc_matrix;
    int		drawstat;
    int		retval1=0;		// default is unsuccessful
    int		retval2=0;		// default is unsuccessful

    Xgl_pt_f3h		*pt2 = (Xgl_pt_f3h *)((char *)pt1 + pt_size);

    float		p1[4], p2[4];
    Xgli_point_list	opl;
    float		opl_space[8];	// enough to hold 2 hom points

    // read transformed point 2 from TEC registers
    p2[0] = TEC_FLOAT(tec, L_TEC_DATA04);
    p2[1] = TEC_FLOAT(tec, L_TEC_DATA05);
    p2[2] = TEC_FLOAT(tec, L_TEC_DATA06);
    p2[3] = (pt_hom || !viewGrpItf->getParallelProj()) ?
		    TEC_FLOAT(tec, L_TEC_DATA07) : 1.0;

    // write point 1 into TEC so it will get transformed
    if (pt_hom)
	TEC_FLOAT(tec, L_TEC_FLINEABSW) = pt1->w;
    TEC_FLOAT(tec, L_TEC_FLINEABSZ) = pt1->z;
    TEC_FLOAT(tec, L_TEC_FLINEABSY) = pt1->y;
    TEC_FLOAT(tec, L_TEC_FLINEABSX) = pt1->x;

    // set the VDC_MATRIX data type to INTERNAL0 to ensure that when
    // we read point 1 back, the transformation will have finished
    save_vdc_matrix = tec[L_TEC_VDC_MATRIX];
    tec[L_TEC_VDC_MATRIX] = L_VDC_DATA_TYPE(L_TEC_VDC_INTRNL0);
    tec[L_TEC_VDC_MATRIX] = save_vdc_matrix;

    // read back transformed point 1
    p1[0] = TEC_FLOAT(tec, L_TEC_DATA04);
    p1[1] = TEC_FLOAT(tec, L_TEC_DATA05);
    p1[2] = TEC_FLOAT(tec, L_TEC_DATA06);
    p1[3] = (pt_hom || !viewGrpItf->getParallelProj()) ?
		    TEC_FLOAT(tec, L_TEC_DATA07) : 1.0;

    // in case this last load set any exception bits
    hardware->restoreGxStatus(tec_clipcheck);

    opl.geom_ptr.base_ptr  = opl_space;
    opl.geom_ptr.step_size = 16;

    // clip to +W
    volume_clip(p1, p2, &opl, FALSE);

    if (opl.current_num_points==0) {
	// the vector is totally outside the viewing volume
	retval1=1;	//indicate success
    } else {

	// now we're ready to scale and offset
	const Xgli_matrix_f4x4  *mat = (const Xgli_matrix_f4x4 *)
			    viewGrpItf->getCcToDc()->getMatrixFloat();

	// store point 1 to FBC
	fbc[L_FBC_ILINEABSY] =
		Xgl_usgn32(opl_space[1] * (*mat)[1][1] + (*mat)[3][1] + 0.5);
	fbc[L_FBC_ILINEABSX] =
		Xgl_usgn32(opl_space[0] * (*mat)[0][0] + (*mat)[3][0] + 0.5);

	// store point 2 to FBC
	fbc[L_FBC_ILINEABSY] =
		Xgl_usgn32(opl_space[5] * (*mat)[1][1] + (*mat)[3][1] + 0.5);
	fbc[L_FBC_ILINEABSX] =
		Xgl_usgn32(opl_space[4] * (*mat)[0][0] + (*mat)[3][0] + 0.5);

	// try to draw the line
	if ((drawstat = (int)fbc[L_FBC_DRAWSTATUS]) < 0)
	    while(drawstat & L_FBC_FULL)
		drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	if (drawstat < 0) {
	    // still might be able to recover from FBC clip failure
	    hardware->restoreGxStatus(tec_clipcheck);
	    retval1 = lineClip2d(cliprects, drawstat);
	} else {
	    retval1 = 1;
	}
    }

    if (! ctx->getViewClipPlusWOnly()) {

	// then we need to clip to -W also
	volume_clip(p1, p2, &opl, TRUE);

	if (opl.current_num_points==0) {
	    // the vector is totally outside the viewing volume
	    retval2=1;	//indicate success
	} else {

	    // now we're ready to scale and offset
	    const Xgli_matrix_f4x4  *mat = (const Xgli_matrix_f4x4 *)
				viewGrpItf->getCcToDc()->getMatrixFloat();

	    // store point 1 to FBC
	    fbc[L_FBC_ILINEABSY] =
		    Xgl_usgn32(opl_space[1] * (*mat)[1][1] + (*mat)[3][1] +0.5);
	    fbc[L_FBC_ILINEABSX] =
		    Xgl_usgn32(opl_space[0] * (*mat)[0][0] + (*mat)[3][0] +0.5);

	    // store point 2 to FBC
	    fbc[L_FBC_ILINEABSY] =
		    Xgl_usgn32(opl_space[5] * (*mat)[1][1] + (*mat)[3][1] +0.5);
	    fbc[L_FBC_ILINEABSX] =
		    Xgl_usgn32(opl_space[4] * (*mat)[0][0] + (*mat)[3][0] +0.5);

	    // try to draw the line
	    if ((drawstat = (int)fbc[L_FBC_DRAWSTATUS]) < 0)
		while(drawstat & L_FBC_FULL)
		    drawstat = (int)fbc[L_FBC_DRAWSTATUS];

	    if (drawstat < 0) {
		// still might be able to recover from FBC clip failure
		hardware->restoreGxStatus(tec_clipcheck);
		retval2 = lineClip2d(cliprects, drawstat);
	    } else {
		retval2 = 1;
	    }
	}
    } else {
	retval2 = 1;
    }

    // clear out any old junk from the TEC
    hardware->restoreGxStatus(tec_clipcheck);

    // write back point 2 to the TEC
    if (pt_hom)
	TEC_FLOAT(tec, L_TEC_FLINEABSW) = pt2->w;
    TEC_FLOAT(tec, L_TEC_FLINEABSZ) = pt2->z;
    TEC_FLOAT(tec, L_TEC_FLINEABSY) = pt2->y;
    TEC_FLOAT(tec, L_TEC_FLINEABSX) = pt2->x;

    return (retval1 & retval2);    // signal failure if either vector failed
}





//if fbc failure was because both ends of vector are clipped,
//try sw clipping and rerendering via fbc
//NOTE: we only get here if #(clip rects)==1.  This code can't be
//used for partially obscured windows, since it isn't pixel perfect

int XglDpCtxGx::window_clip(int *x1, int *y1, int *x2, int *y2, const Xgl_irect *cliprect)
{
    TRACE("  window_clip");

    float slope, invslope;

    TRACE("fbc sw window_clip");
    if(*x1 == *x2){
        //infinite slope
        if(*x1 < cliprect->xmin)
            *x1 = *x2 = (int)cliprect->xmin;
        else if(*x1 > cliprect->xmax)
            *x1 = *x2 = (int)cliprect->xmax;

        invslope = 0.0;

    } else {
        slope = ((float)*y2 - (float)*y1) / ((float)*x2 - (float)*x1);
        invslope = 1.0/slope;

        if(*x1 < cliprect->xmin){
            *y1 = (int)(*y1 + slope*(cliprect->xmin - *x1) +0.5);
            *x1 = (int)cliprect->xmin;
        } else if (*x1 > cliprect->xmax){
            *y1 = (int)(*y1 + slope*(cliprect->xmax - *x1) +0.5);
            *x1 = (int)cliprect->xmax;
        }
        if(*x2 < cliprect->xmin){
            *y2 = (int)(*y2 + slope*(cliprect->xmin - *x2) +0.5);
            *x2 = (int)cliprect->xmin;
        } else if (*x2 > cliprect->xmax){
            *y2 = (int)(*y2 + slope*(cliprect->xmax - *x2) +0.5);
            *x2 = (int)cliprect->xmax;
        }
    }

    if(*y1 < cliprect->ymin){
        if(*y2 < cliprect->ymin)
            return 0;       //line totally clipped
    }
    if(*y1 > cliprect->ymax){
        if(*y2 > cliprect->ymax)
            return 0;       //line totally clipped
    }

    if(*y1 == *y2){
        //zero slope
        if(*y1 < cliprect->ymin)
            *y1 = *y2 = (int)cliprect->ymin;
        else if(*y1 > cliprect->ymax)
            *y1 = *y2 = (int)cliprect->ymax;

    } else {
        if(*y1 < cliprect->ymin){
            *x1 = (int)(*x1 + invslope*(cliprect->ymin - *y1) +0.5);
            *y1 = (int)cliprect->ymin;
        } else if (*y1 > cliprect->ymax){
            *x1 = (int)(*x1 + invslope*(cliprect->ymax - *y1) +0.5);
            *y1 = (int)cliprect->ymax;
        }
        if(*y2 < cliprect->ymin){
            *x2 = (int)(*x2 + invslope*(cliprect->ymin - *y2) +0.5);
            *y2 = (int)cliprect->ymin;
        } else if (*y2 > cliprect->ymax){
            *x2 = (int)(*x2 + invslope*(cliprect->ymax - *y2) +0.5);
            *y2 = (int)cliprect->ymax;
        }
    }
    return 1;
}

int XglDpCtxGx::lineClip2d(const Xgl_irect *cliprect, int status1)
{
    TRACE("XglDpCtxGx::lineClip2d");

    Xgl_usgn32 ix;
    int x1, y1, x2, y2;
    int x2sav, y2sav;
    int winx, winy;
    GxAddr tec,fbc;
    int status;

    if(status1 &
    (L_FBC_FULL|L_FBC_TEC_EXCEPTION|L_FBC_UNSUPPORTED_ATTR|L_FBC_ACC_OVERFLOW))
        return 0;   //some other error, do in sw

    tec = hardware->getTec() ;
    fbc = hardware->getFbc() ;

    if((status1 & (L_FBC_DRAW_SOFTWARE|L_FBC_DRAW_INTERSECT))
    != (L_FBC_DRAW_SOFTWARE|L_FBC_DRAW_INTERSECT))
        return 0;   //some other error, do in sw

    //get the raster offset
    //TODO: cache these in the context when we compute the merged clip list
    winx = (int)fbc[L_FBC_RASTEROFFX];
    winy = (int)fbc[L_FBC_RASTEROFFY];

    //read back xformed points from fbc
    //get register index; to figure out what regs to read from FBC
    ix = (fbc[L_FBC_MISC] & 0x30) >> 4;

    //get line endpoint coords from FBC; line from (x1,y1) to (x2,y2)
    switch (ix) {
    case 0:
        x1=(int)fbc[L_FBC_X2]; 
        y1=(int)fbc[L_FBC_Y2];
        x2sav=x2=(int)fbc[L_FBC_X3]; 
        y2sav=y2=(int)fbc[L_FBC_Y3];
        break;
    case 1:
        x1=(int)fbc[L_FBC_X3]; 
        y1=(int)fbc[L_FBC_Y3];
        x2sav=x2=(int)fbc[L_FBC_X0]; 
        y2sav=y2=(int)fbc[L_FBC_Y0];
        break;
    case 2:
        x1=(int)fbc[L_FBC_X0]; 
        y1=(int)fbc[L_FBC_Y0];
        x2sav=x2=(int)fbc[L_FBC_X1]; 
        y2sav=y2=(int)fbc[L_FBC_Y1];
        break;
    case 3:
        x1=(int)fbc[L_FBC_X1]; 
        y1=(int)fbc[L_FBC_Y1];
        x2sav=x2=(int)fbc[L_FBC_X2]; 
        y2sav=y2=(int)fbc[L_FBC_Y2];
    }

    status = window_clip(&x1, &y1, &x2, &y2, cliprect);
    if(status){ // status==0 means totally clipped
            fbc[L_FBC_ILINEABSY] = y1-winy;	//the RASTEROFF registers
            fbc[L_FBC_ILINEABSX] = x1-winx;	//will add back winx/winy
            fbc[L_FBC_ILINEABSY] = y2-winy;
            fbc[L_FBC_ILINEABSX] = x2-winx;

            //now retry drawing the line
            XGLI_GX_DRAW(fbc,&status);

            //restore original second coordinate to FBC
            fbc[L_FBC_ILINEABSY] = y2sav-winy;
            fbc[L_FBC_ILINEABSX] = x2sav-winx;
    }

    //TODO: make sure clipcheck is reset


    return (status >= 0);   //returns 1 if drew OK, or line all clipped
}


// TODO: this code was taken from Swp3dClipPline.cc because it was a
// private function at FCS.  This needs to be a public function so
// other pipelines may use it.
//
// Modifications:
//	stripped out anything to do with XGL__CLR

#include "xgli/PrimData.h"
#include "../swp/include/SwpCtx3dDef.h"
#include "../swp/include/SwpUtils.h"

#define XGLI_LOAD_MC3_TO_DC(m)  XGLI_LOAD_MC_TO_CC(m)
 
#define XGLI_TRANSFORM_MC3_TO_DC(p, x, y, z, w) \
                                XGLI_TRANSFORM_MC3_TO_CC(p, x, y, z, w)
#define XGLI_TRANSFORM_MC4_TO_DC(p, x, y, z, w) \
                                XGLI_TRANSFORM_MC4_TO_CC(p, x, y, z, w)



void XglDpCtx3dGx::volume_clip(
    float             *p1,
    float             *p2,
    Xgli_point_list*  opl,
    Xgl_boolean       clip_neg_w)
{
    Xgl_pt_f3d*		dp;
    Xgl_boolean		clip_segm;
    float		lambda, u, mu_0, mu_1;
    float		clip_planes[6];
    float		planes[6];
    float		w;
    int			i, cc1, cc2;
    Xgl_usgn32          cmask = (Xgl_usgn32) viewGrpItf->getVclipActivity();
    const Xgl_bounds_d3d& bounds = viewGrpItf->getVclipBoundsDc();

//  all we care about now is +/-z
//  planes[0] = bounds.xmin;
//  planes[1] = bounds.xmax;
//  planes[2] = bounds.ymin;
//  planes[3] = bounds.ymax;
//  planes[4] = bounds.zmin;
//  planes[5] = bounds.zmax;

    planes[0] = -1.0;
    planes[1] = 1.0;
    planes[2] = -1.0;
    planes[3] = 1.0;
    planes[4] = 0.0;
    planes[5] = 1.0;

    dp = (Xgl_pt_f3d*) opl->geom_ptr.base_ptr;

    if (clip_neg_w) {
	p1[0] = -p1[0];
	p1[1] = -p1[1];
	p1[2] = -p1[2];
	p1[3] = -p1[3];

	p2[0] = -p2[0];
	p2[1] = -p2[1];
	p2[2] = -p2[2];
	p2[3] = -p2[3];
    }

    //
    //  Calculate the clip-code for the first point, and setup the clip
    //  bounds.
    //
    cc1 = 0;

    for (i = 0; i < 6; i++) {
	u = p1[i >> 1] - planes[i]*p1[3];
	clip_planes[i] = u;
	if ((cmask >> i) & 0x01) {
	    if (i & 0x01)
		cc1 |= (int) (u > 0.0) << i;
	    else
		cc1 |= (int) (u < 0.0) << i;
	}
    }

    //
    //  If this point is inside, then save it.
    //
    if (! cc1) {
	dp->x = p1[0] / p1[3];
	dp->y = p1[1] / p1[3];
	dp->z = p1[2] / p1[3];
	XGLI_INCR(dp, Xgl_pt_f3d*, opl->geom_ptr.step_size);
    }

    //
    //  Now for the second point.
    //
    cc2 = 0;
    clip_segm = 1;
    mu_0 = 0.0;
    mu_1 = 1.0;

    for (i = 0; i < 6; i++) {
	u = p2[i >> 1] - planes[i]*p2[3];
	if ((cmask >> i) & 0x01) {
	    if (i & 0x01)
		cc2 |= (int) (u > 0.0) << i;
	    else
		cc2 |= (int) (u < 0.0) << i;
	    if (clip_segm) {
		if (((int)(cc1 ^ cc2) >> i) & 0x01) {
		    lambda = clip_planes[i];
		    lambda = lambda / (lambda - u);
		    if (cc2 >> i) {
			if (mu_1 > lambda)
			    mu_1 = lambda;
		    } else {
			if (mu_0 < lambda)
			    mu_0 = lambda;
		    }
		} else
		    clip_segm = ! (cc2 >> i);
		clip_segm = (clip_segm && (mu_0 < mu_1));
	    }
	}
	clip_planes[i] = u;
    }

    //
    //  Save the clipped output, provided the line hasn't been clipped
    //  completely away.
    //
    if (clip_segm) {
	if (mu_0 > 0.0) {
	    w = p1[3] + mu_0 * ((double) p2[3] - p1[3]);
	    dp->x = (p1[0] + mu_0 * ((double) p2[0] - p1[0])) / w;
	    dp->y = (p1[1] + mu_0 * ((double) p2[1] - p1[1])) / w;
	    dp->z = (p1[2] + mu_0 * ((double) p2[2] - p1[2])) / w;
	    XGLI_INCR(dp, Xgl_pt_f3d*, opl->geom_ptr.step_size);
	}
	if (mu_1 < 1.0) {
	    w = p1[3] + mu_1 * ((double) p2[3] - p1[3]);
	    dp->x = (p1[0] + mu_1 * ((double) p2[0] - p1[0])) / w;
	    dp->y = (p1[1] + mu_1 * ((double) p2[1] - p1[1])) / w;
	    dp->z = (p1[2] + mu_1 * ((double) p2[2] - p1[2])) / w;
	} else {
	    dp->x = p2[0] / p2[3];
	    dp->y = p2[1] / p2[3];
	    dp->z = p2[2] / p2[3];
	}
	opl->current_num_points = 2;
    } else
	opl->current_num_points = 0;
}
