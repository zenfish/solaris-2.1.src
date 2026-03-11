/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2TriRend1.cc	1.9	92/10/23 SMI"

#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h"


//
// NOTE: The renderers below are variations of one another, 
//       any code changes should be reflected to all of them
//

void XglSwpCtx3dDef::li2TriStarFill(XglLevel* level,
                     SwpSurfAttr* p_new_surf, float z_offset,
                     Xgl_boolean do_retained)
{
    TRACE("XglSwpCtx3dDef::li2TriStarFill");

    Xgli_point_list*      ipt_lists;
    Xgl_pt_f3d*           xglpts;
    Xgl_pt_f3d*           vertex_0; 
    Xgl_color*            color_0;
    Xgl_usgn32            geom_step;

    ipt_lists = level->getPointLists();
    xglpts    = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    geom_step = ipt_lists->geom_ptr.step_size;

    const Xgl_color*      facet_color=NULL;
    Xgl_color*            color[3];
    Xgl_pt_f3d*           v[3];
    Xgli_span_control_3d  span_control;

    // set span control once
    setSurfSpanControl(span_control, p_new_surf);

    // keep point 0 data around
    // processTriangle may swap vertex[0] and color[0],
    // so we need to reassign every time to make sure
    vertex_0 = xglpts; 
    color_0  = (Xgl_color*)ipt_lists->color_ptr.base_ptr;

    // skip point 0
    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);

    switch (p_new_surf->li2UseColor) {
    case SWP_CTX:             // use ctx color
      {
        // set ctx color as single color for scan conversion
        facet_color = &p_new_surf->faceAttr->color;
 
        for (long i = 0; i < ipt_lists->current_num_points-2; i++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;
 
	    v[0] = vertex_0;	// always want pt 0 for tri star
            for (long j = 1; j < 3; j++) {
                 v[j] = tmp_xglpts;
                 XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
            }
 
            processTriangle(v, color, facet_color, z_offset, do_retained);
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
        }
 
        break;
      }
    case SWP_FACET:    // set color facet by facet
      {
        // set facet color as single color for scan conversion
        facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
        Xgl_usgn32 facet_color_step = level->getFacetList()->color_ptr.step_size;
        for (long i = 0; i < ipt_lists->current_num_points-2; i++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;

	    v[0] = vertex_0;	// always want pt 0 for tri star
            for (long j = 1; j < 3; j++) {
                 v[j] = tmp_xglpts;
                 XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
            }
 
            processTriangle(v, color, facet_color, z_offset, do_retained);
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_CONST_INCR(facet_color, const Xgl_color*, facet_color_step);
        }
 
        break;
      }
   case SWP_1ST_VERTEX:   // use color of first vertex
      {  
        // set 1st vertex color as single color for scan conversion
        facet_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points-2; i++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;

	    v[0] = vertex_0;	// always want pt 0 for tri star
            for (long j = 1; j < 3; j++) {
                 v[j] = tmp_xglpts;
                 XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_CONST_INCR(facet_color, const Xgl_color*, vertex_color_step);
        }
 
        break;
      }
    case SWP_INTERP_VERTEX:   // interp color among vertices
      { 
        // set the three vertex colors for scan conversion
        Xgl_color* vertex_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;
        
        // skip color 0
        XGLI_INCR(vertex_color, Xgl_color*, vertex_color_step);

        for (long i = 0; i < ipt_lists->current_num_points-2; i++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;
            Xgl_color*  tmp_vtx_color = vertex_color;

	    v[0]     = vertex_0;	// always want pt 0 for tri star
            color[0] = color_0;
            for (long j = 1; j < 3; j++) {
                v[j]     = tmp_xglpts;
                color[j] = tmp_vtx_color;
                XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
                XGLI_INCR(tmp_vtx_color, Xgl_color*, vertex_color_step);
            }
 
            processTriangle(v, color, NULL, z_offset, do_retained);
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_INCR(vertex_color, Xgl_color*, vertex_color_step);
        }
 
        break;
      } 
    }
}


void XglSwpCtx3dDef::li2TriRestartFill(XglLevel* level, 
                     SwpSurfAttr* p_new_surf, float  z_offset,
                     Xgl_boolean do_retained)
{

    TRACE("XglSwpCtx3dDef::li2TriRestartFill");

    Xgli_point_list*      ipt_lists;
    Xgl_pt_f3d*           xglpts;
    Xgl_usgn32            geom_step;

    ipt_lists = level->getPointLists();
    xglpts    = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    geom_step = ipt_lists->geom_ptr.step_size;

    const Xgl_color*      facet_color=NULL;
    Xgl_color*            color[3];
    Xgl_pt_f3d*           v[3];
    Xgli_span_control_3d  span_control;

    // set span control once
    setSurfSpanControl(span_control, p_new_surf);

    switch (p_new_surf->li2UseColor) {
    case SWP_CTX:             // use ctx color
      {
        // set ctx color as single color for scan conversion
        facet_color = &p_new_surf->faceAttr->color;
 
        for (long i = 0; i < ipt_lists->current_num_points/3; i++) {
 
            for (long j = 0; j < 3; j++) {
                 v[j] = xglpts;
                 XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            }
 
            processTriangle(v, color, facet_color, z_offset, do_retained);
        }
 
        break;
      }
    case SWP_FACET:    // set color facet by facet
      {
        // set facet color as single color for scan conversion
        facet_color = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
        Xgl_usgn32 facet_color_step = level->getFacetList()->color_ptr.step_size;
        for (long i = 0; i < ipt_lists->current_num_points/3; i++) {

            for (long j = 0; j < 3; j++) {
                 v[j] = xglpts;
                 XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            }
 
            processTriangle(v, color, facet_color, z_offset, do_retained);
            XGLI_CONST_INCR(facet_color, const Xgl_color*, facet_color_step);
        }
 
        break;
      }
   case SWP_1ST_VERTEX:   // use color of first vertex
      {  
        // set 1st vertex color as single color for scan conversion
        facet_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points/3; i++) {

            for (long j = 0; j < 3; j++) {
                 v[j] = xglpts;
                 XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            XGLI_CONST_INCR(facet_color, const Xgl_color*, vertex_color_step);
        }
 
        break;
      }
    case SWP_INTERP_VERTEX:   // interp color among vertices
      { 
        // set the three vertex colors for scan conversion
        Xgl_color* vertex_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points/3; i++) {

            for (long j = 0; j < 3; j++) {
                v[j]     = xglpts;
                color[j] = vertex_color;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                XGLI_INCR(vertex_color, Xgl_color*, vertex_color_step);
            }
 
            processTriangle(v, color, facet_color, z_offset, do_retained);
        }
 
        break;
      } 
    }
}


void XglSwpCtx3dDef::li2TriStarFillEdge(
                     XglPrimData* new_pd,     XglLevel* orig_level,
                     SwpSurfAttr* p_new_surf, float    z_offset,
                     Xgl_boolean do_retained)
{
    TRACE("XglSwpCtx3dDef::li2TriStarFillEdge");
 
    Xgli_point_list*      ipt_lists;
    Xgl_pt_f3d*           xglpts;
    Xgl_usgn32            geom_step;
    XglLevel*             new_level;
    Xgl_usgn32            new_num_pt_list;
    Xgli_point_list*      base_pt_list;
    Xgli_point_list*      tmp_pt_list;
    const Xgl_color*      facet_color=NULL;
    Xgl_color*            color[3];
    Xgl_pt_f3d*           v[3];
    Xgli_span_control_3d  span_control;
 
    // get orig level data for fill
    ipt_lists = orig_level->getPointLists();
    xglpts    = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    geom_step = ipt_lists->geom_ptr.step_size;

    // get new level data for edges
    new_level = new_pd->getCurrentLevel();
    new_num_pt_list = new_level->getNumPointLists();
    base_pt_list = new_level->getPointLists();
    tmp_pt_list  = base_pt_list;
 
    // keep point 0 data around
    v[0]     = xglpts;
    color[0] = (Xgl_color*)ipt_lists->color_ptr.base_ptr;

    // skip point 0
    XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);

    // Loop around old triangle list, get the appropriate
    // color(s) and pass differently inside and call
    // Set span control (if not wide edge) -
    // May need to reset again inside the loop for wide lines
 
    // processTriangle()
    // Loop also the new lists and send to edge
 
    // assign stroke as edge for polyline
    // if wide edge, set span control again
 
    // Begin loop
 
    // processTriangle()
    // draw edge on "facet" one at a time
    // call multipolyline with 1 pd list
 
    // end loop
 
    // set span control first, check for wide edges
    setSurfSpanControl(span_control, p_new_surf);
    Xgl_boolean wide_edge = ctx->getEdgeWidthScaleFactor() >= 2.0; 

    // because we'll pass one list at a time
    new_level->setNumPointLists(1);
    ctx->assignCurStrokeAsEdge();   // assign as edge

    switch (p_new_surf->li2UseColor) {
    case SWP_CTX:             // use ctx color
      {  
        // set ctx color as single color for scan conversion
        facet_color = &p_new_surf->faceAttr->color;
 
        for (long i = 0; i < ipt_lists->current_num_points-2; i++, tmp_pt_list++) {               
            Xgl_pt_f3d* tmp_xglpts = xglpts;
            new_level->setPointLists(tmp_pt_list);

            // Could have put the test at the outer-loop, but the
            // test is simple and not worth the code duplication
            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 1; j < 3; j++) {
                 v[j] = tmp_xglpts;
                 XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
        }

        break;
      }
    case SWP_FACET:    // set color facet by facet
      {  
        // set facet color as single color for scan conversion
        facet_color = (Xgl_color*)(orig_level->getFacetList()->color_ptr.base_ptr);
        Xgl_usgn32 facet_color_step = orig_level->getFacetList()->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points-2; i++, tmp_pt_list++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;
            new_level->setPointLists(tmp_pt_list);

            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control); 

            for (long j = 1; j < 3; j++) { 
                v[j] = tmp_xglpts; 
                XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_CONST_INCR(facet_color, const Xgl_color*, facet_color_step);
        }

        break;
      }
    case SWP_1ST_VERTEX:   // use color of first vertex
      {  
        // set 1st vertex color as single color for scan conversion
        facet_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points-2; i++, tmp_pt_list++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;
            new_level->setPointLists(tmp_pt_list);

            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 1; j < 3; j++) {
                 v[j] = tmp_xglpts;
                 XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
   
            // TODO:
            // What to do for 1st vertex color for TriStar?
            // XGLI_CONST_INCR(facet_color, const Xgl_color*, vertex_color_step);
        }

        break;
      }
    case SWP_INTERP_VERTEX:   // interp color among vertices
      {  
        // set the three vertex colors for scan conversion
        Xgl_color* vertex_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        // Skip color 0        
        XGLI_INCR(vertex_color, Xgl_color*, vertex_color_step);

        // set the three vertex colors for scan conversion
        for (long i = 0; i < ipt_lists->current_num_points-2; i++, tmp_pt_list++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;
            Xgl_color*  tmp_vtx_color = vertex_color;
            new_level->setPointLists(tmp_pt_list);

            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 1; j < 3; j++) {
                v[j]     = tmp_xglpts;
                color[j] = tmp_vtx_color;
                XGLI_INCR(tmp_xglpts, Xgl_pt_f3d*, geom_step);
                XGLI_INCR(tmp_vtx_color, Xgl_color*, vertex_color_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_INCR(vertex_color, Xgl_color*, vertex_color_step);
        }

        break;
      }
    }  

    // close last edge
    new_level->setPointLists(tmp_pt_list);
    itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

    // restore original state
    new_level->setNumPointLists(new_num_pt_list);
    new_level->setPointLists(base_pt_list);
 
}


void XglSwpCtx3dDef::li2TriRestartFillEdge(
                     XglPrimData* new_pd,     XglLevel* orig_level,
                     SwpSurfAttr* p_new_surf, float    z_offset,
                     Xgl_boolean do_retained)
{
    TRACE("XglSwpCtx3dDef::li2TriRestartFillEdge");
 
    Xgli_point_list*      ipt_lists;
    Xgl_pt_f3d*           xglpts;
    Xgl_usgn32            geom_step;
    XglLevel*             new_level;
    Xgl_usgn32            new_num_pt_list;
    Xgli_point_list*      base_pt_list;
    Xgli_point_list*      tmp_pt_list;
    const Xgl_color*      facet_color=NULL;
    Xgl_color*            color[3];
    Xgl_pt_f3d*           v[3];
    Xgli_span_control_3d  span_control;
 
    // get orig level data for fill
    ipt_lists = orig_level->getPointLists();
    xglpts    = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    geom_step = ipt_lists->geom_ptr.step_size;

    // get new level data for edges
    new_level = new_pd->getCurrentLevel();
    new_num_pt_list = new_level->getNumPointLists();
    base_pt_list = new_level->getPointLists();
    tmp_pt_list  = base_pt_list;
 
    // Loop around old triangle list, get the appropriate
    // color(s) and pass differently inside and call
    // Set span control (if not wide edge) -
    // May need to reset again inside the loop for wide lines
 
    // processTriangle()
    // Loop also the new lists and send to edge
 
    // assign stroke as edge for polyline
    // if wide edge, set span control again
 
    // Begin loop
 
    // processTriangle()
    // draw edge on "facet" one at a time
    // call multipolyline with 1 pd list
 
    // end loop
 
    // set span control first, check for wide edges
    setSurfSpanControl(span_control, p_new_surf);
    Xgl_boolean wide_edge = ctx->getEdgeWidthScaleFactor() >= 2.0; 

    // because we'll pass one list at a time
    new_level->setNumPointLists(1);
    ctx->assignCurStrokeAsEdge();   // assign as edge

    switch (p_new_surf->li2UseColor) {
    case SWP_CTX:             // use ctx color
      {  
        // set ctx color as single color for scan conversion
        facet_color = &p_new_surf->faceAttr->color;
 
        for (long i = 0; i < ipt_lists->current_num_points/3; i++, tmp_pt_list++) {               
            new_level->setPointLists(tmp_pt_list);

            // Could have put the test at the outer-loop, but the
            // test is simple and not worth the code duplication
            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 0; j < 3; j++) {
                v[j] = xglpts;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

        }

        break;
      }
    case SWP_FACET:    // set color facet by facet
      {  
        // set facet color as single color for scan conversion
        facet_color = (Xgl_color*)(orig_level->getFacetList()->color_ptr.base_ptr);
        Xgl_usgn32 facet_color_step = orig_level->getFacetList()->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points/3; i++, tmp_pt_list++) {
            new_level->setPointLists(tmp_pt_list);

            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 0; j < 3; j++) {
                v[j] = xglpts;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

            XGLI_CONST_INCR(facet_color, const Xgl_color*, facet_color_step);
        }

        break;
      }
    case SWP_1ST_VERTEX:   // use color of first vertex
      {  
        // set 1st vertex color as single color for scan conversion
        facet_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        for (long i = 0; i < ipt_lists->current_num_points/3; i++, tmp_pt_list++) {
            Xgl_pt_f3d* tmp_xglpts = xglpts;
            new_level->setPointLists(tmp_pt_list);

            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 0; j < 3; j++) {
                 v[j] = xglpts;
                 XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

            XGLI_CONST_INCR(facet_color, const Xgl_color*, vertex_color_step);
        }

        break;
      }
    case SWP_INTERP_VERTEX:   // interp color among vertices
      {  
        // set the three vertex colors for scan conversion
        Xgl_color* vertex_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        Xgl_usgn32 vertex_color_step = ipt_lists->color_ptr.step_size;

        // set the three vertex colors for scan conversion
        for (long i = 0; i < ipt_lists->current_num_points/3; i++, tmp_pt_list++) {
            new_level->setPointLists(tmp_pt_list);

            // set span control for the first round and each
            // after for wide lines
            // No API changes, no need to call setSurfSpanControl
            // again
            if (wide_edge && i != 1)
                itfMgr->li3SetSpanControl(span_control);

            for (long j = 0; j < 3; j++) {
                v[j]     = xglpts;
                color[j] = vertex_color;
                XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
                XGLI_INCR(vertex_color, Xgl_color*, vertex_color_step);
            }

            processTriangle(v, color, facet_color, z_offset, do_retained);
            itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);
        }

        break;
      }
    }  

    // close last edge
    new_level->setPointLists(tmp_pt_list);
    itfMgr->li2MultiPolyline(new_pd, FALSE, do_retained);

    // restore original state
    new_level->setNumPointLists(new_num_pt_list);
    new_level->setPointLists(base_pt_list);
}

