/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2MplWide.cc	1.15	92/10/23 SMI" 
    /* from @(#)ls_wide_geom.c 1.12 92/02/28 Copyr 1990 Sun Micro */

#include "xgli/Device.h"
#include "xgli/LinePattern.h"
#include "SwpCtx3dDef.h"

/**********************************************************************\
 *								      *
 * Swp3dLi2MplWide.cc						      *
 *								      *
 * Solid wide line code is adapted from the LeoSparc code,            *
 * which in turn adapted from GT microcode.			      *
 *								      *
 *								      *
\**********************************************************************/


/* Wide Miter/Bevel Join state Constants */

#define JOIN_DXDY_LT            0x00    /* wide_dy_last and dx < 0.0 */
#define JOIN_DXDY_GT            0x06    /* wide_dy_last and dx >= 0.0 */
#define JOIN_DXLT_DYGT          0x11    /* wide_dx_last < 0.0 and dy >= 0.0 */
#define JOIN_TAN_LT             0x16    /* tan(current line) < tan(last line) */
#define JOIN_DXGT_DYLT          0x18    /* wide_dx_last >= 0.0 and dy < 0.0 */
#define JOIN_TAN_GT             0x19    /* tan(current line) >= tan(last line) */
 
/* Wide line global variables */

#define WIDE_WIDTH_MAX          2048
#define WIDE_TESSEL_FACTOR      0       /* Tesselation factor of Round cap/join */

#define SEMISIN(i)                      qtrCircleTable[i]
#define SEMICOS(i)                      qtrCircleTable[QTR_CIRCLE_SIZE-i-1]
 
static int   wide_last_state;           /* dy/dx encoded state of last line */
static float wide_dx_last;              /* Change in x of last line */
static float wide_dy_last;              /* Change in y of last line */
static Xgl_pt_color_flag_f3d wide_top_last;	/* Last wide line top point */
static Xgl_pt_color_flag_f3d wide_bot_last;	/* Last wide line bottom point */


#define MPL_SET_SURF_FRONT_COLOR(new_color)                             \
{                                                              		\
    if (XGLI_COLOR_NOT_EQUAL(frontSurf.faceAttr->color, new_color, ctx->getDevice()->getColorType())) {	\
        ctx->setSurfFrontColor(new_color);         			\
    }   								\
}


void XglSwpCtx3dDef::wideSolidVector( 
                  const Xgli_vector_3d& vector, 
                  Xgl_usgn32  wide_control, 	// draw joint if FALSE
                  Xgl_boolean interpolate,      // interpolate if TRUE
                  Xgl_boolean do_retained)
{
    TRACE("XglSwpCtx3dDef::wideLine");

    const XglStrokeGroup3d* curr_stroke = ctx->getCurrentStroke();

    float sintheta, costheta;           /* Trig funcs based on line slope */
    float dx, dy;                       /* Change in x and y direction */
    float length;                       /* Length of line to be drawn */
    register float hxsintheta, hxcostheta;      /* Halfwidth x (sin|cos) theta */
    float halfwidth;                    /* line width / 2.0 */

    // wPtIn: 0 - p1_top, 1 - p1_bot, 2 - p2_bot, 3 - p2_top

    /* Z and color components of each point generated from P1/P2 are same as P1/P2 */

    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
        wPtIn1[0].z = wPtIn1[1].z = vector.p1->z;
        wPtIn1[2].z = wPtIn1[3].z = vector.p2->z;
    }
    
    // Note: We should be using itf_mgr->getDevice() (due to backing store)
    // secondary device, but ctx->getDevice()->getColorType() is acceptable
    if (interpolate) {
        if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB) {
            wPtIn1[0].color.rgb.r = wPtIn1[1].color.rgb.r = vector.p1_color->rgb.r;
            wPtIn1[0].color.rgb.g = wPtIn1[1].color.rgb.g = vector.p1_color->rgb.g;
            wPtIn1[0].color.rgb.b = wPtIn1[1].color.rgb.b = vector.p1_color->rgb.b;
    
            wPtIn1[2].color.rgb.r = wPtIn1[3].color.rgb.r = vector.p2_color->rgb.r;
            wPtIn1[2].color.rgb.g = wPtIn1[3].color.rgb.g = vector.p2_color->rgb.g;
            wPtIn1[2].color.rgb.b = wPtIn1[3].color.rgb.b = vector.p2_color->rgb.b;
        }
        else {
            wPtIn1[0].color.index = wPtIn1[1].color.index = vector.p1_color->index;
            wPtIn1[2].color.index = wPtIn1[3].color.index = vector.p2_color->index;
        }
    }

    /* Calculate dx, dy and length of line */
    dx = vector.p2->x - vector.p1->x;
    dy = vector.p2->y - vector.p1->y;

    // Account for floating-point arithmetic error!
    if (XGLI_FABS(dx) < 0.001)	dx = 0.0;
    if (XGLI_FABS(dy) < 0.001)	dy = 0.0;

    length = sqrt((dx * dx) + (dy * dy));


    if (length > 0.0) {
        /* Calculate sine/cosine of angle of line */
        sintheta = dy / length;
        costheta = dx / length;
    }
    else {
        /* Set sine/cosine of line to horizontal */
        sintheta = 0.0;
        costheta = 1.0;
    }
 
    halfwidth = curr_stroke->getWidthScaleFactor() * 0.5;
    hxsintheta = halfwidth * sintheta;
    hxcostheta = halfwidth * costheta;

    /*-
     * Calculate new x,y values for new points half line_width and
     * perpendicular to the given P1 scaled by sine/cosine values.
     */ 
    wPtIn1[0].x = vector.p1->x - hxsintheta;
    wPtIn1[1].x = vector.p1->x + hxsintheta;
 
    wPtIn1[3].x = vector.p2->x - hxsintheta;
    wPtIn1[2].x = vector.p2->x + hxsintheta;
 
    wPtIn1[0].y = vector.p1->y + hxcostheta;
    wPtIn1[1].y = vector.p1->y - hxcostheta;
 
    wPtIn1[3].y = vector.p2->y + hxcostheta;
    wPtIn1[2].y = vector.p2->y - hxcostheta;

    // draw cap or joint if needed

    /* Determine type of Cap/Joint generated at P1 */
    // TODO: don't worry about the joint at the close line for now

    // If interpolate:
    //     1) set XGL_ILLUM_NONE (and XGL_DEPTH_CUE_OFF already) for
    //        caps and joints to force using surfFrontColor
    //     2) set XGL_ILLUM_PER_VERTEX for the vector

    if (interpolate) {
        if (frontSurf.faceAttr3d->illumination != XGL_ILLUM_NONE)
            ctx->setSurfFrontIllumination(XGL_ILLUM_NONE);
        MPL_SET_SURF_FRONT_COLOR(*vector.p1_color);
    }

    /* Determine type of Cap (or join? for closed?) generated at P2 */

    if (wide_control & WIDE_JOIN_ENABLE) {	// draw join at P1
        switch (curr_stroke->getJoin()) {
        case XGL_JOIN_MITER:
             joinBevelMiter(vector.p1, dy, dx, FALSE, do_retained);
             break;
        case XGL_JOIN_ROUND:
             capJoinRound(vector.p1, halfwidth, -sintheta, -costheta, do_retained);
             break;
        case XGL_JOIN_BEVEL:
             joinBevelMiter(vector.p1, dy, dx, TRUE, do_retained);
             break;
        case XGL_JOIN_DEVICE:   // Joins are not performed
             break;
        }
    }
    else {					// draw cap at P1
        // No need to draw cap butt and cap device
        if (curr_stroke->getCap() == XGL_CAP_ROUND) 
             capJoinRound(vector.p1, halfwidth, -sintheta, -costheta, do_retained);           
        else if (curr_stroke->getCap() == XGL_CAP_SQUARE)
             capSquare(wPtIn1[0], wPtIn1[1], -hxsintheta, -hxcostheta, do_retained);
    }

    // force surface vertex color interpolation
    if (interpolate)
        ctx->setSurfFrontIllumination(XGL_ILLUM_PER_VERTEX);
        
    // Draw the line - send to clipPolygon, then rendered as triangle-star
    drawWideSegment(wPlIn1, do_retained);

    // Draw cap at the end if needed
    if (wide_control & WIDE_CAP_ENABLE_P2) {

        // if (interpolate)
        //     1) set XGL_ILLUM_NONE (and XGL_DEPTH_CUE_OFF already) for
        //        caps and joints to force using surfFrontColor

        if (interpolate) {
            if (frontSurf.faceAttr3d->illumination != XGL_ILLUM_NONE)
                ctx->setSurfFrontIllumination(XGL_ILLUM_NONE);
            MPL_SET_SURF_FRONT_COLOR(*vector.p2_color);
        }

        if (curr_stroke->getCap() == XGL_CAP_ROUND) 
             capJoinRound(vector.p2, halfwidth, sintheta, costheta, do_retained);           
        else if (curr_stroke->getCap() == XGL_CAP_SQUARE)
             capSquare(wPtIn1[3], wPtIn1[2], hxsintheta, hxcostheta, do_retained);
    }

    if (curr_stroke->getJoin() == XGL_JOIN_BEVEL || 
        curr_stroke->getJoin() == XGL_JOIN_MITER) {

        /* Save p2_top, p2_bot, dy and dx for join with next point */

        wide_dy_last = dy;
        wide_dx_last = dx;
        wide_top_last = wPtIn1[3];	// p2_top
        wide_bot_last = wPtIn1[2];	// p2_bot
    
        if ((dx < 0.0) && (dy < 0.0))
            wide_last_state = 0;
        else if ((dx < 0.0) && (dy >= 0.0))
            wide_last_state = 1;
        else if ((dx >= 0.0) && (dy >= 0.0))
            wide_last_state = 3;
        else
            wide_last_state = 2;
    }

}  /* End of wideSolidVector */





void XglSwpCtx3dDef::drawWideSegment(Xgli_point_list& w_pl_in,
                                 Xgl_boolean do_retained)
{
    TRACE("XglSwpCtx3dDef::drawWideSegment");

    Xgl_pt_color_flag_f3d* w_pt_in = (Xgl_pt_color_flag_f3d*)w_pl_in.geom_ptr.base_ptr;
    Xgl_boolean clipped = FALSE;

    /* clip the wide line if needed before sending to LI2 for rendering*/

    // check if clipping needed
    Xgl_bounds_d3d  dcBounds;

    dcBounds = viewGrpItf->getVclipBoundsDc();

    // Don't need to clip Z as wide lines don't extend beyond the original Z
    for (int i=0; i<w_pl_in.current_num_points; i++) {
        if (w_pt_in[i].x < dcBounds.xmin || w_pt_in[i].x > dcBounds.xmax || 
            w_pt_in[i].y < dcBounds.ymin || w_pt_in[i].y > dcBounds.ymax) {
            clipPolygon(&w_pl_in, &wPlOut, FALSE);
            clipped = TRUE;
            break;
        }
    }

    if (clipped) {
        if (wPlOut.current_num_points < 3) 
            // completely clipped out, should indeed be <= 0 
            return;
        wLevel->setPointLists(&wPlOut);
    }
    else
        wLevel->setPointLists(&w_pl_in);

    itfMgr->li2TriangleList(&wPd, FALSE, do_retained);
}


/*
 *--------------------------------------------------------------
 *
 *  wide_square_cap - Generate a Wide Line Square Cap
 *
 *--------------------------------------------------------------
 */
void
XglSwpCtx3dDef::capSquare(const Xgl_pt_color_flag_f3d& pt_top, 
                          const Xgl_pt_color_flag_f3d& pt_bot,
                          float hwsinth, 
                          float hwcosth, 
                                /* Halfwidth*Cosine/Sine of wide line */
                          Xgl_boolean do_retained)
{
    // Initialize number of points, may change for wPlIn2
    wPlIn2.current_num_points = 4;

    // Copy first 2 vertices
    wPtIn2[0] = pt_top;		// wPtIn1: pt top
    wPtIn2[1] = pt_bot;		// wPtIn1: pt bottom

    /* Copy color and z values of Point */
    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
        wPtIn2[2].z = wPtIn2[3].z = wPtIn2[0].z;
    }

    /* don't need to copy color because it's always single color for caps */
   
    /*-  
     * Calculate new x,y values for cap points half line width
     * following slope through pt and pb scaled by sine/cosine values.
     */
    wPtIn2[3].x = wPtIn2[0].x + hwcosth;
    wPtIn2[3].y = wPtIn2[0].y + hwsinth;
 
    wPtIn2[2].x = wPtIn2[1].x + hwcosth;
    wPtIn2[2].y = wPtIn2[1].y + hwsinth;
 
    // draw the capSquare
    drawWideSegment(wPlIn2, do_retained);
 
} /* End of capSquare */
 
 


/*
 *--------------------------------------------------------------
 *
 * wide_join - Generate a Wide Line Miter or Bevel Join
 *
 *--------------------------------------------------------------
 */
void
XglSwpCtx3dDef::joinBevelMiter(const Xgl_pt_f3d* p1, 
                               float dy, float dx, Xgl_boolean join_bevel,
			       Xgl_boolean do_retained)
                               /* dx, dy values for line */
                               /* join_bevel: FALSE if join_miter */
{
    float cosangle;                     /* Cosine of angle between vectors */
    float a_dot_b;                      /* Scalar dot product of A dot B */
    float na, nb;                       /* Length of vectors A and B */
    float ba, bb;                       /* Constants of line equations */
    float ma, mb;                       /* Slopes for line equations */
    unsigned tan_state;                 /* Encoded tan(curline) >= tan(lastline) */
    unsigned cur_state;                 /* Encoded slope of current line */
    unsigned join_state;                /* Encoded join state */


    // Initialize number of points, may change for wPlIn2
    wPlIn2.current_num_points = 4;

    /* Set encoded tangent state encoding slope of current line */

    if ((dx < 0.0) && (dy < 0.0))
        cur_state = 0;
    else if ((dx < 0.0) && (dy >= 0.0))
        cur_state = 1;
    else if ((dx >= 0.0) && (dy >= 0.0))
        cur_state = 3;
    else
        cur_state = 2;

    /* Set encoded tangent compare state bit */

    if (wide_dx_last == 0.0)
        tan_state = 0;
    else if (dx == 0.0)
        tan_state = 1;
    else 
        tan_state = (fabs(dy / dx) >= fabs(wide_dy_last / wide_dx_last))? 1 : 0;

    /* Join state derived from comparing slopes of previous and current lines */

    join_state = (tan_state << 4) | (wide_last_state << 2) | cur_state;

    /* Determine which side of wide lines to generate the join */


    if (((join_state & JOIN_TAN_LT) == JOIN_DXDY_LT) ||
            ((join_state & JOIN_TAN_LT) == JOIN_DXDY_GT) ||
            ((join_state & JOIN_TAN_GT) == JOIN_DXGT_DYLT) ||
            ((join_state & JOIN_TAN_GT) == JOIN_DXLT_DYGT)) {
        wPtIn2[0] = wide_top_last;	// previous line's p2_top
        wPtIn2[2] = wPtIn1[0];		// p1_top
    }
    else {
        wPtIn2[0] = wide_bot_last;	// previous line's p2_bot
        wPtIn2[2] = wPtIn1[1];		// p1_bot
    }

    // get info at the joint, x,y,z, color, etc.
    wPtIn2[1]   = wPtIn1[0];
    // get the correct x and y
    wPtIn2[1].x = p1->x;
    wPtIn2[1].y = p1->y;

    // draw the joint
    if (join_bevel) {
        wPlIn2.current_num_points = 3;
    }
    else { // continue with join miter processing
         
    /*-
     * Algorithm:
     *   
     * If this is a miter join and angle between lines is within miter
     *    limit then
     *    a. Find intersection point between outside edges of wide lines.
     *       Call the point pti.
     *       i. Find equation of outside point of last line.
     *          ya = ma*x + ba
     *       ii. Find equation of outside point of current line.
     *          yb = mb*x + bb
     *       iii. Find equation of intersection point pti(x,y).
     *          x = - (ba - bb) / (ma - mb)
     *          y = mb*x + bb
     *    b. Draw a miter join.
     *       Append the intersection pt. as the 4th vertex to the above
     *       three points.
     */

        /*-
         * Find angle between current line & last line to test miter limit.
         * Cosine of angle between vectors is calculated by this algorithm:
         *
         * cosangle = (veca dot vecb) / (norma * normb)
         *
         * Note that since one of the direction vectors is pointing
         * toward the common vertex while the other is pointing away,
         * we must negate one of them.
         */
        a_dot_b = wide_dy_last * -dy + wide_dx_last * -dx;
        na = sqrt((wide_dy_last * wide_dy_last) + (wide_dx_last * wide_dx_last));
        nb = sqrt((dy * dy) + (dx * dx));

        cosangle = a_dot_b / (na * nb);

        // 
        // 1/(sine-half-angle) = miter-length/line-width 
        //                    <= miter-limit
        //
        //                     = 1/sqrt((1-cosangle)/2)

        float miter_limit = 1 / sqrt((1-cosangle)/2);

        if (miter_limit <= ctx->getCurrentStroke()->getMiterLimit()) {
            /* Solve  ya = ma*x + ba using ba = - ma*x  */
            if (wide_dx_last == 0.0)
                wPtIn2[3].x = wPtIn2[0].x;
            else {
                ma = wide_dy_last / wide_dx_last;
                ba = wPtIn2[0].y - ma * wPtIn2[0].x;
            }

            /* Solve  yb = mb*x + bb using bb = - mb*x  */
            if (dx == 0.0)
                wPtIn2[3].x = wPtIn2[2].x;
            else {
                mb = dy / dx;
                bb = wPtIn2[2].y - mb * wPtIn2[2].x;
            }

            /*-
             * Calculate the point of intersection of the two lines.
             * Algorithm:
             *
             * x = - ((ba - bb) / (ma - mb));
             * y = mb*x + bb;
             */
            if (dx != 0.0 && wide_dx_last != 0.0) {
                wPtIn2[3].x = -(ba - bb) / (ma - mb);
                wPtIn2[3].y = mb * wPtIn2[3].x + bb;
            }
            else if (wide_dx_last == 0.0)
                wPtIn2[3].y = mb * wPtIn2[3].x + bb;
            else                        /* dx = 0.0 */
                wPtIn2[3].y = ma * wPtIn2[3].x + ba;

            /* Copy z value of point at intersection */
            wPtIn2[3].z = p1->z;

            wPlIn2.current_num_points = 4;
        }
        else {  // draw as bevel
            wPlIn2.current_num_points = 3;
        }
     }

     drawWideSegment(wPlIn2, do_retained);
}



/*
 *--------------------------------------------------------------
 *
 *  wide_round_cap - Generate a Wide Line Round Cap or Join
 *
 *--------------------------------------------------------------
 */
void
XglSwpCtx3dDef::capJoinRound(
    const Xgl_pt_f3d* pt1,         /* Intersection Pt for round cap/join */
    float halfwidth,               /* linewidth/2.0 */
    float sinth, 
    float costh,                   /* Cosine/Sin values of wide line */
    Xgl_boolean do_retained)
{
    float sinangle, cosangle;      /* Sine/Cosine of point on semicircle */
    float sign;                    /* Sign of Cosine for 1/4 circle */    
    int i, s, w;                   /* Index and sizes */
    int alpha;                     /* Index calculates sine/cosine for alpha */
    int max_pieces, piece;         /* Semi-circle pieces */

    /* Copy initial Point */
    wPtIn2[0].x = pt1->x;
    wPtIn2[0].y = pt1->y;

    /* Round the line width and make it a modulo 2 value */

    w = (int) ctx->getCurrentStroke()->getWidthScaleFactor();
    if (ctx->getCurrentStroke()->getWidthScaleFactor() - w > 0.5)
        ++w;

    if ((w >>= WIDE_TESSEL_FACTOR) == 0)
        s = 1;
    else
        for (i = WIDE_WIDTH_MAX; i > 0; i = i >> 1) {
            if ((s = (w & i)) != 0)
                break;
        }

    /* semi-circle tesselation factor <= 2*(QTR_CIRCLE_SIZE-1) */

    max_pieces = 2 * (QTR_CIRCLE_SIZE - 1);
    if (s > max_pieces)
        s = max_pieces;

    if ((piece = max_pieces / s) == max_pieces)
        piece = QTR_CIRCLE_SIZE - 1;

    /* Now generate a semi-circle as 2 quarter circles */

    Xgl_usgn32 num_pts;

    for (i = 0; i < 2; ++i) {
        /* Cosine alpha is 1st positive then negative 2nd time through */
        sign = 1.0 - 2.0 * i;
        num_pts = 1;

        for (alpha = 0; alpha < QTR_CIRCLE_SIZE; alpha += piece) {

            /*-
             * Construct half of the semi-circle
             *
             * theta = angle of wide line
             * alpha = angle of quarter circle piece
             *
             * 1st time through cos(alpha) is positive for right half.
             * 2nd time through cos(alpha) is negative for left half.
             *
             * Algorithm:
             * sin(theta+alpha) = sin(theta)*cos(alpha) + cos(theta)*sin(alpha)
             * cos(theta+alpha) = cos(theta)*cos(alpha) + sin(theta)*sin(alpha)
             */  
            sinangle = sinth * (sign * SEMICOS(alpha)) + costh * SEMISIN(alpha);
            cosangle = costh * (sign * SEMICOS(alpha)) - sinth * SEMISIN(alpha);

            /* Construct the quarter circle x, y co-ordinates */
            wPtIn2[num_pts].x = pt1->x + halfwidth * sinangle;
            wPtIn2[num_pts].y = pt1->y - halfwidth * cosangle;

            num_pts++;	// current number of points in wPtIn2
        }

        wPlIn2.current_num_points = num_pts;

        if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
            // copy z also
            for (int j=0; j<num_pts; j++) {
                wPtIn2[j].z = pt1->z;
            }
        }

        drawWideSegment(wPlIn2, do_retained);
    }    


} /* End of capJoinRound */


/************************************************************************\
 *								        *
 * XglSwpCtx3dDef::widePatternVector:				     	*
 * 									*
 * if interpolate == TRUE						*
 *   - for ON segments							*
 * 	 interpolate vertex colors - use end color for caps and joins	*
 *									*
 *   - for OFF segments							*
 *       alt_color != NULL:						*
 *           do not interpolate, use solid alt_color 			*
 *									*
 *       alt_color == NULL:						*
 *           interpolate vertex alt_colors				*
 * 									*
 * if interpolate == FALSE						*
 *   - for ON segments							*
 *       line_color != NULL:						*
 *           set line_color as surfFrontColor				*
 *									*
 *       line_color == NULL:						*
 *           if (alt_pattern)						*
 *               set curr_stroke->getColor() as surfFrontColor		*
 *           // otherwise set once only in Mpline			*
 *   									*
 *   - for OFF segments							*
 *       alt_color != NULL:						*
 *           set alt_color as surfFrontColor				*
 *									*
 *       alt_color == NULL:						*
 *           set curr_stroke->getAltColor() as surfFrontColor		*
 *									*
 ************************************************************************/

   
Xgl_usgn32 XglSwpCtx3dDef::widePatternVector( 
           const Xgli_vector_3d& vector, 
           Xgl_usgn32            wide_control,// draw joint if FALSE
           Xgl_boolean           interpolate, // interpolate if TRUE
           const Xgl_color*      line_color,  // vertex n+1 color if not NULL
           const Xgl_color*      alt_color,
           Xgl_usgn32*           p_curr_seg,  // current index of pattern data
           float*                p_seg_remain,// remaining segment from last line
           Xgl_boolean           do_retained)
{
    TRACE("XglSwpCtx3dDef::widePatternVector");

    const XglStrokeGroup3d* curr_stroke = ctx->getCurrentStroke();

    float sintheta, costheta;           /* Trig funcs based on line slope */
    float dx, dy;                       /* Change in x and y direction */
    float length;                       /* Length of line to be drawn */
    register float hxsintheta, hxcostheta; /* Halfwidth x (sin|cos) theta */
    float halfwidth;                    /* line width / 2.0 */

    // data for pattern handling
    Xgl_boolean alt_pattern = (curr_stroke->getStyle() == XGL_LINE_ALT_PATTERNED);
    Xgl_boolean on_seg;
    
    // wPtIn: 0 - p1_top, 1 - p1_bot, 2 - p2_bot, 3 - p2_top

    /* Z and color components of each point generated from P1/P2 are same as P1/P2 */

    if (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {
        wPtIn1[0].z = wPtIn1[1].z = vector.p1->z;
        wPtIn1[2].z = wPtIn1[3].z = vector.p2->z;
    }

    // Note: We should be using itf_mgr->getDevice() (due to backing store)
    // secondary device, but ctx->getDevice()->getColorType() is acceptable
    if (interpolate) {
        if (ctx->getDevice()->getColorType() == XGL_COLOR_RGB) {
            wPtIn1[0].color.rgb.r = wPtIn1[1].color.rgb.r = vector.p1_color->rgb.r;
            wPtIn1[0].color.rgb.g = wPtIn1[1].color.rgb.g = vector.p1_color->rgb.g;
            wPtIn1[0].color.rgb.b = wPtIn1[1].color.rgb.b = vector.p1_color->rgb.b;

            wPtIn1[2].color.rgb.r = wPtIn1[3].color.rgb.r = vector.p2_color->rgb.r;
            wPtIn1[2].color.rgb.g = wPtIn1[3].color.rgb.g = vector.p2_color->rgb.g;
            wPtIn1[2].color.rgb.b = wPtIn1[3].color.rgb.b = vector.p2_color->rgb.b;
        }
        else {
            wPtIn1[0].color.index = wPtIn1[1].color.index = vector.p1_color->index;
            wPtIn1[2].color.index = wPtIn1[3].color.index = vector.p2_color->index;
        }
    } 

    /* Calculate dx, dy and length of line */
    dx = vector.p2->x - vector.p1->x;
    dy = vector.p2->y - vector.p1->y;

    // Account for floating-point arithmetic error!
    if (XGLI_FABS(dx) < 0.001)  dx = 0.0;
    if (XGLI_FABS(dy) < 0.001)  dy = 0.0;

    length = sqrt((dx * dx) + (dy * dy));


    if (length > 0.0) {
        /* Calculate sine/cosine of angle of line */
        sintheta = dy / length;
        costheta = dx / length;
    }
    else {
        /* Set sine/cosine of line to horizontal */
        sintheta = 0.0;
        costheta = 1.0;
    }
 
    halfwidth = curr_stroke->getWidthScaleFactor() * 0.5;
    hxsintheta = halfwidth * sintheta;
    hxcostheta = halfwidth * costheta;

    /*-
     * Calculate new x,y values for new points half line_width and
     * perpendicular to the given P1 scaled by sine/cosine values.
     */ 
    wPtIn1[0].x = vector.p1->x - hxsintheta;
    wPtIn1[1].x = vector.p1->x + hxsintheta;
 
    wPtIn1[3].x = vector.p2->x - hxsintheta;
    wPtIn1[2].x = vector.p2->x + hxsintheta;
 
    wPtIn1[0].y = vector.p1->y + hxcostheta;
    wPtIn1[1].y = vector.p1->y - hxcostheta;
 
    wPtIn1[3].y = vector.p2->y + hxcostheta;
    wPtIn1[2].y = vector.p2->y - hxcostheta;

    // draw cap or joint if needed

    /* Determine type of Cap/Joint generated at P1 */
    // TODO: don't worry about the joint at the close line for now

    // skip off segment at cap/join if not ALT_PATTERNED
    on_seg = (*p_curr_seg % 2) == 0;

    if (on_seg || alt_pattern) {

        // If interpolate:
        //     1) set XGL_ILLUM_NONE (and XGL_DEPTH_CUE_OFF already) for
        //        caps and joints to force using surfFrontColor
        //     2) set XGL_ILLUM_PER_VERTEX for the vector
    
        if (frontSurf.faceAttr3d->illumination != XGL_ILLUM_NONE)
            ctx->setSurfFrontIllumination(XGL_ILLUM_NONE);

        if (interpolate) {
            if (on_seg)
                MPL_SET_SURF_FRONT_COLOR(*vector.p1_color)
            else {  // is alt_pattern
                if (alt_color)
                    MPL_SET_SURF_FRONT_COLOR(*alt_color)
                else
                    MPL_SET_SURF_FRONT_COLOR(*vector.p1_alt_color);
            }
        }
        else {
            if (on_seg) {
                // if not line_color and not alt_pattern,
                // on color is set once in Mpline
                if (line_color) 
                    MPL_SET_SURF_FRONT_COLOR(*line_color)
                else if (alt_pattern)
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getColor())
            }
            else {
                if (alt_color)
                    MPL_SET_SURF_FRONT_COLOR(*alt_color)
                else
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getAltColor())
            }
        }

        if (wide_control & WIDE_JOIN_ENABLE) {	// draw join at P1
            switch (curr_stroke->getJoin()) {
            case XGL_JOIN_MITER:
                 joinBevelMiter(vector.p1, dy, dx, FALSE, do_retained);
                 break;
            case XGL_JOIN_ROUND:
                 capJoinRound(vector.p1, halfwidth, -sintheta, -costheta, do_retained);
                 break;
            case XGL_JOIN_BEVEL:
                 joinBevelMiter(vector.p1, dy, dx, TRUE, do_retained);
                 break;
            case XGL_JOIN_DEVICE:   // Joins are not performed
                 break;
            }
        }
        else {					// draw cap at P1
            // No need to draw cap butt and cap device
            if (curr_stroke->getCap() == XGL_CAP_ROUND) 
                 capJoinRound(vector.p1, halfwidth, -sintheta, -costheta, do_retained);           
            else if (curr_stroke->getCap() == XGL_CAP_SQUARE)
                 capSquare(wPtIn1[0], wPtIn1[1], -hxsintheta, -hxcostheta, do_retained);
        }
    }

    Xgl_line_cap cap_style;
    
    // Draw the wide pattern 
    if ((Xgl_sgn32)length > 0) 
        drawWidePattern(vector, interpolate, line_color, alt_color, p_curr_seg, p_seg_remain, hxsintheta, hxcostheta, do_retained);

    // on_seg may be different now
    on_seg = (*p_curr_seg % 2) == 0;

    // Draw cap at the end if needed
    if ((wide_control & WIDE_CAP_ENABLE_P2) && (on_seg || alt_pattern) &&
        (((cap_style = curr_stroke->getCap()) == XGL_CAP_ROUND) ||
         (cap_style == XGL_CAP_SQUARE)
        )
       ) {

        if (interpolate) {
            if (on_seg)
                MPL_SET_SURF_FRONT_COLOR(*vector.p2_color)
            else {  // is alt_pattern
                if (alt_color)
                    MPL_SET_SURF_FRONT_COLOR(*alt_color)
                else
                    MPL_SET_SURF_FRONT_COLOR(*vector.p2_alt_color)
            }

            // if (interpolate)
            //     1) set XGL_ILLUM_NONE (and XGL_DEPTH_CUE_OFF already) for
            //        caps and joints to force using surfFrontColor
    
            if (frontSurf.faceAttr3d->illumination != XGL_ILLUM_NONE)
                ctx->setSurfFrontIllumination(XGL_ILLUM_NONE);
        }
        else {
            if (on_seg) {
                // if not lcolor and not alt_pattern,
                // on color is set once in Mpline
                if (line_color) 
                    MPL_SET_SURF_FRONT_COLOR(*line_color)
                else if (alt_pattern)
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getColor())
            }
            else {
                if (alt_color)
                    MPL_SET_SURF_FRONT_COLOR(*alt_color)
                else
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getAltColor())
            }
       }

       if (cap_style == XGL_CAP_ROUND) 
           capJoinRound(vector.p2, halfwidth, sintheta, costheta, do_retained);           
       else	// CAP_SQUARE from above test 
           capSquare(wPtIn1[3], wPtIn1[2], hxsintheta, hxcostheta, do_retained);
    }

    if (curr_stroke->getJoin() == XGL_JOIN_BEVEL || 
        curr_stroke->getJoin() == XGL_JOIN_MITER) {

        /* Save p2_top, p2_bot, dy and dx for join with next point */

        wide_dy_last = dy;
        wide_dx_last = dx;
        wide_top_last = wPtIn1[3];	// p2_top
        wide_bot_last = wPtIn1[2];	// p2_bot
    
        if ((dx < 0.0) && (dy < 0.0))
            wide_last_state = 0;
        else if ((dx < 0.0) && (dy >= 0.0))
            wide_last_state = 1;
        else if ((dx >= 0.0) && (dy >= 0.0))
            wide_last_state = 3;
        else
            wide_last_state = 2;
    }

    return length;

}  /* End of widePatternVector */


float XglSwpCtx3dDef::drawWidePattern(const Xgli_vector_3d& vector,
                      Xgl_boolean interpolate,
                      const Xgl_color* line_color,
                      const Xgl_color* alt_color,
                      Xgl_usgn32* p_curr_seg,
                      float* p_seg_remain,
                      float hxsintheta, 
                      float hxcostheta, 
                      Xgl_boolean do_retained)
{
    const XglStrokeGroup3d* curr_stroke = ctx->getCurrentStroke();
    const XglLinePattern*           pat = curr_stroke->getPattern();
    const float*   pat_data = pat->getActualData();
    Xgl_boolean      on_seg = (*p_curr_seg % 2) == 0;
    float         accum_seg = 0;
    Xgl_boolean    hlhsr_on = ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER;
    Xgl_boolean index_color = ctx->getDevice()->getColorType() == XGL_COLOR_INDEX;
    Xgl_boolean alt_pattern = curr_stroke->getStyle() == XGL_LINE_ALT_PATTERNED;
     
    // figure out X major or Y major
    float  dx = vector.p2->x - vector.p1->x;
    float  dy = vector.p2->y - vector.p1->y;
    float  length = (Xgl_sgn32)sqrt((dx * dx) + (dy * dy));

    // length will not be zero when it gets here

    float  xi, yi, zi;
    double Dx, Dy, Dz;		// use double mainly for Z interpolation
    float  Di, Dr, Dg, Db; 	// use float for interpolation (Di)
    float  Dai, Dar, Dag, Dab;  // for alt_color

    // set num pts in wPlIn2
    wPlIn2.current_num_points = 4;

    // calc Dx, Dy and Dz and Di/Drgb
    Dx = dx / length;
    Dy = dy / length;
    if (hlhsr_on)
        Dz = (vector.p2->z - vector.p1->z) / length;

    if (interpolate) {
        if (index_color) {
            Di = ((float)((int)vector.p2_color->index - (int)vector.p1_color->index))/ length;
            if (alt_pattern && !alt_color) 
                Dai = ((float)((int)vector.p2_alt_color->index - (int)vector.p1_alt_color->index)) / length;
        }
        else {
            Dr = (vector.p2_color->rgb.r - vector.p1_color->rgb.r)/length;
            Dg = (vector.p2_color->rgb.g - vector.p1_color->rgb.g)/length;
            Db = (vector.p2_color->rgb.b - vector.p1_color->rgb.b)/length;

            if (alt_pattern && !alt_color) {
                Dar = (vector.p2_alt_color->rgb.r - vector.p1_alt_color->rgb.r)/length;
                Dag = (vector.p2_alt_color->rgb.g - vector.p1_alt_color->rgb.g)/length;
                Dab = (vector.p2_alt_color->rgb.b - vector.p1_alt_color->rgb.b)/length;
            }
        }
        if (!alt_color) 	// set illumination once per vector
            ctx->setSurfFrontIllumination(XGL_ILLUM_PER_VERTEX);
    }
    else {
        // set once per vector
        if (!alt_pattern && line_color) 
            MPL_SET_SURF_FRONT_COLOR(*line_color)
    }
  
    // initialize wPtIn2 to have first vertex info
    wPtIn2[3] = wPtIn1[0];
    wPtIn2[2] = wPtIn1[1];

    while (accum_seg < length) {
       
        if (interpolate && alt_pattern) { 
            // adjust color of last two vertices to use the right segment color
            if (on_seg) {
                if (index_color) {
                    // + 0.5 to make up for float fract loss
                    wPtIn2[2].color.index = wPtIn2[3].color.index = (Xgl_usgn32)((int)(vector.p1_color->index) + accum_seg * Di + 0.5);
                }
                else {
                    wPtIn2[2].color.rgb.r = wPtIn2[3].color.rgb.r = vector.p1_color->rgb.r + accum_seg * Dr;
                    wPtIn2[2].color.rgb.g = wPtIn2[3].color.rgb.g = vector.p1_color->rgb.g + accum_seg * Dg;
                    wPtIn2[2].color.rgb.b = wPtIn2[3].color.rgb.b = vector.p1_color->rgb.b + accum_seg * Db;
                }
            }    
            else {      // off segments
                if (!alt_color) {
                    if (index_color) {
                        // + 0.5 to make up for float fract loss
                        wPtIn2[2].color.index = wPtIn2[3].color.index = (Xgl_usgn32)((int)(vector.p1_alt_color->index) + accum_seg * Dai + 0.5);
                    }
                    else {
                        wPtIn2[2].color.rgb.r = wPtIn2[3].color.rgb.r = vector.p1_alt_color->rgb.r + accum_seg * Dar;
                        wPtIn2[2].color.rgb.g = wPtIn2[3].color.rgb.g = vector.p1_alt_color->rgb.g + accum_seg * Dag;
                        wPtIn2[2].color.rgb.b = wPtIn2[3].color.rgb.b = vector.p1_alt_color->rgb.b + accum_seg * Dab;
                    }
                }
            }
        }

        if (accum_seg == 0) {	// first segment of the vector
            if ((*p_seg_remain) == 0) {
                if (pat_data[*p_curr_seg] <= 0)
                    accum_seg = 0;	// should not happen
                else
                    accum_seg = pat_data[*p_curr_seg];
            }
            else
                accum_seg = *p_seg_remain;
        }
        else 
            accum_seg += pat_data[*p_curr_seg];

        if (accum_seg >= length) {
                *p_seg_remain = accum_seg - length; 
                accum_seg = length;
                if ( ((Xgl_sgn32) (*p_seg_remain)) == 0 && (++(*p_curr_seg) >= pat->getActualDataSize())) 
                    *p_curr_seg = 0;

        }
        else 
            if (++(*p_curr_seg) >= pat->getActualDataSize()) 
                *p_curr_seg = 0;

        xi  = vector.p1->x + accum_seg * Dx;
        yi  = vector.p1->y + accum_seg * Dy;
    
        /*-
         * Calculate new x,y values for new points half line_width and
         * perpendicular to the given P1 scaled by sine/cosine values.
         */
        if (on_seg || alt_pattern) {
            wPtIn2[0] = wPtIn2[3];
            wPtIn2[1] = wPtIn2[2];
        }
     
        wPtIn2[3].x = xi - hxsintheta;
        wPtIn2[2].x = xi + hxsintheta;
     
        wPtIn2[3].y = yi + hxcostheta;
        wPtIn2[2].y = yi - hxcostheta;

        if (hlhsr_on) {
            zi =  vector.p1->z + accum_seg * Dz;
            wPtIn2[2].z = wPtIn2[3].z = zi;
        }

        if (interpolate) {
            if (on_seg || !alt_pattern) { // interpolate vertex color
                if (index_color) {
                    // + 0.5 to make up for float fract loss
                    wPtIn2[2].color.index = wPtIn2[3].color.index = (Xgl_usgn32)((int)(vector.p1_color->index) + accum_seg * Di + 0.5);
                }
                else {
                    wPtIn2[2].color.rgb.r = wPtIn2[3].color.rgb.r = vector.p1_color->rgb.r + accum_seg * Dr;
                    wPtIn2[2].color.rgb.g = wPtIn2[3].color.rgb.g = vector.p1_color->rgb.g + accum_seg * Dg;
                    wPtIn2[2].color.rgb.b = wPtIn2[3].color.rgb.b = vector.p1_color->rgb.b + accum_seg * Db;
                }

                if (on_seg) {
                    if (alt_color)	// set once per segment
                        ctx->setSurfFrontIllumination(XGL_ILLUM_PER_VERTEX); 
                    drawWideSegment(wPlIn2, do_retained);
                }
            }
            else {	// off segments
                if (alt_pattern) {
                    if (alt_color) {
                        ctx->setSurfFrontIllumination(XGL_ILLUM_NONE);
                        MPL_SET_SURF_FRONT_COLOR(*alt_color);
                    }
                    else {
                        if (index_color) {
                            // + 0.5 to make up for float fract loss
                            wPtIn2[2].color.index = wPtIn2[3].color.index = (Xgl_usgn32)((int)(vector.p1_alt_color->index) + accum_seg * Dai + 0.5);
                        }
                        else {
                            wPtIn2[2].color.rgb.r = wPtIn2[3].color.rgb.r = vector.p1_alt_color->rgb.r + accum_seg * Dar;
                            wPtIn2[2].color.rgb.g = wPtIn2[3].color.rgb.g = vector.p1_alt_color->rgb.g + accum_seg * Dag;
                            wPtIn2[2].color.rgb.b = wPtIn2[3].color.rgb.b = vector.p1_alt_color->rgb.b + accum_seg * Dab;
                        }
                    }
                    drawWideSegment(wPlIn2, do_retained);
                }
            }
        }
        else {
            if (on_seg) {
                // if not line_color and not alt_pattern,
                // on color is set once in Mpline
                if (line_color)
                    MPL_SET_SURF_FRONT_COLOR(*line_color)
                else
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getColor())

                drawWideSegment(wPlIn2, do_retained);
            }
            else if (alt_pattern) {
                if (alt_color)
                    MPL_SET_SURF_FRONT_COLOR(*alt_color)
                else
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getAltColor())

                drawWideSegment(wPlIn2, do_retained);
            }
        }
        on_seg = !on_seg;
    }

    return length;

}  /* End of drawWidePattern */
