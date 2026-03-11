/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2Tlist.cc	1.15	92/10/23 SMI"
 
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "SwpCtx3dDef.h" 

int XglSwpCtx3dDef::li2TriangleList(XglPrimData* pd,
                                    Xgl_boolean  do_retained)
{

    TRACE("XglSwpCtx3dDef::li2TriangleList");

    Xgl_usgn32            geom_step;
    Xgli_point_list*      ipt_lists;
    XglLevel              *level, *new_level = NULL;
    Xgl_pt_f3d*           xglpts;
    SwpSurfAttr*          p_new_surf;
    Xgl_usgn32            new_num_pt_list;
    Xgl_usgn32		  tristar;
    float                 z_offset = 0.0;

    // work around for 1106424
    Xgl_depth_cue_mode    orig_dcue = ctx->getDepthCueMode();

    // pd will never be NULL when it gets here

    // ipt_lists->current_num_points should always be > 2

    level     = pd->getCurrentLevelData();

    // Tristrip really should never get here
    if (level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STRIP)
        return li2TriangleStrip(pd, do_retained);

    ipt_lists = level->getPointLists();
    xglpts    = (Xgl_pt_f3d*)ipt_lists->geom_ptr.base_ptr;
    geom_step = ipt_lists->geom_ptr.step_size;

    tristar  = level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STAR;

    // (1) determine front face or back face
    if (((Xgli_surf_attr_3d*)level->getFaceAttrs())->front) 
        p_new_surf = &frontSurf;
    else
        p_new_surf = &backSurf;


    // (2) Select color for surface rendering
    //     SwpCtx will cache a nested class object of front and back
    //     surface attributes.  This is mainly to facilitate cases
    //     in which surface orientation (front/back) changes within
    //     a primitive.  e.g. Swp3dLi2Msp
    //

    if (p_new_surf->faceAttr->fill_style != XGL_SURF_FILL_EMPTY)
        p_new_surf->li2SelectColor(ctx, level);


    // (3) Separate the case when surfaces and edges need to be drawn
    //     one by one

    if (!ctx->getSurfEdgeFlag() ||
        ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER) {

        switch (p_new_surf->faceAttr->fill_style) {
        case XGL_SURF_FILL_OPAQUE_STIPPLE:
        case XGL_SURF_FILL_STIPPLE:
        case XGL_SURF_FILL_PATTERN:
        case XGL_SURF_FILL_SOLID:
          {

            // Determine the z_offset to be applied
            if (ctx->getSurfDcOffset()) {
                XgliUtComputeZTolerance(ipt_lists, &z_offset);
            }

	    if (tristar)
		li2TriStarFill(level, p_new_surf, z_offset, do_retained);
	    else 
                li2TriRestartFill(level, p_new_surf, z_offset, do_retained);

            break;
          }

        case XGL_SURF_FILL_HOLLOW:
          {
            // multiple lists for multipolyline
            cvtLi2Tri2Lines(pd, &p_new_surf->li2UseColor);
            new_level = pd->getCurrentLevel();
            new_num_pt_list = new_level->getNumPointLists();

            // assign stroke as surf hollow
            (ctx->*(p_new_surf->assignCurStrokeAsSurf))();

            switch (p_new_surf->li2UseColor) {
            case SWP_CTX:      	      // use ctx color
            case SWP_INTERP_VERTEX:   // interp color among vertices
              {  
                // send new pd all together
                // points will have vertex colors if needed
                itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                break;
              }  
            case SWP_FACET:    // set color facet by facet
              {  
                // loop and send list by list
                // push facet color as ctx color before sending each list
                // ...

                // end of loop 

                Xgl_color* facet_color        = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);
                Xgli_point_list* base_pt_list = new_level->getPointLists();
                Xgli_point_list* tmp_pt_list  = base_pt_list;

                // keep original context color
                Xgl_color  orig_ctx_color     = p_new_surf->faceAttr->color;
                
                // because we'll pass one list at a time
                new_level->setNumPointLists(1);

                if (tristar) 
                    new_num_pt_list--;	    // handle last edge separately

                for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                    new_level->setPointLists(tmp_pt_list);

                    // set facet color as ctx surf color
                    (ctx->*(p_new_surf->setSurfColor))(*facet_color);

                    itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                    XGLI_INCR(facet_color, Xgl_color*, level->getFacetList()->color_ptr.step_size);
                }

                if (tristar) {
                    // handle last close line with last facet's color
                    new_level->setPointLists(tmp_pt_list);
                    itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                    new_num_pt_list++;	    // restore new_num_pt_list
                }
    
                // restore original state
                // pop back to original ctx color
                (ctx->*(p_new_surf->setSurfColor))(orig_ctx_color);
                new_level->setPointLists(base_pt_list);
                new_level->setNumPointLists(new_num_pt_list);

                break;
              }
            case SWP_1ST_VERTEX:   // use color of first vertex
              {
                Xgli_point_list* base_pt_list = new_level->getPointLists();
                Xgli_point_list* tmp_pt_list  = base_pt_list;

                // loop and send list by list
                // push first vertex color as ctx color before sending each list
                // ...
                // end of loop 

                // keep original context color
                Xgl_color  orig_ctx_color     = p_new_surf->faceAttr->color;
                
                // because we'll pass one list at a time
                new_level->setNumPointLists(1);
 
                for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                    // set 1st vertex color as ctx surf color
                    new_level->setPointLists(tmp_pt_list);
                    (ctx->*(p_new_surf->setSurfColor))(*(Xgl_color*)tmp_pt_list->color_ptr.base_ptr);

                    itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                }

                // restore original state
                // pop back to original ctx color
                (ctx->*(p_new_surf->setSurfColor))(orig_ctx_color);
                new_level->setPointLists(base_pt_list);
                new_level->setNumPointLists(new_num_pt_list);

                break;
              }
            }
            break;
          } 

        case XGL_SURF_FILL_EMPTY:
            break;
        }

        // draw edges on top of the polygons
        if (ctx->getSurfEdgeFlag()) {
            // if new_level not set-up yet
            //     break pts in trilist
            if (!new_level) {
                cvtLi2Tri2Lines(pd);
                new_level = pd->getCurrentLevel();
                new_num_pt_list = new_level->getNumPointLists();
            }
            else {  // already copied for hollow
                // swap edge_ptr's and color_ptr's if depth-cued
                // TODO: would it be faster to just memcpy?
                if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
                    Xgli_point_list* new_pt_lists = new_level->getPointLists();
                    Xgl_color* tmp_color_ptr;
                    for (int i=0; i<new_level->getNumPointLists(); i++, new_pt_lists++) {
                        tmp_color_ptr = (Xgl_color*)new_pt_lists->edge_color_ptr.base_ptr;
                        new_pt_lists->edge_color_ptr.base_ptr = new_pt_lists->color_ptr.base_ptr;
                        new_pt_lists->color_ptr.base_ptr = tmp_color_ptr;
                    }
                }
            }
                    
            // work around for 1106424
            if (orig_dcue != XGL_DEPTH_CUE_OFF)
                ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

            // assign stroke as edge
            ctx->assignCurStrokeAsEdge();

            itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

            // unset work around
            if (orig_dcue != XGL_DEPTH_CUE_OFF)
                ctx->setDepthCueMode(orig_dcue);
        }
    }
    else {	// edge on and Z buffer off - draw facet by facet

        // Convert the level to new_level as point lists of 3 vertices

        // update span control structure
        // take care of the fact that span control may have been set
        // inside polyline for wide lines

        switch (p_new_surf->faceAttr->fill_style) {
        case XGL_SURF_FILL_OPAQUE_STIPPLE:
        case XGL_SURF_FILL_STIPPLE:
        case XGL_SURF_FILL_PATTERN:
        case XGL_SURF_FILL_SOLID:
          {
            // create a new level in pd and copy the triangle data into
            // multiple lists for multipolyline
            cvtLi2Tri2Lines(pd);
            new_level = pd->getCurrentLevel();
            new_num_pt_list = new_level->getNumPointLists();

            if (orig_dcue != XGL_DEPTH_CUE_OFF)
                ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

	    if (tristar)
		li2TriStarFillEdge(pd, level, p_new_surf,z_offset, do_retained);
	    else 
		li2TriRestartFillEdge(pd,level,p_new_surf,z_offset,do_retained);

            if (orig_dcue != XGL_DEPTH_CUE_OFF)
                ctx->setDepthCueMode(orig_dcue);

            break;
          }

        case XGL_SURF_FILL_HOLLOW:
          {
            Xgli_point_list* base_pt_list;
            Xgli_point_list* tmp_pt_list;
            Xgl_color* tmp_color_ptr;

            // convert level to new_level of point lists of 3 vertices
            cvtLi2Tri2Lines(pd);
            new_level = pd->getCurrentLevel();
            base_pt_list = new_level->getPointLists();
            tmp_pt_list  = base_pt_list;
            new_num_pt_list = new_level->getNumPointLists();
             
            // loop around and draw hollow and edge one by one

            // Draw one hollow and one edge one at a time
            new_level->setNumPointLists(1);

            switch (p_new_surf->li2UseColor) {
            case SWP_CTX:      	      // use ctx color
            case SWP_INTERP_VERTEX:   // interp color among vertices
              {
                if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
                    // need to swap edge_color_ptr to color_ptr

                    for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                        new_level->setPointLists(tmp_pt_list);

                        // assign stroke as surf hollow and draw
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        // swap edge_color_ptr.base_ptr w/ color_ptr.base_ptr
                        // TODO: no reason to switch back, right?
                        tmp_color_ptr = (Xgl_color*)tmp_pt_list->edge_color_ptr.base_ptr;
                        tmp_pt_list->edge_color_ptr.base_ptr = tmp_pt_list->color_ptr.base_ptr;
                        tmp_pt_list->color_ptr.base_ptr = tmp_color_ptr;

                        // work around 
                        ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

                        // assign stroke as edge and draw
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        // unset work around
                        ctx->setDepthCueMode(orig_dcue);
                    }
                }
                else {
                    for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                        new_level->setPointLists(tmp_pt_list);

                        // assign stroke as surf hollow and draw
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        // assign stroke as edge and draw
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                    }
                }

                break;
              }
            case SWP_FACET:    // set color facet by facet
              {  
                // loop and send list by list
                // push facet color as ctx color before sending each list
                // ...
                // end of loop

                Xgl_color* facet_color        = (Xgl_color*)(level->getFacetList()->color_ptr.base_ptr);

                // keep original context color
                Xgl_color  orig_ctx_color     = p_new_surf->faceAttr->color;

                if (tristar)
                    new_num_pt_list--;	// handle last edge separately

                if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
                    // need to swap edge_color_ptr to color_ptr

                    for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                        new_level->setPointLists(tmp_pt_list);

                        // set facet color as ctx surf color
                        (ctx->*(p_new_surf->setSurfColor))(*facet_color);

                        // assign stroke as surf hollow and draw
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                          
                        // swap edge_color_ptr.base_ptr w/ color_ptr.base_ptr
                        // TODO: no reason to switch back, right?
                        tmp_color_ptr = (Xgl_color*)tmp_pt_list->edge_color_ptr.base_ptr;                
                        tmp_pt_list->edge_color_ptr.base_ptr = tmp_pt_list->color_ptr.base_ptr;          
                        tmp_pt_list->color_ptr.base_ptr = tmp_color_ptr;

                        ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

                        // assign stroke as edge and draw
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        ctx->setDepthCueMode(orig_dcue);

                        XGLI_INCR(facet_color, Xgl_color*, level->getFacetList()->color_ptr.step_size);
                    }

                    if (tristar) {
                        // handle last close line with last facet's color
                        new_level->setPointLists(tmp_pt_list);
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                        tmp_color_ptr = (Xgl_color*)tmp_pt_list->edge_color_ptr.base_ptr;           
                        tmp_pt_list->edge_color_ptr.base_ptr = tmp_pt_list->color_ptr.base_ptr;     
                        tmp_pt_list->color_ptr.base_ptr = tmp_color_ptr;

                        ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        ctx->setDepthCueMode(orig_dcue);

                        new_num_pt_list++;    // restore new_num_pt_list
                     }
                }
                else {

                    for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                        new_level->setPointLists(tmp_pt_list);

                        // set facet color as ctx surf color
                        (ctx->*(p_new_surf->setSurfColor))(*facet_color);

                        // assign stroke as surf hollow and draw
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        // assign stroke as edge and draw
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        XGLI_INCR(facet_color, Xgl_color*, level->getFacetList()->color_ptr.step_size);
                    }

                    if (tristar) {    
                        // handle last close line with last facet's color
                        new_level->setPointLists(tmp_pt_list);
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                        new_num_pt_list++;    // restore new_num_pt_list
                    }
                }

                // restore original state
                // pop back to original ctx color
                (ctx->*(p_new_surf->setSurfColor))(orig_ctx_color);

                break;
              }
            case SWP_1ST_VERTEX:   // use color of first vertex
              {
                // loop and send list by list
                // push first vertex color as ctx color before sending each list
                // ...
                // end of loop
 
                // keep original context color
                Xgl_color  orig_ctx_color     = p_new_surf->faceAttr->color;
                 
                if (ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF) {
                    // need to swap edge_color_ptr to color_ptr
                    for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                        // set 1st vertex color as ctx surf color
                        new_level->setPointLists(tmp_pt_list);
                        (ctx->*(p_new_surf->setSurfColor))(*(Xgl_color*)tmp_pt_list->color_ptr.base_ptr);

                        // assign stroke as surf hollow and draw
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        // swap edge_color_ptr.base_ptr w/ color_ptr.base_ptr
                        // TODO: no reason to switch back, right?
                        tmp_color_ptr = (Xgl_color*)tmp_pt_list->edge_color_ptr.base_ptr;      
                        tmp_pt_list->edge_color_ptr.base_ptr = tmp_pt_list->color_ptr.base_ptr;
                        tmp_pt_list->color_ptr.base_ptr = tmp_color_ptr;
 
                        ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

                        // assign stroke as edge and draw
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        ctx->setDepthCueMode(orig_dcue);
                    }
                }
                else {
                    for (int i=0; i<new_num_pt_list; i++, tmp_pt_list++) {
                        // set 1st vertex color as ctx surf color
                        new_level->setPointLists(tmp_pt_list);
                        (ctx->*(p_new_surf->setSurfColor))(*(Xgl_color*)tmp_pt_list->color_ptr.base_ptr);

                        // assign stroke as surf hollow and draw
                        (ctx->*(p_new_surf->assignCurStrokeAsSurf))();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                        // assign stroke as edge and draw
                        ctx->assignCurStrokeAsEdge();
                        itfMgr->li2MultiPolyline(pd, FALSE, do_retained);
                    }
                }

                // restore original state
                // pop back to original ctx color
                (ctx->*(p_new_surf->setSurfColor))(orig_ctx_color);

                break;
              }
            }

            new_level->setNumPointLists(new_num_pt_list);
            new_level->setPointLists(base_pt_list);

            break;
          }
 
        case XGL_SURF_FILL_EMPTY:

            if (ctx->getSurfEdgeFlag()) {
                // add new level to pd
                // as point lists of 3 vertices
                cvtLi2Tri2Lines(pd);
                new_level = pd->getCurrentLevel();
                new_num_pt_list = new_level->getNumPointLists();

                if (orig_dcue != XGL_DEPTH_CUE_OFF)
                    ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

                // assign stroke as edges
                ctx->assignCurStrokeAsEdge();

                // setting span control for wide edges will happen there
                itfMgr->li2MultiPolyline(pd, FALSE, do_retained);

                if (orig_dcue != XGL_DEPTH_CUE_OFF)
                    ctx->setDepthCueMode(orig_dcue);
            }

            break;
        }
    }

    if (new_level) { // new_level created
        Xgli_point_list* pt_list = new_level->getPointLists();
 
	if (li2TriPtListLevel > 1) {
	    // destroy the point list at new level
	    destroyLi2TriPtList(pt_list);
	}
	else if (tristar) {	// reset last list w/ 3 points
	    pt_list[new_num_pt_list - 1].current_num_points = 3;
	}
	else {
	    // Unset the closed flag
            pd->unsetProcessFlags(XGLI_CLOSE_FLAG);
	}
 
        if (li2TriPtListLevel == 1)
            li2TriPtListUsed = FALSE;
 
        // restore to original level
        // reset point list to NULL to avoid multiple free
        new_level->setPointLists(NULL);
        pd->restoreLevel();
    }

    return 1;                   // successful!
}

