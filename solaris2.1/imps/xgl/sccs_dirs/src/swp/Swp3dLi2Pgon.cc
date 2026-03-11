/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2Pgon.cc	1.19	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PrimData.h"
#include "xgli/Li3Structs3d.h"
#include "SwpCtx3dDef.h"
#include "Swp3dLi2PgonRend.h"

int
XglSwpCtx3dDef::li2GeneralPolygon(
    XglPrimData*	pd,
    Xgl_boolean		do_retained)
{
    Xgl_usgn32        geom_step;
    Xgl_usgn32        num_pt_lists;
    Xgli_point_list*  ipt_lists;
    XglLevel*         level;
    SwpSurfAttr*      p_surf;
    Xgli_span_control_3d  span_control;
    XglLevel          *new_level;

    TRACE("XglSwpCtx3dDef::li2GeneralPolygon");

    // pd will never be NULL when it gets here
    level = pd->getCurrentLevelData();
    num_pt_lists = level->getNumPointLists();
    ipt_lists = level->getPointLists();
    geom_step = ipt_lists->geom_ptr.step_size;

    // (1) determine front face or back face
    if (((Xgli_surf_attr_3d*)level->getFaceAttrs())->front) { // front face
        p_surf = &frontSurf;
    }
    else {
        p_surf = &backSurf;
    }


    // (2) Select color for surface rendering
    //     SwpCtx will cache a nested class object of front and back
    //     surface attributes.  This is mainly to facilitate cases
    //     in which surface orientation (front/back) changes within
    //     a primitive.  e.g. Swp3dLi2Msp
    //

    if (p_surf->faceAttr->fill_style != XGL_SURF_FILL_EMPTY)
        p_surf->li2SelectColor(ctx, level);


    // (3) Separate the case when surfaces and edges need to be drawn
    //     one by one

/*
    if (primitive changed || attributes changed) {
	// for FILL style only
	//  ...
    }
*/
    // This is not optimized as in the if above 
    setSurfSpanControl(span_control, p_surf);

    switch (p_surf->faceAttr->fill_style) {
    case XGL_SURF_FILL_OPAQUE_STIPPLE:
    case XGL_SURF_FILL_STIPPLE:
    case XGL_SURF_FILL_PATTERN:
    case XGL_SURF_FILL_SOLID:
      {
	const Xgl_color*   facet_color = NULL;

	// TODO: set span control

	switch (p_surf->li2UseColor) {
	case SWP_CTX:		// use ctx color
	    // set ctx color as single color for scan conversion
	    facet_color = &p_surf->faceAttr->color;
	    break;

	case SWP_FACET:		// use facet color
	    // set facet color as single color for scan conversion
	    facet_color =
		(Xgl_color*) (level->getFacetList()->color_ptr.base_ptr);
	    break;

	case SWP_1ST_VERTEX:	// use color of first vertex
	    // set 1st vertex color as single color for scan conversion
	    facet_color = (Xgl_color*) ipt_lists->color_ptr.base_ptr;
	    break;

	case SWP_INTERP_VERTEX:   // interp color among vertices
	    // Leave facet color set to NULL
	    break;
	}

	// TODO: call different routines based on color and/or Z interp
	renderGeneralPolygon(num_pt_lists, ipt_lists, facet_color, do_retained);
	break;
      }

    case XGL_SURF_FILL_HOLLOW:
      {
        Xgl_usgn32 new_num_pt_list;

        new_level = pd->getCurrentLevel();
        new_num_pt_list    = new_level->getNumPointLists();

	(ctx->*(p_surf->assignCurStrokeAsSurf))();
        pd->setProcessFlags(XGLI_CLOSE_FLAG);
	switch (p_surf->li2UseColor) {
	case SWP_CTX:
	case SWP_INTERP_VERTEX:
	    {
                // send new pd all together
                // points will have vertex colors if needed
	        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
		break;
	    }
	case SWP_FACET:
	    {
                // loop and send list by list
                // push facet color as ctx color before sending each list
                // ...
                // end of loop
                Xgl_color* facet_color = (Xgl_color*)
				(level->getFacetList()->color_ptr.base_ptr);
 
                // keep original context color
                Xgl_color  orig_ctx_color     = p_surf->faceAttr->color;
                
                // set facet color as ctx surf color
                (ctx->*(p_surf->setSurfColor))(*facet_color);
 
                itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
 
                // restore original state
                // pop back to original ctx color
                (ctx->*(p_surf->setSurfColor))(orig_ctx_color);
 
                break;
	    }
	case SWP_1ST_VERTEX:
	    {
                // loop and send list by list
                // push first vertex color as ctx color before sending each list
                // end of loop
 
                // keep original context color
                Xgl_color  orig_ctx_color     = p_surf->faceAttr->color;

                // set 1st vertex color as ctx surf color
                (ctx->*(p_surf->setSurfColor))
		    (*(Xgl_color*)(level->getPointLists()->color_ptr.base_ptr));
 
                itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
 
                // restore original state
                // pop back to original ctx color
                (ctx->*(p_surf->setSurfColor))(orig_ctx_color);
 
                break;
            }
      }
        pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
	break;
    }

    case XGL_SURF_FILL_EMPTY:
	break;
    }

    // draw edges on top of the polygons
    if (ctx->getSurfEdgeFlag()) {
        // work around 1106424
        Xgl_depth_cue_mode dcue_mode = ctx->getDepthCueMode();
        if (dcue_mode != XGL_DEPTH_CUE_OFF)
            ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);
	// assign stroke as edge
	ctx->assignCurStrokeAsEdge();
        pd->setProcessFlags(XGLI_CLOSE_FLAG);
	itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
        pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
        // unset work around
        if (dcue_mode != XGL_DEPTH_CUE_OFF)
            ctx->setDepthCueMode(dcue_mode);
    }

    return 1;                   // successful!
}
