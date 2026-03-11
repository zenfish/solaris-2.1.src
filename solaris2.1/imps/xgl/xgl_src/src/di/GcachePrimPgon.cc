/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimPgon.cc	1.3	92/10/23 SMI"	/* SOURCE	*/

#include "xgli/Gcache.h"
#include "xgli/Device.h"
#include "xgli/GcachePrimPgon.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/utils.h"
#include "xgli/Utils3d.h"
#include "xgli/PgonClass.h"

Xgl_boolean
XglGcachePrimPgon::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_PGON)
	return TRUE;
    else
	return XglGcachePrimFacetList::isA(t);
}

void
XglGcachePrimPgon::display(XglContext* ctx)
{
    Xgl_boolean          do_orig_pgon;
    Xgl_boolean          edges;
    XglContext3d*		ctx3d;
    XglContext2d*		ctx2d;
    Xgl_boolean		ctx_is_3d;
	
    if ((ctx->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
	ctx_is_3d = TRUE;
	ctx3d = (XglContext3d*) ctx;
    }
    else if ((ctx->getObjType() == XGL_2D_CTX) && !saved_ctx_is_3d) {
	ctx_is_3d = FALSE;
	ctx2d = (XglContext2d*) ctx;
    }
    else {
	// TODO error mismatch between saved ctx and the current ctx
	return;
    }

    
    do_orig_pgon = FALSE;
    
    if ((render_prim_type == XGL_PRIM_MULTI_SIMPLE_POLYGON) &&
	(gcache_obj->getDoPolygonDecomp())) {
	
	/* The pgon has been decomposed into a list of triangle stars */
	Xgl_surf_fill_style	fill_style;
	Xgl_pt_list_list	*decomp_pll;
	Xgl_boolean         	front_facing = TRUE;
	Xgl_pt_f3d* 		normal;
	Xgl_boolean		do_silhouette = FALSE;
	
	if (ctx_is_3d) {
	    Xgl_boolean 	use_front_attributes, use_back_attributes;
	    Xgl_surf_fill_style front_style;
	    Xgl_surf_fill_style back_style;
	    Xgl_boolean         distinguish;
	    Xgl_surf_cull_mode  cull_mode;
		

	    front_style = ctx3d->getSurfFrontFillStyle();
	    back_style = ctx3d->getSurfBackFillStyle();
	    cull_mode = ctx3d->getSurfFaceCull();
	    distinguish = ctx3d->getSurfFaceDistinguish();

	    /* find out what attributes will be used */
	    if (distinguish) {
		switch (cull_mode) {
		  case XGL_CULL_OFF:
		    use_front_attributes = TRUE;
		    use_back_attributes = TRUE;
		    break;
		    
		  case XGL_CULL_BACK:
		    use_front_attributes = TRUE;
		    use_back_attributes = FALSE;
		    break;
		    
		  case XGL_CULL_FRONT:
		    use_front_attributes = FALSE;
		    use_back_attributes = TRUE;
		    break;
		}
	    }
	    else {
		use_front_attributes = TRUE;
		use_back_attributes = FALSE;
	    }
	    
	    if (use_front_attributes)
		fill_style = front_style;
	    else
		fill_style = back_style;
	    
	    /* see if orig pgon data must be used to avoid seeing */
	    /* the tessalation                                    */
	    if (distinguish) {
		if (cull_mode == XGL_CULL_FRONT &&
		    back_style == XGL_SURF_FILL_HOLLOW)
		    do_orig_pgon = TRUE;
		else if (cull_mode == XGL_CULL_BACK &&
			 front_style == XGL_SURF_FILL_HOLLOW)
		    do_orig_pgon = TRUE;
	    }
	    else if (front_style == XGL_SURF_FILL_HOLLOW)
		do_orig_pgon = TRUE;
	    
	    /* now the biggie - see if we need to determine the pgon */
	    /* facing */
	    if (!do_orig_pgon &&
		use_front_attributes && use_back_attributes &&
		front_style != back_style  &&
		(front_style == XGL_SURF_FILL_HOLLOW ||
		 back_style == XGL_SURF_FILL_HOLLOW)) {
		
		/* determine if pgon is front or back facing */
		switch (decomp_fl.facet_type) {
		  case XGL_FACET_NORMAL:
		    normal = &(decomp_fl.facets.normal_facets->normal);
		    break;
		    
		  case XGL_FACET_COLOR_NORMAL:
		    normal = &(decomp_fl.facets.color_normal_facets->normal);
		    break;
		}
		
		/* if culled were done */
		front_facing = (XgliUtFaceDistinguish(ctx3d, normal,
					display_pll->pt_lists->pts.f3d) ==
				ctx3d->getSurfFrontAttr3d());
		if (front_facing && (cull_mode == XGL_CULL_FRONT))
		    return;
		if (!front_facing && (cull_mode == XGL_CULL_BACK))
		    return;
		
		if (front_facing)
		    fill_style = front_style;
		else
		    fill_style = back_style;
	    }
	    do_silhouette = ctx3d->getSurfSilhouetteEdgeFlag();
	}
	
	if (!gcache_obj->getShowDecompEdges() &&
	    !(do_silhouette &&
	      fill_style == XGL_SURF_FILL_EMPTY &&
	      ctx->getSurfEdgeFlag() == FALSE) &&
	    fill_style == XGL_SURF_FILL_HOLLOW)
	    do_orig_pgon = TRUE;
	
	if (!do_orig_pgon) {
	    if (pgon_convex) {
		if (ctx_is_3d)
		    ctx3d->multiSimplePolygon(mspg_flags,
					      &decomp_fl,
					      display_pll->bbox, 1,
					      display_pll->pt_lists);
		else
		    ctx2d->multiSimplePolygon(mspg_flags,
					      &decomp_fl,
					      display_pll->bbox, 1,
					      display_pll->pt_lists);
	    }
	    else {
		edges = ctx->getSurfEdgeFlag();
		
		if (edges && !gcache_obj->getShowDecompEdges())
		    ctx->setSurfEdgeFlag(FALSE);
		
		/* pgon was decomposed into an msp list */
		decomp_pll = decomp_plm.get_pll();

		if (ctx_is_3d)
		    ctx3d->multiSimplePolygon(mspg_flags,
					      display_fll->facet_lists,
					      decomp_pll->bbox,
					      decomp_pll->num_pt_lists,
					      decomp_pll->pt_lists);
		else
		    ctx2d->multiSimplePolygon(mspg_flags,
					      display_fll->facet_lists,
					      decomp_pll->bbox,
					      decomp_pll->num_pt_lists,
					      decomp_pll->pt_lists);
	    }
	    
	    /* turn edges on and render orig polygon as empty */
	    if (edges && !gcache_obj->getShowDecompEdges() && !pgon_convex) {
		ctx->setSurfEdgeFlag(TRUE);
		
		if (ctx_is_3d) {
		    if (front_facing)
			ctx3d->setSurfFrontFillStyle(XGL_SURF_FILL_EMPTY);
		    else
			ctx3d->setSurfBackFillStyle(XGL_SURF_FILL_EMPTY);
		}
		else {
		    ctx2d->setSurfFrontFillStyle(XGL_SURF_FILL_EMPTY);
		}
		
		if (pgon_pll->num_pt_lists == 0)
		    return;

		if (ctx_is_3d)
		    ctx3d->polygon(pgon_facet_type,
			     pgon_facet_ptr, 
			     pgon_pll->bbox, 
			     pgon_pll->num_pt_lists, 
			     pgon_pll->pt_lists);
		else
		    ctx2d->polygon(pgon_facet_type,
			     pgon_facet_ptr, 
			     pgon_pll->bbox, 
			     pgon_pll->num_pt_lists, 
			     pgon_pll->pt_lists);
		
		/* restore fill style */
		if (ctx_is_3d) {
		    if (front_facing) 
			ctx3d->setSurfFrontFillStyle(fill_style);
		    else
			ctx3d->setSurfBackFillStyle(fill_style);
		}
		else
		    ctx2d->setSurfFrontFillStyle(fill_style);
	    }
	}
    }
    
    if (render_prim_type == XGL_PRIM_POLYGON || do_orig_pgon) {
	if (ctx_is_3d) {
	    if (gcache_obj->getUseApplGeom()) {
		ctx3d->polygon(pgon_facet_type,
			     pgon_facet_ptr, 
			     appl_pll.bbox, 
			     appl_pll.num_pt_lists, 
			     appl_pll.pt_lists);
	    }
	    else {
		if (pgon_pll->num_pt_lists == 0)
		    return;
		ctx3d->polygon(pgon_facet_type,
			     pgon_facet_ptr, 
			     pgon_pll->bbox, 
			     pgon_pll->num_pt_lists, 
			     pgon_pll->pt_lists);
	    }
	}
	else {
	    if (gcache_obj->getUseApplGeom()) {
		ctx2d->polygon(pgon_facet_type,
			     pgon_facet_ptr, 
			     appl_pll.bbox, 
			     appl_pll.num_pt_lists, 
			     appl_pll.pt_lists);
	    }
	    else {
		if (pgon_pll->num_pt_lists == 0)
		    return;
		ctx2d->polygon(pgon_facet_type,
			     pgon_facet_ptr, 
			     pgon_pll->bbox, 
			     pgon_pll->num_pt_lists, 
			     pgon_pll->pt_lists);
	    }
	}
    }
}


Xgl_boolean
XglGcachePrimPgon::validate(XglContext* ctx)
{
    if (saved_ctx_is_3d && (ctx->getObjType() == XGL_3D_CTX))
	return (validateModelClippingState((XglContext3d*)ctx));
    else
	return (TRUE);
}

void
XglGcachePrimPgon::cache(XglContext* 		ctx,
			 Xgl_facet_type	    	facet_type,
			 Xgl_facet	    	*facet,
			 Xgl_bbox	    	*bbox,
			 Xgl_usgn32	    	num_pl,
			 Xgl_pt_list	    	*pl)
{

    if (ctx->getObjType() != XGL_3D_CTX) {
	// TODO
	/* 
	if (xgli_error_detection) {
	    xgli_error_report(XGL_ERR_NUM(103), XGL_GCACHE, 0);	
	}
	*/
	saved_ctx_is_3d = FALSE;
	return;
    }
    saved_ctx_is_3d = TRUE;

    mspg_cwccw_flag = 0;  /* indeterminate */

    if (pl == NULL) {
	orig_prim_type = XGL_PRIM_NONE;
	render_prim_type = XGL_PRIM_NONE;
	return;
    }
    else {
	orig_prim_type = XGL_PRIM_POLYGON;
	render_prim_type = XGL_PRIM_POLYGON;
    }

    if (gcache_obj->getUseApplGeom()) {
	appl_pll.bbox = bbox;
	appl_pll.num_pt_lists = num_pl;
	appl_pll.pt_lists = pl;
	pgon_pll = &(appl_pll);

	pgon_facet_type = facet_type;
	pgon_facet_ptr = facet;
    }
    else {
	plm.reset(pl->pt_type);
	plm.copy_pt_lists(NULL,  num_pl, pl);
		    
	pgon_pll = plm.get_pll();
	
	pgon_facet_type = facet_type;
	if (facet) {
	    pgon_facet_ptr = &pgon_facet;
	    pgon_facet = *facet;
	}
	else {
	    pgon_facet_ptr = NULL;
	}
    }

    /* setup pgon facet list list */

    pgon_fl.facet_type = pgon_facet_type;

    switch (pgon_facet_type) {
	case XGL_FACET_NONE:
	    pgon_fl.num_facets = 0;
	    pgon_fl.facets.color_facets = NULL;
	    break;
        case XGL_FACET_COLOR:
	    pgon_fl.num_facets = 1;
	    pgon_fl.facets.color_facets = 
		&(pgon_facet_ptr->color_facet);
	    break;
	case XGL_FACET_NORMAL:
	    pgon_fl.num_facets = 1;
	    pgon_fl.facets.normal_facets = 
		&(pgon_facet_ptr->normal_facet);
	    break;
	case XGL_FACET_COLOR_NORMAL:
	    pgon_fl.num_facets = 1;
	    pgon_fl.facets.color_normal_facets = 
		&(pgon_facet_ptr->color_normal_facet);
	    break;
    };
    
    pgon_fll_info.facet_lists = &(pgon_fl);
    pgon_fll_info.num_facet_lists = 1;

    display_fll = &(pgon_fll_info);
    display_pll = pgon_pll;

    {
	Xgl_usgn32 num_planes = saveModelClippingState((XglContext3d*)ctx);
	if (num_planes > 0)
	    modelClipPgon((XglContext3d*)ctx);
    }

    if (gcache_obj->getDoPolygonDecomp() && 
       !(display_pll->pt_lists[0].pt_type & XGL__HOM)) {

	int		   status = -1;
	Xgl_usgn32         num_out_pt_lists;
	Xgl_pt_list       *out_pt_list;
	Xgl_color_type     color_type;
	Xgl_pt_list_list  *pll;
	Xgl_usgn32         point_size; /* in bytes */
	Xgl_pt_f3d        *pgon_norm;  /* copy to send to geary_check */
	Xgl_pt_list       *flt_pl;
	
	Xgl_pt_f3d     *d_c_normal;
	Xgl_pt_f3d      double_check_normal;
	Xgl_geom_normal geom_normal_type;
	Xgl_boolean	normal_flip;
	int             cwccw_flag=0;
	Xgl_usgn32	sides = 0;	


	geom_normal_type = ((XglContext3d*)ctx)->getSurfGeomNormal();
	normal_flip = ((XglContext3d*)ctx)->getSurfNormalFlip();
	
	render_prim_type = XGL_PRIM_MULTI_SIMPLE_POLYGON;

	pll = display_pll;

	decomp_plm.reset((Xgl_pt_type)(pll->pt_lists[0].pt_type | XGL_FLT));

	// TODO : what is device is NULL? Should have an gcahce attribute
	// for default color type...

	XglDevice* dev = ctx->getDevice();
	if (dev)
	    color_type = dev->getColorType();
	else
	    color_type = XGL_COLOR_INDEX;	// tmp fix untill we add attr

	/* Need a facet normal to do the polygon decomp */
	
	if (facet_type == XGL_FACET_NONE) {
	    (void)calculate_facet_normal(&(decomp_facet.normal_facet.normal),
					 &(pll->pt_lists[0]),
					 geom_normal_type,
					 normal_flip);
	    
	    decomp_fl.facets.normal_facets = 
		&(decomp_facet.normal_facet);
	    decomp_fl.facet_type = decomp_facet_type =
	      XGL_FACET_NORMAL;

	    d_c_normal = &(decomp_facet.normal_facet.normal);
	    cwccw_flag = 1;  /* ccw */
	}
	else if (facet_type == XGL_FACET_COLOR) {
	    (void)calculate_facet_normal(
			&(decomp_facet.color_normal_facet.normal),
			&(pll->pt_lists[0]),
		        geom_normal_type,
			normal_flip);

	    decomp_facet.color_normal_facet.color =
	      facet->color_facet.color;
	    decomp_fl.facets.color_normal_facets = 
		&(decomp_facet.color_normal_facet);
	    decomp_fl.facet_type = decomp_facet_type =
	      XGL_FACET_COLOR_NORMAL;

	    d_c_normal = &(decomp_facet.color_normal_facet.normal);
	    cwccw_flag = 1;  /* ccw */
	}
	else if (facet_type == XGL_FACET_NORMAL) {
	    decomp_facet.normal_facet.normal = facet->normal_facet.normal;
	    decomp_fl.facets.normal_facets = 
		&(decomp_facet.normal_facet);
	    decomp_fl.facet_type = decomp_facet_type =
	      XGL_FACET_NORMAL;

	    d_c_normal = &double_check_normal;
	    (void)calculate_facet_normal(d_c_normal, &(pll->pt_lists[0]),
					 geom_normal_type,
					 normal_flip);
    
	    if (d_c_normal->x*facet->normal_facet.normal.x +
	        d_c_normal->y*facet->normal_facet.normal.y +
	        d_c_normal->z*facet->normal_facet.normal.z > 0.0)
		    cwccw_flag = 1;  /* ccw */
	    else
		    cwccw_flag = -1;  /* cw */
	}
	else if (facet_type == XGL_FACET_COLOR_NORMAL) {
	    decomp_facet.color_normal_facet.normal =
	      facet->color_normal_facet.normal;
	    
	    decomp_facet.color_normal_facet.color =
	      facet->color_normal_facet.color;
	    
	    decomp_fl.facets.color_normal_facets = 
		&(decomp_facet.color_normal_facet);
	    
	    decomp_fl.facet_type = decomp_facet_type =
	      XGL_FACET_COLOR_NORMAL;

	    d_c_normal = &double_check_normal;
	    (void)calculate_facet_normal(d_c_normal, &(pll->pt_lists[0]),
					 geom_normal_type,
					 normal_flip);

	    if (d_c_normal->x*facet->color_normal_facet.normal.x +
	        d_c_normal->y*facet->color_normal_facet.normal.y +
	        d_c_normal->z*facet->color_normal_facet.normal.z > 0.0)
		    cwccw_flag = 1;  /* ccw */
	    else
		    cwccw_flag = -1;  /* cw */
	}

	if (geom_normal_type==XGL_GEOM_NORMAL_LAST_POINTS)
	    cwccw_flag = -cwccw_flag;

	if (gcache_obj->getPolygonType() == XGL_POLYGON_COMPLEX) {
	  
	  /* see if a tri-star can be used to render the polygon */
	  if (num_pl == 1) {
	      sides = pl->num_pts;
	      if (pl->num_pts == 3)
		status = 3;
	      else {
		  if (decomp_facet_type == XGL_FACET_NORMAL)
		    pgon_norm =
		      &decomp_fl.facets.normal_facets->normal;
		  else
		    pgon_norm =
		      &decomp_facet.color_normal_facet.normal;

		  point_size =
		    xgl_util_compute_size_of_pt (pll->pt_lists->pt_type);

		  setupPrimData();
		  if (XgliUtClassifyPgon(&(primData.getApiData()->point_data), pgon_norm) ==
		      XGL_PGON_TRISTAR) {
		      status = 2;
		  }
	      }
	  }
	  if (status == -1) {
	      /* convert point to floating point - */
	      /* decomp routine only handles floats */
	      if (pl->pt_type & XGL_FLT) {
		  flt_pl = pll->pt_lists;
		  status = XgliUtDecomposePgon(
					       decomp_facet_type, 
					       &(decomp_facet),
					       num_pl, flt_pl,
					       &num_out_pt_lists, &out_pt_list,
					       color_type, d_c_normal,
					       geom_normal_type, normal_flip);
	      }
	  }
      }	
      else if (gcache_obj->getPolygonType() == XGL_POLYGON_NSI) {

	  /* see if a tri-star can be used to render the polygon */
	  if (num_pl == 1) {
	      sides = pl->num_pts;
	      if (pl->num_pts == 3)
		status = 3;
	      else {
		  if (decomp_facet_type == XGL_FACET_NORMAL)
		    pgon_norm =
		      &decomp_fl.facets.normal_facets->normal;
		  else
		    pgon_norm =
		      &decomp_facet.color_normal_facet.normal;

		  point_size =
		    xgl_util_compute_size_of_pt (pll->pt_lists->pt_type);
		  
		  setupPrimData();
		  if (XgliUtClassifyPgon(&(primData.getApiData()->point_data), pgon_norm) ==
		      XGL_PGON_TRISTAR) {
		      status = 2;
		  }

	      }
	  }

	  if (status == -1) {
	      /* convert point to floating point - */
	      /* decomp routine only handles floats */
	      if (pl->pt_type & XGL_FLT) {
		flt_pl = pll->pt_lists;
		status = XgliUtDecomposeNsiPgon(
						decomp_facet_type, 
						&(decomp_facet),
						num_pl, flt_pl,
						&num_out_pt_lists, &out_pt_list,
						color_type, d_c_normal,
						geom_normal_type, normal_flip);
	    }
	  }
	}

	if (status == 1) {
	    /* polygon was decomposed into a list of triangles - will */
            /* be rendered with multi_simple_polygon                  */
	    pgon_convex = FALSE;

	    decomp_plm.use_pt_lists(NULL, num_out_pt_lists, out_pt_list);
	    display_pll = decomp_plm.get_pll();

	    mspg_flags = XGL_FACET_FLAG_SHAPE_CONVEX |
		         XGL_FACET_FLAG_FN_CONSISTENT;

	    decomp_fll_info.num_facet_lists = 1;
	    decomp_fll_info.facet_lists = &(decomp_fl);

	    decomp_fl.facet_type = decomp_facet_type;
	    decomp_fl.num_facets = num_out_pt_lists;

	    flm.reset (decomp_facet_type);

	    flm.duplicate_facet_to_list(num_out_pt_lists,
					&decomp_facet,
					decomp_facet_type);

	    display_fll = flm.get_fll();

	    /* free copy converted list */
	    if (!(pl->pt_type & XGL_FLT))
	      XGLI_FREE (flt_pl);
	}
	else if (status == 2 || status == 3) {
	  /* a tristar can be used to render this polygon */
	  pgon_convex = TRUE;

	  if (status == 3)
	    /* three sided polygon */
	    mspg_flags = XGL_FACET_FLAG_SIDES_ARE_3 |
		                      XGL_FACET_FLAG_SHAPE_CONVEX |
                                      XGL_FACET_FLAG_FN_CONSISTENT;
	  else
	    mspg_flags = XGL_FACET_FLAG_SHAPE_CONVEX |
                                      XGL_FACET_FLAG_FN_CONSISTENT;

	  if (sides == 4)
	    mspg_flags |= XGL_FACET_FLAG_SIDES_ARE_4;

	  decomp_fl.facet_type = decomp_facet_type;
	  decomp_fl.facets.color_facets = 
	    (Xgl_color_facet *) &decomp_facet;
	  decomp_fl.num_facets = 1;
	  display_fll = &decomp_fll_info;

	  flm.reset(decomp_facet_type);

	  flm.duplicate_facet_to_list(1,
				      &decomp_facet,
				      decomp_facet_type);

	  display_fll = flm.get_fll();
	}
	else {
	    /* TODO error -- memory alloc failed */
	    /* xgli_sys_error_report(XGL_ERR_NUM(-1), 0);*/
	}
	if (mspg_flags & XGL_FACET_FLAG_FN_CONSISTENT) {
	    /* this should always be true */
	    if (cwccw_flag == 1)
		mspg_flags |= XGL_FACET_FLAG_FN_CONSISTENT_CCW;
	    else if (cwccw_flag == -1)
		mspg_flags |= XGL_FACET_FLAG_FN_CONSISTENT_CW;
	}
    }

}
