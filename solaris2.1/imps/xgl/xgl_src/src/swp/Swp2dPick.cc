/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident  "@(#)Swp2dPick.cc  1.8   92/10/27 SMI" /* SOURCE   */


#include "xgli/Context2d.h"
#include "xgli/PrimData.h"
#include "xgli/ViewGrp2dItf.h"
#include "SwpCtx2dDef.h"
#include "SwpUtils.h"

#include <memory.h>

#define XGLI_CALC_PICK_OUTCODE_2D(cc, x, y) {   \
   cc = (Xgl_usgn32) (x < xmin);                \
   cc |= (Xgl_usgn32) (x > xmax) << 1;          \
   cc |= (Xgl_usgn32) (y < ymin) << 2;          \
   cc |= (Xgl_usgn32) (y > ymax) << 3;          \
}

#define XGLI_PICK_CLIP_X(xx, yy, b) {     \
   x = b;                                 \
   t = (double) (x - xx) / dx;            \
   y = yy + t * dy;                       \
}

#define XGLI_PICK_CLIP_Y(xx, yy, b) {     \
   y = b;                                 \
   t = (double) (y - yy) / dy;            \
   x = xx + t * dx;                       \
}

#define XGLI_PICK_CLIP_POINT(cc, xx, yy) {   \
   if (cc & XGLI_CLIP_LEFT) {                \
      XGLI_PICK_CLIP_X(xx, yy, xmin);        \
      XGLI_CALC_PICK_OUTCODE_2D(cc, x, y);   \
   } else if (cc & XGLI_CLIP_RIGHT) {        \
      XGLI_PICK_CLIP_X(xx, yy, xmax);        \
      XGLI_CALC_PICK_OUTCODE_2D(cc, x, y);   \
   }                                         \
   if (cc & XGLI_CLIP_TOP) {                 \
      XGLI_PICK_CLIP_Y(xx, yy, ymin);        \
      XGLI_CALC_PICK_OUTCODE_2D(cc, x, y);   \
   } else if (cc & XGLI_CLIP_BOTTOM) {       \
      XGLI_PICK_CLIP_Y(xx, yy, ymax);        \
      XGLI_CALC_PICK_OUTCODE_2D(cc, x, y);   \
   }                                         \
}

int XglSwpCtx2dDef::pickMarker(
   Xgli_point_list*  pl)
{
   const Xgl_bounds_d2d&   aperture = ctx->getPickAperture();
   const Xgl_bounds_d2d&   bounds = viewGrpItf->getVclipBoundsDc();
   Xgl_pt_i2d*    pts;
   Xgl_sgn32     xmin, xmax;
   Xgl_sgn32     ymin, ymax;
   Xgl_sgn32     x, y;
   Xgl_usgn32     cc, i, num_pts, step_size;

   //
   // Convert the pick aperture to int
   //

   xmin = (Xgl_sgn32) aperture.xmin;
   xmax = (Xgl_sgn32) aperture.xmax;
   ymin = (Xgl_sgn32) aperture.ymin;
   ymax = (Xgl_sgn32) aperture.ymax;

   //
   // Loop through all the points in the list until a pick hit
   // is found, or the list is emptied.
   //

   num_pts = pl->current_num_points;
   pts = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
   step_size = pl->geom_ptr.step_size;

   for (i = 0; i < num_pts; i++) {
      x = pts->x;
      y = pts->y;
      XGLI_CALC_PICK_OUTCODE_2D(cc, x, y);

      //
      // If a point is inside the aperture, then record it and exit
      //

      if (cc == 0) {
         ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
         return 1;
      }
      XGLI_INCR(pts, Xgl_pt_i2d*, step_size);
   }

   return 0;
}

int XglSwpCtx2dDef::pickPolyline(
   Xgli_point_list*  pl,
   Xgl_boolean       close_flag)
{
   const Xgl_bounds_d2d&   aperture = ctx->getPickAperture();
   const Xgl_bounds_d2d&   bounds = viewGrpItf->getVclipBoundsDc();
   Xgl_pt_i2d*    pts;
   Xgl_pt_i2d*    first_pt;
   Xgl_sgn32     xmin, xmax;
   Xgl_sgn32     ymin, ymax;
   Xgl_sgn32     x1, y1;
   Xgl_usgn32     acc, cc, i, num_pts, step_size;

   //
   // Read the pick aperture info
   //

   xmin = (Xgl_sgn32) aperture.xmin;
   xmax = (Xgl_sgn32) aperture.xmax;
   ymin = (Xgl_sgn32) aperture.ymin;
   ymax = (Xgl_sgn32) aperture.ymax;

   acc = ~0;
   num_pts = pl->current_num_points;
   first_pt = pts = (Xgl_pt_i2d*) pl->geom_ptr.base_ptr;
   step_size = pl->geom_ptr.step_size;

   for (i = 0; i < num_pts; i++) {
      x1 = pts->x;
      y1 = pts->y;
      XGLI_CALC_PICK_OUTCODE_2D(cc, x1, y1);

      if (cc == 0x0) {
         ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
            return(1);
        }

      if ((acc &= cc) == 0x0) {
         Xgl_sgn32  dx, dy;
         float      x, y;
         double     t;

         acc = cc;

         dx = x1 - (pts - 1)->x;
         dy = y1 - (pts - 1)->y;
         XGLI_PICK_CLIP_POINT(cc, x1, y1);
         if (cc == 0x0) {
            ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
            return 1;
         }
      }

      XGLI_INCR(pts, Xgl_pt_i2d*, step_size);

   }

   //
   // If close_flag, treat this as a polygon
   //

   if (close_flag) {
      x1 = first_pt->x;
      y1 = first_pt->y;

      XGLI_CALC_PICK_OUTCODE_2D(cc, x1, y1);

      if (cc == 0x0) {
         ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
         return(1);
      }

      if ((acc &= cc) == 0x0) {
         Xgl_sgn32  dx, dy;
         Xgl_sgn32  x, y;
         Xgl_sgn32  t;
 
         dx = x1 - (pts - 1)->x;
         dy = y1 - (pts - 1)->y;
         XGLI_PICK_CLIP_POINT(cc, x1, y1);
         if (cc == 0x0) {
            ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
            return 1;
         }
      }
   }

   return 0;
}

//
// used for pgon picking
//

static float aperture[4];


static void xgli_swp_2d_pick_clip_pgon(
   Xgli_point_list*  in_pl,
   Xgli_point_list*  out_pl)
{
   Xgl_pt_i2d*  pre_stage;
   Xgl_pt_i2d*  cur_stage;
   Xgl_pt_i2d*  P;
   Xgl_pt_i2d*  Q;
   Xgl_pt_i2d*  pt;
   Xgl_sgn32    n_pre_s, n_cur_s;
   Xgl_sgn32    i, j, c;
   Xgl_usgn8    P_code, Q_code;
   float        P_plan, Q_plan;
   double       t;

   n_pre_s = in_pl->current_num_points;

   //
   // Initialize the first stage with the input point list.
   // TODO: do we really need to copy here?
   //

   pre_stage = new Xgl_pt_i2d[n_pre_s + 1];
   memcpy((void *) pre_stage, in_pl->geom_ptr.base_ptr,
         n_pre_s * sizeof (Xgl_pt_i2d));

   //
   // Cycle through the 4 clip lines formed by the pick aperture.
   //

   for (i = 0; (i < 4) && (n_pre_s > 2); i++) {
      c = i >> 1;

      //
      // Allocate memory for this stage
      //

      cur_stage = new Xgl_pt_i2d[2 * n_pre_s];

      P = &pre_stage[n_pre_s - 1];
      P_plan = ((Xgl_sgn32 *) P)[c] - aperture[i];
      if (i & 0x01)
         P_code = (P_plan > 0.0);
      else
         P_code = (P_plan < 0.0);

      Q = pre_stage;

      //
      // Scane through all the vertex points stored for the previous
      //  stages.  For any intersections with the i'th clipping
      //  plane, compute the clipped point.
      //

      for (j = 0, n_cur_s = 0; j < n_pre_s; j++) {
         Q_plan = ((Xgl_sgn32 *) Q)[c] - aperture[i];
         if (i & 0x01)
            Q_code = (Q_plan > 0.0);
         else
            Q_code = (Q_plan < 0.0);

         //
         // If one point is inside and the other outside, there must
         //  be an intersection.  Calculate the clipped point.
         //

         if (P_code ^ Q_code) {
            pt = cur_stage + n_cur_s;
            t = P_plan / (P_plan = Q_plan);
            pt->x = P->x + t * (Q->x - P->x);
            pt->y = P->y + t * (Q->y - P->y);
            n_cur_s++;
         }

         if (!Q_code) {
            *(cur_stage + n_cur_s) = *Q;
            n_cur_s++;
         }

         //
         // Move on to the next point
         //

         P = Q;
         Q++;
         P_code = Q_code;
         P_plan = Q_plan;
      }

      //
      // Now that all the vertices have been clipped, free the previous
      //  stage's memory and advance to the next.
      //

      XGLI_DELETE_ARRAY(pre_stage);
      pre_stage = cur_stage;
      n_pre_s = n_cur_s;;
   }

   //
   // Do post-processing
   //

   if (! (n_pre_s & 0x01)) {
      Xgl_pt_i2d* p1;
      Xgl_pt_i2d* p2;

      p1 = pre_stage;
      for (i = 0; i != n_pre_s -1; i++, p1++) {
         p2 = &pre_stage[n_pre_s - (i + 1)];
         if (p1->x != p2->x || p1->y != p2->y)
            break;
      }
      if (i == n_pre_s / 2)
         n_pre_s = 0;
   }

   //
   // Copy to output
   //

   if (n_pre_s > 2) {
      memcpy(out_pl->geom_ptr.base_ptr, (void *) pre_stage,
         n_pre_s * sizeof (Xgl_pt_i2d));
      out_pl->current_num_points = n_pre_s;
   } else
      out_pl->current_num_points = 0;

   XGLI_DELETE_ARRAY (pre_stage);
}


int XglSwpCtx2dDef::pickPolygon(
   Xgl_usgn32        num_lists,
   Xgli_point_list*  pl)
{
   int                   i;
   int                   rval;
   Xgl_usgn32            pick_id1, pick_id2;
   Xgli_point_list       static_opl;
   Xgli_point_list*      opl;
   Xgl_surf_fill_style   fill_style;
   const Xgl_bounds_d2d& ap = ctx->getPickAperture();
   const Xgl_bounds_d2d& vcb = viewGrpItf->getVclipBoundsDc();

   //
   //  Copy the pick aperture
   //
   aperture[0] = (float) ap.xmin;
   aperture[1] = (float) ap.xmax;
   aperture[2] = (float) ap.ymin;
   aperture[3] = (float) ap.ymax;

   //
   // See if pick aperture is outside of view clip bounds in DC
   //
   if ((ap.xmin > (float) vcb.xmax) || (ap.xmax < (float) vcb.xmin) ||
       (ap.ymin > (float) vcb.ymax) || (ap.ymax < (float) vcb.ymin))
      return 0;

   //
   // Test for edge case
   //

   for (i = 0; i < num_lists; i++) {
      if (pickPolyline(&pl[i], TRUE))
         return 1;
   }

   fill_style = ctx->getSurfFrontFillStyle();

   //
   // If we care about fill style then pgon was not picked if hollow
   //  or empty.
   //

   if ((ctx->getPickSurfStyle() == XGL_PICK_SURF_AS_FILL_STYLE) &&
       ((fill_style == XGL_SURF_FILL_HOLLOW) ||
        (fill_style == XGL_SURF_FILL_EMPTY)))
      return 0;

   //
   // Pick style is solid.  See if the pick occurred inside or outside
   // the polygon by clipping the polygon bounds to the
   // pick aperture.
   //

   opl = &static_opl;

   pick_id1 = ctx->getPickId1(); 
   pick_id2 = ctx->getPickId2();

   opl->geom_ptr.base_ptr = (void *) new Xgl_pt_i2d[3*pl->current_num_points];
   xgli_swp_2d_pick_clip_pgon(pl, opl);

   //
   // If there is one bound as a result of the clipping, either
   //  the aperture is inside the pgon, or the pgon is inside
   //  the aperture.  Either way the pick succeeded.
   //

   if (!opl->current_num_points) {
      rval = 0;
   } else {
      ctx->addPickToBuffer(pick_id1, pick_id2);
      rval = 1;
   }

   XGLI_DELETE_ARRAY (opl->geom_ptr.base_ptr);
   return rval;
}


static inline Xgl_boolean xgli_distance_comparison(
	float x, 
	float y, 
	float limit)
{
    return ((x*x + y*y) <= limit);
}

static inline Xgl_boolean xgli_cross_product_up(
	float x0, 
	float y0, 
	float x1, 
	float y1)
{
    return (x0 * y1) >= (x1 * y0);
}


int XglSwpCtx2dDef::pickCircle(
	Xgl_pt_f2d		aperture[4],
	Xgl_pt_flag_f2d&	center,
	float			radius)
{
    TRACE("XglSwpCtx2dDef::pickCircle");

    Xgl_boolean		inside[4];
    float		radius_sq;
    Xgl_boolean		at_least_one_inside;
    Xgl_boolean		all_inside;
    Xgl_surf_fill_style	fill_style;
    Xgl_boolean		edge_flag;

    fill_style = ctx->getSurfFrontFillStyle();
    edge_flag = ctx->getSurfEdgeFlag();

    if ((fill_style == XGL_SURF_FILL_EMPTY) && 
	!(edge_flag && center.flag)) {
	return 0;
    }

    radius_sq = radius * radius;
    inside[0] = xgli_distance_comparison(
			aperture[0].x - center.x,
			aperture[0].y - center.y,
			radius_sq);
    inside[1] = xgli_distance_comparison(
			aperture[1].x - center.x,
			aperture[1].y - center.y,
			radius_sq);
    inside[2] = xgli_distance_comparison(
			aperture[2].x - center.x,
			aperture[2].y - center.y,
			radius_sq);
    inside[3] = xgli_distance_comparison(
			aperture[3].x - center.x,
			aperture[3].y - center.y,
			radius_sq);

    at_least_one_inside = inside[0] || inside[1] || inside[2] || inside[3];
    all_inside = inside[0] && inside[1] && inside[2] && inside[3];
    
    if ((at_least_one_inside && !all_inside && 
	 ((fill_style == XGL_SURF_FILL_HOLLOW) || 
	  (edge_flag && center.flag))) ||
	(at_least_one_inside && 
	 (fill_style != XGL_SURF_FILL_HOLLOW) &&
	 (fill_style != XGL_SURF_FILL_EMPTY))) {

	// This is an actual pick.
	//
	ctx->addPickToBuffer(ctx->getPickId1(), ctx->getPickId2());
	return 1;
    }
    else {
	// If the circle is smaller than the pick aperture and entirely
	// within it, then it should be picked.  The same is true for
	// some cases when a small circle is partly within a large
	// aperture.  But the test above would have missed these cases 
	// because all the aperture's vertices would have
	// been outside of the circle.  This case should be rare so the
	// following test is approximate but fast.  It may miss some
	// picks when less than half of a small circle is within the
	// pick aperture.
	//
	Xgl_boolean	up[4];
	Xgl_boolean	all_up;
	Xgl_boolean	all_down;

	up[0] = xgli_cross_product_up(
			aperture[0].x - center.x, aperture[0].y - center.y,
			aperture[1].x - center.x, aperture[1].y - center.y);
	up[1] = xgli_cross_product_up(
			aperture[1].x - center.x, aperture[1].y - center.y,
			aperture[2].x - center.x, aperture[2].y - center.y);
	up[2] = xgli_cross_product_up(
			aperture[2].x - center.x, aperture[2].y - center.y,
			aperture[3].x - center.x, aperture[3].y - center.y);
	up[3] = xgli_cross_product_up(
			aperture[3].x - center.x, aperture[3].y - center.y,
			aperture[0].x - center.x, aperture[0].y - center.y);

	all_up = up[0] && up[1] && up[2] && up[3];
	all_down = !(up[0] || up[1] || up[2] || up[3]);

	return all_up || all_down;
    }
}
