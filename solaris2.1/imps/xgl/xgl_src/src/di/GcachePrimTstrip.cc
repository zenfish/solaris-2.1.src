/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)GcachePrimTstrip.cc	1.2	92/10/23 SMI"	/* SOURCE	*/


#include "xgli/Gcache.h"
#include "xgli/GcachePrimTstrip.h"
#include "xgli/Context2d.h"
#include "xgli/Context3d.h"
#include "xgli/Utils3d.h"

Xgl_boolean
XglGcachePrimTstrip::isA(XgliGcachePrimType t)
{
    if (t == XGL_GCACHE_PRIM_TSTRIP)
	return TRUE;
    else
	return XglGcachePrimFacetList::isA(t);
}

void
XglGcachePrimTstrip::display(XglContext* ctx)
{
	
    if ((ctx->getObjType() == XGL_3D_CTX) && saved_ctx_is_3d) {
	XglContext3d*		ctx3d;
	register int		i;
	
	ctx3d = (XglContext3d*) ctx;
	for (i = 0; i < display_fll->num_facet_lists; i++) {
	    ctx3d->triangleStrip(&(display_fll->facet_lists[i]),
				 &(display_pll->pt_lists[i]));

	}
    }

}

Xgl_boolean
XglGcachePrimTstrip::validate(XglContext* ctx)
{
    if (saved_ctx_is_3d && (ctx->getObjType() == XGL_3D_CTX))
	return (validateModelClippingState((XglContext3d*)ctx));
    else
	return (TRUE);
}

void
XglGcachePrimTstrip::cache(XglContext* 		ctx,
			   Xgl_facet_list	*fl,
			   Xgl_pt_list		*pl)
{
    Xgl_boolean          need_facets = FALSE;

    if (ctx->getObjType()!= XGL_3D_CTX) {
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

    if (pl == NULL) {
	orig_prim_type = XGL_PRIM_NONE;
	render_prim_type = XGL_PRIM_NONE;
	return;
    }
    else {
	orig_prim_type = XGL_PRIM_TRIANGLE_STRIP;
	render_prim_type = XGL_PRIM_TRIANGLE_STRIP;
    }

    if (gcache_obj->getUseApplGeom()) {
	appl_pll.bbox = NULL;
	appl_pll.num_pt_lists = 1;
	appl_pll.pt_lists = pl;
	display_pll = &(appl_pll);

	appl_fll.num_facet_lists = 1;
	appl_fll.facet_lists = fl;
	display_fll = &(appl_fll);
    }
    else {
      plm.reset(pl->pt_type);
      plm.copy_pt_lists(NULL,  1, pl);
		    
      display_pll = plm.get_pll();
      if (fl) {
	  flm.reset(fl->facet_type);
	  flm.copy_facet_lists(1, fl);
      }
      display_fll = flm.get_fll();
    }

 /* determine if we should calculate facet normals */
 if (fl == NULL)
   need_facets = TRUE;
 else if (fl->facet_type == XGL_FACET_NONE ||
	   fl->facet_type == XGL_FACET_COLOR)
      need_facets = TRUE;
  else if (fl->num_facets + 2 < pl->num_pts)
      need_facets = TRUE;

 if (need_facets)
   {
        char                   *facet;
	Xgl_pt_list             pt_list;
        Xgl_usgn32              facet_size;
        Xgl_usgn32              point_size;
        Xgl_usgn32              num_facets = pl->num_pts - 2;
        Xgl_facet_list          facet_list;
	Xgl_color_normal_facet  c_n_facet;
	Xgl_boolean             calc_normal;
	Xgl_pt_f3d              *normal;
	Xgl_geom_normal         geom_normal;  /*use to flip normals of strip */
	Xgli_api_data		api_data;
	
	facet_list.facets.color_normal_facets = &c_n_facet;
	facet_list.num_facets = 1;
	point_size = xgl_util_compute_size_of_pt (pl->pt_type);

	/* gcache facet will always have a normal */
	if (fl == NULL || fl->num_facets < pl->num_pts - 2)
	  {
	    facet_list.facet_type = XGL_FACET_NORMAL;
	    normal = (Xgl_pt_f3d *) &c_n_facet;
	    calc_normal = TRUE;
	    facet_size = 0;
	    facet = NULL;
	  }
	else
	  {
	    facet_size = xgli_util_compute_size_of_facet (fl->facet_type);
	    facet = (char *) fl->facets.color_facets;

	    switch (fl->facet_type)
	      {
	      case XGL_FACET_NONE:

		facet_list.facet_type = XGL_FACET_NORMAL;
		normal = (Xgl_pt_f3d *) &c_n_facet;
		calc_normal = TRUE;

		break;

	      case XGL_FACET_COLOR:

		facet_list.facet_type = XGL_FACET_COLOR_NORMAL;
		normal = &(c_n_facet.normal);
		c_n_facet.color = fl->facets.color_facets->color;
		calc_normal = TRUE;

		break;

	      case XGL_FACET_NORMAL:

		facet_list.facet_type = XGL_FACET_NORMAL;
		normal = (Xgl_pt_f3d *) &c_n_facet;
		*normal = fl->facets.normal_facets->normal;
		calc_normal = FALSE;

		break;

	      case XGL_FACET_COLOR_NORMAL:

		facet_list.facet_type = XGL_FACET_COLOR_NORMAL;
		c_n_facet.color = fl->facets.color_normal_facets->color;
		c_n_facet.normal = fl->facets.color_normal_facets->normal;
		calc_normal = FALSE;

		break;
	      }
	  }
	
	flm.reset( facet_list.facet_type);

	geom_normal = ((XglContext3d*)ctx)->getSurfGeomNormal();

	pt_list.pt_type = pl->pt_type;
	pt_list.num_pts = 3;
	pt_list.pts.f3d = pl->pts.f3d;
	api_data.point_data.pt_type = pl->pt_type;
	api_data.point_data.num_pt_lists = 1;
	api_data.point_data.pt_lists = &pt_list;
	api_data.point_data.pt_size = point_size;
	
        while (num_facets--)
	  {
	    if (calc_normal)
	      (void)XgliUtComputePolygonFn(geom_normal, TRUE,
					   &api_data,
					   normal);

	    /* copy any available facet data */
	    switch (fl->facet_type)
	      {
	      case XGL_FACET_NORMAL:

		*normal = ((Xgl_normal_facet *)facet)->normal;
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

	    flm.append_facet_to_list (1, &facet_list);

	    if (facet)
	      facet += facet_size;

	    /*(char *) (pt_list.pts.f3d) += point_size;*/
	    pt_list.pts.f3d = (Xgl_pt_f3d*)
		(((char *)(pt_list.pts.f3d)) + point_size);

	    if (geom_normal == XGL_GEOM_NORMAL_FIRST_POINTS)
	      geom_normal = XGL_GEOM_NORMAL_LAST_POINTS;
	    else
	      geom_normal = XGL_GEOM_NORMAL_FIRST_POINTS;

	  }
	display_fll = flm.get_fll();

    }


    Xgl_usgn32 num_planes = saveModelClippingState((XglContext3d*)ctx);
    if (num_planes > 0)
	modelClipTstrip((XglContext3d*)ctx);

}
