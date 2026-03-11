/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2TriRend.cc	1.18	92/10/23 SMI"

#include <math.h>
#include "xgl/xgl.h"
#include "xgli/Device.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h"


/****************************************************************************\
*                                                                            *
*  Swp3dLi2TriRend.cc:                                                       *
*      Scan conversion code for triangles - ported from Leo simulator        *
*          hsim/lf_algs_tri.c 1.24 92/03/18                                  *
*          	- process_rgb_tri()                                          *
*          hsim/leo48_accel.c 1.9 92/03/26                                   *
*          	- ld48_triangle()                                            *
*                                                                            *
*      XglSwpCtx3dDef::processTriangle()                                     *
*                                                                            *
*      Note:                                                                 *
*          This routines scan convert triangles regardless of:               *
*                                                                            *
* 	      color interpolation    - not needed for single color on        *
*                                       whole facet                          *
*              color tyeps            - Index or RGB                         *
* 	      Z buffer (HLHSR) mode  - on or off                             *
*                                                                            *
*          NOTE: Will break the inner loops to make several process routines *
*                when this is done:                                          *
*                                                                            *
*          		processTriangle()                                    *
*          		processRgbZBufTri()                                  *
*          		processRgbTri()                                      *
*          		processIdxZBufTri()                                  *
*          		processIdxTri()                                      *
*                                                                            *
\****************************************************************************/


void 
XglSwpCtx3dDef::processTriangle 
               (Xgl_pt_f3d* tpt[],	         // array of 3 vertices
                Xgl_color*  color[],	         // array of 3 vertex colors
                const Xgl_color*  facet_color,   // non-NULL if single color
                float             z_offset,
                Xgl_boolean       do_retained
               )
{

    // TODO: 
    Xgl_boolean    picked;	// what to do?
    // TOOD: data mapping stuff!!!

    Xgl_pt_f3d*    temp;
    Xgl_color*     temp_color;		// swap pointer for color
    float          dx13, dy13, dz13;
    float          dx12, dy12, dx23, dy23;
    float          etoe;	/* ratio of dy23 to dy13 */
    /* pp = projection point; the point at which vertex 2 projects onto edge 13*/
    float          x_at_pp;
    float          dx3pp, dx2pp;        /* delta x from point N to pp */
    float          result1;             // Results of swap_rr test 1
    float          result2;             // Results of swap_rr test 2
    float          result3;             // Results of swap_rr test 3
    int            swap_rr_bits;        // Swap RR bits

    // Use double to avoid precision lost.  Bugid 1103256, 1103254 
    // They are used inside the scan conversion loops for the accumulators
    double         start_dy;
    double         inv_dy13, inv_dx2pp;
    double         new_x1, new_x2;
    double         new_startx, new_starty, new_startz;
    double         inv_slope12, inv_slope13, inv_slope23;

        // Z and color data
    double         dzDx, dzDy;
    double         drDx, dgDx, dbDx;
    double         drDy, dgDy, dbDy;
    double         diDx, diDy;

    // fields in Leo Ld_triangle structure
    Xgl_sgn32      count12;		// # of lines convered by edge12
    Xgl_sgn32      count13;		// # of lines convered by edge13
                                        //    exit while loop when -ve
    Xgl_usgn32     scan_dir;            // scan direction:
                                        //     0: right to left, dx = -1
                                        //     1: left to right, dx = 1

    // z data
    float  z_at_pp;
    float  dz2pp;
  
    // RGB color data
    float  dr13, dg13, db13;
    float  r_at_pp, g_at_pp, b_at_pp;
    float  dr2pp, dg2pp, db2pp;          /* delta color from point 2 to pp */
    float  new_startr, new_startg, new_startb;

    // Index color data
    float  di13;
    float  i_at_pp;
    float  di2pp;
    float  new_starti;

    // color mode
    Xgl_boolean index_color = itfMgr->getDevice()->getColorType() == XGL_COLOR_INDEX;
    
    TRACE("XglSwpCtx3dDef::processTriangle");

    // Set up incremental DDA drawing parameters

    /*
     * SECTION 1: Vertex sort according to y; pt 1 has least y
     *            tpt[0]->y <= tpt[1]->y <= tpt[2]->y
     */
 
    result1 = tpt[0]->y - tpt[2]->y;
    result2 = tpt[1]->y - tpt[2]->y;
    result3 = tpt[0]->y - tpt[1]->y;
    swap_rr_bits = ((result3 > 0.0 ? 1 : 0) |
        (result2 > 0.0 ? 2 : 0) |
        (result1 > 0.0 ? 4 : 0));
 
    switch (swap_rr_bits) {
    case 0:                 /* All stay in the same chairs (1 2 3) */
        break;
 
    case 1:                 /* Swap r8-15/r16-23 (2 1 3) */
        temp   = tpt[1];
        tpt[1] = tpt[0];
        tpt[0] = temp;
        
        if (!facet_color) { // swap color pointers also
            temp_color = color[1];
            color[1]   = color[0];
            color[0]   = temp_color;
        }
        break;
 
    case 2:                 /* Swap r16-23/r24-31 (1 3 2) */
        temp   = tpt[2];
        tpt[2] = tpt[1];
        tpt[1] = temp;

        if (!facet_color) { // swap color pointers also
            temp_color = color[2];
            color[2]   = color[1];
            color[1]   = temp_color;
        }
        break;
 
    case 3:
        // TODO: Internal Error?
        TRACE("SWAP_RR 3 can't happen");
        break;
 
    case 4:
        // TODO: Internal Error?
        TRACE("SWAP_RR 4 can't happen");
        break;
 
    case 5:                 /* 8<-16, 16<-24, 24<-8 (2 3 1) */
        temp   = tpt[0];
        tpt[0] = tpt[1];
        tpt[1] = tpt[2];
        tpt[2] = temp;

        if (!facet_color) { // swap color pointers also
            temp_color = color[0];
            color[0]   = color[1];
            color[1]   = color[2];
            color[2]   = temp_color;
        }
        break;
 
    case 6:                 /* 8<-24, 16<-8, 24<-16 (3 1 2) */
        temp   = tpt[0];
        tpt[0] = tpt[2];
        tpt[2] = tpt[1];
        tpt[1] = temp;

        if (!facet_color) { // swap color pointers also
            temp_color = color[0];
            color[0]   = color[2];
            color[2]   = color[1];
            color[1]   = temp_color;
        }
        break;
 
    case 7:                 /* 8<-24, 16<-16, 24<-8 (3 2 1) */
        temp   = tpt[0];
        tpt[0] = tpt[2];
        tpt[2] = temp;

        if (!facet_color) { // swap color pointers also
            temp_color = color[0];
            color[0]   = color[2];
            color[2]   = temp_color;
        }
        break;
    }
 

    /*
     * SECTION 2: Check for subpixel triangles
     */
 
    // # lines covered by edges 12 and 13 
    // TODO: assumption valid?
    // this assumes that y is always >= 0
    // make sure we get the floor value 

    count12 = XGLI_FLOOR_INT(tpt[1]->y) - XGLI_FLOOR_INT(tpt[0]->y);
    count13 = XGLI_FLOOR_INT(tpt[2]->y) - XGLI_FLOOR_INT(tpt[0]->y);

    if (count13 == 0 ||		// pts 1, 2, and 3 on the same y
        (XGLI_FLOOR_INT(tpt[0]->x) == XGLI_FLOOR_INT(tpt[1]->x)) && (XGLI_FLOOR_INT(tpt[1]->x) == XGLI_FLOOR_INT(tpt[2]->x))
                                // pts 1, 2 and 3 on the same x
       )  		
        // degenerate triangle, don't draw anything
        return;
    

  /*
   * SECTION 3: Determine coordinates and color for new start points
   */

    /* Calc inv_slope of edge 13 */

    // dx's and dy's will be negative but they compensate one another
    // so that's fine

    dx13 = tpt[0]->x - tpt[2]->x;
    dy13 = tpt[0]->y - tpt[2]->y;
    inv_dy13 = 1.0 / dy13;          /* dy13 is != 0 from test above */
    inv_slope13 = dx13 * inv_dy13;

    /* Calc y for new start point and delta y from new to old start point
*/
    // make sure that we always get the next scan line to avoid overlapping
    new_starty = XGLI_FLOOR_INT(tpt[0]->y + 1.0);	    

    start_dy = new_starty - tpt[0]->y;        /* Delta y from orig to new start */

    /* Calc x for new start point */
    new_startx = tpt[0]->x + start_dy * inv_slope13;

    /* Calc z for new start point */
    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
        dz13 = tpt[0]->z - tpt[2]->z;
        dzDy = dz13 * inv_dy13;
        new_startz = tpt[0]->z + start_dy * dzDy + double(z_offset);
    }

    /* Set up color interpolation if needed */
    if (facet_color == NULL) {	// need color interpolation
        if (index_color) {
            /* Calc index for new start point */
            // Beware of unsigned promotion!!
            di13 = (float)((int)color[0]->index - (int)color[2]->index);
            diDy = di13 * inv_dy13;
            /* don't adjust color for sub-pixel. just add 0.5 to ensure
	       final index value is reached -- avoids fixed-point errors.
	       
	       old code: new_starti = color[0]->index + start_dy * diDy;
	     */
            new_starti = color[0]->index + 0.5;
        }
        else {	// RGB - TODO: ignore GRAY scale?
            /* Calc r for new start point */
            dr13 = color[0]->rgb.r - color[2]->rgb.r;
            drDy = dr13 * inv_dy13;
            new_startr = color[0]->rgb.r + start_dy * drDy;
    
            /* Calc G for new start point */
            dg13 = color[0]->rgb.g - color[2]->rgb.g;
            dgDy = dg13 * inv_dy13;
            new_startg = color[0]->rgb.g + start_dy * dgDy;
    
            /* Calc B for new start point */
            db13 = color[0]->rgb.b - color[2]->rgb.b;
            dbDy = db13 * inv_dy13;
            new_startb = color[0]->rgb.b + start_dy * dbDy;
        }
    }


    /*
     * SECTION 4: Calc slopes for edges 12 and 23
     *            Calc no scan lines covered by 12 and 23
     *            Calc start x for edge 12
     *            Start x for edge 23
     */

    /* Calc slope for edge 12 and x for point opposite new start vert */
    dx12 = tpt[0]->x - tpt[1]->x;
    dy12 = tpt[0]->y - tpt[1]->y;

    /* Calc slope for edge23 and no of whole scan line covered by 23 */
    dx23 = tpt[1]->x - tpt[2]->x;
    dy23 = tpt[1]->y - tpt[2]->y;
    inv_slope23 = dx23 * 1.0 / dy23;
    new_x2 = tpt[1]->x + (XGLI_FLOOR(tpt[1]->y + 1.0) - tpt[1]->y) * inv_slope23;


    /*
     * SECTION 5: New values at projecton point
     */
 
    /* calc RGB/Index/z at point where edge 23 projects to 13 */
    // etoe: edge to edge
    etoe = dy23 * inv_dy13;

    dx3pp = dy23 * inv_slope13;
    x_at_pp = tpt[2]->x + dx3pp;      /* tpt[2]->x + or tpt[0]->x + ?? */
    dx2pp = fabs(tpt[1]->x - x_at_pp);

    /* calc dz/dx for entire triangle */
    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
        // this line moved from above
        z_at_pp = tpt[2]->z + etoe * dz13;    /* z at projection point */
        dz2pp = tpt[1]->z - z_at_pp;
        dzDx = dz2pp * 1.0 / dx2pp;
    }

    if (count12 == 0) {
        inv_slope12 = 0.0;          /* Horizontal, #'s here don't count */
        new_x1 = 0.0;
    }
    else {
        inv_slope12 = dx12 * 1.0 / dy12;
        new_x1 = tpt[0]->x + start_dy * inv_slope12;
    }
    if (tpt[1]->x > x_at_pp)          /* Determine scan direction */
        scan_dir = 1;		    // LD_TRIANGLE_RIGHT
    else
        scan_dir = 0;		    // LD_TRIANGLE_LEFT

    inv_dx2pp = 1.0 / dx2pp;

    if (facet_color == NULL)	{   // need color interpolation
        if (index_color) {
            // Calc index at project point
            i_at_pp = (float)color[2]->index + etoe * di13;

            // Calc delta Index for triangle
            di2pp = (float)color[1]->index - i_at_pp;
            diDx = di2pp * inv_dx2pp;
        }
        else {  // TODO: ignore GRAY scale?
            /* Calc rgb at projection point */
            r_at_pp = color[2]->rgb.r + etoe * dr13;
            g_at_pp = color[2]->rgb.g + etoe * dg13;
            b_at_pp = color[2]->rgb.b + etoe * db13;

            /* Calc delta RGB for triangle */
            dr2pp = color[1]->rgb.r - r_at_pp;
            dg2pp = color[1]->rgb.g - g_at_pp;
            db2pp = color[1]->rgb.b - b_at_pp;
        
            drDx = dr2pp * inv_dx2pp;
            dgDx = dg2pp * inv_dx2pp;
            dbDx = db2pp * inv_dx2pp;
        }
    }


    // ---------- Leo code converts to fixed-point here ---------- //

    // CONTINUE with leo48_accel.c: ld48_triangle()

    // Edge walker accumulators have "_accum" suffix
    // Span interpolator accumulators have "si_" prefix
    double         dxedv;                  // Temporary internal value 
    Xgl_sgn32      ct12_accum,             // num of scan lines left
                   ct13_accum; 	   	   // num of scan lines processed

    // edge walker accumulators
    double         us_accum;		   // major axis start accum
    double         ue_accum;		   // major axis end accum
    double         ys_accum;

    double         z_accum;

    double         r_accum, g_accum, b_accum;
    double         i_accum;		   

    /* Initialize edge-walker address interpolator */
    us_accum = new_startx;
    ue_accum = new_x1;
    dxedv    = inv_slope12;
    ys_accum = new_starty;


    /* Initialize edge-walker ZRGBI interpolation unit */
    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
        z_accum = new_startz;
    }

    if (facet_color == NULL)    {   // need color interpolation
        if (index_color) {
            i_accum = new_starti;
        }
        else {	// TODO: ignore gray scale?
            r_accum = new_startr;
            g_accum = new_startg;
            b_accum = new_startb;
        }
    }

    /* Initialize edge-walker counters */
    ct12_accum = count12;

    /* Outer loop to feed the span interpolation section */

    // data for ld48_process_span(): use in inner while loop
    register double dist_uoff;	 /* Offset from start pixel to edge */
    register double uu;          /* X accumulation value */
    double tmp_num_x;		 // trap negative difference due to precision lost

    while (count13 > 0) {
    
        ct13_accum = 0;

        spanList.num_spans  =
            (count13 > SWP_MAX_SPAN)? SWP_MAX_SPAN : count13;

        count13 -= SWP_MAX_SPAN;

        while (ct13_accum < spanList.num_spans) {

            if (ct12_accum == 0) {
                ue_accum = new_x2;  /* Switch to alternate values */
                dxedv    = inv_slope23;
            }
    
            // From Leo hsim/leo48_accel.c: ld48_process_span()
            if (scan_dir == 0) {    /* Going right to left */
                dist_uoff = XGLI_FRACT(us_accum);
                uu = us_accum - dist_uoff;
                spanList.spans[ct13_accum].x_start = (Xgl_usgn32) uu;
                tmp_num_x = uu - XGLI_FLOOR(ue_accum);
                spanList.spans[ct13_accum].x_delta = -1;
            }
            else {                  /* Going left to right */
                dist_uoff = 1.0 - XGLI_FRACT(us_accum);
                uu = us_accum + dist_uoff;
                spanList.spans[ct13_accum].x_start = (Xgl_usgn32) uu;
                tmp_num_x = XGLI_FLOOR(ue_accum) - uu + 1;
                spanList.spans[ct13_accum].x_delta = 1;
            }

            // additional checking to trap negative tmp_num_x as a result
            // of floating-point arithmetic discrepancy
            if (tmp_num_x > 0) {
                spanList.spans[ct13_accum].num_x = (Xgl_usgn32)tmp_num_x;
                spanList.spans[ct13_accum].y_start = (Xgl_usgn32)ys_accum;

                // Z buffer specific stuff
                if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
                    spanList.spans[ct13_accum].z_start = XGLI_FLOAT_TO_FIX_Z(z_accum + dzDx * dist_uoff);
                    spanList.spans[ct13_accum].z_delta = XGLI_FLOAT_TO_FIX_Z(dzDx);
                    z_accum += dzDy;
                }
                    
                if (facet_color == NULL)    {   // need color interpolation
                    if (index_color) {
                        // covert to fixed xy format for Li3 to interpolate
                        /*
			   Don't used dist_uoff; just use i_accum to ensure final index
			   value is reached.
			   
			   spanList.spans[ct13_accum].color_start.index =
			      XGLI_FLOAT_TO_FIX_XY(i_accum + diDx * dist_uoff);
			 */
                        spanList.spans[ct13_accum].color_start.index = XGLI_FLOAT_TO_FIX_XY(i_accum);
                        spanList.spans[ct13_accum].color_delta.index = XGLI_FLOAT_TO_FIX_XY(diDx);
                        i_accum += diDy;
                    }
                    else {
                        spanList.spans[ct13_accum].color_start.rgb.r = r_accum + drDx * dist_uoff;
                        spanList.spans[ct13_accum].color_start.rgb.g = g_accum + dgDx * dist_uoff;
                        spanList.spans[ct13_accum].color_start.rgb.b = b_accum + dbDx * dist_uoff;
    
                        spanList.spans[ct13_accum].color_delta.rgb.r = drDx;
                        spanList.spans[ct13_accum].color_delta.rgb.g = dgDx;
                        spanList.spans[ct13_accum].color_delta.rgb.b = dbDx;
    
                        r_accum += drDy;
                        g_accum += dgDy;
                        b_accum += dbDy;
                    }
                }
            }
            else {	// 0 span - don't bother to assign the rest
			// I can throw the span away with another counter, but it's not worth it
			// as LI3 will test for it anyway

                spanList.spans[ct13_accum].num_x = 0;

                // Z buffer specific stuff
                if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
                    z_accum += dzDy;
                }
                    
                if (facet_color == NULL)    {   // need color interpolation
                    if (index_color) {
                        i_accum += diDy;
                    }
                    else {
                        r_accum += drDy;
                        g_accum += dgDy;
                        b_accum += dbDy;
                    }
                }
                // skip this span - do not increment num spans
            }

            us_accum += inv_slope13;
            ue_accum += dxedv;
            ys_accum += 1.0;

            ct12_accum -= 1;
            ct13_accum += 1;
        }

       itfMgr->li3MultiSpan(&spanList, facet_color, &picked, do_retained);
    }
}


