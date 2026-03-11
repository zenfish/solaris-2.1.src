/*
 * Copyright (c) 1992 by Sun Microsystems, Inc.
 */

#ifndef _XGLI_XLIB3DLI2MPL_H
#define _XGLI_XLIB3DLI2MPL_H

#pragma ident	"@(#)Xlib3dLi2Mpl.h	1.5	92/06/12 SMI"

// 
// This file define the inline member functions for drawing line by line
// 	for the following situations:
//     		XLIB_VERTEX_COLOR	vertex color is used
//     		XLIB_VERTEX_FLAG	vertex flag is used
// These three inline functions rely on the variation of one macro.
//
// Used only in:
//	XglDpCtx3dXlib::li2MultiPolyline
//		xlib/Xlib3dLi2Mpl.cc
//

// Vertex Color is Used, Vertex Flag is not


void XglDpCtx3dXlib::drawLineWithVColor( Xgl_pt_f3d*& xglpts, Xgli_point_list*& ipt_lists,
     long numpl, Xgl_boolean closed, Drawable drawBuf)
{
    int             x0, y0;
    Xgl_pt_f3d*     prev_xglpts;
    long            numpts;
    Xgl_usgn32      geom_step;
    Xgl_color*      p_v_color;
    Xgl_color*      p_v_color0;

    for (long i = 0; i < numpl; i++, ipt_lists++) {
        p_v_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        p_v_color0 = p_v_color;

        xglpts = (Xgl_pt_f3d*) ipt_lists->geom_ptr.base_ptr;
        geom_step = ipt_lists->geom_ptr.step_size;

        x0 = (int)xglpts->x;
        y0 = (int)xglpts->y;

        numpts = ipt_lists->current_num_points;
        for (long j = 1; j < numpts; j++) {
            prev_xglpts = xglpts;
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_INCR(p_v_color, Xgl_color*, ipt_lists->color_ptr.step_size);
            SET_X_FOREGROUND((*p_v_color));

            XDrawLine(display, drawBuf, gc,
                    (int)prev_xglpts->x, (int)prev_xglpts->y, (int)xglpts->x, (int)xglpts->y);
        }
        if (closed) { 
            SET_X_FOREGROUND((*p_v_color0));
            XDrawLine(display, drawBuf, gc,
                (int)xglpts->x, (int)xglpts->y, x0, y0);
        }
    }
}
 

// Vertex Color and Vertex Flag are used


void XglDpCtx3dXlib::drawLineWithVColorNFlag( Xgl_pt_f3d*& xglpts, Xgli_point_list*& ipt_lists,
     long numpl, Xgl_boolean closed, Drawable drawBuf)
{
    const XglStrokeGroup* curr_stroke = ctx->getCurrentStroke();
    int                   flagmask = (int)curr_stroke->getFlagMask();
    int                   expflag = (int)curr_stroke->getExpectedFlagValue();
    int                   x0, y0;
    Xgl_boolean           close;
    Xgl_pt_f3d*           prev_xglpts;
    long                  numpts;
    Xgl_usgn32            geom_step;
    int*                  p_v_flag;
    Xgl_color*            p_v_color;
    Xgl_color*            p_v_color0;

    for (long i = 0; i < numpl; i++, ipt_lists++) {
        p_v_flag = (int*)ipt_lists->flag_ptr.base_ptr;
        close = closed && ((*p_v_flag & flagmask) == expflag);

        p_v_color = (Xgl_color*)ipt_lists->color_ptr.base_ptr;
        p_v_color0 = p_v_color;

        xglpts = (Xgl_pt_f3d*) ipt_lists->geom_ptr.base_ptr; 
        geom_step = ipt_lists->geom_ptr.step_size;

        x0 = (int)xglpts->x;
        y0 = (int)xglpts->y;

        numpts = ipt_lists->current_num_points;
        for (long j = 1; j < numpts; j++) {
            prev_xglpts = xglpts;
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_INCR(p_v_flag, int*, ipt_lists->flag_ptr.step_size);
            if (!(*p_v_flag & expflag))
                continue;

            XGLI_INCR(p_v_color, Xgl_color*, ipt_lists->color_ptr.step_size);
            SET_X_FOREGROUND((*p_v_color));
            XDrawLine(display, drawBuf, gc,
                (int)prev_xglpts->x, (int)prev_xglpts->y, (int)xglpts->x, (int)xglpts->y);
        }
        if (close) {
            SET_X_FOREGROUND((*p_v_color0));
            XDrawLine(display, drawBuf, gc,
                (int)xglpts->x, (int)xglpts->y, x0, y0);
        }
    }
}


// Vertex Flag is used, Vertex Color is not


void XglDpCtx3dXlib::drawLineWithVFlag(Xgl_pt_f3d*& xglpts, Xgli_point_list*& ipt_lists,
    long numpl, Xgl_boolean closed, Drawable drawBuf)
{
    const XglStrokeGroup* curr_stroke = ctx->getCurrentStroke();
    int                   flagmask = (int)curr_stroke->getFlagMask();
    int                   expflag = (int)curr_stroke->getExpectedFlagValue();

    int                   x0, y0;
    Xgl_boolean           close;
    Xgl_pt_f3d*           prev_xglpts;
    long                  numpts;
    Xgl_usgn32            geom_step;
    int*                  p_v_flag;

    for (long i = 0; i < numpl; i++, ipt_lists++) {
        p_v_flag = (int*)ipt_lists->flag_ptr.base_ptr;
        close = closed && ((*p_v_flag & flagmask) == expflag);
        xglpts = (Xgl_pt_f3d*) ipt_lists->geom_ptr.base_ptr; 
        geom_step = ipt_lists->geom_ptr.step_size;

        x0 = (int)xglpts->x;
        y0 = (int)xglpts->y;

        numpts = ipt_lists->current_num_points;
        for (long j = 1; j < numpts; j++) {
            prev_xglpts = xglpts;
            XGLI_INCR(xglpts, Xgl_pt_f3d*, geom_step);
            XGLI_INCR(p_v_flag, int*, ipt_lists->flag_ptr.step_size);
            if (!(*p_v_flag & expflag))
                continue;

            XDrawLine(display, drawBuf, gc,
                (int)prev_xglpts->x, (int)prev_xglpts->y, (int)xglpts->x, (int)xglpts->y);
        }
        if (close)
            XDrawLine(display, drawBuf, gc,
                (int)xglpts->x, (int)xglpts->y, x0, y0);
    }
}

#endif  /* _XGLI_XLIB3DLI2MPL_H */
