/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimMspg.cc	1.3	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/Gcache.h"
#include "xgli/GcachePrimMspg.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/utils.h"

Xgl_boolean
XglGcachePrimMspg::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_MSPG)
	return TRUE;
    else
	return XglGcachePrimFacetList::isA(t);
}

void
XglGcachePrimMspg::display(XglContext* ctx)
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
    edges = ctx->getSurfEdgeFlag();

    if (ctx_is_3d) {
	Xgl_surf_fill_style front_style;
	Xgl_surf_fill_style back_style;
	Xgl_boolean         distinguish;
	Xgl_surf_cull_mode  cull_mode;
	
	front_style = ctx3d->getSurfFrontFillStyle();
	back_style = ctx3d->getSurfBackFillStyle();
	cull_mode = ctx3d->getSurfFaceCull();
	distinguish = ctx3d->getSurfFaceDistinguish();

	if (!distinguish && front_style == XGL_SURF_FILL_HOLLOW)
	    do_orig_pgon = TRUE;
	else if (cull_mode == XGL_CULL_OFF &&
		 (front_style == XGL_SURF_FILL_HOLLOW ||
		  (back_style == XGL_SURF_FILL_HOLLOW && distinguish)))
	    do_orig_pgon = TRUE;
	else if (cull_mode == XGL_CULL_FRONT &&
		 (distinguish && back_style == XGL_SURF_FILL_HOLLOW))
	    do_orig_pgon = TRUE;
	else if (cull_mode == XGL_CULL_BACK &&
		 front_style == XGL_SURF_FILL_HOLLOW)
	    do_orig_pgon = TRUE;
    }
    else {
	Xgl_surf_fill_style fill_style;
	
	fill_style = ctx->getSurfFrontFillStyle();
	
	if (fill_style == XGL_SURF_FILL_HOLLOW)
	    do_orig_pgon = TRUE;
    }
    
    if (do_orig_pgon || edges) {
	if (gcache_obj->getUseApplGeom()) {
	    if (ctx_is_3d)
		ctx3d->multiSimplePolygon(orig_mspg_flags, 
					  appl_fll.facet_lists,
					  appl_pll.bbox,
					  appl_pll.num_pt_lists,
					  appl_pll.pt_lists);
	    else 
		ctx2d->multiSimplePolygon(orig_mspg_flags, 
					  appl_fll.facet_lists,
					  appl_pll.bbox,
					  appl_pll.num_pt_lists,
					  appl_pll.pt_lists);
	}
	else {
	    if (ctx_is_3d)
		ctx3d->multiSimplePolygon(orig_mspg_flags, 
					  display_fll->facet_lists,
					  display_pll->bbox,
					  display_pll->num_pt_lists,
					  display_pll->pt_lists);
	    else
		ctx2d->multiSimplePolygon(orig_mspg_flags, 
					  display_fll->facet_lists,
					  display_pll->bbox,
					  display_pll->num_pt_lists,
					  display_pll->pt_lists);
	}	
    }
    else {
	    if (ctx_is_3d)
		ctx3d->multiSimplePolygon(mspg_flags,
					  display_fll->facet_lists,
					  display_pll->bbox,
					  display_pll->num_pt_lists,
					  display_pll->pt_lists);
	    else
		ctx2d->multiSimplePolygon(mspg_flags,
					  display_fll->facet_lists,
					  display_pll->bbox,
					  display_pll->num_pt_lists,
					  display_pll->pt_lists);
    }
    
}

Xgl_boolean
XglGcachePrimMspg::validate(XglContext* ctx)
{
    if (saved_ctx_is_3d && (ctx->getObjType() == XGL_3D_CTX))
	return (validateModelClippingState((XglContext3d*)ctx));
    else
	return (TRUE);
}


/* From XGL 2.0: 	pgon_class.h 1.5 91/08/12 SMI	*/

/*
 * Copyright (c) 1991 by Sun Microsystems, Inc.
 */

#define XGL_PGON_DEGENERATE          (Xgl_polygon_class)0x1
#define XGL_PGON_SIDES_ARE_3         (Xgl_polygon_class)0x2
#define XGL_PGON_SIDES_ARE_4         (Xgl_polygon_class)0x4
#define XGL_PGON_SIDES_UNSPECIFIED   (Xgl_polygon_class)0x8
#define XGL_PGON_TRISTAR             (Xgl_polygon_class)0x10
#define XGL_PGON_CONV_ONEBOUND       (Xgl_polygon_class)0x20
#define XGL_PGON_COMPLEX             (Xgl_polygon_class)0x40
#define XGL_PGON_NSI                 (Xgl_polygon_class)0x80
#define XGL_PGON_CHEVRON             (Xgl_polygon_class)0x100
#define XGL_PGON_BOW_TIE             (Xgl_polygon_class)0x200
#define XGL_PGON_MONOTON             (Xgl_polygon_class)0x400

typedef Xgl_sgn32 Xgl_polygon_class;

static void xgli_calculate_f3d_pgon_facet_normal(Xgl_pt_list         *pl,
						 int                  displcmnt,
						 Xgl_pt_f3d          **pnormal);

Xgl_polygon_class
xgli_3d_pgon_categorize (Xgl_facet_type       facet_type,
			 Xgl_facet           *facet,
			 Xgl_usgn32           num_pt_lists,
			 Xgl_pt_list          pl[]);
			 
static
Xgl_polygon_class
xgli_f3d_geary_check (
    Xgl_pt_list         *pl,
    int                  displcmnt, /* displacment in bytes */
    Xgl_pt_f3d          *pnormal);

static Xgl_polygon_class
xgli_f3d_geary_check_tryhard (
			      Xgl_pt_list         *pl,
			      int                  displcmnt, /* displacment in bytes */
			      Xgl_pt_f3d          *pnormal,
			      int		  *offs);    /* ret'd starting tristar vertex*/
						 
void
XglGcachePrimMspg::cache(XglContext*		ctx,
			 Xgl_facet_flags        flags,
			 Xgl_facet_list	    	*fl,
			 Xgl_bbox	    	*bbox,
			 Xgl_usgn32	    	num_pl,
			 Xgl_pt_list	    	*pl)
{
    XglContext3d*	ctx3d;
    Xgl_usgn32          cur_pl;
    Xgl_pt_list         pt_list;
    Xgl_polygon_class   pgon_class = -1;
    Xgl_usgn32          facet_size;      /* in bytes */
    Xgl_usgn32          point_size;      /* in bytes */
    char               *facet;
    Xgl_pt_f3d     *d_c_normal;
    Xgl_pt_f3d      double_check_normal;
    Xgl_geom_normal geom_normal_type;
    int             cwccw_flag=0;
    int		    cwccw_flag_set=0;
    Xgl_boolean      normal_flip;

    if (ctx->getObjType() != XGL_3D_CTX) {
	//if (xgli_error_detection) {
	//    /* generate error message */
	//    xgli_error_report(XGL_ERR_NUM(103), XGL_GCACHE, 0);	
	//}
	return;
    }
    saved_ctx_is_3d = TRUE;
    ctx3d = (XglContext3d*)ctx;

    mspg_cwccw_flag = 0; /* indeterminate */
    geom_normal_type = ctx3d->getSurfGeomNormal();
    normal_flip = ctx3d->getSurfNormalFlip();

    if (fl == NULL) {
	/* build a dummy facet list if we do not get one from the application */
	fl = &(appl_fl);
	fl->facet_type = XGL_FACET_NONE;
	fl->num_facets = 1;
	fl->facets.color_facets = NULL;
    }
    
    flm.reset(fl->facet_type);

    if (pl == NULL) {
	orig_prim_type = XGL_PRIM_NONE;
	render_prim_type = XGL_PRIM_NONE;
	return;
    }
    else {
	orig_prim_type = XGL_PRIM_MULTI_SIMPLE_POLYGON;
	render_prim_type = XGL_PRIM_MULTI_SIMPLE_POLYGON;

	/*for now, believe what caller says about facet normals*/
	mspg_flags = (flags & XGL_FACET_FLAG_FN_CONSISTENT);
    }

    /* calculate facet size - used to increment facet pointer */
    if (fl->facet_type == XGL_FACET_NONE || fl->num_facets < num_pl)
      {
	facet_size = 0;
	facet = NULL;
      }
    else
      {
	facet_size = xgli_util_compute_size_of_facet (fl->facet_type);
	facet = (char *) fl->facets.color_facets;
      }

    point_size = xgl_util_compute_size_of_pt (pl->pt_type);

    if (gcache_obj->getUseApplGeom()) {
	appl_pll.bbox = bbox;
	appl_pll.num_pt_lists = num_pl;
	appl_pll.pt_lists = pl;
	display_pll = &(appl_pll);
	
	appl_fll.num_facet_lists = 1;
	appl_fll.facet_lists = fl;
	display_fll = &(appl_fll);
      }
    else
      {
	/* save original points */
	plm.reset(pl->pt_type);
	plm.copy_pt_lists(NULL, num_pl, pl);

	display_pll = plm.get_pll();

	flm.reset(fl->facet_type);
	flm.copy_facet_lists(1, fl);
	    
	display_fll = flm.get_fll();
      }

    {
	Xgl_usgn32 num_planes = saveModelClippingState((XglContext3d*)ctx);
	if (num_planes > 0) {
	    modelClipPgon((XglContext3d*)ctx);
	    mspg_flags =
 		XGL_FACET_FLAG_SIDES_UNSPECIFIED | XGL_FACET_FLAG_SHAPE_NONCONVEX;
	}

    }

    if (!gcache_obj->getDoPolygonDecomp() || gcache_obj->getUseApplGeom())
      {
	/*Make a pass thru all polygons to categorize.  If we are allowed
	  to decompose, stop as soon as we find a non-tristar.  Otherwise,
	  stop when we have eliminated all possible flags*/

	/* initialize point list structure used by pgon classification */
	pt_list.pt_type = pl->pt_type;

	/* see if any flags can be set */
	if (!facet)
	  {
	    /* do not increment facet data */
	    for (cur_pl = 0; cur_pl < num_pl && pgon_class!=0; cur_pl++)
	      {
		pt_list.num_pts = pl[cur_pl].num_pts;
		pt_list.pts = pl[cur_pl].pts;
		pt_list.bbox = pl[cur_pl].bbox;

		pgon_class &=
		  xgli_3d_pgon_categorize (fl->facet_type, (Xgl_facet*)facet, 1, &pt_list);

		if(gcache_obj->getDoPolygonDecomp() && 
		!(pgon_class & XGL_PGON_TRISTAR))
		    break;
	      }
	  }
	else
	  {
	    for (cur_pl = 0; cur_pl < num_pl && pgon_class!=0; cur_pl++)
	      {
		pt_list.num_pts = pl[cur_pl].num_pts;
		pt_list.pts = pl[cur_pl].pts;
		pt_list.bbox = pl[cur_pl].bbox;

		pgon_class &=
		  xgli_3d_pgon_categorize (fl->facet_type, (Xgl_facet*)facet, 1, &pt_list);

		if(gcache_obj->getDoPolygonDecomp() && 
		   !(pgon_class & XGL_PGON_TRISTAR))
		    break;

		facet += facet_size;
	      }
	  }
      } 

    if (pgon_class & XGL_PGON_SIDES_ARE_3)
      orig_mspg_flags = flags | XGL_FACET_FLAG_SHAPE_CONVEX |
	XGL_FACET_FLAG_SIDES_ARE_3;
    else if (pgon_class & XGL_PGON_TRISTAR)
      orig_mspg_flags = flags | XGL_FACET_FLAG_SHAPE_CONVEX;

    if (pgon_class & XGL_PGON_SIDES_ARE_4)
	     orig_mspg_flags |= XGL_FACET_FLAG_SIDES_ARE_4;


    if(gcache_obj->getDoPolygonDecomp() && !(pl->pt_type & XGL__HOM) &&
        (!gcache_obj->getUseApplGeom() || !(pgon_class & XGL_PGON_TRISTAR)) )
      {
	Xgl_color_type          color_type;
	Xgl_usgn32              num_out_pt_lists;
	Xgl_pt_list            *out_pt_list;
        Xgl_facet_list          gcache_facet;
	Xgl_color_normal_facet  c_n_facet;
        Xgl_boolean             calc_normal;
	void                   *normal;
	register Xgl_boolean    restart = TRUE;
	Xgl_pt_list            *flt_pl;

	/* convert point to floating point - decomp routine only handles floats */
	if (pl->pt_type & XGL_FLT)
	  flt_pl = pl;
	else {
	    // TODO error
	  /* flt_pl = xgli_ctx_3d_cp_cvt (pl, num_pl); */
	    return;
	}

	gcache_facet.facets.color_normal_facets = &c_n_facet;
	gcache_facet.num_facets = 1;

	/* gcache facet will include a calculated normal if none exists */
	if (fl->num_facets < num_pl)
	  {
	    gcache_facet.facet_type = XGL_FACET_NORMAL;
	    normal = (void *) &c_n_facet;
	    facet = NULL;
	    calc_normal = TRUE;
	  }
	else
	  switch (fl->facet_type)
	    {
	    case XGL_FACET_NONE:

	      gcache_facet.facet_type = XGL_FACET_NORMAL;
	      calc_normal = TRUE;
	      normal = (void *) &c_n_facet;
	      facet = NULL;

	      break;

	    case XGL_FACET_NORMAL:

	      gcache_facet.facet_type = XGL_FACET_NORMAL;
	      normal = (void *) &c_n_facet;
	      calc_normal = FALSE;
	      facet = (char *) fl->facets.color_facets;

	      break;

	    case XGL_FACET_COLOR:

	      gcache_facet.facet_type = XGL_FACET_COLOR_NORMAL;
	      normal = (void *) &(c_n_facet.normal);
	      calc_normal = TRUE;
	      facet = (char *) fl->facets.color_facets;

	      break;

	    case XGL_FACET_COLOR_NORMAL:

	      gcache_facet.facet_type = XGL_FACET_COLOR_NORMAL;
	      normal = (void *) &(c_n_facet.normal);
	      calc_normal = FALSE;
	      facet = (char *) fl->facets.color_facets;

	      break;

	    }

	// TODO : what is device is NULL? Should have an gcahce attribute
	// for default color type...

	XglDevice* dev = ctx->getDevice();
	if (dev)
	    color_type = dev->getColorType();
	else
	    color_type = XGL_COLOR_INDEX;	// tmp fix untill we add attr


	flm.reset(gcache_facet.facet_type);

	decomp_plm.reset(flt_pl->pt_type);

	pgon_class = -1;

	/*if we calc the normal, it will be consistent.  Else believe caller*/
	if(calc_normal)
	    mspg_flags = XGL_FACET_FLAG_FN_CONSISTENT;
	    
	/* TODO: It seems like we should also be able to set this if
	 * there's only one point list.  However, on the GPC file
	 * cyl_head, this produces at least 2 polygons that aren't
	 * rendered correctly.  Unfortunately, I don't have time to
	 * figure it out.  Maybe for XGL 3.0 this can be resolved? */
	/* if (num_pl==1)
	    mspg_flags = XGL_FACET_FLAG_FN_CONSISTENT;*/

	for ( cur_pl=0; cur_pl<num_pl ; cur_pl++ )
	  {
	    if (calc_normal) {
	      (void)calculate_facet_normal((Xgl_pt_f3d*)normal,
					   flt_pl, geom_normal_type, normal_flip);
	      d_c_normal = (Xgl_pt_f3d *)normal;
	      if (!cwccw_flag_set) {
		cwccw_flag = 1;  /* ccw */
		cwccw_flag_set = 1;
		if (geom_normal_type == XGL_GEOM_NORMAL_LAST_POINTS)
		    cwccw_flag = -cwccw_flag;
	      }
	    }

	    /* copy any available facet data */
	    switch (fl->facet_type)
	      {
	      case XGL_FACET_NORMAL:

		*((Xgl_pt_f3d *) normal) = ((Xgl_normal_facet *) facet)->normal;
		break;

	      case XGL_FACET_COLOR:

		c_n_facet.color = ((Xgl_color_facet *) facet)->color;
		break;

	      case XGL_FACET_COLOR_NORMAL:

		c_n_facet.normal = ((Xgl_color_normal_facet *) facet)->normal;
		c_n_facet.color = ((Xgl_color_normal_facet *) facet)->color;
		break;

	      default:
		;
	      }

	    if (!calc_normal && (mspg_flags & XGL_FACET_FLAG_FN_CONSISTENT)) {
	      d_c_normal = NULL;
	      if (!cwccw_flag_set) {
		d_c_normal = &double_check_normal;
		if (calculate_facet_normal(d_c_normal,
					   flt_pl,
					   geom_normal_type,
					   normal_flip) == 1) {
		    if (d_c_normal->x * ((Xgl_pt_f3d *) normal)->x +
			d_c_normal->y * ((Xgl_pt_f3d *) normal)->y +
			d_c_normal->z * ((Xgl_pt_f3d *) normal)->z > 0.0)
			    cwccw_flag = 1;  /* ccw */
		    else
			    cwccw_flag = -1;  /* cw */
		    cwccw_flag_set = 1;
		    if (geom_normal_type==XGL_GEOM_NORMAL_LAST_POINTS)
			cwccw_flag = -cwccw_flag;
		}
	      }
	    }

	    /* see if this pgon can be rendered with a tri-star */
	    if (flt_pl->num_pts == 3)
	      {
		decomp_plm.append_pt_lists(flt_pl, 1, restart);

		flm.append_facet_to_list (1, &gcache_facet);
		pgon_class &= ~XGL_PGON_SIDES_ARE_4;
	      }
	    else
	      {
		int offset;


		if (xgli_f3d_geary_check_tryhard (flt_pl, (int)point_size,
			    (Xgl_pt_f3d*)normal, &offset) == XGL_PGON_TRISTAR)
		  {
		    if(offset==0)
		    	decomp_plm.append_pt_lists(flt_pl, 1, restart);
		    else
			decomp_plm.append_pt_lists_offset(flt_pl, 1, offset, restart);


		    flm.append_facet_to_list(1, &gcache_facet);
		    if(flt_pl->num_pts == 4)
			pgon_class &= ~XGL_PGON_SIDES_ARE_3;
		    else
			pgon_class &= 
			    ~(XGL_PGON_SIDES_ARE_3|XGL_PGON_SIDES_ARE_4);
		  }
		else
		  {

		    if (d_c_normal == NULL) {
			d_c_normal = &double_check_normal;
			(void)calculate_facet_normal (d_c_normal, flt_pl,
						      geom_normal_type,
						      normal_flip);
		    }

		    /* decompose into list of triangles */
		    if (XgliUtDecomposePgon (gcache_facet.facet_type,
				(Xgl_facet*)gcache_facet.facets.color_facets, 1, flt_pl,
				&num_out_pt_lists, &out_pt_list, color_type,
				d_c_normal, geom_normal_type, normal_flip) == 1)
		      {
			decomp_plm.append_pt_lists(out_pt_list,
						   num_out_pt_lists,
						   restart);

			flm.append_facet_to_list(num_out_pt_lists, &gcache_facet);
			pgon_class &= 
			    ~(XGL_PGON_SIDES_ARE_3|XGL_PGON_SIDES_ARE_4);
		      }
		    else
		      {
			  // TODO
			/* ran out of meomory in decomp code */
			/* xgli_sys_error_report (XGL_ERR_NUM (-1), 0); */

			return;
		      }
		  }
	      }

	    flt_pl++;
	    restart = FALSE;
	    if (facet)
	      facet += facet_size;
	  }

	display_pll = decomp_plm.get_pll();
	display_fll = flm.get_fll();
    }

    if (mspg_flags & XGL_FACET_FLAG_FN_CONSISTENT) {
	if (cwccw_flag_set) {
	    if (cwccw_flag == 1)
		mspg_flags |= XGL_FACET_FLAG_FN_CONSISTENT_CCW;
	    else if (cwccw_flag == -1)
		mspg_flags |= XGL_FACET_FLAG_FN_CONSISTENT_CW;
	}
    }

    if (pgon_class & XGL_PGON_SIDES_ARE_3)
	mspg_flags |= (XGL_FACET_FLAG_SIDES_ARE_3 |
		XGL_FACET_FLAG_SHAPE_CONVEX);
    else if (pgon_class & XGL_PGON_TRISTAR)
	mspg_flags |= XGL_FACET_FLAG_SHAPE_CONVEX;

    if (pgon_class & XGL_PGON_SIDES_ARE_4)
	mspg_flags |= XGL_FACET_FLAG_SIDES_ARE_4;

    
}



#define XY_PROJECT (int)0
#define YZ_PROJECT (int)1
#define ZX_PROJECT (int)2

#define THRESHOLD 100


#define XGLI_SIZEOF_PT(pt_type) xgl_util_compute_size_of_pt(pt_type)

extern Xgl_usgn32 xgl_util_compute_size_of_pt();

#define ANGLE_LIMIT 100

/*look for tri-starability starting at all vertices, not just vertex 0*/
static
Xgl_polygon_class
xgli_f3d_geary_check_tryhard (
			      Xgl_pt_list         *pl,
			      int                 displcmnt, /* displacment in bytes */
			      Xgl_pt_f3d          *pnormal,
			      int		  *offs)    /* ret'd starting tristar vertex*/
{
    int                  project_type;
    float                cross_ref;
    Xgl_pt_f3d          *first, *next, *wrong, *last, *next_trail;
    Xgl_pt_f3d           v1, v2;
    char		 ang[ANGLE_LIMIT];
    int			 i, offset, using_pos_angles, tcnt;
    Xgl_usgn32		totsize;
    int			 trylimit = 10;	    /*TODO*/

    /* Choose the closest projection plan */
    if (XGLI_ABS ((pnormal)->x) >= XGLI_ABS ((pnormal)->y)) {
	if (XGLI_ABS ((pnormal)->x) >= XGLI_ABS ((pnormal)->z))
	    project_type = YZ_PROJECT;
	else
	    project_type = XY_PROJECT;
    }
    else {
	if (XGLI_ABS ((pnormal)->y) >= XGLI_ABS ((pnormal)->z))
	    project_type = ZX_PROJECT;
	else
	    project_type = XY_PROJECT;
    }

    /*
     * Compare cross products of
     *     vector (0)-(i-2) and vector (0)-(i-1)
     *     and
     *     vector (0)-(i-1) and vector (0)-(i),
     * according to the projection type.
     *
     * If they are of the same sign (same direction)
     *     continue to the next vector
     * else
     *     not a "triangle-star"able polygon
     */

    /* Note: we have at least 3 points */
    totsize = pl->num_pts * displcmnt;
    offset = 0;
    for(tcnt=0; tcnt<trylimit; ++tcnt){
	first = (Xgl_pt_f3d*)((char*)(pl->pts.f3d) + offset * displcmnt);
	next  = (Xgl_pt_f3d*)((char*)first + displcmnt);
	last  = (Xgl_pt_f3d*)((char*)(pl->pts.f3d) + totsize);
	wrong = first;

	switch (project_type) {

	case YZ_PROJECT:
	/***************/

	    /* Find 1st non-null vector */
	    for (;; next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong)
		    return XGL_PGON_DEGENERATE;

		if (next->y != first->y || next->z != first->z) {
		    v1.y = next->y - first->y;
		    v1.z = next->z - first->z;
		    break;
		}
	    }

	    /* Find 1st non-null cross product of 2 successive vectors */
	    for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);;
	    next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong)
		    return XGL_PGON_DEGENERATE;
		v2.y = next->y - first->y;
		v2.z = next->z - first->z;
		cross_ref = v1.y * v2.z - v1.z * v2.y;
		v1 = v2;
    		if (cross_ref != 0.0)
		    break;
	    }


	    /* Verify that the polygon is starable */
	    for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);;
	    next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong){
		    *offs = offset;
		    return XGL_PGON_TRISTAR;
		}
		v2.y = next->y - first->y;
		v2.z = next->z - first->z;
		if ( (v1.y * v2.z - v1.z * v2.y) * cross_ref < 0.0)
		    break;	    /*not starrable with this offset*/
		v1 = v2;
	    }

	    /*if this was initial try (offset 0), build table of obtuse angles
	      to use as other offsets to try*/
	    if(offset==0){
		int neg_prod=0,  pos_prod=0;

		next_trail = (Xgl_pt_f3d*)((char*)last - displcmnt);
		next = first;
		v1.y = next->y - next_trail->y;
		v1.z = next->z - next_trail->z;
		for(i=0; i<pl->num_pts && i<ANGLE_LIMIT; ++i){
		    next_trail = next;
		    next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
		    if(next >= last)
			next = (Xgl_pt_f3d*)((char*)next - totsize);
		    v2.y = next->y - next_trail->y;
		    v2.z = next->z - next_trail->z;
		    cross_ref = v1.y * v2.z - v1.z * v2.y;
		    if(cross_ref <0.0){
			ang[i] = 1;	/*1 for negative cross_product*/
			++neg_prod;
		    } else if(cross_ref >0.0){
			ang[i] = 2;	/*2 for positive cross_product*/
			++pos_prod;
		    } else
			ang[i] = 0;
		    v1 = v2;
		}
		if(neg_prod==pos_prod && ang[0]!=0){
		    /*if tie in negative vs. positive cross products, choose
		      angles with opposite sign to that of angle 0, since we
		      already tried that one*/
		    using_pos_angles = (ang[0]==1);
		} else {
		    /*assume obtuse angles are less common than acute*/
		    using_pos_angles = (neg_prod >= pos_prod);
		}
	    }
	    break;

	case ZX_PROJECT:
	/***************/
	    /* Find 1st non-null vector */
	    for (;; next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong)
		    return XGL_PGON_DEGENERATE;

		if (next->x != first->x || next->z != first->z) {
		    v1.x = next->x - first->x;
		    v1.z = next->z - first->z;
		    break;
		}
	    }

	    /* Find 1st non-null cross product of 2 successive vectors */
	    for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);;
	    next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong)
		    return XGL_PGON_DEGENERATE;
		v2.x = next->x - first->x;
		v2.z = next->z - first->z;
		cross_ref = v1.z * v2.x - v1.x * v2.z;
		v1 = v2;
    		if (cross_ref != 0.0)
		    break;
	    }


	    /* Verify that the polygon is starable */
	    for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);;
	    next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong){
		    *offs = offset;
		    return XGL_PGON_TRISTAR;
		}
		v2.x = next->x - first->x;
		v2.z = next->z - first->z;
		if ( (v1.z * v2.x - v1.x * v2.z) * cross_ref < 0.0)
		    break;	    /*not starrable with this offset*/
		v1 = v2;
	    }

	    /*if this was initial try (offset 0), build table of obtuse angles
	      to use as other offsets to try*/
	    if(offset==0){
		int neg_prod=0,  pos_prod=0;

		next_trail = (Xgl_pt_f3d*)((char*)last - displcmnt);
		next = first;
		v1.x = next->x - next_trail->x;
		v1.z = next->z - next_trail->z;
		for(i=0; i<pl->num_pts && i<ANGLE_LIMIT; ++i){
		    next_trail = next;
		    next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
		    if(next >= last)
			next = (Xgl_pt_f3d*)((char*)next - totsize);
		    v2.x = next->x - next_trail->x;
		    v2.z = next->z - next_trail->z;
		    cross_ref = v1.z * v2.x - v1.x * v2.z;
		    if(cross_ref <0.0){
			ang[i] = 1;	/*1 for negative cross_product*/
			++neg_prod;
		    } else if(cross_ref >0.0){
			ang[i] = 2;	/*2 for positive cross_product*/
			++pos_prod;
		    } else
			ang[i] = 0;
		    v1 = v2;
		}
		if(neg_prod==pos_prod && ang[0]!=0){
		    /*if tie in negative vs. positive cross products, choose
		      angles with opposite sign to that of angle 0, since we
		      already tried that one*/
		    using_pos_angles = (ang[0]==1);
		} else {
		    /*assume obtuse angles are less common than acute*/
		    using_pos_angles = (neg_prod >= pos_prod);
		}
	    }
	    break;


	case XY_PROJECT:
	/***************/
	    /* Find 1st non-null vector */
	    for (;; next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong)
		    return XGL_PGON_DEGENERATE;

		if (next->x != first->x || next->y != first->y) {
		    v1.x = next->x - first->x;
		    v1.y = next->y - first->y;
		    break;
		}
	    }

	    /* Find 1st non-null cross product of 2 successive vectors */
	    for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);;
	    next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong)
		    return XGL_PGON_DEGENERATE;
		v2.x = next->x - first->x;
		v2.y = next->y - first->y;
		cross_ref = v1.x * v2.y - v1.y * v2.x;
		v1 = v2;
    		if (cross_ref != 0.0)
		    break;
	    }


	    /* Verify that the polygon is starable */
	    for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);;
	    next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
		if(next >= last)
		    next = (Xgl_pt_f3d*)((char*)next - totsize);
		if(next == wrong){
		    *offs = offset;
		    return XGL_PGON_TRISTAR;
		}
		v2.x = next->x - first->x;
		v2.y = next->y - first->y;
		if ( (v1.x * v2.y - v1.y * v2.x) * cross_ref < 0.0)
		    break;	    /*not starrable with this offset*/
		v1 = v2;
	    }

	    /*if this was initial try (offset 0), build table of obtuse angles
	      to use as other offsets to try*/
	    if(offset==0){
		int neg_prod=0,  pos_prod=0;

		next_trail = (Xgl_pt_f3d*)((char*)last - displcmnt);
		next = first;
		v1.x = next->x - next_trail->x;
		v1.y = next->y - next_trail->y;
		for(i=0; i<pl->num_pts && i<ANGLE_LIMIT; ++i){
		    next_trail = next;
		    next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
		    if(next >= last)
			next = (Xgl_pt_f3d*)((char*)next - totsize);
		    v2.x = next->x - next_trail->x;
		    v2.y = next->y - next_trail->y;
		    cross_ref = v1.x * v2.y - v1.y * v2.x;
		    if(cross_ref <0.0){
			ang[i] = 1;	/*1 for negative cross_product*/
			++neg_prod;
		    } else if(cross_ref >0.0){
			ang[i] = 2;	/*2 for positive cross_product*/
			++pos_prod;
		    } else
			ang[i] = 0;
		    v1 = v2;
		}
		if(neg_prod==pos_prod && ang[0]!=0){
		    /*if tie in negative vs. positive cross products, choose
		      angles with opposite sign to that of angle 0, since we
		      already tried that one*/
		    using_pos_angles = (ang[0]==1);
		} else {
		    /*assume obtuse angles are less common than acute*/
		    using_pos_angles = (neg_prod >= pos_prod);
		}
	    }
	    break;

	}
    /*If we get here, polygon is not starrable starting at vertex 
      "offset".  Try another starting vertex*/

	for(i=offset+1;; ++i){
	    if(i==pl->num_pts || i==ANGLE_LIMIT)
		return XGL_PGON_COMPLEX;
	    if(using_pos_angles && ang[i]==2 || !using_pos_angles && ang[i]==1)
		break;
	}
	offset = i;
    }

    return XGL_PGON_COMPLEX;
}


/* Notes: NO need to normalize or reverse or change the calculation
 *        depending upon XGL_3D_CTX_SURF_GEOM_NORMAL
 */

static Xgl_pt_f3d xgl_constant_facet_normal = { 0.0, 0.0, 1.0};
static Xgl_pt_f3d xgl_variable_facet_normal;

static void
xgli_calculate_f3d_pgon_facet_normal (
    Xgl_pt_list         *pl,
    int                  displcmnt,
    Xgl_pt_f3d          **pnormal)
{
    int                  float_displ;
    float               *A, *B, *S;
    float                vx1, vy1, vz1, vx2, vy2, vz2;
    float                lambda_x, lambda_y, lambda_z;
    Xgl_boolean          identical, colinear = TRUE, use_x, use_y, use_z;

    /* Initialization */
    float_displ = displcmnt/4;
    A = (float *)(pl->pts.f3d);	/* first point */

    B = A + float_displ;
    S = A + pl->num_pts * float_displ;

    /* Find the next non-identical point */
    do {
	vx1 = *B - *A;
	vy1 = *(B + 1) - *(A + 1);
	vz1 = *(B + 2) - *(A + 2);
	identical = (vx1 == 0.0 && vy1 == 0.0 && vz1 == 0.0);
	B += float_displ;
	if (B == S)
	    break;
    } while (identical);

/* sign of infinity ??? */

    /* Find the next non-colinear point */
    do {
	if (B == S)
	    break;
	vx2 = *B - *A;
	vy2 = *(B + 1) - *(A + 1);
	vz2 = *(B + 2) - *(A + 2);

	if (vx2 != 0.0) {
            lambda_x = vx1 / vx2;
	    use_x = TRUE;
	}
	else if (vx1 != 0.0) {
	    lambda_x = infinity ();
	    use_x = TRUE;
        } else {
	    use_x = FALSE;
	}

	if (vy2 != 0.0) {
	    lambda_y = vy1 / vy2;
	    use_y = TRUE;
	}
	else if (vy1 != 0.0) {
	    lambda_y = infinity ();
	    use_y = TRUE;
        } else {
	    use_y = FALSE;
	}

	if (vz2 != 0.0) {
	    lambda_z = vz1 / vz2;
	    use_z = TRUE;
	}
	else if (vz1 != 0.0) {
	    lambda_z = infinity ();
	    use_z = TRUE;
        } else {
	    use_z = FALSE;
	}

	if (use_x && use_y && use_z)
	    colinear = (lambda_x == lambda_y && lambda_x == lambda_z);
	else if (!use_x && use_y && use_z)
	    colinear = (lambda_y == lambda_z);
	else if (!use_y && use_x && use_z)
	    colinear = (lambda_x == lambda_z);
	else if (!use_z && use_x && use_y)
	    colinear = (lambda_x == lambda_y);
        /* else: still colinear */

	B += float_displ;
    } while (colinear);

    if (identical || colinear) {
	*pnormal = &xgl_constant_facet_normal;
    } else {
        /* Compute the facet normal */
        xgl_variable_facet_normal.x = (vy1 * vz2 - vy2 * vz1);
        xgl_variable_facet_normal.y = (vx2 * vz1 - vx1 * vz2);
        xgl_variable_facet_normal.z = (vx1 * vy2 - vx2 * vy1);
	*pnormal = &xgl_variable_facet_normal;
    }

    return;
}



static void
xgli_pgon_facet_normal (
    Xgl_facet_type       facet_type,
    Xgl_facet           *facet,
    Xgl_pt_list         *pl,
    int                  displcmnt,
    Xgl_pt_f3d         **pnormal)
{

    if (facet == (Xgl_facet *) NULL) {
      if (pl->pt_type & XGL_FLT)
	  xgli_calculate_f3d_pgon_facet_normal (pl, displcmnt, pnormal);
        return;
    }

    switch (facet_type) {
    default:
    case XGL_FACET_NONE:
    case XGL_FACET_COLOR:
      if (pl->pt_type & XGL_FLT)
	  xgli_calculate_f3d_pgon_facet_normal (pl, displcmnt, pnormal);

        return;
    case XGL_FACET_NORMAL:
	*pnormal = &facet->normal_facet.normal;
        return;
    case XGL_FACET_COLOR_NORMAL:
	*pnormal = &facet->color_normal_facet.normal;
        return;
    }
}


Xgl_polygon_class
xgli_3d_pgon_categorize (Xgl_facet_type       facet_type,
			 Xgl_facet           *facet,
			 Xgl_usgn32           num_pt_lists,
			 Xgl_pt_list          *pl)
{
    Xgl_polygon_class	pg_class;

    pg_class = 0;

    if (num_pt_lists == 1) {
	Xgl_pt_f3d           *normal;
	int                  displcmnt;

	switch (pl[0].num_pts) {
	case 0:
	case 1:
	case 2:
	    return XGL_PGON_DEGENERATE;
	case 3:
	    return XGL_PGON_SIDES_ARE_3 | XGL_PGON_TRISTAR | XGL_PGON_CONV_ONEBOUND;
	case 4:
	    pg_class = XGL_PGON_SIDES_ARE_4;
            /* Could we have a "special function" to do:
             *    o the geary test faster
             *    o the chevron starting on the wings and bow-tie detection
             *      (look at sil_edge_4side() in the Phigs code)
             */
	    break;
	default:
            /* Heuristic trivial reject: could be made device dependent */
            if (pl[0].num_pts > THRESHOLD)
                return XGL_PGON_COMPLEX;
	    pg_class = XGL_PGON_SIDES_UNSPECIFIED;
	    break;
	}

	displcmnt = (int) XGLI_SIZEOF_PT (pl->pt_type);
	xgli_pgon_facet_normal (facet_type, facet, pl, displcmnt, &normal);

	if (pl->pt_type & XGL_FLT)
	    return (pg_class | xgli_f3d_geary_check (pl, displcmnt, normal));
	else 
	    return XGL_PGON_COMPLEX;
    }
    else {
	/* Could we differentiate between NSI and COMPLEX */
	return XGL_PGON_COMPLEX;
    }
}


static
Xgl_polygon_class
xgli_f3d_geary_check (
    Xgl_pt_list         *pl,
    int                  displcmnt, /* displacment in bytes */
    Xgl_pt_f3d          *pnormal)
{
    int                  project_type;
    float                cross_ref;
    Xgl_pt_f3d          *first, *next, *wrong;
    Xgl_pt_f3d           v1, v2;

    /* Choose the closest projection plan */
    if (XGLI_ABS ((pnormal)->x) >= XGLI_ABS ((pnormal)->y)) {
	if (XGLI_ABS ((pnormal)->x) >= XGLI_ABS ((pnormal)->z))
	    project_type = YZ_PROJECT;
	else
	    project_type = XY_PROJECT;
    }
    else {
	if (XGLI_ABS ((pnormal)->y) >= XGLI_ABS ((pnormal)->z))
	    project_type = ZX_PROJECT;
	else
	    project_type = XY_PROJECT;
    }

    /*
     * Compare cross products of
     *     vector (0)-(i-2) and vector (0)-(i-1)
     *     and
     *     vector (0)-(i-1) and vector (0)-(i),
     * according to the projection type.
     *
     * If they are of the same sign (same direction)
     *     continue to the next vector
     * else
     *     not a "triangle-star"able polygon
     */

    /* Note: we have at least 3 points */
    first = (Xgl_pt_f3d*)(pl->pts.f3d);
    next  = (Xgl_pt_f3d*)((char*)first + displcmnt);
    wrong = (Xgl_pt_f3d*)((char*)first + pl->num_pts * displcmnt);

    switch (project_type) {

    case YZ_PROJECT:
    /***************/

	/* Find 1st non-null vector */
	for (; next != wrong; next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
	    if (next->y != first->y || next->z != first->z) {
		v1.y = next->y - first->y;
		v1.z = next->z - first->z;
		break;
	    }
	}

	if (next == wrong)
	    return XGL_PGON_DEGENERATE;

	/* Find 1st non-null cross product of 2 successive vectors */
	for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
	     next != wrong;
	     next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {

	    v2.y = next->y - first->y;
	    v2.z = next->z - first->z;
	    cross_ref = v1.y * v2.z - v1.z * v2.y;
	    v1 = v2;
	    if (cross_ref != 0)
		break;
	}

	if (next == wrong)
	    return XGL_PGON_DEGENERATE;

	/* Verify that the polygon is starable */
	for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
	     next != wrong;
	     next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {

	    v2.y = next->y - first->y;
	    v2.z = next->z - first->z;
	    if ( (v1.y * v2.z - v1.z * v2.y) * cross_ref < 0)
		return XGL_PGON_COMPLEX;
	    v1 = v2;
	}

        return XGL_PGON_TRISTAR;

    case ZX_PROJECT:
    /***************/

	/* Find 1st non-null vector */
	for (; next != wrong; next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
	    if (next->x != first->x || next->z != first->z) {
		v1.x = next->x - first->x;
		v1.z = next->z - first->z;
		break;
	    }
	}

	if (next == wrong)
	    return XGL_PGON_DEGENERATE;

	/* Find 1st non-null cross product of 2 successive vectors */
	for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
	     next != wrong;
	     next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {

	    v2.x = next->x - first->x;
	    v2.z = next->z - first->z;
	    cross_ref = v1.z * v2.x - v1.x * v2.z;
	    v1 = v2;
	    if (cross_ref != 0)
		break;
	}

	if (next == wrong)
	    return XGL_PGON_DEGENERATE;

	/* Verify that the polygon is starable */
	for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
	     next != wrong;
	     next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {

	    v2.x = next->x - first->x;
	    v2.z = next->z - first->z;
	    if ( (v1.z * v2.x - v1.x * v2.z) * cross_ref < 0)
		return XGL_PGON_COMPLEX;
	    v1 = v2;
	}

        return XGL_PGON_TRISTAR;

    case XY_PROJECT:
    /***************/

	/* Find 1st non-null vector */
	for (; next != wrong; next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {
	    if (next->x != first->x || next->y != first->y) {
		v1.x = next->x - first->x;
		v1.y = next->y - first->y;
		break;
	    }
	}

	if (next == wrong)
	    return XGL_PGON_DEGENERATE;

	/* Find 1st non-null cross product of 2 successive vectors */
	for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
	     next != wrong;
	     next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {

	    v2.x = next->x - first->x;
	    v2.y = next->y - first->y;
	    cross_ref = v1.x * v2.y - v1.y * v2.x;
	    v1 = v2;
	    if (cross_ref != 0)
		break;
	}

	if (next == wrong)
	    return XGL_PGON_DEGENERATE;

	/* Verify that the polygon is starable */
	for (next = (Xgl_pt_f3d *) ((char *) next + displcmnt);
	     next != wrong;
	     next = (Xgl_pt_f3d *) ((char *) next + displcmnt)) {

	    v2.y = next->y - first->y;
	    v2.x = next->x - first->x;
	    if ( (v1.x * v2.y - v1.y * v2.x) * cross_ref < 0)
		return XGL_PGON_COMPLEX;
	    v1 = v2;
	}

        return XGL_PGON_TRISTAR;

    }

    return XGL_PGON_COMPLEX;
}
