
/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#pragma ident	"@(#)Swp3dLi2Mpl.cc	1.38	92/10/23 SMI"
 
#include "xgli/Utils3d.h"
#include "xgli/Context3d.h"
#include "xgli/Device.h"
#include "xgli/LinePattern.h"
#include "xgli/ItfMgr3d.h"
#include "xgli/Li3Structs3d.h"
#include "SwpCtx3dDef.h" 

/********************************************************************\
*                                                                    *
*  li2MultiPolyline:                                                 *
*      if (thin lines)                                               *
*          set vector control, select color, pack data,              *
*           and send to LI3;                                         *
*      else  // wide lines                                           *
*          scan convert, etc. (TBD)                                  *
*                                                                    *
\********************************************************************/ 

 
/*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<*\
 
   NOTE: This file is modified to work around bugid 1105764:
         Synopsis: Depth-cueing not done for alt_color with
                   ALT_PATTERNED for lines and edges (in LI1)
         (See difference for sccs sccsdiff -r1.34 -r1.35)
         
         The modification should be undone when the bug is fixed in
         all LI1's

\*<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<<*/


#define INIT_GEOM()						\
		numpts = pl->current_num_points; 		\
                /* check if enough numpts */			\
                if (numpts < 2) continue;			\
		pt     = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;

#define INIT_FLAG()						\
                Xgl_usgn32 flagmask = curr_stroke->getFlagMask();	  \
                Xgl_usgn32 expflag = curr_stroke->getExpectedFlagValue(); \
								\
                flag   = (int*)pl->flag_ptr.base_ptr;		\
                closed = closed && ((*flag & flagmask) == expflag);

#define INIT_PAT_DATA()						\
                lastnpix = 0;					\
                if (dstyle == XGL_LPAT_FIXED_OFFSET)		\
                    vector.pat_offset = doffset;		\
                else						\
                    /* TODO: line pattern balancing below */	\
                    vector.pat_offset = 0;
                  //vector.pat_offset = pl->ptn_first;

#define INIT_WIDE_PAT_DATA()					\
                lastnpix = 0;					\
                if (dstyle == XGL_LPAT_FIXED_OFFSET)		\
                    vector.pat_offset = doffset;		\
                else						\
                    /* TODO: line pattern balancing below */	\
                    vector.pat_offset = 0;			\
                  /*vector.pat_offset = pl->ptn_first; */	\
                SWP_LI2_CALC_DASH(curr_stroke->getPattern(), 	\
			vector.pat_offset, &curr_seg, &seg_remain);

#define MPL_CHECK_FLAG()					\
		/* check flag */				\
                XGLI_INCR(flag, int*, flag_step);		\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom ptr before cont */		\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
		    continue;					\
		}

#define MPL_CHECK_WIDE_FLAG()					\
		/* check flag */				\
                XGLI_INCR(flag, int*, flag_step);		\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom ptr before cont */		\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
                    /* next line don't join */			\
                    wide_control = 0;				\
		    continue;					\
		}

#define MPL_CHECK_FLAG_INTERP()					\
		/* check flag */				\
                XGLI_INCR(flag, int*, flag_step);		\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom and color ptrs before cont */	\
		    XGLI_INCR(color, Xgl_color*, color_step);	\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
		    continue;					\
		}

#define MPL_CHECK_WIDE_FLAG_INTERP()				\
		/* check flag */				\
                XGLI_INCR(flag, int*, flag_step);		\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom and color ptrs before cont */	\
		    XGLI_INCR(color, Xgl_color*, color_step);	\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
                    /* next line don't join */			\
                    wide_control = 0;				\
		    continue;					\
		}

#define MPL_CHECK_FLAG_PAT()					\
		/* check flag */				\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom ptr before cont */		\
                    XGLI_INCR(flag, int*, flag_step);		\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
                    /* restart pattern offset from 0 */         \
                    vector.pat_offset = 0;			\
		    continue;					\
		}						\
                else						\
                    XGLI_INCR(flag, int*, flag_step);

#define MPL_CHECK_WIDE_FLAG_PAT()				\
		/* check flag */				\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom ptr before cont */		\
                    XGLI_INCR(flag, int*, flag_step);		\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
                    /* restart pattern offset from 0 */         \
                    vector.pat_offset = 0;			\
                    /* next line don't join */			\
                    wide_control = 0;				\
		    continue;					\
		}						\
                else						\
                    XGLI_INCR(flag, int*, flag_step);

#define MPL_CHECK_FLAG_PAT_INTERP()				\
		/* check flag */				\
                XGLI_INCR(flag, int*, flag_step);		\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom, color and alt_color ptrs before cont */	\
		    XGLI_INCR(color, Xgl_color*, color_step);	\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
                    if (dcue_alt_pat)				\
		        XGLI_INCR(alt_color, Xgl_color*, alt_color_step);\
                    /* restart pattern offset from 0 */         \
                    vector.pat_offset = 0;			\
		    continue;					\
		}

#define MPL_CHECK_WIDE_FLAG_PAT_INTERP()			\
		/* check flag */				\
                XGLI_INCR(flag, int*, flag_step);		\
		if (!((*flag & flagmask) == expflag)) {		\
                    /* incr geom, color and alt_color ptrs before cont */	\
		    XGLI_INCR(color, Xgl_color*, color_step);	\
		    XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);	\
                    if (dcue_alt_pat)				\
		        XGLI_INCR(alt_color, Xgl_color*, alt_color_step);\
                    /* restart pattern offset from 0 */         \
                    vector.pat_offset = 0;			\
                    /* next line don't join */			\
                    wide_control = 0;				\
		    continue;					\
		}

#define MPL_INTERP_COLOR()					\
                vector.p1_color = color;			\
		XGLI_INCR(color, Xgl_color*, color_step);	\
                vector.p2_color = color;

#define MPL_INTERP_ALT_COLOR()					\
{								\
                vector.p1_alt_color = alt_color;		\
		XGLI_INCR(alt_color, Xgl_color*, alt_color_step);	\
                vector.p2_alt_color = alt_color;		\
}

// handle depth-cued lines with depth-cue-interp FALSE for vertex alt-color
#define MPL_ALT_COLOR_CTL()					\
{								\
                vec_control.line_style_info.alt_color = alt_color; \
                itfMgr->li3SetVectorControl(vec_control);	\
}

#define MPL_DRAW_VECTOR()					\
		vector.p1 = pt;					\
		XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);		\
		vector.p2 = pt;					\
                if (numpts > 1 || closed)			\
                    vector.draw_last_pixel = FALSE;		\
                else						\
                    vector.draw_last_pixel = TRUE;		\
                lastnpix = itfMgr->li3Vector(&vector, lcolor, &picked, do_retained);

// copied from Swp2dLi2Mpl.cc

#define MPL_CALC_PAT_OFFSET()						\
                if (dstyle == XGL_LPAT_FIXED_OFFSET || numpts > 1 || closed) {	\
                    XGLI_CALC_PAT_OFFSET(dstyle, bdash,			\
                             pat_data, lastnpix, dashlen, vector)	\
                }							\
                else /* Last segment(maybe clipped) when numpts = 1 */	\
                    /* TODO: line pattern balancing below */		\
                    vector.pat_offset = 0;
                    //vector.pat_offset = pl->ptn_last;


#define MPL_CLOSE_LINE()						\
		if (closed) {						\
		    vector.p1 = pt;					\
		    vector.p2 = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;	\
                    itfMgr->li3Vector(&vector, lcolor, &picked, do_retained);	\
		}

#define MPL_CLOSE_LINE_INTERP()						\
		if (closed) {						\
		    vector.p1 = pt;					\
                    vector.p1_color = color;				\
		    vector.p2 = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;	\
		    vector.p2_color = (Xgl_color*)pl->color_ptr.base_ptr;\
                    itfMgr->li3Vector(&vector, lcolor, &picked, do_retained);	\
		}

//
// Macros for wide lines ------------------------------------------------
//

#define MPL_DRAW_WIDE_VECTOR(interpolate)				\
{									\
		vector.p1 = pt;						\
		XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);			\
		vector.p2 = pt;						\
                if (numpts < 2 && !closed)				\
                    wide_control |= WIDE_CAP_ENABLE_P2;			\
                wideSolidVector(vector, wide_control, interpolate, do_retained);\
                if (!(wide_control & WIDE_JOIN_ENABLE))			\
                    /* draw cap above already */			\
                    wide_control |= WIDE_JOIN_ENABLE;			\
}


#define MPL_DRAW_WIDE_PAT_VECTOR(interpolate, lcolor, stroke_alt_color)	\
{									\
		vector.p1 = pt;						\
		XGLI_INCR(pt, Xgl_pt_f3d*, geom_step);			\
		vector.p2 = pt;						\
                if (numpts < 2 && !closed)				\
                    wide_control |= WIDE_CAP_ENABLE_P2;			\
                lastnpix = widePatternVector(vector, wide_control, interpolate, lcolor, stroke_alt_color, &curr_seg, &seg_remain, do_retained);\
                if (!(wide_control & WIDE_JOIN_ENABLE))			\
                    /* draw cap above already */			\
                    wide_control |= WIDE_JOIN_ENABLE;			\
}


#define MPL_CLOSE_WIDE_LINE()						\
{									\
		if (closed) {						\
		    vector.p1 = pt;                                     \
                    vector.p2 = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;     \
                    wide_control |= WIDE_CAP_ENABLE_P2;			\
		    wideSolidVector(vector, wide_control, FALSE, do_retained);\
		}							\
}
                

#define MPL_CLOSE_WIDE_PAT_LINE(lcolor, stroke_alt_color)		\
{									\
		if (closed) {						\
		    vector.p1 = pt;                                     \
                    vector.p2 = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;     \
                    wide_control |= WIDE_CAP_ENABLE_P2;			\
		    widePatternVector(vector, wide_control, FALSE, lcolor, stroke_alt_color, &curr_seg, &seg_remain, do_retained);\
		}							\
}


#define MPL_CLOSE_WIDE_LINE_INTERP()					\
{									\
		if (closed) {						\
		    vector.p1 = pt;                                     \
                    vector.p1_color = color;				\
                    vector.p2 = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;     \
		    vector.p2_color = (Xgl_color*)pl->color_ptr.base_ptr;\
                    wide_control |= WIDE_CAP_ENABLE_P2;			\
		    wideSolidVector(vector, wide_control, TRUE, do_retained);\
		}							\
}
                

// If stroke_alt_color != NULL, use stroke_alt_color instead of 
// interpolating vector's alt_color (because depth-cue is off)

#define MPL_CLOSE_WIDE_PAT_LINE_INTERP(stroke_alt_color)		\
{									\
		if (closed) {						\
		    vector.p1 = pt;                                     \
                    vector.p1_color = color;				\
                    vector.p2 = (Xgl_pt_f3d*)pl->geom_ptr.base_ptr;     \
		    vector.p2_color = (Xgl_color*)pl->color_ptr.base_ptr;\
                    wide_control |= WIDE_CAP_ENABLE_P2;			\
		    widePatternVector(vector, wide_control, TRUE, NULL, stroke_alt_color, &curr_seg, &seg_remain, do_retained);\
		}							\
}
                

#define MPL_SET_SURF_FRONT_COLOR(new_color)				\
{									\
    if (XGLI_COLOR_NOT_EQUAL(frontSurf.faceAttr->color, new_color, ctx->getDevice()->getColorType())) {						\
        ctx->setSurfFrontColor(new_color);				\
    }									\
}


// inline - swp member data not needed
inline
void SWP_LI2_CALC_DASH(XglLinePattern* pat,
                       float           offset,
                       Xgl_usgn32*     p_curr_seg,
                       float*          p_seg_remain)
{
    register Xgl_usgn32 index;
    float               incr_len = 0.0;
    const float*        actual_data = pat->getActualData();
 
    // regular error checking for offset not needed here
 
    if (pat->getLength() != 0.0) {
 
        // find the dash the offset is now in
        for (index=0; index<pat->getActualDataSize(); index++) {
            incr_len += actual_data[index];
            if (incr_len > offset) break;
        }
     
        if (index < pat->getActualDataSize()) {
            *p_curr_seg   = index;
            *p_seg_remain = incr_len - offset;
        }
        else {
            *p_curr_seg   = 0;
            *p_seg_remain = actual_data[0];
        }
    }
    else {  // probably not meaningful anyway
            *p_curr_seg   = 0;
            *p_seg_remain = actual_data[0];
    }

} 


int XglSwpCtx3dDef::li2MultiPolyline(XglPrimData* pd,
                                     Xgl_boolean  do_retained)
{
    TRACE("XglSwpCtx3dDef::li2MultiPolyline");
    
    Xgl_boolean              closed;    // close all polyline
    Xgl_color*               color;
    Xgl_usgn32               color_step;
    const XglStrokeGroup3d*  curr_stroke = ctx->getCurrentStroke();
    Xgl_boolean	             dcue_on = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;
    Xgl_boolean	             dcue_alt_pat = dcue_on && (curr_stroke->getStyle() == XGL_LINE_ALT_PATTERNED);
    int*                     flag;
    Xgl_usgn32               flag_step;
    Xgl_usgn32               geom_step;
    Xgl_usgn32               lastnpix;  // number of pixel drawn in last vector call
    const Xgl_color*         lcolor = NULL; // Non-null if not interp color
    XglLevel*                level;
    Xgl_usgn32               numpl;     // number of point list
    Xgl_usgn32               numpts;
    Xgl_boolean              picked;    // TODO: what?
    Xgli_point_list*         pl;
    Xgl_pt_f3d*              pt;
    Xgli_vector_3d           vector;

 
    // pd will never be NULL when it gets here

    dcue_on = ctx->getDepthCueMode() != XGL_DEPTH_CUE_OFF;

    // No alt_color "vertex" color when depth_cue off
    // NOTE: work around 1105764
    // dcue_alt_pat = dcue_on && (curr_stroke->getStyle() == XGL_LINE_ALT_PATTERNED);
    dcue_alt_pat = FALSE;

    closed = (Xgl_boolean)(pd->getProcessFlags() & XGLI_CLOSE_FLAG);
 
    level  = pd->getCurrentLevelData();
    numpl  = level->getNumPointLists();
    pl     = level->getPointLists();

    // initialize vector's pointers to NULL - LI3 depends on that
    vector.p1           = vector.p2 = NULL;
    vector.p1_color     = vector.p2_color = 
    vector.p1_alt_color = vector.p2_alt_color 
                        = NULL;

    //
    // NOTE: TODO: In the current release, the z in the output pt list
    // is modified and then rendered. This may in some cases result in 
    // modifying of the application's pt list. In order to avoid this,
    // if dc_offset is on, we need to copy the pts into tmp storage and apply
    //  the dc_offset before calling the li3Vector. 
    //
    if ((curr_stroke->getDcOffset() != XGLI_DC_OFFSET_NONE)&&
        (ctx->getHlhsrMode() == XGL_HLHSR_Z_BUFFER)) {
        Xgli_point_list*   tmp_pl = pl;
        float               z_offset;
        if (curr_stroke->getDcOffset()  == XGLI_DC_OFFSET_FRONT) {
            for (Xgl_usgn32 n = 0; n < numpl; n++, tmp_pl++) {
                Xgl_pt_f3d* tmp_ptr = (Xgl_pt_f3d*)tmp_pl->geom_ptr.base_ptr;
                Xgl_usgn32  step = tmp_pl->geom_ptr.step_size;
                XgliUtComputeZTolerance(tmp_pl, &z_offset);
                for (Xgl_usgn32 m = 0; m < tmp_pl->current_num_points; m++) {
                    tmp_ptr->z -= z_offset;
                    XGLI_INCR(tmp_ptr, Xgl_pt_f3d*,step);
                }                               
            }
        }
        else if (curr_stroke->getDcOffset() == XGLI_DC_OFFSET_BACK) {
            for (Xgl_usgn32 n = 0; n < numpl; n++, tmp_pl++) {
                Xgl_pt_f3d* tmp_ptr = (Xgl_pt_f3d*)tmp_pl->geom_ptr.base_ptr;
                Xgl_usgn32  step = tmp_pl->geom_ptr.step_size;
                XgliUtComputeZTolerance(tmp_pl, &z_offset);
                for (Xgl_usgn32 m = 0; m < tmp_pl->current_num_points; m++) {
                    tmp_ptr->z += z_offset;
                    XGLI_INCR(tmp_ptr, Xgl_pt_f3d*,step);
                }                               
            }
        }
    }

    // initialize step sizes
    geom_step = pl->geom_ptr.step_size;
    flag_step = pl->flag_ptr.step_size;
    color_step = pl->color_ptr.step_size;

    // check wide line or thin line
    // the goal is to optimize thin solid lines

    // NOTE: Just draw wide edge as thin edge for now
    //if (1) {  // 1-pixel wide lines

    if (curr_stroke->getWidthScaleFactor() < 2.0) {  // 1-pixel wide lines

        Xgl_line_style          line_style;
        Xgli_vector_control_3d  vec_control;

        // set vector control
        setVectorControl(vec_control);

        if ((line_style=curr_stroke->getStyle()) == XGL_LINE_SOLID) {  // solid lines
            // select color, pack data, and draw one line at a time
            if (!dcue_on &&
                ((curr_stroke->getColorSelector() == XGL_LINE_COLOR_CONTEXT) || 
                 !(pl->pt_type & XGL__CLR)
                )
               ) {  // use context color and set once

                lcolor = &(curr_stroke->getColor());
 
                if (pl->pt_type & XGL__FLG) {    // w/ flags 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        INIT_FLAG();
                        
                        while (--numpts) {
                            MPL_CHECK_FLAG();
                            MPL_DRAW_VECTOR();
                        }                        
                        MPL_CLOSE_LINE();
                    }
                } 
                else { 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        
                        while (--numpts) {
                            MPL_DRAW_VECTOR();
                        }                        
                        MPL_CLOSE_LINE(); 
                    }
                } 
            }
            else { 
                if (curr_stroke->getColorInterp() ||
                    (dcue_on && ctx->getDepthCueInterp())
                   ) {  // interpolate two vertex colors
  
                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            INIT_FLAG();
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_CHECK_FLAG_INTERP();
                                MPL_INTERP_COLOR();
                                MPL_DRAW_VECTOR();
                            }                        
                            MPL_CLOSE_LINE_INTERP(); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_INTERP_COLOR();
                                MPL_DRAW_VECTOR();
                            }                        
                            MPL_CLOSE_LINE_INTERP(); 
                        }
                    } 
                }
                else {  // use vertex color n+1
                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            INIT_FLAG();
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                MPL_CHECK_FLAG();
                                MPL_DRAW_VECTOR();
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            MPL_CLOSE_LINE(); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                MPL_DRAW_VECTOR();
                            }                            
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            MPL_CLOSE_LINE(); 
                        }
                    } 
                }
            }
        }
        else {	// patterned lines, do offset and alt.colors

            XglLinePattern*   pat      = curr_stroke->getPattern();
            const float*      pat_data = pat->getActualData();
            Xgl_lpat_style    dstyle   = pat->getStyle();
            Xgl_lpat_bal_dash bdash    = pat->getBalancedDash();
            int               dashlen  = (int)pat->getLength();
            int               doffset  = (int)pat->getOffset();
            Xgl_color*        alt_color;
            Xgl_usgn32        alt_color_step = pl->alt_color_ptr.step_size;

            // select color, pack data, and draw one line at a time
            if (!dcue_on && 
                ((curr_stroke->getColorSelector() == XGL_LINE_COLOR_CONTEXT) || 
                 !(pl->pt_type & XGL__CLR)
                )
               ) {  // use stroke color and set once

                lcolor = &(curr_stroke->getColor());
 
                if (pl->pt_type & XGL__FLG) {    // w/ flags 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        INIT_FLAG();
                        INIT_PAT_DATA();
                        
                        while (--numpts) {
                            MPL_CHECK_FLAG_PAT();
                            MPL_DRAW_VECTOR();
                            MPL_CALC_PAT_OFFSET();
                        }                        
                        MPL_CLOSE_LINE(); 
                    }
                } 
                else { 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        INIT_PAT_DATA();
                        
                        while (--numpts) {
                            MPL_DRAW_VECTOR();
                            MPL_CALC_PAT_OFFSET();
                        }                        
                        MPL_CLOSE_LINE(); 
                    }
                } 
            }
            else { 


                if (curr_stroke->getColorInterp() ||
                    (dcue_on && ctx->getDepthCueInterp())
                   ) {  // interpolate two vertex colors
  
                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            INIT_FLAG();
                            INIT_PAT_DATA(); 
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_CHECK_FLAG_PAT_INTERP();
                                MPL_INTERP_COLOR();
                                if (dcue_alt_pat)
                                    MPL_INTERP_ALT_COLOR();
                                MPL_DRAW_VECTOR();
                                MPL_CALC_PAT_OFFSET();
                            }                        

                            if (dcue_alt_pat) {
                                vector.p1_alt_color = alt_color;
                                vector.p2_alt_color = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            } 
                            MPL_CLOSE_LINE_INTERP(); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            INIT_PAT_DATA(); 
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_INTERP_COLOR();
                                if (dcue_alt_pat)
                                    MPL_INTERP_ALT_COLOR();
                                MPL_DRAW_VECTOR();
                                MPL_CALC_PAT_OFFSET();
                            }                        

                            if (dcue_alt_pat) {
                                vector.p1_alt_color = alt_color;
                                vector.p2_alt_color = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            } 
                            MPL_CLOSE_LINE_INTERP(); 
                        }
                    } 
                }
                else {  // use vertex color n+1
                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            INIT_FLAG();
                            INIT_PAT_DATA(); 
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                if (dcue_alt_pat)
                                    XGLI_INCR(alt_color, Xgl_color*, alt_color_step);
                                MPL_CHECK_FLAG_PAT();
                                if (dcue_alt_pat)
                                    MPL_ALT_COLOR_CTL();
                                MPL_DRAW_VECTOR();
                                MPL_CALC_PAT_OFFSET();
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat) {
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                                MPL_ALT_COLOR_CTL();
                            }
                            MPL_CLOSE_LINE(); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            INIT_PAT_DATA(); 
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                if (dcue_alt_pat) {
                                    XGLI_INCR(alt_color, Xgl_color*, alt_color_step);
                                    MPL_ALT_COLOR_CTL();
                                }
                                MPL_DRAW_VECTOR();
                                MPL_CALC_PAT_OFFSET();
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat) {
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                                MPL_ALT_COLOR_CTL();
                            }
                            MPL_CLOSE_LINE(); 
                        }
                    } 
                }
            }
        }   // if solid lines
    }
    else {	// multi-pixel wide lines

        // NOTE: Ideally this should probably be a separate routine, but
        //       we need every bit of performance speed up we can get ...

        Xgl_line_style        line_style;
        Xgl_boolean	      wide_control;     // control end caps & join

        // initialize the point types for the wide line point lists
        wPlOut.pt_type = pl->pt_type & ~XGL__FLG;
        wPlIn1.pt_type = pl->pt_type & ~XGL__FLG;
        wPlIn2.pt_type = pl->pt_type & ~XGL__FLG;

        // no need to set vector control

        // cache surface attributes
        Xgl_surf_illumination surf_fr_illum   = frontSurf.faceAttr3d->illumination;
        Xgl_surf_color_sel    surf_fr_clr_sel = frontSurf.faceAttr->color_selector;
        Xgl_surf_fill_style   surf_fr_fill_style = frontSurf.faceAttr->fill_style;
        Xgl_boolean           face_dist       = ctx->getSurfFaceDistinguish();
        Xgl_boolean           edge_flag       = ctx->getSurfEdgeFlag();
        
        // TODO: what about silhouette edges??

        // make sure ProcessFlags is not CLOSED
        wPd.unsetProcessFlags(XGLI_CLOSE_FLAG);

        // set surface attributes to render wide lines as surface
        if (surf_fr_illum != XGL_ILLUM_NONE)
            ctx->setSurfFrontIllumination(XGL_ILLUM_NONE);

        if (surf_fr_fill_style != XGL_SURF_FILL_SOLID)
            ctx->setSurfFrontFillStyle(XGL_SURF_FILL_SOLID);

        if (face_dist)
            ctx->setSurfFaceDistinguish(FALSE);

        if (edge_flag)
            ctx->setSurfEdgeFlag(FALSE);

        // NOTE: don't need to worry about transparency - no hollow wide lines
        
        if ((line_style=curr_stroke->getStyle()) == XGL_LINE_SOLID) {  // solid lines
            // select color, pack data, and draw one line at a time
            if (ctx->getDepthCueMode() == XGL_DEPTH_CUE_OFF &&
                ((curr_stroke->getColorSelector() == XGL_LINE_COLOR_CONTEXT) || 
                 !(pl->pt_type & XGL__CLR)
                )
               ) {  // use stroke color and set once

                Xgl_color surf_fr_color = ctx->getSurfFrontColor();

                // set color selector to use context color
                if (surf_fr_clr_sel != XGL_SURF_COLOR_CONTEXT) 
                    ctx->setSurfFrontColorSelector(XGL_SURF_COLOR_CONTEXT);

                MPL_SET_SURF_FRONT_COLOR(curr_stroke->getColor());
 
                if (pl->pt_type & XGL__FLG) {    // w/ flags 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        wide_control = 0;	// reset wide_control
                        INIT_FLAG();
                        
                        while (--numpts) {
                            MPL_CHECK_WIDE_FLAG();
                            MPL_DRAW_WIDE_VECTOR(FALSE);
                        }                        
                        MPL_CLOSE_WIDE_LINE();
                    }
                } 
                else { 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        wide_control = 0;	// reset wide_control
                        
                        while (--numpts) {
                            MPL_DRAW_WIDE_VECTOR(FALSE);
                        }                        
                        MPL_CLOSE_WIDE_LINE(); 
                    }
                } 

                // set original attributes back
                MPL_SET_SURF_FRONT_COLOR(surf_fr_color);

                // color selector reset at the end
            }
            else { 
                // depth-cue mode will be turned off if on now
                Xgl_depth_cue_mode dcue_mode = ctx->getDepthCueMode();

                // Turn depth-cue off for caps and joints and
                // for color n+1 case below
                if (dcue_on)
                    ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);

                if (curr_stroke->getColorInterp() ||
                    (dcue_on && ctx->getDepthCueInterp())
                   ) {  // interpolate two vertex colors

                    Xgl_color surf_fr_color = ctx->getSurfFrontColor();

                    // when drawing the vector, 
                    // 1) set XGL_ILLUM_NONE (and XGL_DEPTH_CUE_OFF) for
                    //    caps and joints to force using surfFrontColor
                    // 2) set XGL_ILLUM_PER_VERTEX for the vector to
                    //    force vertex color interpolation

                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            INIT_FLAG();
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_CHECK_WIDE_FLAG_INTERP();
                                MPL_INTERP_COLOR();
                                MPL_DRAW_WIDE_VECTOR(TRUE);
                            }                        
                            MPL_CLOSE_WIDE_LINE_INTERP(); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_INTERP_COLOR();
                                MPL_DRAW_WIDE_VECTOR(TRUE);
                            }                        
                            MPL_CLOSE_WIDE_LINE_INTERP(); 
                        }
                    } 
               
                    // restore original attributes
                    MPL_SET_SURF_FRONT_COLOR(surf_fr_color);
                }
                else {  // use vertex color n+1
                    Xgl_color surf_fr_color = ctx->getSurfFrontColor();

                    // set color selector to use context color
                    if (surf_fr_clr_sel != XGL_SURF_COLOR_CONTEXT)
                        ctx->setSurfFrontColorSelector(XGL_SURF_COLOR_CONTEXT);

                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            INIT_FLAG();
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                MPL_CHECK_WIDE_FLAG();
                                MPL_SET_SURF_FRONT_COLOR(*lcolor);
                                MPL_DRAW_WIDE_VECTOR(FALSE);
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            MPL_CLOSE_WIDE_LINE(); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                MPL_SET_SURF_FRONT_COLOR(*lcolor);
                                MPL_DRAW_WIDE_VECTOR(FALSE);
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            MPL_CLOSE_WIDE_LINE(); 
                        }
                    } 

                    // set original attributes back
                    ctx->setSurfFrontColor(surf_fr_color);

                    // color selector reset at the end
                }

                // reset depth-cue mode to be on
                if (dcue_mode != XGL_DEPTH_CUE_OFF)
                    ctx->setDepthCueMode(dcue_mode);
            }
        }
        else {	// patterned lines, do offset and alt.colors

            XglLinePattern*   pat      = curr_stroke->getPattern();
            const float*      pat_data = pat->getActualData();
            Xgl_lpat_style    dstyle   = pat->getStyle();
            Xgl_lpat_bal_dash bdash    = pat->getBalancedDash();
            int               dashlen  = (int)pat->getLength();
            int               doffset  = (int)pat->getOffset();  
            Xgl_usgn32        curr_seg;
            float             seg_remain;
            Xgl_color*        alt_color;
            Xgl_usgn32        alt_color_step = pl->alt_color_ptr.step_size;

            // select color, pack data, and draw one line at a time
            if (ctx->getDepthCueMode() == XGL_DEPTH_CUE_OFF &&
                ((curr_stroke->getColorSelector() == XGL_LINE_COLOR_CONTEXT) || 
                 !(pl->pt_type & XGL__CLR)
                )
               ) {  // use stroke color and set once

                Xgl_color surf_fr_color = ctx->getSurfFrontColor();

                // only need to set once if no alt_color
                if (curr_stroke->getStyle() != XGL_LINE_ALT_PATTERNED) {
                    // set color selector to use context color
                    if (surf_fr_clr_sel != XGL_SURF_COLOR_CONTEXT)
                        ctx->setSurfFrontColorSelector(XGL_SURF_COLOR_CONTEXT);
 
                    MPL_SET_SURF_FRONT_COLOR(curr_stroke->getColor());
                }

                if (pl->pt_type & XGL__FLG) {    // w/ flags 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        wide_control = 0;	// reset wide_control
                        INIT_FLAG();
                        INIT_WIDE_PAT_DATA();
                        
                        while (--numpts) {
                            MPL_CHECK_WIDE_FLAG_PAT();
                            MPL_DRAW_WIDE_PAT_VECTOR(FALSE, NULL, NULL);
                            MPL_CALC_PAT_OFFSET();
                        }                        
                        MPL_CLOSE_WIDE_PAT_LINE(NULL, NULL); 
                    }
                } 
                else { 
                    for (; numpl--; pl++) {
                        INIT_GEOM();
                        wide_control = 0;	// reset wide_control
                        INIT_WIDE_PAT_DATA();
                        
                        while (--numpts) {
                            MPL_DRAW_WIDE_PAT_VECTOR(FALSE, NULL, NULL);
                            MPL_CALC_PAT_OFFSET();
                        }                        
                        MPL_CLOSE_WIDE_PAT_LINE(NULL, NULL); 
                    }
                } 

                // set original attributes back
                MPL_SET_SURF_FRONT_COLOR(surf_fr_color);

                // color selector reset at the end
            }
            else { 
               // depth-cue mode will be turn off if on now
                Xgl_depth_cue_mode dcue_mode = ctx->getDepthCueMode();
                const Xgl_color*   stroke_alt_color = NULL;

                // Turn depth-cue off for caps and joints and
                // for color n+1 case below
                if (dcue_on)
                    ctx->setDepthCueMode(XGL_DEPTH_CUE_OFF);
/*      ****>>> NOTE: work around 1105764
                else	// do not interpolate alt_color if depth-cue off
*/
                   if (curr_stroke->getStyle() == XGL_LINE_ALT_PATTERNED)
                       stroke_alt_color = &(curr_stroke->getAltColor());

                if (curr_stroke->getColorInterp() ||
                    (dcue_on && ctx->getDepthCueInterp())
                   ) {  // interpolate two vertex colors

                    Xgl_color surf_fr_color = ctx->getSurfFrontColor();

                    // when drawing the vector,
                    // 1) set XGL_ILLUM_NONE (and XGL_DEPTH_CUE_OFF) for
                    //    caps and joints to force using surfFrontColor
                    // 2) set XGL_ILLUM_PER_VERTEX for the vector to
                    //    force vertex color interpolation
  
                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            INIT_FLAG();
                            INIT_WIDE_PAT_DATA(); 
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_CHECK_WIDE_FLAG_PAT_INTERP();
                                MPL_INTERP_COLOR();
                                if (dcue_alt_pat) {
                                    MPL_INTERP_ALT_COLOR();
                                    MPL_DRAW_WIDE_PAT_VECTOR(TRUE, NULL, NULL);
                                }
                                else {
                                    MPL_DRAW_WIDE_PAT_VECTOR(TRUE, NULL, stroke_alt_color);
                                }

                                MPL_CALC_PAT_OFFSET();
                            }                        

                            if (dcue_alt_pat) {
                                vector.p1_alt_color = alt_color;
                                vector.p2_alt_color = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                                MPL_CLOSE_WIDE_PAT_LINE_INTERP(NULL); 
                            } 
                            else
                                MPL_CLOSE_WIDE_PAT_LINE_INTERP(stroke_alt_color); 
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            INIT_WIDE_PAT_DATA(); 
                            color  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                MPL_INTERP_COLOR();
                                if (dcue_alt_pat) {
                                    MPL_INTERP_ALT_COLOR();
                                    MPL_DRAW_WIDE_PAT_VECTOR(TRUE, NULL, NULL);
                                }
                                else 
                                    MPL_DRAW_WIDE_PAT_VECTOR(TRUE, NULL, stroke_alt_color);

                                MPL_CALC_PAT_OFFSET();
                            }                        

                            if (dcue_alt_pat) {
                                vector.p1_alt_color = alt_color;
                                vector.p2_alt_color = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                                MPL_CLOSE_WIDE_PAT_LINE_INTERP(NULL); 
                            } 
                            else {
                                MPL_CLOSE_WIDE_PAT_LINE_INTERP(stroke_alt_color); 
                            }
                        }
                    } 

                    // restore original attributes
                    MPL_SET_SURF_FRONT_COLOR(surf_fr_color);
                }
                else {  // use vertex color n+1
                    Xgl_color surf_fr_color = ctx->getSurfFrontColor();
 
                    // set color selector to use context color
                    if (curr_stroke->getStyle() != XGL_LINE_ALT_PATTERNED) {
                        if (surf_fr_clr_sel != XGL_SURF_COLOR_CONTEXT)
                            ctx->setSurfFrontColorSelector(XGL_SURF_COLOR_CONTEXT);
                    }

                    if (pl->pt_type & XGL__FLG) {    // w/ flags 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            INIT_FLAG();
                            INIT_WIDE_PAT_DATA(); 
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                if (dcue_alt_pat)
                                    XGLI_INCR(alt_color, Xgl_color*, alt_color_step);
                                MPL_CHECK_WIDE_FLAG_PAT();

                                if (dcue_alt_pat) {
                                    MPL_DRAW_WIDE_PAT_VECTOR(FALSE, lcolor, alt_color);
                                }
                                else {
                                    MPL_DRAW_WIDE_PAT_VECTOR(FALSE, lcolor, stroke_alt_color);
                                }

                                MPL_CALC_PAT_OFFSET();
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat) {
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                                MPL_CLOSE_WIDE_PAT_LINE(lcolor, alt_color); 
                            }
                            else {
                                MPL_CLOSE_WIDE_PAT_LINE(lcolor, stroke_alt_color); 
                            }
                        }
                    } 
                    else { 
                        for (; numpl--; pl++) {
                            INIT_GEOM();
                            wide_control = 0;	// reset wide_control
                            INIT_WIDE_PAT_DATA(); 
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat)
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                            
                            while (--numpts) {
                                XGLI_CONST_INCR(lcolor, const Xgl_color*, color_step);
                                if (dcue_alt_pat) {
                                    XGLI_INCR(alt_color, Xgl_color*, alt_color_step);
                                    MPL_DRAW_WIDE_PAT_VECTOR(FALSE, lcolor, alt_color);
                                }
                                else
                                    MPL_DRAW_WIDE_PAT_VECTOR(FALSE, lcolor, stroke_alt_color);
                                MPL_CALC_PAT_OFFSET();
                            }                        
                            // use first color for close line
                            lcolor  = (Xgl_color*)pl->color_ptr.base_ptr;
                            if (dcue_alt_pat) {
                                alt_color  = (Xgl_color*)pl->alt_color_ptr.base_ptr;
                                MPL_CLOSE_WIDE_PAT_LINE(lcolor, alt_color); 
                            }
                            else
                                MPL_CLOSE_WIDE_PAT_LINE(lcolor, stroke_alt_color); 
                        }
                    } 

                    // set original attributes back
                    ctx->setSurfFrontColor(surf_fr_color);

                    // color selector reset at the end

                }

                // reset depth-cue mode to be on
                if (dcue_mode != XGL_DEPTH_CUE_OFF)
                    ctx->setDepthCueMode(dcue_mode);
            }
        }   // if solid lines

        // restore original surface attributes
        if (surf_fr_illum != frontSurf.faceAttr3d->illumination)
            ctx->setSurfFrontIllumination(surf_fr_illum);

        if (surf_fr_clr_sel != frontSurf.faceAttr->color_selector)
            ctx->setSurfFrontColorSelector(surf_fr_clr_sel);

        if (surf_fr_fill_style != XGL_SURF_FILL_SOLID)
            ctx->setSurfFrontFillStyle(surf_fr_fill_style);

        if (face_dist)	// orig face_dist == TRUE
            ctx->setSurfFaceDistinguish(TRUE);

        if (edge_flag)	// orig edge_flag == TRUE
            ctx->setSurfEdgeFlag(TRUE);
    }

    return(1);
}
