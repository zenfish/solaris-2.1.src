
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)SwpCtx3dDef.cc	1.24	92/10/23 SMI"
 
#include <malloc.h>
#include "xgli/utils.h"
#include "xgli/Context3d.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/PipeCtx3d.h"
#include "xgli/PrimData.h" 
#include "xgli/Li3Structs3d.h"
#include "SwpCtx3dDef.h" 

Xgli_span_3d XglSwpCtx3dDef::span[SWP_MAX_SPAN]; // reuse for span list call
Xgli_span_list_3d XglSwpCtx3dDef::spanList;      // reuse for span list call

// used for round cap/join
float XglSwpCtx3dDef::qtrCircleTable[QTR_CIRCLE_SIZE] = {    
    /* Quarter Circle sine/cosine table */
    0.000000, 0.195090, 0.382683, 0.555570,
    0.707107, 0.831470, 0.923880, 0.980785, 1.000000
};



XglSwpCtx3dDef::XglSwpCtx3dDef(XglContext3d* context) 
            : XglSwpCtx3d(context),
              frontSurf(context->getSurfFrontFaceAttr(),
                        context->getSurfFrontFaceAttr3d(), TRUE),
              backSurf(context->getSurfBackFaceAttr(),
                        context->getSurfBackFaceAttr3d(), FALSE)
{
    TRACE("XglSwpCtx3dDef::XglSwpCtx3dDef");
    
    li2TriPtListLevel = 0;
    li2TriPtListUsed = FALSE;
    spanList.spans   = span;	// cheap enough to just do it for every object
    li2TriPtList     = createLi2TriPtList();

    cached_ti = NULL;
    allocated_ti = 0;

    clip_ctx.pointers_bucket_0 = NULL;
    clip_ctx.pointers_bucket_1 = NULL;
    clip_ctx.pts_bucket = NULL;
    clip_ctx.pointers_bucket_0_max = 0;
    clip_ctx.pointers_bucket_1_max = 0;
    clip_ctx.pts_bucket_index = 0;
    clip_ctx.pts_bucket_max = 0;

    // Initialize primdata, level, internal point lists used for wide lines

    wPd.newLevel(FALSE);
    wLevel = wPd.getCurrentLevel();
    wLevel->setInitialized(TRUE);       // prevent calling initLevel
    wLevel->setNumPointLists(1);
    wLevel->setFaceAttrs((void*)ctx->getSurfFrontFaceAttr3d()); // always assume front facing
    wLevel->setRenderFlags(XGLI_RENDER_FLAG_TRI_STAR);
    wLevel->getFacetList()->facet_type = XGL_FACET_NONE;

    // TODO: Do we care about other data in Level?

    wPlOut.geom_ptr.base_ptr = &(wPtOut[0]);
    wPlOut.color_ptr.base_ptr = &(wPtOut[0].color);
    wPlOut.flag_ptr.base_ptr = &(wPtOut[0].flag);
    wPlOut.geom_ptr.step_size = sizeof(Xgl_pt_color_flag_f3d);
    wPlOut.color_ptr.step_size = wPlOut.geom_ptr.step_size;
    wPlOut.flag_ptr.step_size = wPlOut.geom_ptr.step_size;

    wPlIn1.current_num_points = 4;      // 4 vertices of the segment
    wPlIn1.geom_ptr.base_ptr = &(wPtIn1[0]);
    wPlIn1.color_ptr.base_ptr = &(wPtIn1[0].color);
    wPlIn1.flag_ptr.base_ptr = &(wPtIn1[0].flag);
    wPlIn1.geom_ptr.step_size = wPlOut.geom_ptr.step_size;
    wPlIn1.color_ptr.step_size = wPlIn1.geom_ptr.step_size;
    wPlIn1.flag_ptr.step_size = wPlIn1.geom_ptr.step_size;

    wPlIn2.current_num_points = 4;      // may change to < 4
    wPlIn2.geom_ptr.base_ptr = &(wPtIn2[0]);
    wPlIn2.color_ptr.base_ptr = &(wPtIn2[0].color);
    wPlIn2.flag_ptr.base_ptr = &(wPtIn2[0].flag);
    wPlIn2.geom_ptr.step_size = wPlOut.geom_ptr.step_size;
    wPlIn2.color_ptr.step_size = wPlIn2.geom_ptr.step_size;
    wPlIn2.flag_ptr.step_size = wPlIn2.geom_ptr.step_size;
}


XglSwpCtx3dDef::~XglSwpCtx3dDef()
{
    TRACE("XglSwpCtx3dDef::XglSwpCtx3dDef");

    if (cached_ti)	
        XGLI_FREE(cached_ti);

    if (clip_ctx.pointers_bucket_0)
        XGLI_FREE(clip_ctx.pointers_bucket_0);

    if (clip_ctx.pointers_bucket_1)
        XGLI_FREE(clip_ctx.pointers_bucket_1);

    if (clip_ctx.pts_bucket)
        XGLI_FREE(clip_ctx.pts_bucket);

    destroyLi2TriPtList(li2TriPtList);
}



// create and initialize
Xgli_point_list* XglSwpCtx3dDef::createLi2TriPtList() 
{
    TRACE("XglSwpCtx3dDef::createLi2TriPtList");

    // Last entry is used for closing the last triangle
    Xgli_point_list* pl = new Xgli_point_list[XGLI_TRISTRIP_BLOCK_SIZE+1];
    li2TriPtListLevel++;

    Xgl_pt_f3d (*tmp_geom_ptr)[3] = new Xgl_pt_f3d[XGLI_TRISTRIP_BLOCK_SIZE+1][3];
    Xgl_usgn32 (*tmp_flag_ptr)[3] = new Xgl_usgn32[XGLI_TRISTRIP_BLOCK_SIZE+1][3];

    // could have allocate all color ptr's together, but we may swap
    // color pointers and edge color pointers
    Xgl_color (*tmp_color_ptr)[3] = new Xgl_color[XGLI_TRISTRIP_BLOCK_SIZE+1][3];
    Xgl_color (*tmp_edge_color_ptr)[3] = new Xgl_color[XGLI_TRISTRIP_BLOCK_SIZE+1][3];
    Xgl_color (*tmp_alt_color_ptr)[3] = new Xgl_color[XGLI_TRISTRIP_BLOCK_SIZE+1][3];


    Xgl_usgn32 color_size = sizeof(Xgl_color);

    // initialize common data
    pl[0].current_num_points = 3;
    pl[0].geom_ptr.step_size = sizeof(Xgl_pt_f3d);
    pl[0].color_ptr.step_size = color_size;
    pl[0].alt_color_ptr.step_size = color_size;
    pl[0].edge_color_ptr.step_size = color_size;
    pl[0].flag_ptr.step_size = sizeof(Xgl_usgn32);

    // initialize all point list base_ptr's
    for (int i=1; i < XGLI_TRISTRIP_BLOCK_SIZE+1; i++) {
        pl[i] = pl[0];
        pl[i].geom_ptr.base_ptr = &tmp_geom_ptr[i][0];
        pl[i].flag_ptr.base_ptr = &tmp_flag_ptr[i][0];
        pl[i].color_ptr.base_ptr = &tmp_color_ptr[i][0];
        pl[i].edge_color_ptr.base_ptr = &tmp_edge_color_ptr[i][0];
        pl[i].alt_color_ptr.base_ptr = &tmp_alt_color_ptr[i][0];
    }

    // initialize pl[0] base_ptr's
    pl[0].geom_ptr.base_ptr = tmp_geom_ptr;
    pl[0].flag_ptr.base_ptr = tmp_flag_ptr;
    pl[0].color_ptr.base_ptr = tmp_color_ptr;
    pl[0].edge_color_ptr.base_ptr = tmp_edge_color_ptr;
    pl[0].alt_color_ptr.base_ptr = tmp_alt_color_ptr;
   
    return pl;
}


void XglSwpCtx3dDef::destroyLi2TriPtList(Xgli_point_list*& pl)
{
#ifdef _SOLARIS1
    free ((char*)pl[0].geom_ptr.base_ptr);
    free ((char*)pl[0].flag_ptr.base_ptr);
    free ((char*)pl[0].color_ptr.base_ptr);	// free *ALL* color ptr here
    free ((char*)pl);
#else
    free (pl[0].geom_ptr.base_ptr);
    free (pl[0].flag_ptr.base_ptr);
    free (pl[0].color_ptr.base_ptr);	// free *ALL* color ptr here
    free (pl);
#endif
    pl = NULL;

    li2TriPtListLevel--;
}


// Convert Li2 Triangle list to multipolyline lists to draw hollow and/
//     or edge.
// If use_color_ptr is NULL, then the edge color's (when depth-cued), will
//     be copied as color's instead, as that's what multipolyline will use.

void XglSwpCtx3dDef::cvtLi2Tri2Lines(
    XglPrimData* pd, 
    Xgli_swp_color_selector* use_color_ptr 	// NULL for edge only
    )
{
    TRACE("XglSwpCtx3dDef::cvtTri2Lines");

    XglLevel        *cur_level, *new_level;
    Xgli_point_list *cur_pt_list, *new_pt_list;
    Xgl_usgn32      copy_check_bit = 0;	    // group checking together

    /* local data for copy loops below */
    Xgli_point_list* tmp_new_pt_list;

    // tmp pointers to triangle list data
    Xgl_pt_f3d* tri_geom; 
    Xgl_usgn32* tri_flag;
    Xgl_color*  tri_color;
    Xgl_color*  tri_edge_color;
    Xgl_color*  tri_alt_color;

    // tmp pointers to triangle list data, change within the inner loop
    Xgl_pt_f3d* tmp_tri_geom;
    Xgl_usgn32* tmp_tri_flag;
    Xgl_color*  tmp_tri_color;
    Xgl_color*  tmp_tri_edge_color;
    Xgl_color*  tmp_tri_alt_color;

    // tmp pointers to the new point list, loop for all point lists
    Xgl_pt_f3d* tmp_new_geom;
    Xgl_usgn32* tmp_new_flag;
    Xgl_color*  tmp_new_color;
    Xgl_color*  tmp_new_edge_color;
    Xgl_color*  tmp_new_alt_color;

    // save current level
    pd->saveLevel();

    // reconstruct point list from current triangle list
    cur_level   = pd->getCurrentLevelData();
    cur_pt_list = cur_level->getPointLists();
    pd->newLevel(FALSE);
    new_level   = pd->getCurrentLevel();	// don't initialize

    // set the facet list
    new_level->setFacetList(cur_level->getFacetList());

    if (li2TriPtListUsed) {

        // pre-allocated list being used, create a new list
        new_pt_list = createLi2TriPtList();
    }
    else {
        new_pt_list = li2TriPtList;
        li2TriPtListUsed = TRUE;
    }

    new_level->setPointLists(new_pt_list);	// set the point list for level

    // will never be XGL_TLIST_FLAG_USE_VERTEX_FLAGS in LI2

    // always copy geom_ptr
    // TODO: handle XGL_TLIST_FLAG_EDGES_ON!!  Turn all edge flags on!!
    // TODO: Do I need to change the point type for pt_list?
    // 1: if cur_level->getPointLists()->pt_type & XGL__FLG, copy flag
    // 2: if *use_color_ptr == SWP_INTERP_VERTEX, copy color_ptr 
    // 4: if edge on, depth-cued, copy edge_color_ptr
    // 8: if edge on, depth-cued, edge alt pattern, copy alt_color_ptr

    copy_check_bit |= (cur_level->getPointLists()->pt_type & XGL__FLG)? 1 : 0;
    copy_check_bit |= (use_color_ptr && *use_color_ptr==SWP_INTERP_VERTEX)? 2 : 0;
/*  // NOTE: work around 1106404
    //       LI1 does not provide edge_color/alt_color for depth-cued edges
    copy_check_bit |= (ctx->getSurfEdgeFlag())?
                  ((ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF)?
                      4 | ((ctx->getEdgeStyle() == XGL_LINE_ALT_PATTERNED)? 8 : 0)
                    : 0
                  ) 
                 : 0;
*/
                    
    // Could have a switch and group different combinations all within
    // one loop, but there're too many combinations and it's not worth
    // the complexity.  Below is a comprise approach.

    /************************************************************/
    // Convert Tri_Strips

    if (cur_level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STRIP) {
        
        // set number of final point lists + 1 (closed)
        new_level->setNumPointLists(cur_pt_list->current_num_points-1);
        
        // always copy geom_ptr, copy flag_ptr if needed
        if (copy_check_bit & 1) {	// copy flag also
            tri_geom = (Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
            tri_flag = (Xgl_usgn32*)cur_pt_list->flag_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // NOTE: This is *NOT* the order of the vertices of
            //       the triangles, but the order in which lines
            //       for hollow or edges are drawn

            // copy pts 2,0,1; 3,1,2; 4,2,3; ...; n+2,n,n+1 (closed if n+2 Edge on)

            tmp_tri_geom = tri_geom;
            tmp_tri_flag = tri_flag;

            for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                tmp_tri_geom = tri_geom;
                tmp_tri_flag = tri_flag;
                tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;
                tmp_new_flag = (Xgl_usgn32*)tmp_new_pt_list->flag_ptr.base_ptr;

                for (long j = 1; j < 3; j++) {
                     tmp_new_geom[j] = *tmp_tri_geom;
                     XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                }

                tmp_new_geom[0] = *tmp_tri_geom;

                // always copy internal edge flags
                // copy external edge flags only when edges are on
                XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                    tmp_new_flag[2] = *tmp_tri_flag;
                    XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                if (ctx->getSurfEdgeFlag()) {	// copy external edge flags also
                    tmp_new_flag[1] = ((*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)?
                                       XGL_EDGE_IS_INTERNAL : 0)
                                    | ((*tmp_tri_flag & XGL_DRAW_PREV_EDGE)?
                                        XGL_DRAW_EDGE : 0);
                }
                else {	// copy only internal edge flags for hollow
                    tmp_new_flag[1] = (*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)?
                                       XGL_EDGE_IS_INTERNAL : 0;
                }

                // flag for the first vertex is not used when not closed
                tmp_new_flag[0] = 0;

                XGLI_INCR(tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                XGLI_INCR(tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                // assign the appropriate pt_type from the original list
	        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
                tmp_new_pt_list++;
            }

            // close last edge, just copy both
            // assign the appropriate pt_type from the original list
	    tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
            tmp_new_flag = (Xgl_usgn32*)tmp_new_pt_list->flag_ptr.base_ptr;
            tmp_new_flag[0] = 0;
            tmp_new_flag[1] = *tmp_tri_flag;	// last vertex this edge/internal
        }
        else {	// only copy geom data
            tri_geom = (Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy pts 2,0,1; 3,1,2; 4,2,3; ...; n+2,n,n+1 (closed)

            for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                tmp_tri_geom = tri_geom;
                tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;

                for (long j = 1; j < 3; j++) {
                     tmp_new_geom[j] = *tmp_tri_geom;
                     XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                }

                tmp_new_geom[0] = *tmp_tri_geom;

                XGLI_INCR(tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
	        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
                tmp_new_pt_list++;
            }
        }
        
        // copy geom data for last list
        Xgl_pt_f3d*  prev_new_geom = tmp_new_geom;
	tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
        tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;
        tmp_new_geom[0] = prev_new_geom[2];
        tmp_new_geom[1] = prev_new_geom[0];

        // copy color_ptr if hollow && use vertex
        if (copy_check_bit & 2) {	// copy color_ptr
            tri_color = (Xgl_color*)cur_pt_list->color_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy pts 2,0,1; 3,1,2; 4,2,3; ...; n+2,n,n+1 (closed)

            for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                tmp_tri_color = tri_color;
                tmp_new_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;

                for (long j = 1; j < 3; j++) {
                     tmp_new_color[j] = *tmp_tri_color;
                     XGLI_INCR(tmp_tri_color, Xgl_color*, cur_pt_list->color_ptr.step_size);
                }

                tmp_new_color[0] = *tmp_tri_color;

                XGLI_INCR(tri_color, Xgl_color*, cur_pt_list->color_ptr.step_size);
                tmp_new_pt_list++;
            }
            
            // copy color data for last list
            Xgl_color* prev_new_color = tmp_new_color;
            tmp_new_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
            tmp_new_color[0] = prev_new_color[2];
            tmp_new_color[1] = prev_new_color[0];
        }
        
        // copy edge color data if depth_cued
        if (copy_check_bit & 4) {	// copy edge_color_ptr
            if (copy_check_bit & 8) {	// copy alt_color_ptr
                tri_edge_color = (Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                tri_alt_color = (Xgl_color*)cur_pt_list->alt_color_ptr.base_ptr;
                tmp_new_pt_list = new_pt_list;

                // copy pts 2,0,1; 3,1,2; 4,2,3; ...; n+2,n,n+1 (closed)
                for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                    tmp_tri_edge_color = tri_edge_color;
                    tmp_tri_alt_color = tri_alt_color;
                    tmp_new_alt_color = (Xgl_color*)tmp_new_pt_list->alt_color_ptr.base_ptr;
                    if (use_color_ptr) {	// with hollow data
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                    }
                    else {			// just copy edge_color's as color's
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                    }

                    for (long j = 1; j < 3;j++) {
                         tmp_new_edge_color[j] = *tmp_tri_edge_color;
                         tmp_new_alt_color[j] = *tmp_tri_alt_color;
                         XGLI_INCR(tmp_tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                         XGLI_INCR(tmp_tri_alt_color, Xgl_color*, cur_pt_list->alt_color_ptr.step_size);
                    }

                    tmp_new_edge_color[0] = *tmp_tri_edge_color;
                    tmp_new_alt_color[0] = *tmp_tri_alt_color;

                    XGLI_INCR(tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                    XGLI_INCR(tri_alt_color, Xgl_color*, cur_pt_list->alt_color_ptr.step_size);
                    tmp_new_pt_list++;
                }

                // copy alt_color data for last list
                Xgl_color* prev_new_alt_color = tmp_new_alt_color;
                tmp_new_alt_color = (Xgl_color*)tmp_new_pt_list->alt_color_ptr.base_ptr;
                tmp_new_alt_color[0] = prev_new_alt_color[2];
                tmp_new_alt_color[1] = prev_new_alt_color[0];
            }
            else {			// copy edge_color_ptr only
                tri_edge_color = (Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                tmp_new_pt_list = new_pt_list;

                tmp_tri_edge_color = tri_edge_color;
                if (use_color_ptr) {	// with hollow data
                    tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                }
                else {			// just copy edge_color's as color's
                    tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                }

                // copy pts 2,0,1; 3,1,2; 4,2,3; ...; n+2,n,n+1 (closed)
                for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                    tmp_tri_edge_color = tri_edge_color;
                    if (use_color_ptr) {	// with hollow data
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                    }
                    else {			// just copy edge_color's as color's
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                    }

                    for (long j = 1; j < 3; j++) {
                         tmp_new_edge_color[j] = *tmp_tri_edge_color;
                         XGLI_INCR(tmp_tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                    }

                    tmp_new_edge_color[0] = *tmp_tri_edge_color;

                    XGLI_INCR(tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                    tmp_new_pt_list++;
                }
            }

            // copy edge_color data for last list
            Xgl_color* prev_new_edge_color = tmp_new_edge_color;
            if (use_color_ptr) {	// with hollow data
                tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
            }
            else {		// just copy edge_color's as color's
                tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
            }
            tmp_new_edge_color[0] = prev_new_edge_color[2];
            tmp_new_edge_color[1] = prev_new_edge_color[0];
        }

        // Last list only have two points
        // NOTE: reset to 3 after the primitive call
        tmp_new_pt_list->current_num_points = 2;
    }


    /************************************************************/
    // Convert Tri_Stars

    else if (cur_level->getRenderFlags() & XGLI_RENDER_FLAG_TRI_STAR) {

        // set number of final point lists + 1 (closed)
        new_level->setNumPointLists(cur_pt_list->current_num_points-1);

        // always copy geom_ptr, copy flag_ptr if needed
        if (copy_check_bit & 1) {	// copy flag also
            tri_geom = (Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
            tri_flag = (Xgl_usgn32*)cur_pt_list->flag_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // NOTE: This is *NOT* the order of the vertices of
            //       the triangles, but the order in which lines
            //       for hollow or edges are drawn

            // copy pts 0,1,2; 0,2,3; 0,3,4; ... 0,n+1,n+2 (closed?);

            for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                tmp_tri_geom = tri_geom;
                tmp_tri_flag = tri_flag;
                tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;
                tmp_new_flag = (Xgl_usgn32*)tmp_new_pt_list->flag_ptr.base_ptr;

                // NOTE: These two lines are the only differences from Tri_Strips
                // copy first point 
                tmp_new_geom[0] = *(Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
                for (long j = 1; j < 3; j++) {
                    XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                    tmp_new_geom[j] = *tmp_tri_geom;
                }

                tmp_new_flag[0] = 0;
                XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                if (i == 1) {  // fix flag for 1st list
                    tmp_new_flag[1] = *tmp_tri_flag;
                    XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                }
                else {
                    if (ctx->getSurfEdgeFlag()) {   // copy external edge flags also
                        tmp_new_flag[1] = ((*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)?
                                           XGL_EDGE_IS_INTERNAL : 0)
                                        | ((*tmp_tri_flag & XGL_DRAW_PREV_EDGE)?
                                            XGL_DRAW_EDGE : 0);
                    }
                    else { // copy only internal edge flags for hollow
                        tmp_new_flag[1] = (*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)?
                                           XGL_EDGE_IS_INTERNAL : 0;
                    }
                }
                XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                tmp_new_flag[2] = *tmp_tri_flag;

                XGLI_INCR(tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                XGLI_INCR(tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
	        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
                tmp_new_pt_list++;
            }

            // close last edge, just copy both edge and hollow flags
            // assign the appropriate pt_type from the original list
            tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
            tmp_new_flag = (Xgl_usgn32*)tmp_new_pt_list->flag_ptr.base_ptr;
            tmp_new_flag[0] = 0;
            tmp_new_flag[1] = ((*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)? 
                                  XGL_EDGE_IS_INTERNAL : 0)
                                | ((*tmp_tri_flag & XGL_DRAW_PREV_EDGE)?
                                  XGL_DRAW_EDGE : 0);
        }
        else {	// only copy geom data
            tri_geom = (Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy pts 0,1,2; 0,2,3; 0,3,4; ... 0,n+1,n+2 (closed?);

            for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                tmp_tri_geom = tri_geom;
                tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;

                tmp_new_geom[0] = *(Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;

                for (long j = 1; j < 3; j++) {
                     XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                     tmp_new_geom[j] = *tmp_tri_geom;
                }

                XGLI_INCR(tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
	        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
                tmp_new_pt_list++;
            }
        }
        
        // copy geom data for last list
        // last pt. -> p0
        Xgl_pt_f3d*  prev_new_geom = tmp_new_geom;
        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
        tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;
        tmp_new_geom[0] = prev_new_geom[2];
        tmp_new_geom[1] = *((Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr);

        // copy color_ptr if hollow && use vertex
        if (copy_check_bit & 2) {	// copy color_ptr
            tri_color = (Xgl_color*)cur_pt_list->color_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy pts 0,1,2; 0,2,3; 0,3,4; ... 0,n+1,n+2 (closed?);

            for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                tmp_tri_color = tri_color;
                tmp_new_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;

                tmp_new_color[0] = *(Xgl_color*)cur_pt_list->color_ptr.base_ptr;

                for (long j = 1; j < 3; j++) {
                     XGLI_INCR(tmp_tri_color, Xgl_color*, cur_pt_list->color_ptr.step_size);
                     tmp_new_color[j] = *tmp_tri_color;
                }

                XGLI_INCR(tri_color, Xgl_color*, cur_pt_list->color_ptr.step_size);
                tmp_new_pt_list++;
            }

            // copy color data for last list
            Xgl_color* prev_new_color = tmp_new_color;
            tmp_new_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
            tmp_new_color[0] = prev_new_color[2];
            tmp_new_color[1] = *((Xgl_color*)cur_pt_list->color_ptr.base_ptr);
        }
        
        // copy edge color data if depth_cued
        if (copy_check_bit & 4) {	// copy edge_color_ptr
            if (copy_check_bit & 8) {	// copy alt_color_ptr
                tri_edge_color = (Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                tri_alt_color = (Xgl_color*)cur_pt_list->alt_color_ptr.base_ptr;
                tmp_new_pt_list = new_pt_list;

                // copy pts 0,1,2; 0,2,3; 0,3,4; ... 0,n+1,n+2 (closed?);

                for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                    tmp_tri_edge_color = tri_edge_color;
                    tmp_tri_alt_color = tri_alt_color;
                    tmp_new_alt_color = (Xgl_color*)tmp_new_pt_list->alt_color_ptr.base_ptr;
                    if (use_color_ptr) {	// with hollow data
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                    }
                    else {			// just copy edge_color's as color's
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                    }

                    tmp_new_edge_color[0] = *(Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                    tmp_new_alt_color[0] = *(Xgl_color*)cur_pt_list->alt_color_ptr.base_ptr;

                    for (long j = 1; j < 3; j++) {
                         XGLI_INCR(tmp_tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                         XGLI_INCR(tmp_tri_alt_color, Xgl_color*, cur_pt_list->alt_color_ptr.step_size);
                         tmp_new_edge_color[j] = *tmp_tri_edge_color;
                         tmp_new_alt_color[j] = *tmp_tri_alt_color;
                    }

                    XGLI_INCR(tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                    XGLI_INCR(tri_alt_color, Xgl_color*, cur_pt_list->alt_color_ptr.step_size);
                    tmp_new_pt_list++;
                }

                // copy alt_color data for last list
                Xgl_color* prev_new_alt_color = tmp_new_alt_color;
                tmp_new_alt_color = (Xgl_color*)tmp_new_pt_list->alt_color_ptr.base_ptr;
                tmp_new_alt_color[0] = prev_new_alt_color[2];
                tmp_new_alt_color[1] = *((Xgl_color*)cur_pt_list->alt_color_ptr.base_ptr);

            }
            else {			// copy edge_color_ptr only
                tri_edge_color = (Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                tmp_new_pt_list = new_pt_list;

                // copy pts 0,1,2; 0,2,3; 0,3,4; ... 0,n+1,n+2 (closed?);

                for (long i = 0; i < cur_pt_list->current_num_points-2; i++) {

                    tmp_tri_edge_color = tri_edge_color;
                    if (use_color_ptr) {	// with hollow data
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                    }
                    else {			// just copy edge_color's as color's
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                    }

                    tmp_new_edge_color[0] = *(Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;

                    for (long j = 1; j < 3; j++) {
                         XGLI_INCR(tmp_tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                         tmp_new_edge_color[j] = *tmp_tri_edge_color;
                    }

                    XGLI_INCR(tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                    tmp_new_pt_list++;
                }
            }

            // copy edge_color data for last list
            Xgl_color* prev_new_edge_color = tmp_new_edge_color;
            if (use_color_ptr) {        // with hollow data
                tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
            }
            else {              // just copy edge_color's as color's
                tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
            }
            tmp_new_edge_color[0] = prev_new_edge_color[2];
            tmp_new_edge_color[1] = *((Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr);
        }

        // Last list only have two points
        // NOTE: reset to 3 after the primitive call
        tmp_new_pt_list->current_num_points = 2;
    }


    /************************************************************/
    // Convert Independent Triangles

    else { 	// assume independent triangles

        // set number of final point lists
        new_level->setNumPointLists(cur_pt_list->current_num_points/3);

        // close the triangle
        pd->setProcessFlags(XGLI_CLOSE_FLAG);

        // always copy geom_ptr, copy flag_ptr if needed
        if (copy_check_bit & 1) {	// copy flag also

            tmp_tri_geom = (Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
            tmp_tri_flag = (Xgl_usgn32*)cur_pt_list->flag_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy "closed" list: 0,1,2; 3,4,5; 6,7,8; ...
            for (long i = 0; i < cur_pt_list->current_num_points/3; i++) {

                tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;
                tmp_new_flag = (Xgl_usgn32*)tmp_new_pt_list->flag_ptr.base_ptr;

                tmp_new_geom[0] = *tmp_tri_geom;
                XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                
                // copy last two points
                for (long j = 1; j < 3; j++) {
                     tmp_new_geom[j] = *tmp_tri_geom;
                     tmp_new_flag[j] = *tmp_tri_flag;
                     XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                     XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                }

                // 1st flag not needed
                XGLI_INCR(tmp_tri_flag, Xgl_usgn32*, cur_pt_list->flag_ptr.step_size);
                for (j = 1; j < 3; j++) {
                    tmp_new_flag[j] = *tmp_tri_flag;
                }
                if (ctx->getSurfEdgeFlag()) {  // copy external edge flags also
                    tmp_new_flag[0] = ((*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)?
                                       XGL_EDGE_IS_INTERNAL : 0)
                                    | ((*tmp_tri_flag & XGL_DRAW_PREV_EDGE)?
                                       XGL_DRAW_EDGE : 0);
                }
                else {  // copy only internal edge flags for hollow
                    tmp_new_flag[0] = (*tmp_tri_flag & XGL_PREV_EDGE_IS_INTERNAL)?
                                       XGL_EDGE_IS_INTERNAL : 0;
                }

	        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
                tmp_new_pt_list++;
            }
        }
        else {	// only copy geom data

            tmp_tri_geom = (Xgl_pt_f3d*)cur_pt_list->geom_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy "closed" list: 0,1,2; 3,4,5; 6,7,8; ...
            for (long i = 0; i < cur_pt_list->current_num_points/3; i++) {

                tmp_new_geom = (Xgl_pt_f3d*)tmp_new_pt_list->geom_ptr.base_ptr;

                // copy points
                for (long j = 0; j < 3; j++) {
                     tmp_new_geom[j] = *tmp_tri_geom;
                     XGLI_INCR(tmp_tri_geom, Xgl_pt_f3d*, cur_pt_list->geom_ptr.step_size);
                }

	        tmp_new_pt_list->pt_type = cur_pt_list->pt_type;
                tmp_new_pt_list++;
            }
        }
        
        // copy color_ptr if hollow && use vertex
        if (copy_check_bit & 2) {	// copy color_ptr

            tmp_tri_color = (Xgl_color*)cur_pt_list->color_ptr.base_ptr;
            tmp_new_pt_list = new_pt_list;

            // copy "closed" list: 0,1,2; 3,4,5; 6,7,8; ...
            for (long i = 0; i < cur_pt_list->current_num_points/3; i++) {

                tmp_new_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;

                // copy first two points
                for (long j = 0; j < 3; j++) {
                     tmp_new_color[j] = *tmp_tri_color;
                     XGLI_INCR(tmp_tri_color, Xgl_color*, cur_pt_list->color_ptr.step_size);
                }

                tmp_new_pt_list++;
            }
        }
        
        // copy edge color data if depth_cued
        if (copy_check_bit & 4) {	// copy edge_color_ptr
            if (copy_check_bit & 8) {	// copy alt_color_ptr

                tmp_tri_edge_color = (Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                tmp_tri_alt_color = (Xgl_color*)cur_pt_list->alt_color_ptr.base_ptr;
                tmp_new_pt_list = new_pt_list;

                // copy "closed" list: 0,1,2; 3,4,5; 6,7,8; ...
                for (long i = 0; i < cur_pt_list->current_num_points/3; i++) {

                    tmp_new_alt_color = (Xgl_color*)tmp_new_pt_list->alt_color_ptr.base_ptr;
                    if (use_color_ptr) {	// with hollow data
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                    }
                    else {			// just copy edge_color's as color's
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                    }

                    // copy first two points
                    for (long j = 0; j < 3; j++) {
                         tmp_new_edge_color[j] = *tmp_tri_edge_color;
                         tmp_new_alt_color[j] = *tmp_tri_alt_color;
                         XGLI_INCR(tmp_tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                         XGLI_INCR(tmp_tri_alt_color, Xgl_color*, cur_pt_list->alt_color_ptr.step_size);
                    }

                    tmp_new_pt_list++;
                }
            }
            else {			// copy edge_color_ptr only

                tmp_tri_edge_color = (Xgl_color*)cur_pt_list->edge_color_ptr.base_ptr;
                tmp_new_pt_list = new_pt_list;

                // copy "closed" list: 0,1,2; 3,4,5; 6,7,8; ...
                for (long i = 0; i < cur_pt_list->current_num_points/3; i++) {

                    if (use_color_ptr) {	// with hollow data
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->edge_color_ptr.base_ptr;
                    }
                    else {			// just copy edge_color's as color's
                        tmp_new_edge_color = (Xgl_color*)tmp_new_pt_list->color_ptr.base_ptr;
                    }

                    // copy first two points
                    for (long j = 0; j < 3; j++) {
                         tmp_new_edge_color[j] = *tmp_tri_edge_color;
                         XGLI_INCR(tmp_tri_edge_color, Xgl_color*, cur_pt_list->edge_color_ptr.step_size);
                    }

                    tmp_new_pt_list++;
                }
            }
        }
    }

    new_level->setInitialized(TRUE);
}


//
// SwpSurfAttr's Member Functions
//

#ifdef XGL_CC21
typedef XglSwpCtx3dDef::SwpSurfAttr XglSurfAttrInCtx3dXlib;

XglSurfAttrInCtx3dXlib::SwpSurfAttr
#else
XglSwpCtx3dDef::SwpSurfAttr::SwpSurfAttr
#endif
    (const Xgli_surf_face_attr*    face_attr,
     const Xgli_surf_face_attr_3d* face_attr3d,
     Xgl_boolean                   is_front) :
                 faceAttr(face_attr), faceAttr3d(face_attr3d), isFront(is_front) 
{
    if (is_front) {
        assignCurStrokeAsSurf = XglContext3d::assignCurStrokeAsSurfFront;
        setSurfColor          = XglContext3d::setSurfFrontColor; 
    }
    else {
        assignCurStrokeAsSurf  = XglContext3d::assignCurStrokeAsSurfBack;
        setSurfColor           = XglContext3d::setSurfBackColor;
    }

}
                

#ifdef XGL_CC21
void XglSurfAttrInCtx3dXlib::li2SelectColor
#else
void XglSwpCtx3dDef::SwpSurfAttr::li2SelectColor
#endif
    (XglContext3d* contx, XglLevel* level)
{
    TRACE("XglSwpCtx3dDef::SwpSurfAttr::li2SelectColor");

    switch (faceAttr3d->illumination) {
    case XGL_ILLUM_NONE_INTERP_COLOR:
        // all vertices must be of the same point type -
        // if one has no vertex color, all the rest will not have
        // vertex color either
        if (faceAttr->color_selector == XGL_SURF_COLOR_VERTEX_ILLUM_DEP ||
            faceAttr->color_selector == XGL_SURF_COLOR_VERTEX_ILLUM_INDEP) {
            if (level->getPointLists()->pt_type & XGL__CLR) {
                li2UseColor = SWP_INTERP_VERTEX;
                break;
            }
        }
        // no break

    case XGL_ILLUM_NONE:
    case XGL_ILLUM_PER_FACET:   // LI1 computed "single facet color"

        if (contx->getDepthCueMode() == XGL_DEPTH_CUE_OFF) {
            if (faceAttr3d->illumination == XGL_ILLUM_PER_FACET) {
                // LI1 computed "single facet color"
                // LI1 will always provide facet color
                li2UseColor = SWP_FACET;
            }
            else {

                switch (faceAttr->color_selector) {
                case XGL_SURF_COLOR_CONTEXT:
                    li2UseColor = SWP_CTX;
                    break;
                case XGL_SURF_COLOR_FACET:
                case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
                    // if no facet color, use Context color
                    if (level->getFacetList()->facet_type & XGL_F__CLR)
                        li2UseColor = SWP_FACET;
                    else
                        li2UseColor = SWP_CTX;
                    break;
                case XGL_SURF_COLOR_VERTEX_ILLUM_INDEP:
                    // use first vertex color if exist
                    if (level->getPointLists()->pt_type & XGL__CLR)
                        li2UseColor = SWP_1ST_VERTEX;
                    else if (level->getFacetList()->facet_type & XGL_F__CLR)
                        li2UseColor = SWP_FACET;
                    else
                        li2UseColor = SWP_CTX;
                    break;
                }
            }
        }
        else {	// Depth-cueing supercedes color selector
            if (contx->getDepthCueInterp())
                li2UseColor = SWP_INTERP_VERTEX;
            else	// use 1st vertex color
                li2UseColor = SWP_1ST_VERTEX;
        }
        break;
    case XGL_ILLUM_PER_VERTEX:
        li2UseColor = SWP_INTERP_VERTEX;
    }
}
   


Xgli_swp_color_selector XglSwpCtx3dDef::li1SelectColor(Xgl_pt_type pt_type, Xgli_facet_list* fl, Xgl_boolean front)
{
    const Xgli_surf_attr_3d*   surf_attrs_3d;
    Xgl_surf_color_sel         color_sel;
    Xgli_swp_color_selector    color_used = SWP_CTX;
    Xgl_facet_type             fct_type = XGL_FACET_NONE;

    if (front) {
        surf_attrs_3d = ctx->getSurfFrontAttr3d();
    }
    else {
        surf_attrs_3d = ctx->getSurfBackAttr3d();
        
    }
    color_sel = surf_attrs_3d->surf_attrs->color_selector;

    if (fl->facet_type != XGL_FACET_NONE && fl->orig_num_facets) 
        fct_type = fl->facet_type;

    switch (color_sel) {
        case XGL_SURF_COLOR_CONTEXT:
            color_used = SWP_CTX;
            break;
        case XGL_SURF_COLOR_FACET:
            if (fct_type & XGL_F__CLR)
                color_used = SWP_FACET;
            else 
                color_used = SWP_CTX;
                break;
        case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
            if (surf_attrs_3d->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX||
                surf_attrs_3d->illum_attrs->illumination == 
                                               XGL_ILLUM_NONE_INTERP_COLOR) {
                if (pt_type & XGL__CLR)
                    color_used = SWP_INTERP_VERTEX;
                else if (fct_type & XGL_F__CLR)
                    color_used = SWP_FACET;
                else
                    color_used = SWP_CTX;
            }
            else {
                if (fct_type & XGL_F__CLR)
                    color_used = SWP_FACET;
                else 
                    color_used = SWP_CTX;
            }
            break;
        case XGL_SURF_COLOR_VERTEX_ILLUM_INDEP:
            if (surf_attrs_3d->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX||
                surf_attrs_3d->illum_attrs->illumination == 
                                               XGL_ILLUM_NONE_INTERP_COLOR) {
                if (pt_type & XGL__CLR)
                    color_used = SWP_INTERP_VERTEX;
                else if (fct_type & XGL_F__CLR)
                    color_used = SWP_FACET;
                else
                    color_used = SWP_CTX;
            }
            else {
                if (pt_type & XGL__CLR)
                    color_used = SWP_1ST_VERTEX;
                else if (fct_type & XGL_F__CLR)
                    color_used = SWP_FACET;
                else 
                    color_used = SWP_CTX;
            }
            break;
    }
    return color_used;
}


Xgli_swp_color_selector XglSwpCtx3dDef::li1SelectNormal(Xgl_pt_type pt_type, Xgl_boolean front)
{
    const Xgli_surf_attr_3d*   surf_attrs_3d;
    Xgl_surf_color_sel         color_sel;
    Xgli_swp_color_selector    nrm_used = SWP_FACET;

    if (front) {
        surf_attrs_3d = ctx->getSurfFrontAttr3d();
    }
    else {
        surf_attrs_3d = ctx->getSurfBackAttr3d();
        
    }
    color_sel = surf_attrs_3d->surf_attrs->color_selector;
    switch (color_sel) {
        case XGL_SURF_COLOR_CONTEXT:
        case XGL_SURF_COLOR_FACET:
        case XGL_SURF_COLOR_VERTEX_ILLUM_DEP:
            if (surf_attrs_3d->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX)
                if (pt_type & XGL__NOR)
                    nrm_used = SWP_INTERP_VERTEX;
            break;
        case XGL_SURF_COLOR_VERTEX_ILLUM_INDEP:
            if (surf_attrs_3d->illum_attrs->illumination == XGL_ILLUM_PER_VERTEX)
                if (pt_type & XGL__NOR)
                    nrm_used = SWP_INTERP_VERTEX;
            else if(surf_attrs_3d->illum_attrs->illumination==XGL_ILLUM_PER_FACET)
                if (pt_type & XGL__NOR)
                    nrm_used = SWP_1ST_VERTEX;
            break;
    }
    return nrm_used;
}


// XglSwpCtx3dDef::setSurfSpanControl:
//
// Note:
//   - The function takes in a span_control structure, so that
//     the structure can be reused without calling this function
//     again (if no API changes) next time span control needs to be set,
//   - LI2 data will always be single-facing.
//   - this really shouldn't be called for FILL_EMPTY or FILL_HOLLOW
//
// I can't optimize setting since last call because:
//   1. last time I made this call, it might be front or back facing;
//   2. they could have been set in dp for other primitives
//
// However, if I'm still within the same surface primitive call since
// the last span control call, I won't need to call and set this
// again unless I call other rendering call in the interim that
// may indirectly call other surface primitives,
// e.g. multipolyline for wide edges
 
void XglSwpCtx3dDef::setSurfSpanControl(
                     Xgli_span_control_3d& span_control,
                     SwpSurfAttr* p_surf)
{
    Xgl_boolean   filled = TRUE;

    TRACE("XglSwpCtx3dDef::setSurfSpanControl");
    switch (p_surf->faceAttr->fill_style) {
    case XGL_SURF_FILL_OPAQUE_STIPPLE:
    case XGL_SURF_FILL_STIPPLE:
    case XGL_SURF_FILL_PATTERN:
        span_control.fill_style_info.fill_raster = p_surf->faceAttr->fpat;
        span_control.fill_style_info.offset = p_surf->faceAttr->fpat_position;
        // no break
    case XGL_SURF_FILL_SOLID:
        span_control.fill_style_info.fill_style = p_surf->faceAttr->fill_style;
        break;
    case XGL_SURF_FILL_HOLLOW:
    case XGL_SURF_FILL_EMPTY:
        filled = FALSE;
        break;
    }
 
    if (filled) {
        switch (ctx->getSurfTranspMethod()) {
        case XGL_TRANSP_NONE:
            span_control.blend_type = XGLI_BLEND_TYPE_NONE;
            break;
        case XGL_TRANSP_SCREEN_DOOR:
            span_control.blend_type = XGLI_BLEND_TYPE_SCREEN_DOOR;
            // TODO: I don't need to get transp_info for screen door, right?
            break;
        case XGL_TRANSP_BLENDED:
            span_control.blend_type = XGLI_BLEND_TYPE_TRANSP;
            p_surf->isFront?
                span_control.transp_info.transp_val = ctx->getSurfFrontTransp() :             
                span_control.transp_info.transp_val = ctx->getSurfBackTransp() ;              
                span_control.transp_info.blend_eq = ctx->getSurfTranspBlendEq();              
    
            break;
        }
 
        // TODO: may not be needed anymore
        span_control.do_dc_offset = ctx->getSurfDcOffset();
 
        itfMgr->li3SetSpanControl(span_control);
    }
}

